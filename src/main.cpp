#include "lobster.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <thread>
#include <unistd.h>

namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
volatile std::sig_atomic_t stopped = 0;
void stop(int) { stopped = 1; }

struct Screen {
    bool live = isatty(STDOUT_FILENO);
    Screen() {
        if (live) std::cout << "\033[2J\033[H\033[?25l" << std::flush;
    }
    ~Screen() {
        if (live) std::cout << "\033[0m\033[?25h" << std::flush;
    }
};

std::string price(Price p) {
    std::ostringstream out;
    out << p / 10000 << '.' << std::setfill('0') << std::setw(4) << p % 10000;
    return out.str();
}

void compareBooks(const OrderBookSnapshot& historical, const OrderBookSnapshot& local,
                  const std::string& timestamp, double speed, OrderID count,
                  const std::optional<TradeInfo>& last, bool live) {
    std::ostringstream out;
    const auto reset = live ? "\033[0m" : "";
    const auto newline = live ? "\033[K\n" : "\n";
    if (live) out << "\033[H";
    int t = static_cast<int>(std::stod(timestamp));
    out << "LOBSTER   " << std::setfill('0') << std::setw(2) << t / 3600 << ':'
        << std::setw(2) << t / 60 % 60 << ':' << std::setw(2) << t % 60
        << std::setfill(' ') << "    " << speed << "x    Event " << count << newline;
    auto spread = [](const OrderBookSnapshot& s) -> std::string {
        if (s.bids.empty() || s.asks.empty()) return "--";
        return price(s.asks.front().price - s.bids.front().price);
    };
    out << std::left << std::setw(37) << ("HISTORICAL     Spread " + spread(historical))
        << " | RECONSTRUCTED  Spread " << spread(local) << std::right << newline;
    const std::string header = "     SIZE       BID       ASK    SIZE";
    out << header << " | " << header << newline;
    int differences = 0;
    for (size_t i = 0; i < 10; ++i) {
        auto side = [&](const auto& levels, const auto& reference, bool bid, bool mark) {
            bool present = i < levels.size();
            bool differs = present != (i < reference.size()) ||
                (present && (levels[i].price != reference[i].price ||
                             levels[i].volume != reference[i].volume));
            if (mark && differs) ++differences;
            if (live) out << (bid ? "\033[92m" : "\033[91m");
            auto p = present ? price(levels[i].price) : "--";
            auto q = present ? std::to_string(levels[i].volume) : "--";
            if (bid) out << std::setw(9) << q << std::setw(10) << p;
            else out << std::setw(10) << p << std::setw(8) << q;
            out << reset;
            if (mark) {
                if (differs && live) out << "\033[1;93m";
                out << (differs ? '*' : ' ') << reset;
            }
        };
        side(historical.bids, historical.bids, true, false);
        side(historical.asks, historical.asks, false, false);
        out << " |";
        side(local.bids, historical.bids, true, true);
        side(local.asks, historical.asks, false, true);
        out << newline;
    }
    out << "* Price or size differs at " << differences << "/20 levels    Last simulated fill ";
    if (last) out << last->quantity_ << " @ " << price(last->price_);
    else out << "--";
    out << newline;
    if (live) out << "\033[J";
    std::cout << out.str() << std::flush;
}

void render(const OrderBook& book, const std::string& timestamp, double speed,
            OrderID count, const std::optional<TradeInfo>& last, bool live) {
    auto snapshot = book.getSnapshot(10);
    Quantity peak = 1;
    for (auto side : {&snapshot.bids, &snapshot.asks})
        for (const auto& level : *side) peak = std::max(peak, level.volume);

    std::ostringstream out;
    auto reset = live ? "\033[0m" : "";
    auto green = live ? "\033[92m" : "";
    auto red = live ? "\033[91m" : "";
    int seconds = static_cast<int>(std::stod(timestamp));
    if (live) out << "\033[H";
    out << "LOBSTER  |  " << std::setfill('0') << std::setw(2) << seconds / 3600
        << ':' << std::setw(2) << seconds / 60 % 60 << ':' << std::setw(2)
        << seconds % 60 << std::setfill(' ') << "  |  " << speed << "x  |  "
        << count << " events  |  " << book.size() << " resting orders\n"
        << "---------------------------------------------------------------------\n"
        << green << std::setw(21) << "SIZE" << std::setw(12) << "BID" << reset
        << " | " << red << std::left << std::setw(12) << "ASK" << std::right
        << std::setw(9) << "SIZE" << reset << "\n";
    auto bar = [peak](Quantity q) {
        return std::string(std::max(1, int(11.0 * q / peak)), '#');
    };
    for (size_t i = 0; i < 10; ++i) {
        if (i < snapshot.bids.size()) {
            auto [p, q] = snapshot.bids[i];
            out << green << std::setw(11) << bar(q) << std::setw(10) << q
                << std::setw(12) << price(p) << reset;
        } else out << std::string(33, ' ');
        out << " | ";
        if (i < snapshot.asks.size()) {
            auto [p, q] = snapshot.asks[i];
            out << red << std::left << std::setw(12) << price(p) << std::right
                << std::setw(9) << q << ' ' << bar(q) << reset;
        }
        out << '\n';
    }
    auto spread = book.getSpread();
    out << "---------------------------------------------------------------------\n"
        << "Spread " << (spread ? price(*spread) : "--") << "    Last fill ";
    if (last) out << last->quantity_ << " @ " << price(last->price_);
    else out << "--";
    out << "\n";
    if (live) out << "\033[J";
    std::string frame = out.str();
    if (live) {
        // Erase stale characters at the end of each row without clearing the screen.
        for (size_t i = 0; (i = frame.find('\n', i)) != std::string::npos; i += 4)
            frame.insert(i, "\033[K");
    }
    std::cout << frame << std::flush;
}
}

int main(int argc, char** argv) try {
    if (argc > 4 || (argc > 1 && std::string(argv[1]) == "--help")) {
        std::cout << "Usage: Exchange [speed multiplier (default 100)] [LOBSTER message CSV] [orderbook CSV or - for standalone]\n";
        return argc > 4;
    }
    std::string arg = argc > 1 ? argv[1] : "100";
    size_t consumed;
    double speed = std::stod(arg, &consumed);
    if (consumed != arg.size() || !std::isfinite(speed) || speed <= 0)
        throw std::invalid_argument("Expected a positive replay speed");
    auto path = argc > 2 ? argv[2] : DEFAULT_MESSAGES;
    std::ifstream input(path);
    if (!input) throw std::runtime_error(std::string("Cannot open ") + path);
    std::string paired(path);
    auto token = paired.rfind("_message_");
    if (argc == 4) paired = argv[3];
    else if (token != std::string::npos) paired.replace(token, 9, "_orderbook_");
    else paired = "-";
    std::ifstream snapshots;
    OrderBookSnapshot historical;
    if (paired != "-") {
        snapshots.open(paired);
        if (!snapshots) throw std::runtime_error("Cannot open " + paired + " (use - for standalone)");
    }
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);
    Screen screen;
    OrderBook book;
    lobster::Message message;
    OrderID count = 0;
    std::optional<TradeInfo> last;
    std::string timestamp;
    auto draw = [&] {
        if (snapshots.is_open())
            compareBooks(historical, book.getSnapshot(10), timestamp, speed, count, last, screen.live);
        else render(book, timestamp, speed, count, last, screen.live);
    };
    double first = 0;
    auto start = Clock::now();
    auto refresh = start;
    while (!stopped && lobster::read(input, message)) {
        double time = std::stod(message.timestamp);
        if (!count) first = time;
        auto due = start + std::chrono::duration<double>((time - first) / speed);
        while (!stopped && Clock::now() < due)
            std::this_thread::sleep_until(std::min(decltype(due)(Clock::now() + 50ms), due));
        if (stopped) break;
        if (snapshots.is_open() && !lobster::readSnapshot(snapshots, historical))
            throw std::runtime_error("Missing snapshot at event " + std::to_string(count + 1));
        auto trades = lobster::apply(book, message, std::numeric_limits<OrderID>::max() - count);
        if (trades && !trades->empty()) last = trades->back().getBidTrade();
        ++count;
        timestamp = message.timestamp;
        if (screen.live && Clock::now() >= refresh) {
            draw();
            refresh = Clock::now() + 33ms;
        }
    }
    if (!stopped && snapshots.is_open() && snapshots.peek() != std::char_traits<char>::eof())
        throw std::runtime_error("More snapshots than messages");
    if (count) draw();
    std::cout << (stopped ? "Stopped" : "Complete") << " after " << count << " events.\n";
} catch (const std::exception& e) {
    std::cerr << "Replay failed: " << e.what() << '\n';
    return 1;
}

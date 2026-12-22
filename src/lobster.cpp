#include "lobster.h"
#include <charconv>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace lobster {
namespace {
template<class T>
T number(std::string_view field) {
    T value{};
    auto end = field.data() + field.size();
    auto result = std::from_chars(field.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end)
        throw std::invalid_argument("Invalid LOBSTER number: " + std::string(field));
    return value;
}
}

bool read(std::istream& input, Message& message) {
    std::string line;
    if (!std::getline(input, line)) {
        if (input.eof() && !input.bad()) return false;
        throw std::runtime_error("Cannot read LOBSTER messages");
    }
    if (line.ends_with('\r')) line.pop_back();
    std::string_view rest(line);
    auto next = [&] {
        auto comma = rest.find(',');
        if (comma == rest.npos)
            throw std::invalid_argument("Missing LOBSTER field: " + line);
        auto field = rest.substr(0, comma);
        rest.remove_prefix(comma + 1);
        return field;
    };

    auto timestamp = next();
    auto type = number<int>(next());
    auto id = number<OrderID>(next());
    auto size = number<Quantity>(next());
    auto price = number<std::int64_t>(next());
    auto direction = number<int>(rest);
    auto seconds = number<double>(timestamp);
    if (!(seconds >= 0 && seconds < 86400) || (direction != 1 && direction != -1) ||
        !((type >= 1 && type <= 5) || type == 7))
        throw std::invalid_argument("Invalid LOBSTER message: " + line);

    auto event = static_cast<Event>(type);
    if (event == Event::Halt) {
        if (price < -1 || price > 1)
            throw std::invalid_argument("Invalid halt indicator: " + line);
    } else if (!size || price <= 0 || price > std::numeric_limits<Price>::max()) {
        throw std::invalid_argument("Invalid LOBSTER size or price: " + line);
    }
    message = {std::string(timestamp), event, id, size, price,
               direction == 1 ? Side::BID : Side::ASK};
    return true;
}

OrderPointer Message::toOrder(OrderID syntheticId) const {
    if (event == Event::Submit)
        return std::make_shared<Order>(price, quantity, side, Type::LIMIT, TimeInForce::GTC, id);
    if (event == Event::Execute) {
        auto incoming = side == Side::ASK ? Side::BID : Side::ASK;
        return std::make_shared<Order>(price, quantity, incoming, Type::LIMIT,
                                       TimeInForce::IOC, syntheticId);
    }
    return nullptr;
}

std::optional<Trades> apply(OrderBook& book, const Message& message, OrderID syntheticId) {
    if (auto order = message.toOrder(syntheticId))
        return book.Add(order);

    if (message.event == Event::Cancel || message.event == Event::Delete) {
        auto remaining = book.remainingQuantity(message.id);
        if (!remaining) return std::nullopt;
        if (message.event == Event::Delete) {
            book.Remove(message.id);
            return Trades{};
        }
        if (message.quantity > *remaining) return std::nullopt;
        return book.ModifyQuantity(message.id, *remaining - message.quantity);
    }
    return std::nullopt;
}
}

// LOBSTER rows interleave ask price/size and bid price/size at each rank.
bool lobster::readSnapshot(std::istream& input, OrderBookSnapshot& snapshot) {
    std::string line;
    if (!std::getline(input, line)) {
        if (input.eof() && !input.bad()) return false;
        throw std::runtime_error("Cannot read LOBSTER snapshots");
    }
    if (line.ends_with('\r')) line.pop_back();
    std::string_view row(line);
    auto field = [&] {
        auto end = row.find(',');
        if (end == row.npos) throw std::invalid_argument("Incomplete snapshot row");
        auto value = row.substr(0, end);
        row.remove_prefix(end + 1);
        return value;
    };
    snapshot.asks.clear();
    snapshot.bids.clear();
    auto level = [&](auto& levels, int rank, bool ask) {
        auto p = number<std::int64_t>(field());
        auto q = number<Quantity>(!ask && rank == 9 ? row : field());
        if (!q && p == (ask ? 9999999999LL : -9999999999LL)) return;
        if (!q || p <= 0 || p > std::numeric_limits<Price>::max() ||
            levels.size() != static_cast<size_t>(rank))
            throw std::invalid_argument("Invalid snapshot level");
        levels.push_back({static_cast<Price>(p), q});
    };
    for (int rank = 0; rank < 10; ++rank) {
        level(snapshot.asks, rank, true);
        level(snapshot.bids, rank, false);
    }
    return true;
}

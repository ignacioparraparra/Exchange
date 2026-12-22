#pragma once

#include "orderbook/orderBook.h"
#include <istream>
#include <string>

namespace lobster {
enum class Event { Submit = 1, Cancel, Delete, Execute, Hidden, Halt = 7 };

struct Message {
    std::string timestamp; // Exact seconds after midnight as printed in the CSV.
    Event event;
    OrderID id;
    Quantity quantity;
    std::int64_t price; // Dollar price x 10,000, or a signed halt indicator.
    Side side; // Resting side for executions.

    // Only submissions and visible executions create incoming orders.
    OrderPointer toOrder(OrderID syntheticId) const;
};

// Reads one headerless six-column message. Returns false only at EOF.
bool read(std::istream& input, Message& message);
bool readSnapshot(std::istream& input, OrderBookSnapshot& snapshot);

// Returns nullopt for ignored events and missing/inconsistent resting orders.
// Use a fresh synthetic ID for each visible execution.
std::optional<Trades> apply(OrderBook& book, const Message& message, OrderID syntheticId);
}

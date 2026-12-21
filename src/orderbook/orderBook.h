#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include "order.h"
#include "trade.h"
#include "types.h"

#include <map>
#include <vector>
#include <list>
#include <memory>
#include <unordered_map>

using OrderPointer = std::shared_ptr<Order>;
using OrderPointers = std::list<OrderPointer>;

struct PriceLevel {
    OrderPointers orders;
    std::uint64_t volume;
};

struct OrderEntry {
    OrderPointer order;
    OrderPointers::iterator position;
};

using Orders = std::unordered_map<OrderID, OrderEntry>;
using Bids = std::map<Price, PriceLevel, std::greater<Price>>;
using Asks = std::map<Price, PriceLevel, std::less<Price>>;

class OrderBook {
    public:
        std::vector<Trades> AddOrders(std::vector<OrderPointer> order);

        Trades Add(OrderPointer order);

        void Remove(OrderID orderID);

        Trades Match();

        Trades Match(OrderPointer order);

        void displayBook();

        std::uint64_t size() {
            return orders_.size();
        }

    private:
        Trades Match(OrderPointer order);

        Bids bids_;
        Asks asks_;
        Orders orders_;
};

#endif
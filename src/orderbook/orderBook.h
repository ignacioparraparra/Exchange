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
#include <optional>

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

struct LevelSnapshot {
    Price price;
    Quantity volume;
};

struct OrderBookSnapshot {
    std::vector<LevelSnapshot> bids;
    std::vector<LevelSnapshot> asks;
};

class OrderBook {
    public:

        std::vector<Trades> AddOrders(std::vector<OrderPointer> order);

        Trades Add(OrderPointer order);

        Trades ExecuteOrder(OrderID orderID, Quantity quantity);

        void Remove(OrderID orderID);

        /*
            Modification Specs from CME
                When the price of an order is modified, the order loses time priority. This means that the order will appear below existing orders at the same price in the stack.
                When the quantity on an order is increased, the order loses time priority.
                When the quantity on an order is decreased, the order maintains its existing time priority, and therefore its place in the order stack.
        */
        Trades ModifyPrice(OrderID orderID, Price price);

        Trades ModifyQuantity(OrderID orderID, Quantity newRemainingQuantity);

        void displayBook() const;

        std::optional<Quantity> remainingQuantity(OrderID id) const {
            auto it = orders_.find(id);
            if (it == orders_.end()) return std::nullopt;
            return it->second.order->getRemainingQuantity();
        }

        OrderBookSnapshot getSnapshot(std::size_t depth = 10) const;

        bool canFullyFill(const OrderPointer& order) const;

        std::optional<Price> getSpread() const {
            if (bids_.empty() or asks_.empty()) {
                return std::nullopt;
            }

            const auto& [bestBid, bids] = *bids_.begin();
            const auto& [bestAsk, asks] = *asks_.begin();

            return bestAsk - bestBid;
        }

        std::uint64_t size() const {
            return orders_.size();
        }

    private:
        Trades Match(OrderPointer order);

        Bids bids_;
        Asks asks_;
        Orders orders_;
        Price lastTradedPrice;
};

#endif
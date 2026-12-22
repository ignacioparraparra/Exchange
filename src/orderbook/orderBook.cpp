#include "orderBook.h"
#include <iomanip>
#include <stdexcept>
#include <iostream>
std::vector<Trades> OrderBook::AddOrders(std::vector<OrderPointer> orders)
{
    std::vector<Trades> trades;

    for (auto &order : orders)
    {
        Trades trade = Add(order);
        displayBook();
        if (trade.empty())
            continue;
        trades.push_back(trade);
    }

    return trades;
}
/*
Add order to order book, if match exists: match
                         else add to appropiate price level
*/
Trades OrderBook::Add(OrderPointer order)
{
    if (order == nullptr)
        return {};

    if (orders_.contains(order->getOrderID()))
        return {};

    OrderPointers::iterator iterator;

    // Execute order before trying to rest it on the book
    Trades trades = Match(order);

    /* if the order is not fully filled, rest it on the book */
    if (!order->isFilled() and order->getType() == Type::LIMIT and order->getTimeInForce() == TimeInForce::GTC)
    {
        /* Place on the book */
        if (order->getSide() == Side::ASK)
        {   
            auto &level = asks_[order->getPrice()];
            level.volume += order->getRemainingQuantity();
            level.orders.push_back(order);
            iterator = std::prev(level.orders.end());
        }
        else if (order->getSide() == Side::BID)
        {   
            auto& level = bids_[order->getPrice()];
            level.volume += order->getRemainingQuantity();
            level.orders.push_back(order);
            iterator = std::prev(level.orders.end());
        }

        orders_[order->getOrderID()] = OrderEntry{order, iterator};
    }

    return trades;
}

Trades OrderBook::ExecuteOrder(OrderID, Quantity) {
    throw std::logic_error("ExecuteOrder is not implemented");
}

void OrderBook::Remove(OrderID orderID)
{
    if (!orders_.contains(orderID))
        return;

    const auto [order, iterator] = orders_.at(orderID);
    orders_.erase(orderID);

    if (order->getSide() == Side::ASK)
    {
        auto price = order->getPrice();
        asks_.at(price).volume -= order->getRemainingQuantity();
        auto &orders = asks_.at(price).orders;
        orders.erase(iterator);
        if (orders.empty())
        {
            asks_.erase(price);
        }
    }
    else if (order->getSide() == Side::BID)
    {
        auto price = order->getPrice();
        bids_.at(price).volume -= order->getRemainingQuantity();
        auto &orders = bids_.at(price).orders;
        orders.erase(iterator);
        if (orders.empty())
        {
            bids_.erase(price);
        }
    }
}

Trades OrderBook::ModifyPrice(OrderID orderID, Price price)
{
    if (!orders_.contains(orderID))
        return {};

    auto [order, iterator] = orders_.at(orderID);

    if (order->getPrice() == price)
        return {};

    Remove(orderID);

    order->price_ = price;

    return Add(order);
}

Trades OrderBook::ModifyQuantity(OrderID orderID, Quantity newRemainingQuantity)
{
    if (!orders_.contains(orderID))
        return {};

    auto [order, iterator] = orders_.at(orderID);

    if (order->getRemainingQuantity() == newRemainingQuantity)
        return {};

    // maintain time priority if q decreases
    if (order->getRemainingQuantity() > newRemainingQuantity)
    {
        if (newRemainingQuantity == 0)
        {
            Remove(order->getOrderID());
            return {};
        }

        const auto volumeDecrease = order->getRemainingQuantity() - newRemainingQuantity;

        auto &level = order->getSide() == Side::ASK ? asks_.at(order->getPrice())
                                                    : bids_.at(order->getPrice());

        level.volume -= volumeDecrease;

        order->remainingQuantity_ = newRemainingQuantity;
        return {};
    }

    Remove(orderID);

    order->remainingQuantity_ = newRemainingQuantity;

    return Add(order);
}

Trades OrderBook::Match(OrderPointer order)
{
    if (!order)
        return {};

    Trades trades;

    if (order->getTimeInForce() == TimeInForce::FOK and !canFullyFill(order))
        return {};

    if (order->getSide() == Side::ASK)
    {
        /* Traverses all levels */
        while (!order->isFilled() and !bids_.empty())
        {
            auto &[bestBid, bids] = *bids_.begin();

            if (order->getType() == Type::LIMIT and order->getPrice() > bestBid)
                break;

            /* Traverse all orders in a level */
            while (!bids.orders.empty() and !order->isFilled())
            {
                auto bid = bids.orders.front();

                Quantity quantity = std::min(order->getRemainingQuantity(), bid->getRemainingQuantity());

                order->Fill(quantity);
                bid->Fill(quantity);

                bids.volume -= quantity;
                lastTradedPrice = bid->getPrice();

                /* Report trade */
                trades.push_back(Trade{
                    TradeInfo{bid->getOrderID(), bid->getPrice(), quantity},
                    TradeInfo{order->getOrderID(), bid->getPrice(), quantity}});

                /* Resting order filled, remove from book */
                if (bid->isFilled())
                {
                    bids.orders.pop_front();
                    orders_.erase(bid->getOrderID());
                }
            }

            /*
                Allows us to traverse to the next price level, ie walking the book
            */
            if (bids.orders.empty())
            {
                bids_.erase(bids_.begin());
            }
        }
    }
    else if (order->getSide() == Side::BID)
    {
        /* Traverses all levels */
        while (!order->isFilled() and !asks_.empty())
        {
            auto &[bestAsk, asks] = *asks_.begin();

            if (order->getType() == Type::LIMIT and order->getPrice() < bestAsk)
                break;

            /* Traverse all orders in a level */
            while (!asks.orders.empty() and !order->isFilled())
            {
                auto ask = asks.orders.front();

                Quantity quantity = std::min(order->getRemainingQuantity(), ask->getRemainingQuantity());

                order->Fill(quantity);
                ask->Fill(quantity);

                asks.volume -= quantity;
                lastTradedPrice = ask->getPrice();

                /* Report trade */
                trades.push_back(Trade{
                    TradeInfo{order->getOrderID(), ask->getPrice(), quantity},
                    TradeInfo{ask->getOrderID(), ask->getPrice(), quantity}});

                /* Resting order filled, remove from book */
                if (ask->isFilled())
                {
                    asks.orders.pop_front();
                    orders_.erase(ask->getOrderID());
                }
            }

            if (asks.orders.empty())
            {
                asks_.erase(asks_.begin());
            }
        }
    }

    return trades;
}

bool OrderBook::canFullyFill(const OrderPointer &order) const
{
    Quantity available{};

    if (order->getSide() == Side::ASK)
    {
        for (const auto &[price, level] : bids_)
        {
            if (order->getType() == Type::LIMIT and order->getPrice() > price)
                return false;
            available += level.volume;
            if (available >= order->getRemainingQuantity())
                return true;
        }
        return false;
    }

    for (const auto &[price, level] : asks_)
    {
        if (order->getType() == Type::LIMIT and order->getPrice() < price)
            return false;
        available += level.volume;
        if (available >= order->getRemainingQuantity())
            return true;
    }

    return false;
}

OrderBookSnapshot OrderBook::getSnapshot(std::size_t depth) const
{
    OrderBookSnapshot snapshot;
    snapshot.bids.reserve(std::min(bids_.size(), depth));
    snapshot.asks.reserve(std::min(asks_.size(), depth));

    for (const auto &[price, level] : bids_)
    {
        if (snapshot.bids.size() == depth)
            break;

        snapshot.bids.push_back({price, level.volume});
    }

    for (const auto &[price, level] : asks_)
    {
        if (snapshot.asks.size() == depth)
            break;

        snapshot.asks.push_back({price, level.volume});
    }

    return snapshot;
}

void OrderBook::displayBook() const
{
    constexpr int priceWidth = 10;
    constexpr int volumeWidth = 20;
    constexpr std::size_t maxLevels = 7;

    const auto printRow = [=](const auto &price, const auto &volume)
    {
        std::cout << std::setw(priceWidth) << price << " | "
                  << std::setw(volumeWidth) << volume << '\n';
    };

    const auto printSide = [=](const char *label, const auto &levels)
    {
        std::cout << label << '\n';
        std::size_t count = 0;
        for (const auto &[price, level] : levels)
        {
            printRow(price, level.volume);
            if (++count == maxLevels)
                break;
        }
    };

    const auto flags = std::cout.flags();
    std::cout << std::right;
    printRow("PRICE", "VOLUME");
    printSide("----ASKS----", asks_);
    printSide("----BIDS----", bids_);
    std::cout.flags(flags);
}
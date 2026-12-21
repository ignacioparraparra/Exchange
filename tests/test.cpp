#include "orderbook/orderBook.h"

#include <gtest/gtest.h>
#include <memory>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

std::vector<OrderPointer> loadOrders(const std::string& filename);

TEST(OrderBookTest, EmptyBookProducesNoTrades) {
    OrderBook book;
    EXPECT_TRUE(book.Match().empty());
}

TEST(OrderBookTest, LoneBidProducesNoTrades) {
    OrderBook book;
    auto bid = std::make_shared<Order>(1, 10, Side::BID, Type::LIMIT, 1);
    EXPECT_TRUE(book.Add(bid).empty());
}

TEST(OrderBookTest, SmallerAskPartiallyFillsBid) {
    OrderBook book;
    auto bid = std::make_shared<Order>(1, 10, Side::BID, Type::LIMIT, 1);
    auto ask = std::make_shared<Order>(1, 3, Side::ASK, Type::LIMIT, 2);
    book.Add(bid);
    const auto trades = book.Add(ask);

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades.front().getBidTrade().quantity_, 3u);
    EXPECT_EQ(trades.front().getAskTrade().quantity_, 3u);
    EXPECT_EQ(bid->getRemainingQuantity(), 7u);
    EXPECT_TRUE(ask->isFilled());
}

TEST(OrderBookTest, LoadOrdersFromFileAndDisplayBook) {
    OrderBook book;

    auto orders = loadOrders("test1.txt");

    ASSERT_EQ(orders.size(), 5);

    book.AddOrders(orders);
    
    book.displayBook();
}

std::vector<OrderPointer> loadOrders(const std::string& filename) {
    std::ifstream file(std::string(TEST_DATA_DIR) + "/" + filename);

    if (!file.is_open()) {
        throw std::runtime_error("Cannot open " + filename);
    }

    std::vector<OrderPointer> orders;
    std::string line;

    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);

        std::string price, quantity, side, type, id;

        std::getline(ss, price, ',');
        std::getline(ss, quantity, ',');
        std::getline(ss, side, ',');
        std::getline(ss, type, ',');
        std::getline(ss, id, ',');

        orders.push_back(std::make_shared<Order>(
            std::stoul(price),
            std::stoull(quantity),
            side == "BID" ? Side::BID : Side::ASK,
            type == "LIMIT" ? Type::LIMIT : Type::MARKET,
            std::stoull(id)
        ));
    }

    return orders;
}


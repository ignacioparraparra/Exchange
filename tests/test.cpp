#include "orderbook/orderBook.h"

#include <gtest/gtest.h>
#include <memory>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

std::vector<OrderPointer> loadOrders(const std::string& filename);

TEST(OrderBookTest, EmptyBookEmpty) {
    OrderBook book;
    ASSERT_EQ(book.size(), 0);
}

TEST(OrderBookTest, LoneBidProducesNoTrades) {
    OrderBook book;
    auto bid = std::make_shared<Order>(1, 10, Side::BID, Type::LIMIT, TimeInForce::GTC, 1);
    EXPECT_TRUE(book.Add(bid).empty());
}

TEST(OrderBookTest, SmallerAskPartiallyFillsBid) {
    OrderBook book;
    auto bid = std::make_shared<Order>(1, 10, Side::BID, Type::LIMIT, TimeInForce::GTC, 1);
    auto ask = std::make_shared<Order>(1, 3, Side::ASK, Type::LIMIT, TimeInForce::GTC, 2);
    book.Add(bid);
    const auto trades = book.Add(ask);

    ASSERT_EQ(trades.size(), 1);
    ASSERT_EQ(bid.get()->getRemainingQuantity(), 7);
    ASSERT_EQ(ask.get()->getFilledQuantity(), 3);
    ASSERT_EQ(bid.get()->getInitialQuantity(), 10);
    ASSERT_EQ(book.size(), 1);
}

TEST(OrderBookTest, MarketOrderWalksBook) {
    OrderBook book;

    auto orders = loadOrders("test1.txt");

    std::vector<Trades> trades = book.AddOrders(orders);

    for (auto& trade : trades) {
        for (auto& tradeInfo : trade) {
            tradeInfo.displayTrade();
        }
    }

    EXPECT_EQ(book.size(), 0);
    
    book.displayBook();
}

TEST(OrderBookTest, FOK) {
    OrderBook book;

    auto orders = loadOrders("FOKtest.txt");

    auto trades = book.AddOrders(orders);

    ASSERT_EQ(book.size(), 2);

    auto cantFullyFill = std::make_shared<Order>(100, 100, Side::BID, Type::LIMIT, TimeInForce::FOK, 4);

    ASSERT_TRUE(!book.canFullyFill(cantFullyFill)); 
    auto trade = book.Add(cantFullyFill);
    ASSERT_TRUE(trade.empty());
    auto fullyFill = std::make_shared<Order>(100, 10, Side::BID, Type::LIMIT, TimeInForce::FOK, 5);
    ASSERT_TRUE(book.canFullyFill(fullyFill));
    trade = book.Add(fullyFill);
    ASSERT_EQ(trade.size(), 1);
}

TEST(OrderBookTest, OrderModify) {
    OrderBook book;

    auto bid = std::make_shared<Order>(100, 10, Side::BID, Type::LIMIT, TimeInForce::GTC, 1);
    book.Add(bid);
    ASSERT_EQ(book.size(), 1);

    Price newPrice = 101;

    book.ModifyPrice(bid->getOrderID(), newPrice);
    ASSERT_EQ(bid->getPrice(), newPrice);
    ASSERT_EQ(book.size(), 1);
    book.ModifyQuantity(bid->getOrderID(), 0);
    ASSERT_EQ(book.size(), 0);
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

        std::string price, quantity, side, type, timeInForce, id;

        std::getline(ss, price, ',');
        std::getline(ss, quantity, ',');
        std::getline(ss, side, ',');
        std::getline(ss, type, ',');
        std::getline(ss, timeInForce, ',');
        std::getline(ss, id, ',');

        orders.push_back(std::make_shared<Order>(
            std::stoul(price),
            std::stoull(quantity),
            side == "BID" ? Side::BID : Side::ASK,
            type == "LIMIT" ? Type::LIMIT : Type::MARKET,
            timeInForce == "FOK" ? TimeInForce::FOK : timeInForce == "GTC" ? TimeInForce::GTC : TimeInForce::IOC,
            std::stoull(id)
        ));
    }

    return orders;
}


#include "lobster.h"
#include <gtest/gtest.h>
#include <fstream>
#include <limits>
#include <sstream>

TEST(Lobster, ReplayMessages) {
    std::istringstream input(
        "34200.001,1,42,20,5857400,-1\r\n"
        "34201,2,42,5,5857400,-1\n"
        "34202,4,42,10,5857400,-1\n"
        "34203,5,0,2,5857400,-1\n"
        "34204,3,42,5,5857400,-1\n");
    OrderBook book;
    lobster::Message m;
    ASSERT_TRUE(lobster::read(input, m));
    EXPECT_EQ(m.timestamp, "34200.001");
    ASSERT_TRUE(lobster::apply(book, m, 101));
    ASSERT_TRUE(lobster::read(input, m));
    ASSERT_TRUE(lobster::apply(book, m, 102));
    EXPECT_EQ(book.remainingQuantity(42), 15u);
    ASSERT_TRUE(lobster::read(input, m));
    auto trades = lobster::apply(book, m, 103);
    ASSERT_TRUE(trades);
    ASSERT_EQ(trades->size(), 1u);
    EXPECT_EQ(trades->front().getBidTrade().orderId_, 103u);
    EXPECT_EQ(trades->front().getAskTrade().price_, 5857400u);
    ASSERT_TRUE(lobster::read(input, m));
    EXPECT_FALSE(lobster::apply(book, m, 104));
    EXPECT_EQ(book.remainingQuantity(42), 5u);
    ASSERT_TRUE(lobster::read(input, m));
    EXPECT_TRUE(lobster::apply(book, m, 105));
    EXPECT_EQ(book.size(), 0u);
    EXPECT_FALSE(lobster::read(input, m));
}

TEST(Lobster, RejectsMalformedRows) {
    std::istringstream input("34200,1,42,10,100\n34200,1,42,10,100,0\n");
    lobster::Message m;
    EXPECT_THROW(lobster::read(input, m), std::invalid_argument);
    EXPECT_THROW(lobster::read(input, m), std::invalid_argument);
}

TEST(Lobster, AppleSample) {
    std::ifstream input(std::string(TEST_DATA_DIR) +
        "/../data/AAPL_2012-06-21_34200000_57600000_message_10.csv");
    if (!input) GTEST_SKIP() << "LOBSTER sample unavailable";
    OrderBook book;
    lobster::Message m;
    std::size_t rows = 0;
    while (lobster::read(input, m)) {
        ++rows;
        lobster::apply(book, m, std::numeric_limits<OrderID>::max() - rows);
        if (rows == 1) {
            auto snapshot = book.getSnapshot(1);
            ASSERT_EQ(snapshot.bids.size(), 1u);
            EXPECT_EQ(snapshot.bids.front().price, 5853300u);
            EXPECT_EQ(snapshot.bids.front().volume, 18u);
        }
    }
    EXPECT_EQ(rows, 400391u);
}

TEST(Lobster, SnapshotPricesSizesAndEmptyLevels) {
    std::stringstream rows;
    rows << "5859400,200,5853300,18,5859800,100,5853000,150";
    for (int i = 2; i < 10; ++i) rows << ",9999999999,0,-9999999999,0";
    rows << "\r\n";
    OrderBookSnapshot s;
    ASSERT_TRUE(lobster::readSnapshot(rows, s));
    ASSERT_EQ(s.asks.size(), 2u);
    ASSERT_EQ(s.bids.size(), 2u);
    EXPECT_EQ(s.asks.front().price, 5859400u);
    EXPECT_EQ(s.asks.back().volume, 100u);
    EXPECT_EQ(s.bids.front().volume, 18u);
    EXPECT_EQ(s.bids.back().price, 5853000u);
    EXPECT_FALSE(lobster::readSnapshot(rows, s));
}

TEST(Lobster, RejectsShortSnapshot) {
    OrderBookSnapshot s;
    std::istringstream input("101,2,100,3\n");
    EXPECT_THROW(lobster::readSnapshot(input, s), std::invalid_argument);
}

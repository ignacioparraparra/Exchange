#include <iostream>
#include <memory>
#include <chrono>


#include <unordered_map> 
#include "orderbook/orderBook.h"

int main() {

	OrderBook orderbook;

	auto bid = std::make_shared<Order>(1, 10, Side::BID, Type::LIMIT, 1);
	auto ask = std::make_shared<Order>(1, 3, Side::ASK, Type::LIMIT, 2);
	orderbook.Add(bid);
	orderbook.Add(ask);
	orderbook.displayBook();

	// Trades trades = orderbook.Add(ask);

	// for (auto& trade : trades) {
	// 	trade.displayTrade();
	// }

	return 0;
}

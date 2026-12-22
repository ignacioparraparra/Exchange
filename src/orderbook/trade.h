#ifndef TRADE_H
#define TRADE_H

#include <vector>
#include <iostream>
#include "types.h"

struct TradeInfo {
    OrderID orderId_;
    Price price_;
    Quantity quantity_;

    void displayTradeInfo() const {
        std::cout<<"Trade Info:\nID:"<<std::to_string(orderId_)<<"\nPrice: "<<std::to_string(price_)<<"\nQuantity: "<<std::to_string(quantity_)<<"\n";
    }
};

class Trade {
    public:
        Trade(const TradeInfo& bidTrade, const TradeInfo& askTrade) : bid{bidTrade}, ask{askTrade} {};

        const TradeInfo& getBidTrade() const {
            return bid;
        }

        const TradeInfo& getAskTrade() const {
            return ask;
        }

        void displayTrade() const {
            std::cout<<"BID INFO\n";
            bid.displayTradeInfo();
            std::cout<<"ASK INFO\n";
            ask.displayTradeInfo();
        }

    private:
        TradeInfo bid;
        TradeInfo ask;
};

using Trades = std::vector<Trade>;

#endif
#ifndef ORDER_H
#define ORDER_H

#include <cstdint>
#include "types.h"

enum class Type {
    LIMIT,
    MARKET,
    FOK
};

enum class TimeInForce {
    GTC, /* Good till cancel */
    IOC, /* Immediate or cancel */
    FOK /* Fill or kill */
};

class Order {
    public:
        friend class OrderBook;

        Order(Price price, Quantity quantity, Side side, Type type, TimeInForce timeInForce, OrderID id) :
        price_{price}, initialQuantity_{quantity}, remainingQuantity_{quantity}, side_{side}, type_{type}, timeInForce_{timeInForce}, id_{id}
        {};

        OrderID getOrderID() {
            return this->id_;
        }

        Side getSide() {
            return this->side_;
        }

        Price getPrice() {
            return this->price_;
        }

        Quantity getInitialQuantity() {
            return this->initialQuantity_;
        }

        Quantity getRemainingQuantity() {
            return this->remainingQuantity_;
        }

        Quantity getFilledQuantity() {
            return this->initialQuantity_ - this->remainingQuantity_;
        }

        Type getType() {
            return this->type_;
        }

        TimeInForce getTimeInForce() {
            return this->timeInForce_;
        }

        bool isFilled() {
            return getRemainingQuantity() == 0;
        }

    private:
        void Fill(Quantity quantity) {
            if (quantity > this->remainingQuantity_) return;

            this->remainingQuantity_ -= quantity;
        }

        void setMarketPrice(Price marketPrice) {
            price_ = marketPrice;
        }

        Price price_;
        Quantity initialQuantity_;
        Quantity remainingQuantity_;
        Quantity filledQuantity_;
        Side side_;
        Type type_;
        TimeInForce timeInForce_;
        OrderID id_;
};

#endif
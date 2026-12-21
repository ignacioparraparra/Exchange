#pragma once

#include <cstdint>

using OrderID = std::uint64_t;
using Price = std::uint32_t;
using Quantity = std::uint64_t;
using TradeID = std::uint64_t;

enum class Side {
    BID,
    ASK
};
#include <benchmark/benchmark.h>
#include "../src/orderbook/orderBook.h"

static void BM_AddOrdersToSinglePriceLevel(benchmark::State& state)
{
    std::vector<OrderPointer> orders;
    const auto count = state.range(0);

    orders.reserve(count);

    /*
        Create the orders outside the benchmark so they dont effect timing
    */
    for (OrderID i = 1; i <= static_cast<OrderID>(count); ++i)
    {
        orders.push_back(std::make_shared<Order>(
            100,
            10,
            Side::BID,
            Type::LIMIT,
            TimeInForce::GTC,
            i
        ));
    }

    for (auto _ : state)
    {
        state.PauseTiming();
        auto book = std::make_unique<OrderBook>();
        state.ResumeTiming();

        for (const auto& order : orders)
        {
            benchmark::DoNotOptimize(book->Add(order));
        }

        state.PauseTiming();
        book.reset();
        state.ResumeTiming();
    }

    state.SetItemsProcessed(state.iterations() * count);
}

static void BM_AddOrderToMultiplePriceLevels(benchmark::State& state)
{
    const auto count = state.range(0);
    const auto priceLevels = state.range(1);

    std::vector<OrderPointer> orders;
    orders.reserve(count);

    for (OrderID i = 0; i < static_cast<OrderID>(count); ++i)
    {
        Price price = 100 + (i % priceLevels);

        orders.push_back(std::make_shared<Order>(
            price,
            10,
            Side::BID,
            Type::LIMIT,
            TimeInForce::GTC,
            i + 1
        ));
    }

    for (auto _ : state)
    {
        state.PauseTiming();
        auto book = std::make_unique<OrderBook>();
        state.ResumeTiming();

        for (const auto& order : orders)
        {
            benchmark::DoNotOptimize(book->Add(order));
        }

        state.PauseTiming();
        book.reset();
        state.ResumeTiming();
    }

    state.SetItemsProcessed(state.iterations() * count);
}

BENCHMARK(BM_AddOrdersToSinglePriceLevel)
    ->Arg(100)
    ->Arg(1000)
    ->Arg(10000)
    ->Arg(100000);

BENCHMARK(BM_AddOrderToMultiplePriceLevels)
    ->Args({100000, 1})
    ->Args({100000, 10})
    ->Args({100000, 100})
    ->Args({100000, 1000})
    ->Args({100000, 10000})
    ->Args({100000, 100000});
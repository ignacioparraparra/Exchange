file(GLOB benchmark_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
if(NOT benchmark_sources)
    message(STATUS "No benchmark sources yet. Add a .cpp file under benchmarks/ to enable orderbook_benchmarks.")
    return()
endif()

find_package(benchmark CONFIG QUIET)
if(NOT benchmark_FOUND)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Build Google Benchmark's own tests")
    set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "Install Google Benchmark")
    FetchContent_Declare(googlebenchmark
        URL https://codeload.github.com/google/benchmark/tar.gz/refs/tags/v1.9.1
    )
    FetchContent_MakeAvailable(googlebenchmark)
endif()

add_executable(orderbook_benchmarks ${benchmark_sources})
target_link_libraries(orderbook_benchmarks PRIVATE orderbook benchmark::benchmark_main)
target_compile_definitions(orderbook_benchmarks PRIVATE
    BENCHMARK_DATA_DIR="${PROJECT_SOURCE_DIR}/data"
)

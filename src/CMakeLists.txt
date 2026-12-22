add_library(orderbook STATIC
    orderbook/orderBook.cpp
    lobster.cpp
)

target_include_directories(orderbook PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(orderbook PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_executable(exchange main.cpp)
set_target_properties(exchange PROPERTIES OUTPUT_NAME Exchange RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")

target_link_libraries(exchange PRIVATE orderbook)
target_compile_definitions(exchange PRIVATE
    DEFAULT_MESSAGES="${PROJECT_SOURCE_DIR}/data/AAPL_2012-06-21_34200000_57600000_message_10.csv")

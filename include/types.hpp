#pragma once
#include <iostream>
#include <string>
#include <cstdint>
#include <iterator>
#include <list>

enum class Side{
    Buy, Sell
};

enum class OrderType{
    Limit, Market, IOC, FOK
};

struct Order{
    uint64_t id;
    uint64_t timestamp;
    std::string symbol;
    Side side;
    int64_t price;
    uint64_t quantity;
    OrderType orderType;
};

struct Trade{
    uint64_t buy_order_id;
    uint64_t sell_order_id;
    int64_t price;
    uint64_t quantity;
    uint64_t timestamp;
};

struct orderLocation{
    Side side;
    int64_t price;
    std::list<Order>::iterator it;
};
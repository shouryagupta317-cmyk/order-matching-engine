#pragma once
#include "types.hpp"
#include <map>
#include <unordered_map>
#include <vector>
#include <optional>

class OrderBook{
    std::string symbol;
    std::map<int64_t, std::list<Order>, std::greater<int64_t>> bids;
    std::map<int64_t, std::list<Order>> asks;
    std::unordered_map<uint64_t, orderLocation> order_info;
public:
    std::vector<Trade> add_order(Order& order);
    bool cancel_order(uint64_t order_id);
    std::optional<int64_t> best_bid() const;
    std::optional<int64_t> best_ask() const;
    std::optional<int64_t> spread() const;
    std::optional<std::vector<Trade>> modify_order(uint64_t order_id, int64_t new_price, uint64_t new_quantity, uint64_t timestamp);
    // for debugging purposes im also adding print() to see the orderbook
    void print() const;
};
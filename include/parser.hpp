#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>
#include "types.hpp"
#include "order_book.hpp"

enum class MsgAction {
    Place, Cancel, Modify
};

struct ParsedMessage {
    MsgAction action;
    uint64_t user_order_id;
    Order order;
    int64_t new_price; // for modify only
    uint64_t new_qty;
};

std::optional<ParsedMessage> parse_message(uint64_t client_id, const std::string& msg);
uint64_t get_timestamp();
std::string trade_to_string(uint64_t user_ord_id, const Trade& trade);
std::string trades_to_string(uint64_t user_ord_id, const std::vector<Trade>& trades);
std::string accepted_order(uint64_t user_ord_id, uint64_t timestamp);
using best3orders = std::array<std::optional<std::pair<int64_t, uint64_t>>, 3>;
std::string best3_to_string(const best3orders& levels, Side side);
std::string best3_to_string(const OrderBook& order_book);
std::uint64_t get_internal_order_id(uint64_t client_id, uint64_t client_order_id);
std::pair<uint64_t, uint64_t> get_client_order_id(uint64_t internal_order_id);

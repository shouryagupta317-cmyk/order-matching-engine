#include <chrono>
#include <cassert>
#include <parser.hpp>

uint64_t get_timestamp() {
    using namespace std::chrono;
    return static_cast<uint64_t>(
        duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count()
    );
}

uint64_t get_order_id() {
    static uint64_t order_id = 0;
    return order_id++;
}

uint64_t get_internal_order_id(uint64_t client_id, uint64_t client_order_id) {
    assert((client_id <= (1ull << 31)) && (client_order_id <= (1ull << 31)));
    return (client_id<<32) | client_order_id;
}

std::pair<uint64_t, uint64_t> get_client_order_id(uint64_t internal_order_id) {
    uint64_t client_id = internal_order_id >> 32;
    uint64_t client_order_id = internal_order_id & ((1ull<<32)-1);
    return std::make_pair(client_id, client_order_id);
}

static bool parse_4digits(const std::string& msg, size_t offset, uint64_t& out) {
    uint64_t value = 0;
    for (size_t i = offset; i < offset + 4; ++i) {
        if (msg[i] < '0' || msg[i] > '9') return false;
        value = value * 10 + (msg[i] - '0');
    }
    out = value;
    return true;
}

static std::optional<ParsedMessage> parse_place(uint64_t client_id, const std::string& msg) {
    // PLACE::XXXX:X:XXXX:XXXX:X
    if (msg.size() != 25) return std::nullopt;
    if (msg[11] != ':' || msg[13] != ':' || msg[18] != ':' || msg[23] != ':') return std::nullopt;

    uint64_t user_order_id, price_u, qty;
    if (!parse_4digits(msg, 7, user_order_id) ||
        !parse_4digits(msg, 14, price_u) ||
        !parse_4digits(msg, 19, qty)) return std::nullopt;

    int side_num = msg[12] - '0';
    int type_num = msg[24] - '0';
    if (side_num < 0 || side_num > 1 || type_num < 0 || type_num > 3) return std::nullopt;

    OrderType type = static_cast<OrderType>(type_num);
    int64_t price = static_cast<int64_t>(price_u);
    if (qty == 0 || (price == 0 && type != OrderType::Market)) return std::nullopt;

    Side side = side_num == 0 ? Side::Buy : Side::Sell;
    return ParsedMessage{MsgAction::Place,
                          user_order_id,
                          Order{get_internal_order_id(client_id, user_order_id),
                            get_timestamp(), side, price, qty, type}, 0, 0};
}

static std::optional<ParsedMessage> parse_cancel(const std::string& msg) {
    // CANCEL::XXXX
    if (msg.size() != 12) return std::nullopt;
    uint64_t user_order_id;
    if (!parse_4digits(msg, 8, user_order_id)) return std::nullopt;
    return ParsedMessage{MsgAction::Cancel, user_order_id, Order{}, 0, 0};
}

static std::optional<ParsedMessage> parse_modify(const std::string& msg) {
    // MODIFY::XXXX:XXXX:XXXX
    if (msg.size() != 22) return std::nullopt;
    if (msg[12] != ':' || msg[17] != ':') return std::nullopt;
    uint64_t user_order_id, price_u, qty;
    if (!parse_4digits(msg, 8, user_order_id) || !parse_4digits(msg, 13, price_u) ||
        !parse_4digits(msg, 18, qty)) {
        return std::nullopt;
    }
    return ParsedMessage{MsgAction::Modify, user_order_id, Order{},
                         static_cast<int64_t>(price_u), qty};
}

std::optional<ParsedMessage> parse_message(uint64_t client_id, const std::string& msg) {
    if (msg.size()>=7 && msg.substr(0, 7) == "PLACE::") return parse_place(client_id, msg);
    if (msg.size()>=8 && msg.substr(0, 8) == "CANCEL::") return parse_cancel(msg);
    if (msg.size()>=8 && msg.substr(0, 8) == "MODIFY::") return parse_modify(msg);
    return std::nullopt;
}

std::string trade_to_string(uint64_t user_ord_id, const Trade& trade) {
    return ("trades:" +
            std::to_string(user_ord_id) + ':' +
            std::to_string(trade.price) + ':' +
            std::to_string(trade.quantity));
}

std::string best3_to_string(const best3orders& levels, Side side) {
    std::string message = side == Side::Buy ? "BID" : "ASK";
    for (const auto& level : levels) {
        if (level) message += "::" + std::to_string(level->first) + ':' + std::to_string(level->second);
        else message += "::NONE";
    }
    return message;
}

std::string best3_to_string(const OrderBook& order_book) {
    return best3_to_string(order_book.best3orders(Side::Buy), Side::Buy) + '\n' +
           best3_to_string(order_book.best3orders(Side::Sell), Side::Sell) + '\n';
}

std::string accepted_order(uint64_t user_ord_id, uint64_t timestamp) {
    return "accepted:" + std::to_string(user_ord_id) + ':' + std::to_string(timestamp) + '\n';
}

std::string trades_to_string(uint64_t user_ord_id, const std::vector<Trade>& trades) {
    std::string message;
    for (const auto& trade : trades) message += trade_to_string(user_ord_id, trade) + '\n';
    return message;
}

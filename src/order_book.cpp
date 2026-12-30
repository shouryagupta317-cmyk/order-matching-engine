#include "order_book.hpp"

std::optional<int64_t> OrderBook::best_bid() const {
    if (bids.empty()) return std::nullopt;
    return bids.begin()->first;
}

std::optional<int64_t> OrderBook::best_ask() const {
    if (asks.empty()) return std::nullopt;
    return asks.begin()->first;
}

std::array<std::optional<std::pair<int64_t, uint64_t>>, 3> OrderBook::best3orders(Side side) const {
    // return price, qty of 3 best orders in array of optional pairs
    std::array<std::optional<std::pair<int64_t, uint64_t>>, 3> best3{};
    auto fill = [&](const auto& levels) {
        std::size_t i = 0;
        for (const auto& [price, orders] : levels) {
            uint64_t total_qty = 0;
            for (const auto& order : orders) total_qty += order.quantity;
            best3[i++] = std::make_pair(price, total_qty);
            if (i == best3.size()) break;
        }
    };
    if (side == Side::Buy) fill(bids);
    else fill(asks);
    return best3;
}

std::optional<int64_t> OrderBook::spread() const {
    auto bestBid = best_bid();
    auto bestAsk = best_ask();
    if (bestBid.has_value() && bestAsk.has_value()){
        return *bestAsk - *bestBid;
    }
    return std::nullopt;
}

template<typename T>
std::vector<Trade> OrderBook::execute_order(Order&order, std::map<int64_t, std::list<Order>, T>& opposite_map) {
    std::vector<Trade> trades;

    if (order.orderType == OrderType::FOK){
        uint64_t available{0}; // lowk cringe
        for (auto it = opposite_map.begin(); it != opposite_map.end(); it = next(it, 1)){
            if (T{}(order.price, it->first) || available >= order.quantity) break;
            for (Order& ord : it->second){
                available += ord.quantity;
            }
        }
        if (available < order.quantity) return trades;
    }

    while (order.quantity > 0 && !opposite_map.empty() &&
        ((order.orderType == OrderType::Market) ||
         (T{}(opposite_map.begin()->first, order.price)|| (opposite_map.begin()->first == order.price)))) {

        Order& opp_order = (opposite_map.begin()->second).front();
        uint64_t trade_quantity = std::min(order.quantity, opp_order.quantity);
        order.quantity -= trade_quantity;

        trades.emplace_back((order.side == Side::Buy? order.id : opp_order.id),
                            (order.side == Side::Sell? order.id : opp_order.id),
                            opp_order.price, trade_quantity, order.timestamp);

        opp_order.quantity -= trade_quantity;
        if (opp_order.quantity == 0) {
            order_info.erase(opp_order.id);
            auto best_opp_list = &(opposite_map.begin()->second);
            best_opp_list->erase(best_opp_list->begin());
            if (best_opp_list->empty()) {
                opposite_map.erase(opposite_map.begin());
            }
        }
    }
    return trades;
}

std::vector<Trade> OrderBook::add_order(Order& order){
    if (order.price < 0 || (order.orderType != OrderType::Market && order.price == 0) || order.quantity == 0 ||
        order_info.count(order.id)) return {};
    // std::map<int64_t, std::list<Order>>& opposite = (order.side == Side::Buy ? asks : bids);
    auto trades = (order.side == Side::Buy? execute_order(order, asks) : execute_order(order, bids));

    if (order.orderType == OrderType::Limit) {
        if (order.quantity > 0) {
            auto order_lst = (order.side == Side::Buy? &bids[order.price] : &asks[order.price]);
            order_lst->push_back(order);
            auto it = prev(order_lst->end());
            order_info[order.id] = {order.side, order.price, it};
        }
    }
    return trades;
}

orderLocation* OrderBook::get_orderLocation(uint64_t order_id) {
    auto it = order_info.find(order_id);
    return (it != order_info.end()) ? &(it->second) : nullptr;
}

bool OrderBook::cancel_order(uint64_t order_id){
    orderLocation* order_location = get_orderLocation(order_id);
    if (!order_location) return false;

    auto it = order_location->it;
    if (order_location->side == Side::Buy){
        bids[order_location->price].erase(it);
        if (bids[order_location->price].empty()){
            bids.erase(order_location->price);
        }
    }
    else{
        asks[order_location->price].erase(it);
        if (asks[order_location->price].empty()){
            asks.erase(order_location->price);
        }
    }
    order_info.erase(order_id);
    return true;
}

std::vector<Trade> OrderBook::modify_order(uint64_t order_id, int64_t new_price, uint64_t new_quantity, uint64_t timestamp){
    if (new_quantity == 0){
        cancel_order(order_id);
        return std::vector<Trade>{};
    }
    orderLocation* order_location = get_orderLocation(order_id);
    if (!order_location || new_price <= 0) return std::vector<Trade>{};

    auto it = order_location->it;
    if (new_price != it->price || new_quantity > it->quantity){
        Order new_order = {order_id, timestamp, it->side, new_price, new_quantity, it->orderType};
        cancel_order(order_id);
        return add_order(new_order);
    }
    else{
        it->quantity = new_quantity;
        return std::vector<Trade>{};
    }
}

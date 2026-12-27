#include "order_book.hpp"

std::optional<int64_t> OrderBook::best_bid() const {
    if (bids.empty()) return std::nullopt;
    return bids.begin()->first;
}

std::optional<int64_t> OrderBook::best_ask() const {
    if (asks.empty()) return std::nullopt;
    return asks.begin()->first;
}

std::optional<int64_t> OrderBook::spread() const {
    auto bestBid = best_bid();
    auto bestAsk = best_ask();
    if (bestBid.has_value() && bestAsk.has_value()){
        return *bestAsk - *bestBid;
    }
    return std::nullopt;
}

std::vector<Trade> OrderBook::add_order(Order& order){
    if (order.price <= 0 || order.quantity == 0 || order_info.count(order.id)) return {};
    // std::map<int64_t, std::list<Order>>& opposite = (order.side == Side::Buy ? asks : bids);
    std::vector<Trade> trades; 
    if (order.side == Side::Buy){
        while (order.quantity > 0 && best_ask().has_value() && *best_ask() <= order.price){
            Order& seller = (asks.begin()->second).front();
            uint64_t trade_quantity = std::min(order.quantity, seller.quantity);
            order.quantity -= trade_quantity;
            seller.quantity -= trade_quantity;
            trades.push_back({order.id, seller.id, seller.price, trade_quantity, order.timestamp});
            if (seller.quantity == 0){
                order_info.erase(seller.id);
                (asks.begin()->second).erase((asks.begin()->second).begin());
                if ((asks.begin()->second).empty()){
                    asks.erase(asks.begin());
                }
            }
        }
        if (order.quantity > 0){
            bids[order.price].push_back(order);
            auto it = prev(bids[order.price].end());
            order_info[order.id] = {order.side, order.price, it};
        }
    }
    else{
        while (order.quantity > 0 && best_bid().has_value() && *best_bid() >= order.price){
            Order& buyer = (bids.begin()->second).front();
            uint64_t trade_quantity = std::min(order.quantity, buyer.quantity);
            order.quantity -= trade_quantity;
            buyer.quantity -= trade_quantity;
            trades.push_back({buyer.id, order.id, buyer.price, trade_quantity, order.timestamp});
            if (buyer.quantity == 0){
                order_info.erase(buyer.id);
                (bids.begin()->second).erase((bids.begin()->second).begin());
                if ((bids.begin()->second).empty()){
                    bids.erase(bids.begin());
                }
            }
        }
        if (order.quantity > 0){
            asks[order.price].push_back(order);
            auto it = prev(asks[order.price].end());
            order_info[order.id] = {order.side, order.price, it};
        }
    }
    return trades;
}

bool OrderBook::cancel_order(uint64_t order_id){
    if (!order_info.count(order_id)) return false;
    orderLocation order_location = order_info[order_id];
    auto it = order_location.it;
    if (order_location.side == Side::Buy){
        bids[order_location.price].erase(it);
        if (bids[order_location.price].empty()){
            bids.erase(order_location.price);
        }
    }
    else{
        asks[order_location.price].erase(it);
        if (asks[order_location.price].empty()){
            asks.erase(order_location.price);
        }
    }
    order_info.erase(order_id);
    return true;
}
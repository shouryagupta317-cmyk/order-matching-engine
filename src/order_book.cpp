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
    if (order.price < 0 || (order.orderType != OrderType::Market && order.price == 0) || order.quantity == 0 ||
        order_info.count(order.id)) return {};
    // std::map<int64_t, std::list<Order>>& opposite = (order.side == Side::Buy ? asks : bids);
    std::vector<Trade> trades; 
    if (order.side == Side::Buy){
        bool isAvailable_FOK = false;
        bool isFOK = false;
        if (order.orderType == OrderType::FOK){
            isFOK = true;
            uint64_t available{0};
            for (auto it = asks.begin(); it != asks.end(); it = next(it, 1)){
                if (it->first > order.price || available >= order.quantity) break;
                for (Order ord : it->second){
                    available += ord.quantity;
                }
            }
            if (available >= order.quantity) isAvailable_FOK = true;
        }
        while (order.quantity > 0 && best_ask().has_value()){
            if (isFOK && !isAvailable_FOK) break;
            if (order.orderType == OrderType::Limit || order.orderType == OrderType::IOC){
                if (*best_ask() > order.price) break;
            }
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
        if (order.orderType == OrderType::Limit){
            if (order.quantity > 0){
                bids[order.price].push_back(order);
                auto it = prev(bids[order.price].end());
                order_info[order.id] = {order.side, order.price, it};
            }
        }
    }
    else{
        bool isAvailable_FOK = false;
        bool isFOK = false;
        if (order.orderType == OrderType::FOK){
            isFOK = true;
            uint64_t available{0};
            for (auto it = bids.begin(); it != bids.end(); it = next(it, 1)){
                if (it->first < order.price || available >= order.quantity) break;
                for (Order ord : it->second){
                    available += ord.quantity;
                }
            }
            if (available >= order.quantity) isAvailable_FOK = true;
        }
        while (order.quantity > 0 && best_bid().has_value()){
            if (isFOK && !isAvailable_FOK) break;
            if (order.orderType == OrderType::Limit || order.orderType == OrderType::IOC){
                if (*best_bid() < order.price) break;
            }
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
        if (order.orderType == OrderType::Limit){
            if (order.quantity > 0){
                asks[order.price].push_back(order);
                auto it = prev(asks[order.price].end());
                order_info[order.id] = {order.side, order.price, it};
            }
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

std::optional<std::vector<Trade>> OrderBook::modify_order(uint64_t order_id, int64_t new_price, uint64_t new_quantity, uint64_t timestamp){
    if (!order_info.count(order_id) || new_price <= 0){
        return std::nullopt;
    }
    if (new_quantity == 0){
        cancel_order(order_id);
        return std::vector<Trade>{};
    }
    auto it = order_info[order_id].it;
    if (new_price != it->price || new_quantity > it->quantity){
        Order new_order = {order_id, timestamp, it->symbol, it->side, new_price, new_quantity, it->orderType};
        cancel_order(order_id);
        return add_order(new_order);
    }
    else{
        it->quantity = new_quantity;
        return std::vector<Trade>{};
    }
}
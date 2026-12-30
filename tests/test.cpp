#include "types.hpp"
#include "order_book.hpp"
#include <cassert>
#include <iostream>

void print_vector(std::vector<Trade> trades){
    for (auto trade: trades) {
        std::cout << trade.buy_order_id << " " << trade.sell_order_id << " " << trade.price << " " << trade.quantity << " " << trade.timestamp << "\n";
    }
}

int main() {
    OrderBook ob;

    Order invalid_ord1{1, 1, Side::Buy, 0, 10, OrderType::Limit};
    assert(ob.add_order(invalid_ord1).empty());

    Order invalid_ord2{2, 1, Side::Buy, 100, 0, OrderType::Limit};
    assert(ob.add_order(invalid_ord2).empty());

    Order ask_ord1{10, 1, Side::Sell, 100, 5, OrderType::Limit};
    assert(ob.add_order(ask_ord1).empty());
    assert(ob.best_ask() == 100);

    Order duplicate{10, 1, Side::Sell, 100, 1, OrderType::Limit};
    assert(ob.add_order(duplicate).empty());

    Order buy{11, 2, Side::Buy, 105, 3, OrderType::Limit};
    auto trades = ob.add_order(buy);
    // print_vector(trades);
    assert(trades.size() == 1);
    assert(trades[0].buy_order_id == 11);
    assert(trades[0].sell_order_id == 10);
    assert(trades[0].price == 100);
    assert(trades[0].quantity == 3);

    Order market{12, 3, Side::Buy, 0, 2, OrderType::Market};
    trades = ob.add_order(market);
    assert(trades.size() == 1);
    assert(trades[0].quantity == 2);
    assert(!ob.best_ask().has_value());

    Order ioc{13, 4, Side::Buy, 90, 5, OrderType::IOC};
    assert(ob.add_order(ioc).empty());
    assert(!ob.best_bid().has_value());

    Order fok_ask{14, 5, Side::Sell, 100, 2, OrderType::Limit};
    assert(ob.add_order(fok_ask).empty());

    Order fok_too_big{15, 6, Side::Buy, 100, 3, OrderType::FOK};
    assert(ob.add_order(fok_too_big).empty());
    assert(ob.best_ask() == 100);

    Order fok_fill{16, 7, Side::Buy, 100, 2, OrderType::FOK};
    std::cout << "HERE\n";
    trades = ob.add_order(fok_fill);
    assert(trades.size() == 1);
    assert(trades[0].sell_order_id == 14);
    assert(!ob.best_ask().has_value());

    Order cancel_ask{17, 8, Side::Sell, 110, 4, OrderType::Limit};
    assert(ob.add_order(cancel_ask).empty());
    assert(ob.cancel_order(17));
    assert(!ob.cancel_order(17));
    assert(!ob.best_ask().has_value());

    Order bid{20, 9, Side::Buy, 95, 1, OrderType::Limit};
    Order ask2{21, 10, Side::Sell, 100, 1, OrderType::Limit};
    assert(ob.add_order(bid).empty());
    assert(ob.add_order(ask2).empty());
    assert(ob.spread() == 5);

    std::cout << "all tests passed\n";
}

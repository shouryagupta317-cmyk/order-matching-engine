#include <cassert>
#include <csignal>
#include <client_mux.hpp>
#include <order_book.hpp>
#include <types.hpp>
#include <parser.hpp>

OrderBook order_book;
ClientMux client_mux;
std::vector<uint64_t> client_ids;
// std::unordered_map<uint64_t, std::pair<uint64_t, uint64_t>> order_id_map; // internal_order_id -> (client_id, user_order_id)
// std::unordered_map<uint64_t, std::unordered_map<uint64_t, uint64_t>> user_order_map; // client_id -> (user_order_id -> internal_order_id)

uint64_t get_id() {
    static uint64_t id = 0;
    return id++;
}

void broadcast_trades(const std::vector<Trade>& trades) {
    for (const auto& trade : trades) {
        for (auto internal_order_id : {trade.buy_order_id, trade.sell_order_id}) {
            auto [client_id, user_order_id] = get_client_order_id(internal_order_id);
            client_mux.write_to_client(client_id, trade_to_string(user_order_id, trade) + '\n');
        }
    }
}

void handle_place(uint64_t client_id, ParsedMessage& parsed) {
    uint64_t user_ord_id = parsed.user_order_id;
    Order& order = parsed.order;
    client_mux.write_to_client(client_id, accepted_order(user_ord_id, order.timestamp));
    broadcast_trades(order_book.add_order(order));
}

void handle_cancel(uint64_t client_id, ParsedMessage& parsed) {
    uint64_t user_ord_id = parsed.user_order_id;
    uint64_t internal_order_id = get_internal_order_id(client_id, user_ord_id);
    auto result = order_book.cancel_order(internal_order_id);
    if (result) client_mux.write_to_client(client_id, "cancelled:" + std::to_string(user_ord_id) + '\n');
    else client_mux.write_to_client(client_id, "error:unknown_order\n");
}

void handle_modify(uint64_t client_id, ParsedMessage& parsed) {
    uint64_t user_ord_id = parsed.user_order_id;
    uint64_t internal_order_id = get_internal_order_id(client_id, user_ord_id);
    uint64_t timestamp = get_timestamp();
    auto trades = order_book.modify_order(internal_order_id, parsed.new_price, parsed.new_qty, timestamp);
    client_mux.write_to_client(client_id, accepted_order(user_ord_id, timestamp));
    broadcast_trades(trades);
}

int iter_cnt() {
    static int cnt = 0;
    return cnt++;
}

void loop() {
    for (auto client_id : client_ids) {
        auto messages_opt = client_mux.read_from_client(client_id);
        if (!messages_opt) continue;

        for (const auto& message : messages_opt.value()) {
            auto parsed = parse_message(client_id, message);
            if (!parsed) {
                client_mux.write_to_client(client_id, "error:couldn't parse\n");
                continue;
            }

            auto& pa = parsed->action;
            if (pa == MsgAction::Place) handle_place(client_id, parsed.value());
            else if (pa == MsgAction::Cancel) handle_cancel(client_id, parsed.value());
            else if (pa == MsgAction::Modify) handle_modify(client_id, parsed.value());
            else assert(false);
            client_mux.write_to_client(client_id, best3_to_string(order_book));
            if (iter_cnt() == 100000) {
                std::cout<<"exiting\n"; _exit(0);
            }
        }
    }
}

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        std::string path = std::string(argv[i]);
        auto id = get_id();
        if (!client_mux.add_client(id, path)) {
            std::cerr << "Couldn't add " << path << "\n";
        }
        else client_ids.push_back(id);
    }

    std::signal(SIGPIPE, SIG_IGN);
    while (true) loop();
}

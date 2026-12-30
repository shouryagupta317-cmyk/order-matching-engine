#!/usr/bin/env python3
import random
import time
import matplotlib.pyplot as plt

action = [
    lambda order_id, side, price, qty, order_type: f"PLACE::{order_id:04d}:{side}:{price:04d}:{qty:04d}:{order_type}",
    lambda order_id: f"CANCEL::{order_id:04d}",
    lambda order_id, new_price, new_qty: f"MODIFY::{order_id:04d}:{new_price:04d}:{new_qty:04d}",
]

def write_log(msg):
    with open("bots/output_log.txt", "a") as f:
        f.write(msg + "\n")

def read_log(msg):
    with open("bots/input_log.txt", "a") as f:
        f.write(msg + "\n")

current_orders = {}
reference_price = 500
rpl = [reference_price]*100
order_id = 0
iter = 0
while True:
    # time.sleep(10)
    if iter >= len(rpl): break
    rpl[iter] = reference_price
    iter += 1
    side = random.randint(0, 1)
    order_type = random.randint(0, 3)
    price = max(1, min(9999, reference_price + random.randint(-5, 5)))
    qty = random.randint(1, 5)
    act_rng = random.random()
    pending_qty = None
    if current_orders and (act_rng < 0.2 or len(current_orders) == 10000):
        oid = random.choice(tuple(current_orders))
        ac = (action[1](oid))
        write_log(ac); print(ac, flush=True)
    elif act_rng < 0.8 or not current_orders:
        while order_id in current_orders:
            order_id = (order_id + 1) % 10000
        oid = order_id
        ac = (action[0](oid, side, price, qty, order_type))
        print(ac, flush=True); write_log(ac)
        if order_type == 0:
            pending_qty = qty
        order_id = (order_id + 1) % 10000
    else:
        oid = random.choice(tuple(current_orders))
        ac = (action[2](oid, price, qty))
        print(ac, flush=True); write_log(ac)
        pending_qty = qty

    bid = None
    try:
        while True:
            raw_line = input()
            with open("bots/input_log.txt", "a") as f:
                f.write(raw_line + "\n")
            line = raw_line.strip()
            label, _, levels = line.partition("::")
            if label in ("BID", "ASK"):
                price = levels.split(":", 1)[0]
                best = int(price) if price.isdecimal() else None
                if label == "BID":
                    bid = best
                    continue
                if bid is not None and best is not None:
                    reference_price = (bid + best) >> 1
                elif bid is not None:
                    reference_price = bid
                elif best is not None:
                    reference_price = best
                break

            fields = line.split(":")
            if fields[0] == "accepted" and len(fields) == 3:
                if int(fields[1]) == oid and pending_qty is not None:
                    current_orders[oid] = pending_qty
            elif fields[0] == "trades" and len(fields) == 4:
                filled_id = int(fields[1])
                if filled_id in current_orders:
                    current_orders[filled_id] -= int(fields[3])
                    if current_orders[filled_id] <= 0:
                        del current_orders[filled_id]
                if filled_id == oid and oid not in current_orders:
                    pending_qty = None
            elif fields[0] == "cancelled" and len(fields) == 2:
                current_orders.pop(int(fields[1]), None)
            elif line == "error:unknown_order":
                current_orders.pop(oid, None)
            elif line == "error:couldn't parse":
                break
    except EOFError:
        break

plt.plot(rpl)
plt.savefig("bots/short_run.png")
plt.show()

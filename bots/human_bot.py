#!/usr/bin/env python3

import time

while True:
    time.sleep(10)
    with open("bots/in.txt", 'w') as f:
        f.write(input())
    with open("bots/out.txt", "r") as f:
        data = f.read()
        if data.strip(): print(data.strip())

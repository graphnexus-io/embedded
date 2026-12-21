#!/usr/bin/env python3

import hal
import time

h = hal.component("double_value")

h.newpin("in", hal.HAL_FLOAT, hal.HAL_IN)
h.newpin("out", hal.HAL_FLOAT, hal.HAL_OUT)

h.ready()

try:
    while True:
        h["out"] = h["in"] * 2.0
        time.sleep(0.01)   # 10 ms userspace loop
except KeyboardInterrupt:
    pass
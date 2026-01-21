#!/bin/bash
source ~/zephyrproject/.venv/bin/activate
west build -p auto -b rpi_pico/rp2040 -d build -- -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

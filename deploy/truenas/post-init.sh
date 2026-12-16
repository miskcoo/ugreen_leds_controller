#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
CLI="$SCRIPT_DIR/ugreen_leds_cli"

if [ ! -x "$CLI" ]; then
    echo "UGREEN DXP480T LED: executable not found or not executable: $CLI" >&2
    exit 1
fi

I2C_DEV_WAS_PRESENT=0
if grep -q "^i2c_dev " /proc/modules 2>/dev/null; then
    I2C_DEV_WAS_PRESENT=1
else
    for node in /dev/i2c-*; do
        if [ -c "$node" ]; then
            I2C_DEV_WAS_PRESENT=1
            break
        fi
    done
fi

I2C_DEV_LOADED_HERE=0
cleanup() {
    status=$?
    trap - EXIT
    if [ "$I2C_DEV_LOADED_HERE" -eq 1 ]; then
        if modprobe -r i2c-dev; then
            echo "UGREEN DXP480T LED: temporary i2c-dev module unloaded."
        else
            echo "UGREEN DXP480T LED: i2c-dev remains loaded (busy); no forced unload attempted." >&2
            [ "$status" -ne 0 ] || status=1
        fi
    fi
    exit "$status"
}
trap cleanup EXIT

if [ "$I2C_DEV_WAS_PRESENT" -eq 0 ]; then
    modprobe i2c-dev
    I2C_DEV_LOADED_HERE=1
fi

"$CLI" dxp480t white

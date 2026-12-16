#!/bin/sh
set -eu

generic_help=$(./ugreen_leds_cli 2>&1)
printf "%s\n" "$generic_help" | grep -q "Usage: ugreen_leds_cli"
printf "%s\n" "$generic_help" | grep -q "dxp480t probe"
printf "%s\n" "$generic_help" | grep -q "dxp480t white"

set +e
./ugreen_leds_cli dxp480t >/dev/null 2>&1
rc=$?
set -e
[ "$rc" -eq 2 ] || {
    echo "FAIL: incomplete DXP480T command should show usage without accessing I2C" >&2
    exit 1
}

echo "CLI dispatch regression tests passed"

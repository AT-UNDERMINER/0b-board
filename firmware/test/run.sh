#!/bin/sh
# Check firmware/keymap.c against docs/keymap.csv using the host C compiler.
# Run from anywhere: sh firmware/test/run.sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
fw="$here/.."
csv="$fw/../docs/keymap.csv"
sdk="${PICO_SDK_PATH:-$HOME/.pico-sdk/sdk/2.3.1}"
out="${TMPDIR:-/tmp}/0b-keymap-test"

${CC:-gcc} -std=c11 -Wall -Wextra -o "$out" \
    -I "$fw" -I "$sdk/lib/tinyusb/src" -DCFG_TUSB_MCU=OPT_MCU_RP2040 \
    "$here/keymap_test.c" "$fw/keymap.c"

"$out" > "$out.raw"
tr -d "\r" < "$out.raw" > "$out.txt"
# Drop the CSV header and its last column (group) before comparing
tail -n +2 "$csv" | tr -d '\r' | sed 's/,[^,]*$//' | diff - "$out.txt"
echo "keymap.c matches docs/keymap.csv (256 values)"

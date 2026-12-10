#!/bin/bash
# Copyright (c) Meta Platforms, Inc. and affiliates.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# Build and upload one board with one command:
#   tools/upload.sh                 # devkitc-st7789, the port found for you
#   tools/upload.sh <board> [port]  # any tools/muse/board.sh alias
#   MONITOR=1 tools/upload.sh       # then open the console
#
# It only adds what tools/muse/board.sh leaves to the caller: an ESP-IDF on
# PATH (v6.0.3 by default, `IDF_EXPORT` to change it) and the order build then
# flash. The SDK token still goes in the build directory (esp32/AGENTS.md).
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1

board=${1:-devkitc-st7789}
# A lone port is the likely invocation with a cable plugged in: it names the
# port, not the board, so the default board stays and the port is still passed.
case $board in
    /dev/*|cu.*|COM*) board=devkitc-st7789 ;;
    *) [ $# -gt 0 ] && shift ;;
esac

idf=${IDF_EXPORT:-$HOME/.espressif/v6.0.3/esp-idf/export.sh}
if [ -f "$idf" ]; then
    # shellcheck disable=SC1090
    . "$idf" >/dev/null 2>&1
fi
command -v idf.py >/dev/null 2>&1 || { echo "no idf.py: set IDF_EXPORT to an ESP-IDF v6.0.3 export.sh" >&2; exit 1; }

tools/muse/board.sh build "$board" || exit 1
tools/muse/board.sh flash "$board" "$@" || exit 1

dir=$(tools/muse/board.sh dir "$board") || exit 1
echo "uploaded: $dir/muse-gadget.bin"
if [ "${MONITOR:-0}" = 1 ]; then
    echo "console: Ctrl-] to leave"
    exec idf.py -B "$dir" monitor
fi
echo "console: MONITOR=1 $0 $board, or idf.py -B $dir monitor"

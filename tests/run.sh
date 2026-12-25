#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# The sketch itself, with stand-ins for the board, the lightning chip and sensor_node.h
cp firmware/storm_notice/storm_notice.ino firmware/storm_notice/as3935.h firmware/storm_notice/storm_logic.h \
  firmware/storm_notice/config.h firmware/storm_notice/sensor_link.h "$out"
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"

#!/bin/bash
# Заражённые и бой без Unreal
cd "$(dirname "$0")/.."; o=${TMPDIR:-/tmp}/qd_test; mkdir -p "$o"; export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
python3 Tests/gen_people.py Content/Data/people.json Content/Data/meta.json > "$o/people.txt" && xcrun --sdk macosx clang++ -std=c++20 -O2 -Wall -Wshadow -ISource/QuietDistrict -ISource/QuietDistrict/Core Tests/town_test.cpp Source/QuietDistrict/Core/*.cpp -o "$o/town" && "$o/town" Content/Data/collision.bin Content/Data/nav.bin Content/Data/people.bin "$o/people.txt"

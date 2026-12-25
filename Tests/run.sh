#!/bin/bash
# Проверка ядра без Unreal
cd "$(dirname "$0")/.."; o=${TMPDIR:-/tmp}/qd_test; mkdir -p "$o"; export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
python3 Tests/gen_routes.py Content/Data/meta.json > "$o/routes.txt" && xcrun --sdk macosx clang++ -std=c++20 -O2 -Wall -ISource/QuietDistrict -ISource/QuietDistrict/Core Tests/parkour_test.cpp Source/QuietDistrict/Core/{Parkour,Rig,TriWorld}.cpp -o "$o/t" && "$o/t" Content/Data/collision.bin "$o/routes.txt"

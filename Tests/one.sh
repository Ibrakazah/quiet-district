#!/bin/bash
# Одна проверка: bash Tests/one.sh имя собирает и запускает Tests/имя_test.cpp на настоящей карте
cd "$(dirname "$0")/.."; o=${TMPDIR:-/tmp}/qd_test_$1; mkdir -p "$o"; export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
python3 Tests/gen_people.py Content/Data/people.json Content/Data/meta.json > "$o/people.txt" && xcrun --sdk macosx clang++ -std=c++20 -O2 -Wall -Wshadow -ISource/QuietDistrict -ISource/QuietDistrict/Core "Tests/$1_test.cpp" Source/QuietDistrict/Core/*.cpp -o "$o/t" && "$o/t" Content/Data/collision.bin Content/Data/nav.bin Content/Data/people.bin "$o/people.txt"

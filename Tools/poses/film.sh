#!/bin/bash
# Лист кадров движения без Unreal: film.sh сцена имя вид шаг кадров столбцов → .crew/film/имя.jpg
# Сцены: swing hits heavy kick block walk run sprint jump slide dodge crouch fall6 route:m0:5 walker:attack. Виды: eye side front foe
cd "$(dirname "$0")/../.." || exit 1; mkdir -p .crew/film; export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
if [ ! -x .crew/film/film ] || [ -n "$(find Source/QuietDistrict/Core Tools/poses/film.cpp Tests/kit.h -newer .crew/film/film)" ]; then
  xcrun --sdk macosx clang++ -std=c++20 -O2 -ISource/QuietDistrict -ISource/QuietDistrict/Core Tools/poses/film.cpp Source/QuietDistrict/Core/*.cpp -o .crew/film/film || exit 1
  python3 Tests/gen_people.py Content/Data/people.json Content/Data/meta.json > .crew/film/people.txt
  python3 -c "
import json
for r in json.load(open('Content/Data/meta.json'))['routes']: print(r['name'].replace(' ', '_'), len(r['points'])); print(*[c for p in r['points'] for c in p]); print(*r['moves'])" > .crew/film/routes.txt
fi
f=".crew/film/$2"; .crew/film/film Content/Data/collision.bin Content/Data/nav.bin Content/Data/people.bin .crew/film/people.txt "$1" "$f.bin" "${4:-0.05}" "${5:-24}" .crew/film/routes.txt | grep -vE "^ok|^улица"
nice -n 10 /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup --python Tools/poses/render.py -- "$f.bin" "$f.jpg" "${3:-eye}" "${6:-4}" 2>&1 | grep -E "ЛИСТ|Error|error|line"

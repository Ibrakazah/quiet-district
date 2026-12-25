#!/bin/bash
# Город целиком из City/: Blender → столкновения, карта путей, файлы для импорта. Всё без окна.
cd "$(dirname "$0")/.."; set -e; o=${TMPDIR:-/tmp}/qd_city.txt; G=/Applications/Godot.app/Contents/MacOS/Godot
(cd City && /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup --python godot/tools/build_hq.py) > "$o" 2>&1; c=$?; grep -E 'BUILD OK|AUDIT solids|Error|Traceback' "$o"; test "$c" -eq 0; grep -q 'BUILD OK' "$o"; grep -q 'Traceback' "$o" && exit 1 # иначе prep_map.py берёт старый hq_out или map/out без marks
python3 City/godot/tools/prep_map.py; "$G" --headless --path City/godot --import >> "$o" 2>&1 || true; "$G" --headless --path City/godot -s tools_bake_nav.gd >> "$o" 2>&1; "$G" --headless --path City/godot -s "$PWD/Tools/bake_nav.gd" -- "$PWD/Content/Data/nav.bin" >> "$o" 2>&1; grep -E 'навигация|вершин|SCRIPT ERROR' "$o"; grep -q 'навигация:' "$o"; grep -q 'вершин ' "$o"
python3 Tools/prep.py City/godot SourceAssets; python3 Tools/prep_props.py City/godot SourceAssets; python3 Tools/bake_collision.py; python3 Tools/heights.py; cp City/godot/map/meta.json Content/Data/meta.json

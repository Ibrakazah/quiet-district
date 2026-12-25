#!/bin/bash
# Всё подряд после правок города, людей и материалов: код → импорт → материалы → уровень → приложение. Ждёт, пока закроют игру, перед каждым шагом.
cd "$(dirname "$0")/.."; export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer; L=.crew/all; mkdir -p "$L"; echo "$(date +%H:%M:%S) начало" > "$L/ход.txt"
say() { echo "$(date +%H:%M:%S) $*" | tee -a "$L/ход.txt"; }
idle() { local first=1; while pgrep -f 'parkour-city/build/.*Contents/MacOS/' > /dev/null; do [ $first = 1 ] && say "игра открыта, жду"; first=0; sleep 15; done; }
ue() { # имя скрипта
  idle; say "$1"; nice -n 5 "/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Import.uproject" -run=pythonscript -script="$PWD/Tools/$1.py" -unattended -nullrhi -nosplash -nosound -stdout -FullStdOutLogOutput > "$L/$1.txt" 2>&1; local c=$?
  grep -E 'LogPython: Error|Traceback|Fatal error|Assertion failed' "$L/$1.txt" | head -5; if grep -qE 'LogPython: Error|Traceback|Fatal error|Assertion failed' "$L/$1.txt" || ! grep -q 'Python script executed successfully' "$L/$1.txt"; then # код выхода не годится: Unreal возвращает 1 из-за чужих предупреждений
    say "СБОЙ $1, код $c"; exit 1; fi; grep 'LogPython:' "$L/$1.txt" | tail -2 | cut -c1-220; }
idle; say "код"; nice -n 5 bash Tools/build.sh || { say "СБОЙ кода"; exit 1; }
for s in ${STEPS:-import_people import_city build_materials import_loot}; do ue "$s"; done
if [ -f Content/Maps/City.umap ]; then mkdir -p .crew/maps; mv Content/Maps/City.umap ".crew/maps/City.$(date +%d_%H%M%S).umap"; fi
ue build_level; ue check_level
idle; say "приложение"; nice -n 5 bash Tools/package.sh || { say "СБОЙ приложения"; exit 1; }
say "ГОТОВО"

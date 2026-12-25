#!/bin/bash
# Самостоятельное приложение. package.sh → Dist/Mac
cd "$(dirname "$0")/.."; export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}; o=${TMPDIR:-/tmp}/qd_package.txt
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/QuietDistrict.uproject" -platform=Mac -clientconfig=${1:-Development} -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="$PWD/Dist" -map=/Game/Maps/City -unattended -utf8output -nop4 -NoUBA -MaxParallelActions=4 > "$o" 2>&1; c=$?
grep -E 'error:|Error:|ERROR' "$o" | sort -u | head -20; tail -4 "$o"; echo "код $c, журнал $o"; exit $c

#!/bin/bash
# Сборка кода. build.sh [цель]
cd "$(dirname "$0")/.."; export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer; o=${TMPDIR:-/tmp}/qd_build.txt
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" ${1:-QuietDistrictEditor} Mac ${2:-Development} -Project="$PWD/QuietDistrict.uproject" -WaitMutex -NoUBA -MaxParallelActions=4 > "$o" 2>&1; c=$?; grep -E 'error|warning:' "$o" | sort -u | head -${N:-30}; grep '^Result' "$o"; grep -q 'Result: Succeeded' "$o" || exit 1; exit $c

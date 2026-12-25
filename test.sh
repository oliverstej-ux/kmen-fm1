#!/bin/sh
# the simulator on this computer and every test script on it, side by side; each line must end in 0
cd "$(dirname "$0")"; export X0X_FONTSET=terminus
python3 base/tools/build.py kmen --host || exit 1
H="$PWD/kmen/build/host/kmen_host"; mkdir -p out
for f in kmen/tests/*.txt; do s=$(basename "$f" .txt); (mkdir -p "out/$s"; "$H" "$f" "out/$s" > "out/$s.log" 2>&1; echo "$s: $?") & done; wait

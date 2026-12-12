#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

if ! command -v vitis-run >/dev/null 2>&1 || ! command -v v++ >/dev/null 2>&1; then
  echo 'ERROR: Source the installed Vitis 2026.1 settings64.sh first.' >&2
  exit 1
fi

printf '\n=== Native C++ test ===\n'
bash scripts/run_native.sh

printf '\n=== HLS C simulation ===\n'
vitis-run --mode hls --csim --config hls_config.cfg --work_dir build

printf '\n=== C-to-RTL synthesis ===\n'
v++ -c --mode hls --config hls_config.cfg --work_dir build

printf '\n=== C/RTL co-simulation ===\n'
vitis-run --mode hls --cosim --config hls_config.cfg --work_dir build

printf '\n=== Evidence files ===\n'
find build -type f \( -name '*csynth.rpt' -o -name '*cosim.rpt' \
  -o -name '*.v' -o -name '*.vhd' \) | sort | head -100

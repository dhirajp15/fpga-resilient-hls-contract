#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build-native
${CXX:-g++} -std=c++17 -Wall -Wextra -Werror \
  -Isrc src/resilient_dot_product.cpp src/resilient_dot_product_tb.cpp \
  -o build-native/resilient_dot_product_tb
./build-native/resilient_dot_product_tb

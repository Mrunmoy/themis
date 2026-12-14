#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cmake -S "$root" -B "$root/build/native" -G Ninja -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "$root/build/native"
ctest --test-dir "$root/build/native" --output-on-failure
cmake --install "$root/build/native" --prefix "$root/build/install"
cmake -S "$root/examples/consumer" -B "$root/build/consumer" -G Ninja -DCMAKE_PREFIX_PATH="$root/build/install"
cmake --build "$root/build/consumer"
"$root/build/consumer/consumer"

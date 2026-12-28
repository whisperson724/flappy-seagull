#!/bin/sh
set -eu

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
ln -sf build/compile_commands.json compile_commands.json
cmake --build build --parallel


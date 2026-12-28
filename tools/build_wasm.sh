#!/bin/sh
# Compiles the firmware UI code to WebAssembly and embeds it in web/site/simulator.html.
set -e
cd "$(dirname "$0")/.."
SRC="$(ls firmware/src/*.cpp | grep -v -e hal_esp32 -e main.cpp) tools/sim/wasm_api.cpp"
clang++ --target=wasm32 -O2 -nostdlib -ffreestanding -fno-exceptions -fno-rtti -fno-builtin \
  -fno-threadsafe-statics -Ifirmware/include -Itools/sim -Wl,--no-entry -Wl,--export-memory \
  -o tools/pocketlab.wasm $SRC
python3 -I tools/build_prototype.py

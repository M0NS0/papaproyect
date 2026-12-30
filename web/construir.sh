#!/bin/bash
# Compila el motor a WebAssembly con clang (no hace falta emscripten) y prepara datos.js.
set -e
cd "$(dirname "$0")"
clang++ --target=wasm32 -std=c++17 -Os -mbulk-memory -msign-ext -mnontrapping-fptoint \
  -nostdlib -fno-exceptions -fno-rtti -fvisibility=hidden -Wall -Wextra \
  -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -Wl,--initial-memory=1048576 \
  motor_wasm.cpp ../motor/src/*.cpp -o motor.wasm
python3 ../herramientas/datos.py
python3 ../gemini/construir.py
python3 ../sesion/construir.py

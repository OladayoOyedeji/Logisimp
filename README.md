# Logisimp

A browser-based logic circuit simulator. Build circuits from gates, wire them
together, and watch the signals propagate.

**[Try it live](https://logisimp.netlify.app/)**

![Screenshot](docs/screenshot.png)

## Features

- Basic gates: AND, OR, NOT, XOR, NOR
- Custom gates built from your own circuits
- Save and load projects
- Runs in the browser via WebAssembly, with no install needed

## Getting started

### Run online

Open the live link above.

### Build locally (desktop)

Requirements: Qt 6.10, CMake 3.16+, a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build
./build/UI/Logisimp
```

### Build for the web

Requirements: Qt 6 for WebAssembly and a matching Emscripten version.

```bash
qt-cmake -S . -B build-wasm
cmake --build build-wasm
```

## Project structure

```
backend/     Logic engine (static library, no Qt dependency)
UI/          Qt Widgets application
resources/   Images and sprite sheets embedded into the app
unit_test/   GoogleTest suite for the logic engine
```

## Testing

```bash
cmake -S unit_test -B build-tests
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Tests run automatically on every push through GitHub Actions, and a failing
test blocks the deploy.

## License

MIT

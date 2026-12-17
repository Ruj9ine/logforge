# LogForge

A log processing and analysis engine written in C++20: streaming input, several log formats,
filtering, search, error statistics and a multithreaded pipeline with ordered output.

## Quick start
```bash
cmake --preset release
cmake --build --preset release
ctest --preset release
./build/release/bin/logforge errors examples/sample.log
```
Needs a C++20 compiler (MSVC 2022 or newer, or GCC 13) and CMake 3.21+.

## Examples
```bash
logforge filter --min-level error --since 2026-01-15 logs/
logforge search timeout -i --format json app.log
logforge stats app.log api.log
logforge errors --top 5 logs/
```

## Documentation
- [Setup: Windows, VS Code, GitHub, Docker](docs/SETUP.md)
- [CLI reference](docs/CLI.md)
- [Architecture and design decisions](docs/ARCHITECTURE.md)
- [C++ concepts](docs/CONCEPTS.md)
- [Benchmarks](docs/BENCHMARKS.md)

## Testing
`ctest --preset release` runs the GoogleTest suite. CI also runs it with AddressSanitizer,
UndefinedBehaviorSanitizer and ThreadSanitizer. API docs: `doxygen Doxyfile`.

Developed with AI assistance.

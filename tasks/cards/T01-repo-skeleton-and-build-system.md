# T01 — Repo skeleton and build system

- Phase: 1
- Kind: infra
- Depends on: none
- Status: open

## Goal

Create the three build trees so later cards only add files: ESP-IDF 5.x firmware, host-side C tests, Python tools.

## Files

- firmware/CMakeLists.txt, firmware/main/main.c (prints build info, idles)
- firmware/sdkconfig.defaults (target esp32p4, PSRAM on, 48 kHz audio build flags)
- lib/ (portable C shared by firmware, host and plugin): lib/CMakeLists.txt as an IDF component and a plain CMake library
- host/CMakeLists.txt + host/test_main.c using Unity (fetched as a submodule or vendored)
- tools/requirements.txt (numpy, scipy, soundfile)
- .github/workflows/ci.yml: build host tests and run them; build firmware with espressif/idf:v5.3 container

## Tests

- [ ] `cmake -S host -B build/host && cmake --build build/host && ctest --test-dir build/host` passes with one placeholder test
- [ ] `idf.py -C firmware build` succeeds in CI

## Acceptance

- [ ] CI green on main
- [ ] README build section matches the commands

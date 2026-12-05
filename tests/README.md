# lapEngine tests

The suite uses CTest and ordinary C++20 checks (no new test framework dependency). Each new case is a separate process with a timeout, and checks remain active in Release. The default build registers 68 cases: 4 original executables and 64 new cases. Tests cover typed values, hierarchy, cloning, events, resources, actions, world transitions, system registration, Middleman, JSON/YAML, projects, prefabs, Tiled loading, physics, scripting and CPU-side UI layout. Optional system/YAML cases are gated by the corresponding CMake options.

## Full suite

```sh
cmake -S . -B build-tests -DLAP_BUILD_TESTS=ON -DLAP_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tests --config Debug --parallel
ctest --test-dir build-tests -C Debug --output-on-failure
```

Use `ctest --test-dir build-tests -C Debug -N` for inventory, `-L regression` for known-defect cases, or `-R 'lap_core_extended'` for core cases. Cases marked `contract` check a consistency rule where API semantics should be documented. Known bugs are NOT marked expected-pass: CI should remain red until they are corrected. Tests include input cases that may crash a separate process, which CTest reports as failures.

## Dependency-free subset

```sh
cmake -S tests/standalone -B build-value -DCMAKE_BUILD_TYPE=Release
cmake --build build-value --parallel
ctest --test-dir build-value --output-on-failure
```

This uses only `source/json/value.cpp` and the standard library. It does not test RapidYAML parsing/emission. Verified in this environment: 13 passed, 0 failed after stabilization, see `results/standalone-ctest.txt`.

## CI

`.github/workflows/ci.yml` defines Debug and Release builds on Windows, Linux and macOS, a Linux minimal-feature build, and standalone tests. CI has not been executed here; dependency branches are unpinned and the full build could not configure due to DNS restrictions. The README status badge will reflect actual workflow results once pushed.

## Limits and follow-up

This is a broad initial test suite, not exhaustive coverage. Full engine tests have not been compiled or run here. Real GPU rendering, window/audio lifecycle, hardware input, sanitizers, performance thresholds and fuzzing require additional infrastructure. See `../AUDIT.md` for the source audit and recommendations. The stabilization patch addresses the audited implementation issues; see `../FIXES.md` for scope and unverified areas.

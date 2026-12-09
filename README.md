# Aer Hardware

Aer is my open-source wearable project for live captions and transcript recall. I’m building it to make conversations easier to follow and revisit, with people who are hard of hearing or have memory difficulties in mind.

**Work in progress.** This public repo contains the Zephyr firmware scaffold, a laptop HUD preview, and host tests. The current hardware target is the XIAO ESP32-S3 Sense. The next milestone is capturing audio from its onboard microphone and displaying captions in the laptop preview. See the [development plan](docs/ai/development_plan.md) for the rest of the roadmap.

Active development happens on `develop`. A project-wide license is still pending. Third-party files retain their existing notices.

**Starting on another computer or with another AI:** read [AGENTS.md](AGENTS.md), then [the current handoff](docs/ai/README.md). The [codebase structure](docs/ai/codebase_structure.md) explains the target layout and small migration steps. These documents belong to this repository and travel with committed/pushed changes.

Use the [personal memory ledger](docs/personal/memory_calculations.md) for per-chip resource accounting, and [project context](docs/personal/project_context.md) for earlier decisions and important references. The old 2 MB RAM ceiling was superseded; exact hardware and budgets remain unresolved. The laptop preview displays a shared 640 × 350 one-bit framebuffer with paged sample text. Code and device operations remain user-controlled; see the latest handoff for the active lesson.

## Laptop tests and preview

Clone the public repository and run the commands below from its root.

```sh
git clone https://github.com/aad45/aer-hardware.git
cd aer-hardware
```

Requires CMake 3.28+, GCC or Clang with AddressSanitizer/UndefinedBehaviorSanitizer support, and SDL3 3.4+. Unity is already included in the repository. Host commands do not require a board or Zephyr environment.

### Configure

Run once, and again after changing test targets, dependencies or build options:

```sh
cmake -S tests -B build/host-tests -DCMAKE_BUILD_TYPE=Debug -DGLASS_TEST_SANITIZERS=ON
```

If SDL3 is not found, use its installed CMake package path. On this Mac:

```sh
cmake -S tests -B build/host-tests -DCMAKE_BUILD_TYPE=Debug -DGLASS_TEST_SANITIZERS=ON -DSDL3_DIR=/opt/homebrew/opt/sdl3/lib/cmake/SDL3
```

On another computer, use that computer's checkout and SDL paths. Generate its own `build/` directory locally.

### Build and run all tests

Rebuild after source changes before running CTest; CTest does not rebuild code:

```sh
cmake --build build/host-tests
ctest --test-dir build/host-tests -V --no-tests=error
```

Prepared suite: **208 Unity cases across 13 CTest executables**. Live-time main integration is saved and the user confirmed the preview advances to the next minute. The previous203-case suite was user-reported green; the208-case test result has not been explicitly reported. `-V` shows individual Unity results; `--no-tests=error` rejects an empty test selection. Sanitizers are enabled by the configuration above.

### Run one test suite

After rebuilding, choose one command:

| Suite | Command |
| --- | --- |
| Framebuffer sizing, initialization, clear and pixels | `ctest --test-dir build/host-tests -R '^framebuffer_test$' -V --no-tests=error` |
| Preview helpers, including injected SDL errors | `ctest --test-dir build/host-tests -R '^preview_test$' -V --no-tests=error` |
| Real SDL headless integration | `ctest --test-dir build/host-tests -R '^preview_sdl_test$' -V --no-tests=error` |
| Main event loop and failure exits | `ctest --test-dir build/host-tests -R '^preview_main_test$' -V --no-tests=error` |
| Keyboard action translation | `ctest --test-dir build/host-tests -R '^preview_input_test$' -V --no-tests=error` |
| Clock initialization and synchronization | `ctest --test-dir build/host-tests -R '^clock_test$' -V --no-tests=error` |
| HUD clock text formatting | `ctest --test-dir build/host-tests -R '^clock_text_test$' -V --no-tests=error` |
| Status clock rendering | `ctest --test-dir build/host-tests -R '^status_bar_test$' -V --no-tests=error` |
| Laptop local-time adapter | `ctest --test-dir build/host-tests -R '^preview_time_test$' -V --no-tests=error` |

These select whole executables, not individual Unity functions. Test details and verification history are in [tests/README.md](tests/README.md).

### Open the laptop preview

After configuring, build and launch the preview:

```sh
cmake --build build/host-tests --target glass_preview_app
./build/host-tests/glass_preview_app
```

Expect centered paged sample text on a black 640 × 350 framebuffer. Focus the window and use Right/Left to move forward/back. The top-right clock shows laptop local24-hour time and checks again after each requested one-second idle wait (or input wake). Minute rollover has been user-confirmed. Close the window to exit. The interactive app is separate from CTest; the real-SDL test above runs headlessly. SDL and host test instrumentation add **0 bytes** to shipping glasses RAM/flash.

## Firmware build and flash

These are separate from the laptop workflow. For the current XIAO scaffold, activate its configured Zephyr environment and run from the hardware root:

```bash
west build -p always -b xiao_esp32s3/esp32s3/procpu/sense .
```

Flash the connected board with:

```bash
west flash
```

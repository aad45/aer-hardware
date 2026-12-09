# Host tests

For copyable commands to configure, build, run all or individual suites, and open the window, see [Laptop tests and preview](../README.md#laptop-tests-and-preview).

```text
tests/
├── CMakeLists.txt             # all targets, options and registration helper
├── framebuffer_test.c        # 20 cases: sizing, init, clear, pixels
├── preview_test.c            # 19 cases: preview methods and local SDL fakes
├── preview_sdl_test.c        # 5 cases: real SDL, headless
├── preview_main_test.c       # 7 cases: entry loop and failure exits
├── README.md
└── unity/                    # upstream source and provenance/license README
```

Register an executable with one line after declaring its module target:

```cmake
add_glass_test(framebuffer_test framebuffer_test.c glass_graphics)
```

Each additional case uses a test function and `RUN_TEST(...)` in that file; no new CMake entry. Keep all build logic in this single CMakeLists.txt.

From the hardware repository root:

```sh
cmake -S tests -B build/host-tests -DCMAKE_BUILD_TYPE=Debug -DGLASS_TEST_SANITIZERS=ON
cmake --build build/host-tests
ctest --test-dir build/host-tests -V --no-tests=error
```

The complete suite requires an installed SDL3 CMake package (3.4 or newer). If discovery fails, add `-DSDL3_DIR=/path/to/SDL3/lib/cmake/SDL3` to configure. This Mac used `/opt/homebrew/opt/sdl3/lib/cmake/SDL3`; use the other computer's own installation path. No configure-time downloads. Unity 2.6.1 is vendored with its full license notice in `unity/README.md`.

The graphics target compiles actual `framebuffer.c` without SDL or Zephyr. Both preview executables compile actual `preview.c`: deterministic tests supply SDL replacements in `preview_test.c` and link only SDL headers; the separate integration executable links real SDL. Fake handles never reach the real library. Integration forces SDL's dummy video driver and software renderer before each initialization; it opens no visible window. Quit and window-close use independent sessions so previous poll-cycle state does not contaminate the checks.

Warnings are errors. AddressSanitizer and UndefinedBehaviorSanitizer instrument tests, owned production module sources and Unity; sanitizer diagnostics fail the run. Installed SDL itself is not rebuilt with instrumentation. Disabling sanitizers is not equivalent validation. CTest applies a ten-second timeout per executable; `--no-tests=error` rejects an empty selection. Generated `build/` stays ignored, and tests/sanitizers stay out of shipping firmware.

## Verified September 11, 2026

| Executable | Unity cases | Result |
| --- | ---: | --- |
| `framebuffer_test` | 12 | Pass |
| `preview_test` | 17 | Pass |
| `preview_sdl_test` | 4 | Pass |
| **Total** | **33** | **3/3 CTest executables pass; no sanitizer diagnostics** |

Environment: Apple Clang 21.0.0, arm64 macOS, CMake 4.4.3, SDL 3.4.14, Unity 2.6.1, Debug C17, ASan/UBSan enabled. User explicitly authorized execution for this catch-up.

Deliberately changed the 28,000-byte expectation to 28,001: CTest reported the mismatch and exited 8. Restored it, then ran a clean rebuild and the full suite successfully. Final evidence is in the local ignored `build/host-tests/Testing/Temporary/LastTest.log`.

All seven existing methods now have host contract tests. These cover boundaries, unchanged state/storage on failure, cleanup order, SDL errors and real-SDL lifecycle/events. They do not establish physical display appearance, firmware resource limits, timing or power. Host preview main was subsequently added by the user; the user reports its September 12 tests passed and the preview opens. PR/push CI remains pending; add it before the first PR/merge. Continue with the next user-written product method and focused tests.

## Added September 12 — user reports passing

`preview_main_test` adds seven cases: initialization failure, immediate close, one frame, repeated frames, first/later presentation failure and wait failure. It checks exit status, ordering, initially empty handles, descriptor identity, waiting with NULL, wait-error logging and cleanup exactly once after successful initialization. Existing helper tests remain responsible for SDL internals and helper failure cleanup.

The test build compiles actual `tools/preview/main.c` with private `main=glass_preview_main` and `SDL_MAIN_HANDLED` definitions. Its single test file supplies controlled preview helpers and SDL wait/log functions, linking SDL headers only. A bounded trace catches runaway loops. Product source is unchanged; the separate real app compiles main normally and links the actual preview helpers and SDL.

The full suite contains **40 Unity cases across four CTest executables**. The user reports “all passed, preview opens” after receiving the commands above. Raw output was not supplied; this is user-reported success, distinct from the directly verified September 11 baseline. Normal window close was not separately confirmed.

The same CMake file also builds the standalone laptop window. After the tests pass, run it from the hardware root:

```sh
./build/host-tests/glass_preview_app
```

Expect a blank black 640 × 350 window that closes normally. This app is not a CTest test because it waits for user input. It inherits the host sanitizer/warning options; no SDL code or test instrumentation enters firmware. User owns command execution for this step. No formatting changes were made.

## Pixel setter — eight cases, user reports passing

Source review passed under the initialized-descriptor/live-storage contract. Added cases directly to `framebuffer_test.c`; no new target or CMake entry. They cover null pointers, outside coordinates, insufficient full-frame capacity, all eight MSB-first set/clear positions, repeat calls, odd-row padding, extra storage, metadata, 640 × 350 corners and maximum uint16 width. Test bytes are explicitly initialized; no uninitialized pixel reads.

The user reports “all ran green” after receiving the rebuild/CTest commands: 48 Unity cases across four CTest executables, including 20 framebuffer cases. Recorded as user-reported success; raw output was not supplied. From the hardware root:

```sh
cmake --build build/host-tests
ctest --test-dir build/host-tests -V --no-tests=error
```

For just the 20 framebuffer cases after building, add `-R '^framebuffer_test$'` to CTest. This latest user-reported pass covers the expanded suite. Product code/formatting left unchanged; commands remain user-run.

## Texture cleanup — user reports passing

Updated all positional preview initializers for the third texture member, added a test-only SDL_DestroyTexture replacement, and made main's init fake assert that the new handle starts null. New deterministic cleanup coverage checks texture → renderer → window → SDL order and repeated shutdown. New real-SDL coverage creates a 1 × 1 streaming texture and checks cleared handles and repeated shutdown. Existing null/empty/partial cases remain.

Expected suite: 50 cases (20 framebuffer, 18 preview helpers, 5 real SDL, 7 main). The semicolon is fixed in the inspected header. User reports the full suite green after the build/CTest commands; raw output was not supplied and the assistant did not rerun it. CMake wiring is unchanged.

## Texture initialization — CTest pass supplied

Source review of the current hardware C/header files, four test files and build/config wiring found the new init control flow consistent with the lesson. Test integration needed updating: deterministic SDL replacements lacked CreateTexture/SetTextureScaleMode/SetTextureBlendMode, success traces omitted those calls, and the real cleanup test replaced init's new texture. Those issues are fixed in tests only.

Coverage now includes all seven populated-handle combinations, RGBA32/streaming/dimensions arguments, nearest/no-blend requests, each new failure's cleanup/logging and retry, and real texture property/mode queries. Real cleanup uses init's owned texture. The main fake now supplies and clears all three handles. Existing blank presentation remains independent of framebuffer data.

Current source registers 51 Unity cases (20 framebuffer, 19 preview, 5 real SDL, 7 main). User supplied CTest output showing all four executables passed in 0.92 seconds. The excerpt does not include individual Unity case summaries; do not claim a separately inspected case/ignored count or performance benchmark. Use the normal build/CTest commands above. Product code and formatting were not edited.

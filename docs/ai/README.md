# Start here — Aer Hardware handoff

Updated 2026-12-09. Read this and [AGENTS.md](../../AGENTS.md), then verify the checkout before continuing.

## Current direction — December 8

Aer is the name for the open-source project. Its first release focuses on live captions and transcript recall, with hands-on embedded learning throughout. Keep the existing graphics, preview and full app roadmap. The working host components and minimal Zephyr entry point come from the original firmware. Earlier ESP-IDF mic work provides context for a fresh Zephyr capture path.

The user confirmed that Aer Hardware comes first and that the current target is the XIAO ESP32-S3 Sense running Zephyr. Start by building the current stub, recording its RAM/flash baseline and tracing one LED blink through the board configuration and GPIO driver. Then bring up bounded onboard mic capture over USB and use the existing laptop preview for captions. See the [development plan](development_plan.md) for the first-release milestones. The user still owns implementation and build/flash execution unless they explicitly delegate a step.

## Repository status

This is the public firmware repository, [aer-hardware](https://github.com/aad45/aer-hardware). `develop` is the default branch for active work. Its snapshot starts from the original hardware repository at `c42e94b` plus the December 8 roadmap edits. The companion app and backend repositories are private and contain scope READMEs.

A project-wide license is still pending. Verify third-party notices and keep private material out of public commits. Verify a fresh checkout can run the host build and bring up one XIAO ESP32-S3 Sense in Zephyr. Proceed with the blink lesson, followed by onboard mic capture over USB.

December 9: At the user's request, configured the host build in `build/host-tests` and built `glass_preview_app` with sanitizers. Launched the SDL app with macOS display access after the sandboxed launch could not see a display. No ESP32 is required for this preview. No firmware build or flash was performed.

## Read order

| File | Purpose |
| --- | --- |
| [Working rules](../../AGENTS.md) | User writes code; requirements and code one method at a time; formatting and resource limits |
| [Product direction](product_direction.md) | Appearance-first eyewear, chip evidence, power budget example and streaming questions |
| [System components and OS](system_components.md) | Hardware/software inventory, full HUD shell, app dependencies and deferred IMU/ring |
| [Codebase structure](codebase_structure.md) | Current vs target layout, module ownership, build boundaries |
| [Development plan](development_plan.md) | Captions and transcript recall milestones, plus the full app roadmap |
| [Memory budget](../personal/memory_calculations.md) | Compact byte tables; estimates and measurements kept separate |
| [Embedded references](../personal/embedded_references.md) | Specific wearable/SDK functions to study |
| [Earlier context](../personal/project_context.md) | Recovered decisions, videos/docs, historical evidence and gaps |

`v0_ideation1.md` and `todo.md` retain long-term product/backlog context. Their older phase order and `subsys/` layouts are superseded by the active plan and structure above.

## Fixed direction

| Topic | Decision |
| --- | --- |
| Glasses | Complete lightweight HUD/OS shell: clock/home, notifications, launcher, settings and app lifecycle; capture, communication and local state/power |
| Product priority | Appearance first: Even G2-like physical frames; original HUD design because the user dislikes Even's interface; comfort, low power and everyday tasks |
| Streaming / silicon | XIAO ESP32-S3 Sense on Zephyr is the current development target. STM32N6 is a prior candidate for later custom hardware. Video remains in exploration. |
| Heavy work | Phone/backend: transcription, OCR, translation, routing, search, AI, reminder persistence and meeting-note storage/generation |
| Scope/order | Barebones OS foundation (current screen setup/graphics) → HUD interface → mic → camera → BLE/phone → transcription → AI/search → OCR → directions → translation → reminders → meeting notes → added IMU → ring last. Design components within their implementation stages; no separate upfront planning or later second OS phase |
| Deferred hardware | Seeed documents BLE on Sense, with camera/mic but no onboard IMU. BLE stays early; added IMU and ring do not block OS/apps. Use keyboard/local input initially |
| Existing prototype | XIAO Sense = sensors; DevKit N16R8 = HUD; wired `sensor_link`; HUD owns one outward BLE connection. This is current checkout context pending the STM32 decision |
| Display | 640 × 350, 1 bit/pixel; laptop preview can run the same C renderer first, then display actual MCU-produced bytes over USB. Physical panel/lens unavailable; hardware display acceptance remains separate |
| Budget | RAM ceiling TBD; old 2 MB cap superseded September 14. Tentative two roughly 4 MB chips. Storage budget pending; no new flash capacity specified |
| Work style | User implements all product functionality from chat-pasted methods; assistant may write tests, test tooling and docs directly. Requirements → reference → header → source → resource accounting → review. One method at a time |
| Build timing | User normally executes commands; explicitly authorized assistant host execution for September 11 catch-up. Focused tests accompany each method; flashing/physical acceptance remain user-controlled |
| Readiness | Early foundation using sound embedded practices; not production-ready or measured optimal. All seven current methods pass 33 host tests; target memory, timing, radio/capture integration and power remain unverified |

## Current implementation

Code baseline inspected September 12: `hardware` at `6a55eb7` (`day commit`). User restored `src/main.c` to a firmware stub with no SDL/preview includes and added the host loop at untracked `tools/preview/main.c`. Both source changes remain uncommitted. Assistant added main tests and the standalone host preview build target plus documentation; no product edits, build/run or Git synchronization performed.

| Area | Current evidence | Verification |
| --- | --- | --- |
| Framebuffer sizing, initialization, clear and pixel setter | All four methods and matching declarations exist; tests compile actual source | User reports all 20 framebuffer cases green; prior 12 directly verified |
| Preview initialization, shutdown, event polling and blank presentation | All four methods and declarations exist; tests compile actual source | 17 deterministic cases plus 4 real-SDL headless cases pass under ASan/UBSan |
| Host `main` | Now correctly located in `tools/preview/main.c`; firmware entry has no SDL/preview includes | Source review passed for lifecycle, event loop and failure cleanup; User reports all tests passed and preview opens; raw output and normal-close result not supplied |
| Test layout | One `tests/CMakeLists.txt`; four test files directly under `tests/`; upstream Unity under `tests/unity` | Earlier 33 cases directly verified; latest user report confirms expanded 48-case / four-executable suite green |
| Failure reporting | Temporarily expected 28,001 instead of 28,000, then restored | CTest exited 8 on mismatch; clean rebuild and complete suite then passed |
| CI | PR/push automation accepted | Not implemented; add before first PR/merge |
| Firmware build / memory | Root Zephyr scaffold includes graphics; no product framebuffer instance yet | Target build, map/size and peak RAM remain pending; 28,000-byte pixels + estimated 16-byte target descriptor |
| Target folders | `apps/`, `lib/`, `services/`, `drivers/` proposed only | No production source moves |
| App/backend | Separate repositories; previously inspected with no code/commits | Not rechecked in this host-test session |
| Earlier audio success | Historical ESP-IDF onboard-microphone/caption/ACK path | Not current Zephyr verification |

Test scope is the seven methods' current contracts, not a full vendor/legacy audit. Framebuffer clear assumes an initialized descriptor and live backing storage; preview owns one SDL lifetime. Headless SDL checks exercise lifecycle/events/presentation APIs, not visible pixels or optics. Product source and firmware CMake were left unchanged.

## Source review follow-ups

Earlier source-only review covered authored C/Python source, headers, tests, build/config files and editor/container settings in `hardware/` and `extra/`. This session additionally compiled and ran the seven-method host suite; no device access. Generated/vendor code was not audited. Firmware `src/main.c` is restored to an empty stub; host main is correctly under `tools/preview`; no framebuffer storage exists yet; user reports `glass_preview_app` opens successfully.

| File / area | Finding / action |
| --- | --- |
| `framebuffer.c:16,43` | Correct comments: stride is bytes per row, not pixels; a null pointer is invalid storage, not an already-cleared screen. No logic defect found in the three methods under their stated contracts. |
| `extra/xiao_live_transcribe.py:187-192,248-253` | A full audio queue blocks the sole receiver while transcription waits for an ACK without draining audio. A valid ACK can go unread and cause a timeout. Define a bounded overload policy that keeps control reception running before reusing this bridge. |
| `extra/live_transcribe.py:230,369-370` | Blocking returned-audio enqueue stalls caption service when full and cannot observe shutdown. Stop/join the worker before closing serial; use a bounded, stop-aware enqueue policy. |
| `extra/xiao_blinky/pytest_blink.py:15` | Test expects `blink.bin`; project and existing output are `xiao_s3_sense_blinky.bin`. The inherited Kconfig/README options also do not control the hardcoded GPIO/period in this experiment. |
| Editor configuration | Removed the unsuccessful root preview profile, preserving the original ESP-IDF configuration. Added `hardware/.vscode/c_cpp_properties.json` with a single native Mac preview profile and ignored `.vscode/` in the hardware repo. Open `hardware` as the VS Code workspace to use it. Firmware editor alignment with Zephyr remains pending. |

These experiment/tooling issues do not block portable pixel lessons. `extra/` and root editor files are outside the hardware repo. Legacy experiment source was not changed; the authorized desktop editor fix is recorded below.

## Laptop screen proposal

The user accepted proceeding with a small [SDL3](https://wiki.libsdl.org/SDL3/FrontPage) desktop window using the actual portable C framebuffer. First establish a blank host preview, then teach the pixel writer; a host executable requires a laptop build but no firmware flash. SDL 3.4.14 is already installed at `/opt/homebrew/opt/sdl3`, verified from its headers; no installation was performed by the assistant. Keep SDL in the separate host target and retain one-method lessons. The latest method-test request supersedes earlier host-build deferral.

Use a 640 × 350 logical canvas with integer zoom and nearest-neighbor sampling. Convert packed bits to desktop texture pixels on the laptop only. A later scene-background overlay can illustrate the HUD layout; it cannot validate optical focus, field of view, brightness, eyebox or eye comfort. Native preview tests drawing logic; later receive complete MCU-rendered frames over USB to verify the device path. Physical lens testing is a third milestone. The original device-produced-pixel requirement still applies.

The host preview is now in `hardware/tools/preview/`, with the firmware's host harness; the later gateway/pixel receiver remains development tooling as described in the structure document. All four preview methods exist; host main and the standalone `glass_preview_app` target now exist; user reports the new target builds and opens. Host-only tooling adds 0 glasses RAM/flash; future USB export costs remain TBD and must preserve framebuffer ownership while reading it.

Current product lesson: host main is implemented in `tools/preview/main.c` and source-reviewed after relocation. No new header declaration is needed for this executable entry point; include existing `preview.h`, `<stdlib.h>` and `<SDL3/SDL_main.h>` (only in this host entry file). Mark unused arguments, zero-initialize one preview descriptor, initialize an exit status to `EXIT_SUCCESS`, and call `preview_init`. On init failure return `EXIT_FAILURE` because initialization already logs/cleans up. Loop while `preview_poll_events()` returns true: present a blank frame, then `SDL_WaitEvent(NULL)` so the idle preview waits for an event. NULL leaves the event queued for our next poll, verified in SDL 3.4.14 source. Presentation/wait failures set `EXIT_FAILURE` and break; log wait failure immediately. After successful initialization, every loop exit reaches `preview_shutdown` once and returns the exit status. This static host preview redraws after event batches; future changing content/USB input needs a deliberate wake-up mechanism. No product framebuffer pixels yet; standalone preview target user-reported working; helper runtime verification now comes from the test executables.

## Next step

1. September 12: user reports “all passed, preview opens” after receiving the full configure/build/CTest and app commands. Accept this as user-reported success of the expanded suite and visible startup. No raw test output supplied; clean close and physical display behavior are not separately confirmed.
2. User implemented `framebuffer_set_pixel` and its header with `<stdbool.h>`; source review passed under the initialized-descriptor/live-storage contract. Added eight cases directly to tests/framebuffer_test.c. User now reports “all ran green” after the rebuild/CTest commands: 20 framebuffer cases / 48 total across four executables. Raw output was not supplied; recorded as user-reported success. Product comments need small corrections (x/8 rounds down; shift count is x%8; stride is bytes per row; capacity check tests total backing capacity). No assistant product/formatting edits. Next continue the SDL framebuffer adapter with short reading, header first and one method at a time.
3. Add accepted PR/push host automation before the first PR/merge. Existing-method catch-up is complete; CI remains outstanding and does not delay this next local lesson. Target budget gates require a selected board/SDK and measured baseline.

## Environment / unresolved work

| Item | Evidence or next decision |
| --- | --- |
| Zephyr | Inspected checkout: `4.4.99`, commit `b9df9f46ae4618a97c138b2c3cc11685264f967c`; development snapshot, not a selected release baseline |
| SDK | This machine has a `zephyr-sdk-1.0.1` directory; Zephyr `SDK_VERSION` also says `1.0.1`; compiler invocation not reverified |
| Desktop preview | SDL 3.4.14 headers at `/opt/homebrew/opt/sdl3/include/SDL3`; `/usr/bin/clang` and Homebrew present. `pkg-config` was not found on the session PATH; do not prescribe an unchecked pkg-config build command. Real-SDL headless test build/link/run passed; visible preview main remains absent |
| Host test tools | CMake 4.4.3, Apple Clang 21.0.0 (`/usr/bin/cc`), arm64 macOS; Debug C17 with warnings as errors and ASan/UBSan. SDL3_DIR used `/opt/homebrew/opt/sdl3/lib/cmake/SDL3` |
| Other machine | Environment and checkout not inspected; do not copy absolute paths or cached build files |
| STM32 preference | User likely wants an STM32N6 board; no exact board/SKU or SDK confirmed. Resolve before target-specific build guidance, without blocking portable C lessons |
| Sensor feasibility | Zephyr PDM microphone path remains unresolved; preserve known ESP-IDF evidence before choosing a sensor implementation |
| Budget / link feasibility | Obtain firmware baselines for both boards and test the intended phone link against simultaneous audio plus camera traffic before expanding feature integrations |
| Pinning | Record/pin Zephyr, SDK and module revisions for both machines before comparing builds; do not silently update to different `latest` versions |
| UI details | Full OS screen/input model now in scope; display arrangement, pixel bit order, initial languages/fonts and physical optics need explicit contracts |
| Phone / deferred ring | Phone platform and display arrangement asked, unanswered. Ring question deferred after user's correction; IMU/ring follow core applications |
| Product requirements | Streaming direction/duration/quality and target daily runtime are pending user answers; shape, weight, battery volume and heat feasibility run alongside HUD work |

## Moving between computers

| Leaving a computer | Starting on the other computer |
| --- | --- |
| Update this handoff and memory table with actual progress | Preserve/commit local work before integrating incoming changes |
| Commit the intended code/docs in the relevant child repo | Fetch, inspect divergence, and fast-forward when possible; merge deliberately if both sides changed |
| Push and verify the branch update | Read this handoff, inspect source, and continue its next step |
| Note anything left uncommitted | Recreate build output locally with matching tools/configuration |

The parent `glass/` folder, `extra/`, and installed SDK/SDL packages are outside the three repos and do not travel with a hardware push. The other computer must integrate the intended commits and supply its own host dependencies. Keep existing source untouched when publishing a docs-only update.

Session result September 12: user reports all expanded tests pass and the preview opens. Recorded as user-reported execution, not assistant-observed output; no tests/build/window operation repeated. Main and app wiring milestone can advance to framebuffer presentation. Normal close still needs confirmation during ordinary preview use. Docs updated; product code/formatting untouched, local changes remain uncommitted and remote synchronization unchecked.

Latest teaching update: pixel-setter lesson shown only; no source/test edits or executions. This establishes the bit contract before adding the SDL adapter. Main/preview pass evidence remains the user report above.

Command documentation update: the root hardware README now contains configure (including this Mac's SDL fallback), full build/CTest, each of the four suite selections, and standalone preview build/run commands. tests/README links to that quick reference. Commands were checked against current CMake target names; no builds/tests were executed for this docs-only change. Pixel-setter implementation review remains the next coding step.

Reading preference update September 12: user wants relevant material before each method. Added portable rule in AGENTS.md and a short pixel-setter reading list in embedded_references.md. Rechecked source: pixel setter/header declaration still absent; next remains that method, not a new feature. Provide short bitwise/shift reading, explain one coordinate example, then continue the existing header/source lesson. No source changes, builds or tests this turn.

Latest pixel implementation review: header/source are present and were already staged by the user. Preserved all staged work; added tests and updated docs only in the working tree. New pixel tests cover errors, bit order, idempotence, neighbors/padding/guards, metadata, screen corners and maximum width. No configure/build/test execution. Target code/stack measurements remain TBD.

Latest verification update: user reports the full 48-case suite green after pixel-setter tests. No assistant rerun or target measurements. Pixel milestone is complete for its host contract; next is SDL presentation of the same packed bytes, with focused reading and ownership/memory budget before header/source changes.

## September 13 texture ownership — implementation review

User added the texture member and updated shutdown in the intended order. The missing semicolon is now fixed, verified in source. Cleanup logic matches the lesson. Retain zero-initialized descriptors, one SDL owner and main-thread lifecycle. This establishes cleanup before adding allocation in the next init lesson.

Assistant updated positional test initializers, main fake zero-handle checks, and the SDL_DestroyTexture fake. Added one deterministic texture-order/repeat test and one real-SDL test using a tiny 1 × 1 texture. User reports all 50 cases across four executables green. Raw output was not supplied; recorded as user-reported success. Product source and formatting left untouched.

Following lessons: extend preview_init to create one reusable 640 × 350 streaming texture with nearest scaling and failure cleanup, including a reuse guard for texture; then presentation reads MSB-first source bytes into a complete locked RGBA pixel plane respecting returned pitch, unlocks and renders. Avoid a separate full-frame conversion array and per-frame texture creation. Wire one caller-owned framebuffer into host main after these methods. Main's idle wait still needs a deliberate wake-up path when content becomes dynamic. Full texture path is planned, not implemented or measured.

Latest action: checked the corrected header and recorded user-reported 50-case pass. No assistant compiler/test/preview execution. Texture cleanup step is complete for the host contract. Next: preview_init texture creation, with focused reading, header/source one method at a time.

## Active lesson: create the reusable texture

September 13: supplied complete updated preview_init in chat only. Public signature unchanged; header comment should include texture. Reuse guard checks window, renderer and texture. After existing SDL/window creation, create a 640 × 350 SDL_PIXELFORMAT_RGBA32 / SDL_TEXTUREACCESS_STREAMING texture, request SDL_SCALEMODE_NEAREST and SDL_BLENDMODE_NONE. Check each result, log immediately, use preview_shutdown on every new failure. Existing early SDL failures retain cleanup. Success owns all three handles until shutdown; no per-frame creation. Texture content is undefined until the later presentation method writes the whole locked region.

Next review user implementation and update tests before user-run build. Fakes must add texture creation/scale/blend APIs, failure injection and new lifecycle traces, and verify texture-only reuse is rejected. Real tests should check dimensions, format/access, requested scale/blend settings and cleanup/restart. IMPORTANT: existing real-SDL shutdown test manually assigns a new 1 × 1 texture; after init allocates one, remove that replacement and test the init-owned texture so the old one is not leaked. No new production/test edits or test execution in this lesson; last pass is user-reported 50 cases before init change.

## Latest review — initialization implemented

September 13: reviewed all authored C sources/headers in hardware, all four test files, both CMake files, prj.conf, app.overlay and .gitignore. Generated/vendor sources and historical extra/ experiments were not audited in this review. No new functional product-code defect found under the initialized-framebuffer and single-preview/main-thread contracts. Texture init code now exists and matches the lesson; source/config review is not runtime validation.

Updated tests for SDL_CreateTexture, scale/blend setup, all seven populated-handle combinations, new failure cleanup and retry, and real texture properties/modes. Removed the old real-test texture replacement, so it tests the actual init-owned texture. Main fake now represents all three resources. Expected count is 51 cases across four executables; not run. Existing 50-case user-reported pass is historical. User next rebuilds/runs; after green, teach framebuffer presentation.

Minor product text corrections remain with user: preview.c log says "scale model" instead of "scale mode"; blend comment should not imply blend mode controls monochrome hardware color; framebuffer comments should say stride is bytes per row, x/8 rounds down and mask shifts by x%8. No formatting or production edits by assistant. All source and test storage remain within their existing ownership boundaries; complete glasses/target memory remains unmeasured.

Latest execution evidence: user pasted CTest summary showing 100% passed, four executables, 0.92 seconds total. Registered suite contains 51 Unity cases; per-case/ignored output was not included in the excerpt. This confirms the updated texture-init suite at the executable level; no assistant rerun, new target memory measurement or performance claim. Next user-written method: convert the caller-owned one-bit framebuffer into the reusable streaming texture and present it, with short reading, explicit pitch/format/ownership contract and header-first code.

## Active lesson: preview_present_framebuffer

Latest test update: verified all three source corrections (width constant, uint16_t row counter, modulo bit position). Added four deterministic presentation cases plus SDL lock/unlock/render fakes, and one real-SDL full-image readback/rewrite case. Registered total: 56 Unity cases across four executables (20 graphics, 23 preview fake, 6 real SDL, 7 entry). Tests not built or run; source review and diff whitespace checks only. Assistant changed tests/CMake/docs only. User next configures/builds and runs verbose CTest; after green, teach main framebuffer wiring. Preview still calls blank presentation. Minor source comment remains incorrect: RGBA is red/green/blue/alpha, not source/R/G/B.

Readback test rerenders the uploaded texture after the method's Present, then reads before another Present; it checks every pixel across two frames and releases its surface even on assertion failure. Fake coverage includes input validation, all bit positions, rows beyond 255, source preservation, source/destination padding, destination guards, exact source capacity, complete redraw, failure logging, unlock order and retry. No new runtime/performance/target memory evidence. References: https://wiki.libsdl.org/SDL3/SDL_RenderReadPixels and https://wiki.libsdl.org/SDL3/SDL_ReadSurfacePixel.

Display integration documentation update: recorded the portable graphics → hardware driver → display module → optics boundary in codebase_structure.md, with expected reuse, module/PCB selection checks and hardware validation requirements. Added future display resource rows to the memory ledger; controller/transfer costs remain TBD, and SDL remains host-only. No product code, hardware selection, builds or tests changed. Immediate next step remains the three presentation-method corrections below, then presentation tests; display planning does not advance that lesson.

Latest implementation review: user added header declaration/forward declaration and source method. Three functional corrections are required before running: width is compared to PREVIEW_HEIGHT instead of PREVIEW_WIDTH; outer y counter is uint8_t and wraps at 255 before reaching height 350; mask uses x & 8U instead of x % 8U. Four texture bytes are R, G, B, alpha (not on/off plus RGB). Product edits remain user-owned. No build/test execution or new presentation tests in this review; extend SDL fakes and conversion/failure/readback tests after source corrections, before user-run build. Existing executable-level green result predates this method. Main still presents blank.

September 13: supplied header/source in chat only. Add file-scope `struct framebuffer;` forward declaration and `bool preview_present_framebuffer(struct preview *preview, const struct framebuffer *fb);` in preview.h; include framebuffer.h in preview.c. Assistant added the private graphics include directory to the existing glass_preview host target; no product source written or commands run.

Contract: valid init-owned 640 × 350 RGBA32 streaming texture, default window render target and unchanged texture settings; live initialized independently-owned source bytes stable for the whole call; main-thread single owner. Validate handles, source pointer, exact 640 × 350 dimensions, stride at least 80, and full stride × height capacity before SDL access. Lock whole texture; use returned pointer/pitch, and expand row-packed MSB-first bits into four RGBA bytes (RGB 0 or 255, alpha255). Write every logical pixel before unlock, leave pitch padding alone, then opaque-black clear → RenderTexture(full source/destination) → RenderPresent. Every Boolean SDL failure logs and returns false. No unlock on lock failure; successful lock has one unlock before any fallible rendering call. Source never changes; texture may already be updated if rendering fails. No extra CPU conversion buffer or per-frame texture creation.

Next review the user implementation, then update deterministic SDL lock/unlock/render fakes, source/texture guard/pitch/conversion tests and real-SDL pixel readback before user-run build. New link symbols will require those test updates; existing 51-case pass does not cover the new method. After passing tests, one separate main lesson allocates/initializes/clears a host framebuffer, sets a sample pixel and calls presentation so the user sees it. Future dynamic input needs a wake-up policy; current redraws remain event-driven.

## Current next step — host main framebuffer wiring

User reports the presentation tests work after the verbose-count guidance. Recorded as user-reported green; no raw per-case output inspected and no assistant execution. Supplied the next main lesson in chat only: include framebuffer.h, own one static row-packed 28,000-byte array, initialize/clear the descriptor, set (320,175) on, then initialize preview and use preview_present_framebuffer in the existing poll/draw/wait loop. Check/log each graphics error before SDL initialization; preserve existing SDL cleanup behavior. No new public header declaration or graphics method. Setup runs once, redraw reuses storage, future clocks still require timed wake-ups.

User implements main next. Before their next build, review it and update preview_main_test fakes/coverage for the graphics setup failures and framebuffer contents/ownership, plus graphics include/link wiring for glass_preview_entry and glass_preview_app in tests/CMakeLists.txt. That wiring is not added in this lesson. Existing 56-case pass predates main changes; do not claim it tests the new entry point. Next visible milestone is a small white pixel at (320,175) on black, using the actual portable framebuffer.

Latest main review: user added framebuffer.h, static 28,000-byte array, descriptor initialization, clear and center-pixel setup with checked errors before SDL init. One remaining functional correction: the loop still calls preview_present_blank(&preview); replace it with preview_present_framebuffer(&preview, &fb). Source setup/lifetime/error cleanup otherwise matches the lesson. No product edits or execution. Entry tests and graphics include/link wiring remain pending until that correction; do not run the new main against stale test wiring. Next: review corrected call, author entry tests/wiring, then user build/CTest and visual pixel check.

## Latest review — main ready for user verification

Verified main now calls preview_present_framebuffer(&preview, &fb). Setup, capacity, sample coordinates and cleanup match the lesson. Assistant updated host CMake: entry-test target exports the graphics header directory; standalone preview links actual glass_graphics. Entry tests use controlled graphics/preview fakes to check orchestration, while graphics and real-SDL suites retain actual module coverage. Added setup error propagation before SDL startup, exact framebuffer dimensions/capacity and center-pixel fixture checks on each presentation, one setup per event loop, and repeated static-buffer sessions. Existing cleanup/wait/presentation failure tests retained with updated traces.

Expected total is now 60 Unity cases across four executables: graphics 20, preview fake 23, real SDL 6, main 11. Not built or run; diff whitespace checks pass. User next configures, builds, runs verbose CTest, then opens glass_preview_app and checks one white pixel at (320,175) on black and normal close. Earlier reported green is before these main-test changes. No product source edited, no target measurements or remote sync performed.

## Latest user verification — visible framebuffer milestone complete

User confirms “yep, it works!” after instructions to run the 60-case suite, open the preview, verify the white center pixel and close normally. Record as user-reported success of the test/preview step, not assistant-observed output or individually inspected test counts/close behavior. No assistant build/test/UI execution. Host main now owns and presents the actual packed framebuffer; first visible pixel milestone achieved. Target display, whole-glasses memory/power and physical optics remain unvalidated.

Suggested next lesson: a bounded horizontal-line primitive in portable graphics, requirements and focused reading first, header before one method, user-written implementation followed by assistant-authored tests. Confirm its exact API/error/bounds contract from current graphics code before teaching; no new primitive or tests have been added. Keep the existing laptop preview as the visual check for each drawing addition.

## Active lesson — framebuffer_draw_hline (shown only)

Next user-written method: framebuffer_draw_hline(fb, x, y, length, on), header first in existing framebuffer.h then source in framebuffer.c. Contract: live initialized descriptor with stable metadata/storage, no concurrent mutation; draw exactly length pixels starting at (x,y), preserve neighbors and padding. NULL pointers or zero length -> -EINVAL; invalid start or length greater than width-x -> -ERANGE; insufficient stride*height capacity -> -ENOSPC. Validate all before writes, reject rather than clip. Compute row once, iterate bits directly with MSB-first masks, on/off supported. No per-pixel helper calls or allocation. O(length), target code/stack TBD. This is a straightforward baseline, not a measured optimum; byte-span optimization awaits workload evidence.

Lesson reading is the existing framebuffer_set_pixel mask/set/clear block. User adds the method only; leave main unchanged for now. Next review source, add boundary/error/no-partial-write/padding/on-off tests, user runs them, then separately change preview sample to show a line. No source/test/build changes or executions for this lesson; latest green remains user-reported 60-case/visible pixel step.

Text-rendering explanation: described glyph bitmaps/metrics composed into our existing framebuffer and compared inspected Brilliant Labs Frame lua_display_text/draw_sprite. Reference note saved in embedded_references.md. Illustrative row-packed 8×12 font: 12 bytes/glyph, 95 glyphs = 1,140 bitmap bytes excluding metrics/code; not a selected production font or measured build. Text rendering remains future work; current active implementation lesson is horizontal line. No product code/tests/builds changed.

## Latest hline review and scope update

Reviewed current framebuffer source/header, preview source/header/main and firmware CMake/config. hline matches the taught initialized-descriptor contract: complete validation before writes, safe span check, MSB-first masks, no allocation. No functional correction identified in this scope; historical/vendor code not re-audited. Main still displays the center pixel. Added four hline cases covering invalid inputs/no mutation, every valid small span with draw/erase/repeat and padding/guards/metadata, bottom screen row, maximum width and last padding bit. Expected 64 cases across four executables (24 graphics,23 preview,6 SDL,11 main). Not built or run; user next builds and runs tests.

User permits small groups of similar methods; updated AGENTS.md and development_plan.md to supersede the strict one-method pacing. Next batch after hline tests: vertical line plus rectangle outline, followed by group tests/preview. No new product methods supplied or implemented this turn. Translation initially displays translated output only, using English alphabet plus agreed digits/punctuation; no required original-text display. Broader characters/transliteration policy remain future decisions.

## Active batch — vertical line and rectangle outline

User reports green after 64-case hline test instructions; no raw output or assistant rerun. Next batch supplied in chat: framebuffer_draw_vline and framebuffer_draw_rect, declarations first. Both borrow a live initialized framebuffer, reject zero extent (-EINVAL), invalid start/extent (-ERANGE), or short full storage (-ENOSPC) before writing. vline keeps one bit mask and advances by stride. Rectangle draws top/bottom horizontal edges and interior vertical edges, avoiding duplicate corners and handling width/height one or two. Helper returns propagate; validated stable metadata and serialized access are preconditions. No heap/static storage; stack/code TBD. No source/test edits or builds for this lesson. User implements both, then assistant reviews/adds tests before user execution. Main still displays one pixel; visual rectangle wiring follows tested primitives.

## Latest vertical-line / rectangle review

Reviewed both source implementations and declarations: no functional defect found under the initialized, stable-descriptor contract. Bounds and capacity checked before drawing; vline uses constant bit mask and row stride; rectangle avoids duplicate corners and supports width/height one or two. Minor user-owned comment corrections: rectangle corners belong to horizontal edges, vline fits remaining column/height, and rect is an outline (not a fill).

Added seven cases to existing framebuffer_test.c, no CMake/layout changes: invalid calls preserve storage, exhaustive small vertical spans and rectangle shapes in both modes/repeated calls with independent geometric oracle and full storage/metadata comparison, max height, max width, and full-screen border draw/erase. Expected 71 Unity cases across four executables: graphics31, preview23, realSDL6, entry11. Not built or run. User next builds and runs verbose CTest; after green, visual rectangle sample is the next change. Assistant changed tests/docs only, no product edits or runtime/target claims.

## Next visual check — centered rectangle

User reports green after the 71-case batch; no raw per-case output inspected or assistant execution. Next chat-only main edit replaces the center-pixel setup/error block with framebuffer_draw_rect(&fb, 240U, 135U, 160U, 80U, true) and a rectangle-specific error log. Expected visual: white 160×80 outline, black interior, approximately centered in 640×350. No additional framebuffer/heap allocation; same 28,000-byte source and texture reused. User implements then sends check before building; assistant must update entry-test fake from pixel setup to rectangle setup and expected fixture/error log before next user test run. Existing tests currently expect a center pixel and will need that update. After tests pass, user opens preview and checks outline/normal close. No production code or test wiring changed in this lesson.

## Latest rectangle sample review

Verified main calls framebuffer_draw_rect(&fb,240,135,160,80,true) after clear with checked error, before preview init. Presentation loop remains correct. Updated entry fake to rectangle signature, exact geometry, fixture bytes and rectangle error log; removed old pixel fake. All 11 entry cases now exercise rectangle setup, including failure before SDL and reset/reuse; actual rectangle drawing is tested separately in graphics. Expected total remains 71 across four executables. No builds/tests run; product untouched. User next rebuilds, runs verbose CTest, then opens preview for white centered 160×80 outline with black interior and normal close. No memory allocation change from previous sample.

## Active lesson — filled rectangle

User reports rectangle test/preview step done; recorded as user-reported success, not raw test inspection. Supplied framebuffer_fill_rect(fb,x,y,width,height,on) in chat only, declaration first. Same initialized/stable descriptor contract and validation order as outline: null/zero extent -> -EINVAL; start/extent outside -> -ERANGE; full storage short -> -ENOSPC. Validate before any writes, then call hline for each row and propagate error. Draw/erase all interior pixels, preserve outside bits and padding; synchronous borrow, no allocation. Current baseline O(width×height), not byte-optimized or benchmarked. User adds method/declaration, then assistant reviews/adds fill tests; main stays outline until later visual wiring. No production/test edits or execution this lesson.

## Latest fill review — ready for user test run

Verified framebuffer_fill_rect declaration and implementation match the taught contract; no functional issue found under stable initialized descriptor assumptions. All validation before writes, bounded size_t row iteration, hline error propagation. Added four fill cases to existing graphics suite: invalid geometry/pointers/storage with no mutation; exhaustive small fills in both modes/repeat preserving outside bits, row padding, guards and metadata; max width/height; full-screen draw/erase. Shared geometric test oracle now has explicit vertical/outline/fill selectors. Expected 75 cases across four executables (35 graphics,23 preview,6 SDL,11 entry). No build/test execution; user runs build and verbose CTest. Product untouched; main still outline. After green, demonstrate fill visually before bitmap work.

## Fill preview build wiring correction

User switched main to fill and reported CMake/build failure before the entry fake update. Source inspection found a definite missing test symbol: main references framebuffer_fill_rect while entry test still defined framebuffer_draw_rect. Updated fake to fill, full solid expected bytes, and current user log text (Setting framebuffer result failed). No raw error supplied; do not claim this explains a configure failure or that rebuild passed. User next rebuilds/runs 75 cases, then opens preview for centered solid white rectangle. No product edits or build/test execution; no new storage allocation. Prior fill suite green was user-reported before main changed.

## Active lesson — opaque monochrome bitmap

User reports filled preview works after entry-fake update; user-reported success only. Next supplied header/source in chat: framebuffer_draw_bitmap(fb,x,y,bitmap,bitmap_size,width,height). Source const bytes, tightly row-packed ceil(width/8) stride, MSB first, per-row padding ignored. Opaque copy: source 1 sets and 0 clears; destination outside rectangle untouched. NULL/zero dimensions -> -EINVAL; destination geometry -> -ERANGE; insufficient source or full destination capacity -> -ENOSPC, all before writes. Destination initialized/live/stable; source readable and must not overlap destination storage, both stable except this call's destination writes. No allocation, no clipping, no transparency parameter in first contract. Existing graphics header already provides required types. User implements then assistant reviews/adds tests; leave main as filled rectangle until tested bitmap visual sample. No product/test edits or execution in this lesson.

## Latest bitmap review — corrections needed

User implementation/header present. Found three functional typos: x >- fb->width must be x >= fb->width (current tokenization is greater-than negative width); source mask uses column & 8U rather than column % 8U; on branch ORs destination_index rather than destination_mask. Explained source byte/bit versus destination byte/bit with x=3, column=6: source mask0x02, destination_x9 and mask0x40. Header and remaining structure match contract; no product edits or executions. User corrects these then assistant reviews/adds bitmap tests before next build. Current bitmap not verified; previous75-case green predates it.

## Latest bitmap test preparation — source still needs correction

Rechecked saved source: all three previously reported typos remain (>-, column & 8U, OR destination_index). User explicitly requested tests after review, so added four bitmap cases even though current code is expected to fail. Coverage: invalid inputs/capacities with preservation; known x=3 unaligned copy with literal expected bytes F6 5F; source widths1–17 at all8 destination bit alignments over3rows, opaque copy/repeat/source preservation and destination metadata/padding/guards; maximum width/height and clearing old pixels. Total79 cases in4 executables (39graphics,23preview,6SDL,11entry). No build/test execution. Product untouched. User must save the three fixes, then build/run; bitmap is not green. Explanation reinforced: small bitmap is source image, framebuffer is complete screen; index chooses byte and mask chooses pixel bit. Main remains filled rectangle.

## Bitmap corrections applied with explicit authorization

User requested “fix it urself pls.” Assistant changed only the three reported bitmap expressions in product source: x >= fb->width, column % 8U, and OR destination_mask. This scoped fix does not change general user-written product ownership or user-run build policy. Source fixes applied; 79-case suite still awaits user execution. No builds/tests run or new allocations. Next user rebuilds and runs verbose CTest, then bitmap visual sample after green.

## Bitmap visual lesson — sample A

User reports bitmap testing done after three fixes; no raw results or assistant execution. Supplied chat-only main change: static const8-byte bitmap {18,24,42,7E,42,42,42,00} hex, draw opaque8×8 at(316,171) instead of filled rectangle, bitmap-specific error log. This is a handmade image shaped like A, not a font renderer. User may build only glass_preview_app and open it for visual verification; that target links actual graphics and does not build outdated entry fakes. Full suite must wait for entry-test update to bitmap signature/asset/fixture/error log after source review. No product edits, tests or commands executed this lesson. Existing main source still fill at review. Asset adds8 host constant bytes, no heap/framebuffer expansion or glasses code change.

## Bitmap visual milestone complete — text is next

User reports visible A works. Reviewed main's8-byte asset and bitmap call; updated entry fake for source bytes/capacity/8×8 dimensions/(316,171), split-byte fixture and bitmap error case. Suite remains79 cases, updated entry tests not run. User next rebuilds/runs full CTest. Product untouched. Next phase is small-font data/lookup, glyph drawing through bitmap, bounded text measurement/drawing, then layout. Select font size/coverage/license and calculate asset/metadata bytes before importing assets; handmade A is not a font renderer. Initial English alphabet scope unchanged. No new font API or product implementation supplied this turn.

## Latest verification — bitmap suite green

User reports “pass all” after the full79-case suite instructions following bitmap main-fake update. Recorded as user-reported pass, no raw per-case output or assistant rerun. Visible bitmap A and entry-test update are complete for host progression. Next choose first font dimensions/coverage/licensed asset and calculate bitmap/metadata cost before implementing lookup/glyph/text batches. No font has been selected or added; no product/test code or execution this turn.

## Active font lesson — descriptor and lookup

Supplied new src/graphics/font.h and font.c content in chat only, no files created. Fixed-size row-packed MSB-first glyphs stored consecutively for an inclusive uint8_t character range. struct bitmap_font: const uint8_t *pixels, size_t buffer_size, uint8_t width/height/first_char/last_char. font_get_glyph(font,character,const uint8_t **glyph) clears writable output to NULL first; null/bad dimensions/reversed range -> -EINVAL; insufficient whole-font storage -> -ENOSPC; unsupported character -> -ENOENT; success borrows glyph pointer without copying/allocation. Output pointer storage must be independent of font descriptor/data. Bitmap storage remains live during glyph use. Width/height uint8_t supports1..255; direct lookup O(1). User implements then assistant adds font tests and host wiring before building.

First development font proposed:8×8, printable ASCII32..126 (95glyphs,760 bitmap bytes). Reference dhepper/font8x8 README/basic table, public-domain stated upstream; source uses LSB-first and must be converted once offline to our MSB-first, retaining provenance. No asset imported/pinned/selected as final HUD typography. Readability on optics unverified; no font rendering/asset yet. Next after lookup tests: asset integration plus character drawing, then bounded text measure/draw.

## Latest font lookup review — ready for user build/test

User-created font.h/font.c match the lesson; no functional defect found within the independent-output/lifetime contract. Added tests/font_test.c (seven cases) and glass_font host library/font_test registration in the single tests/CMakeLists.txt. Tests cover nulls, invalid metadata, whole-font short capacity, row padding/exact and extra capacity, borrowed pointer/data+metadata preservation, output reset on unsupported character, all256 codes, maximum glyph dimensions and single-character range. 86 registered cases across five executables (39graphics,7font,23preview,6SDL,11entry). No build/test execution. User next configures/builds/runs verbose CTest; no firmware CMake change. Font asset and drawing remain pending. Minor header comment still describes framebuffer; user may correct description only. Product source untouched.

## Latest verification — font lookup green

User reports all tests passed after86-case/five-executable instructions. User-reported result only, no raw output or assistant rerun. Font lookup milestone ready to advance. Next: character drawing that composes font_get_glyph with framebuffer_draw_bitmap, plus a small bounded font asset before HELLO/string rendering. No font asset imported or character API implemented yet. Existing framebuffer remains28,000 bytes; keep asset budget/provenance and output-character policy explicit. No product/test edits or commands executed this turn.

## Active text lesson — draw one character

Supplied text.h/text.c in chat only. text_draw_char(fb,x,y,font,character): validate destination pointer/pixels, call font_get_glyph, propagate font errors, compute row-packed glyph byte count, return framebuffer_draw_bitmap result. Forward declarations in text.h, full headers in text.c; no SDL/board dependency. O(glyph area), borrowed immutable font bytes, no new buffer/heap. Destination initialized/stable, source font pixels must not overlap destination and both outlive synchronous drawing; opaque glyph copy including zero pixels. Unsupported character returns -ENOENT; no implicit fallback, newline, wrapping or spacing. User creates files then assistant reviews/adds actual-module integration tests and host-only wiring before user build. No product files created this turn; font asset and string rendering follow separately. Prior font suite user-reported86 green.

## Latest character drawing review — ready for user tests

Reviewed text.h/text.c; matches intended borrowed, opaque character drawing contract. No functional defect found. Added tests/text_test.c and glass_text host target linked to actual graphics/font, no fakes. Five tests cover null destination, font error propagation/no writes, destination bounds/capacity errors/no writes, second-glyph selection with unaligned opaque pixels/repeat/source+metadata/padding preservation, and odd-width blank glyph at bottom-right with source padding ignored. Total91 cases across6 executables:39graphics,7font,5text,23preview,6SDL,11entry. No builds/tests run; user next configures/builds/runs verbose CTest. No firmware/main/asset changes. Font data and visible character lookup follow after green.

## Latest verification — character drawing green

User reports green after91-case/six-executable instructions; no raw test output inspected or assistant execution. text_draw_char host integration milestone complete for progression. Next font_8x8 asset definition/declaration with provenance and MSB-first data, then main visual sample through text_draw_char and matching entry-test update. Printable ASCII development budget remains760 bitmap bytes plus descriptor; actual asset not imported yet. No production or test edits this turn.

## Active asset lesson — printable ASCII font8x8

Supplied full font_8x8.c in chat only: flat static const pixels array,95 glyphs x8 bytes, MSB-first conversion from public-domain dhepper/font8x8 basic table (master raw retrieved this turn; no commit pinned). Verified conversion count760 bytes with orchestration script, no project build/tests. Converted byte SHA256: f5ed4e3cc75031fe0feefca2efbe7b11ddac82d89edb52ff3b1f79ba66194bb5. Public-domain author/origin credit included. Array unsized with _Static_assert(sizeof==95*8), public const descriptor8x8 codes32..126. User creates source then assistant reviews against checksum and adds asset tests/build wiring. No product source file created; fonts remain development typography, no optical readability claim.

## Latest font asset review — copied bytes verified

User created font_8x8.h/c. Parsed only pixels initializer, verified760 bytes and SHA256 f5ed4e3cc75031fe0feefca2efbe7b11ddac82d89edb52ff3b1f79ba66194bb5 matches converted reference exactly. Header, descriptor and compile-time count check correct. This is source-data verification, not a compile/runtime run. Added asset to host glass_font library, three asset cases in font_test and one real-asset character drawing/space-erase case in text_test. Total95 cases across6 executables:39graphics,10font,6text,23preview,6SDL,11entry. User reports green September 13; no raw output inspected or assistant execution.

## Active visual lesson — real font character

Current saved main still draws handmade bitmap A. Supplied chat-only change: include text.h/font_8x8.h, remove handmade bitmap and replace its draw/error block with text_draw_char(&fb,316U,171U,&font_8x8,'F'), log Character drawing failed on error. No new public declaration needed. User edits then requests review; assistant next updates entry fake/fixture/error assertions and host preview linkage to glass_text before the user builds/runs full tests and preview. No product/test changes or execution this lesson. Existing framebuffer reused, no new allocation; font asset already budgeted, removed sample saves8 logical host constant bytes. Target code/stack still unmeasured.

## Font preview entry review

Saved main now correctly draws F using text_draw_char and font_8x8 at (316,171), retaining its existing checked error log. Old static bitmap_a array remains unused: user must delete that array before building with warnings-as-errors. Assistant updated entry fake to assert actual font pointer/character, F fixture and character-error case; linked entry test to glass_font and real preview app to glass_text. 95 cases across6 executables remain expected, updated suite unrun. User deletes unused array, configures/builds/tests, then opens build/host-tests/glass_preview_app for small white F near center. No product edits or build/runtime execution. String APIs only proposed, not implemented.

## Active string measurement lesson

User reports previous preview/test step done; no raw output or assistant runtime verification. Next chat-only text_measure_string declaration/implementation uses struct text_metrics (uint16_t width,height), explicit size_t length, printable ASCII only, fixed font cells, no newline/spacing/wrapping. Requires valid font even for empty input; text NULL allowed only when length0. Writable metrics independent of font/text; zeroed on failure, empty succeeds0x0. Validate font via font_get_glyph(first_char), reject pixel widths beyond UINT16_MAX with -ERANGE before multiplication, validate each byte32..126 and font coverage, then assign dimensions. No allocation, O(length); caller storage4 bytes; code/stack unmeasured. User implements then assistant reviews/adds tests before drawing-string method. Product/tests untouched.

## String measurement reviewed — tests ready

Saved text_measure_string and text_metrics match the lesson; no functional issue found within valid lifetime/nonoverlapping output contract. Added5 cases to existing text_test: invalid pointers/font metadata/capacity with zero outputs; empty semantics; exact nonterminated input/prefix bounds/space/custom height; all256 byte codes and narrower font coverage; width65528/65535 successes and next-width/SIZE_MAX rejection before reads. Total100 cases across6 executables (39graphics,10font,11text,23preview,6SDL,11entry). No CMake changes, product edits or test execution. User builds/runs verbose CTest next; after green, teach text_draw_string using preflight measurement and destination validation before any writes.

## Measurement green — string drawing lesson

User reports green for100 cases, no raw output inspected or assistant execution. Supplied text_draw_string header/source in chat only: validate destination pointer, measure/validate entire text, empty success without coordinate/capacity checks, validate whole rectangle and full framebuffer capacity, then text_draw_char per fixed-width cell. Initialized stable framebuffer and immutable font/text required throughout, serialized writes; text/font storage must not overlap destination. All ordinary validation failures occur before writes under those preconditions. No wrapping/spacing/clipping/newline; opaque cells. User implements then assistant reviews/adds tests before preview changes. No product or test edits this turn.

## String drawing reviewed — user test run next

Saved header/source match the lesson; no functional issue found under initialized/stable descriptor, stable nonoverlapping input and serialized drawing preconditions. Added5 text tests: invalid pointers/font/characters/geometry/capacity with no partial writes; empty semantics; odd3x2 glyph cells at all8 bit alignments with independent pixel oracle, padding/guards/source/metadata preservation and repeat; real-font F-space-F exact fit and erase with bounded prefix; maximum65535-pixel line and final padding preservation. Expected105 cases across6 executables (39graphics,10font,16text,23preview,6SDL,11entry). No product edits, CMake changes or test execution. User builds/runs verbose CTest; after green, show HELLO preview edit and update entry fake before full build.

## String suite green — HELLO preview lesson

User reports105-case suite green; no raw output inspected or assistant execution. Chat-only main change replaces F draw call with text_draw_string(&fb,300U,171U,&font_8x8,"HELLO",5U), keeping existing checked error block. Word occupies40x8 centered in640x350. User saves then assistant reviews/updates entry fake and fixture before full test build. Current saved main/entry fake remain F until user edit. Existing real preview app already links glass_text; user may build only glass_preview_app and run it for visual check immediately after edit. HELLO literal6 bytes including terminator, host-only sample, no additional framebuffer/heap; no product/test edits this turn.

## HELLO visible — entry tests updated

User reports HELLO preview works. Verified saved main draws text_draw_string at(300,171), font_8x8, HELLO length5 with checked existing log. Updated entry fake to assert full call, fixed8x6 packed screen fixture and string-error case.105 cases remain across6 executables; latest entry changes unrun. User next rebuilds full suite/runs verbose CTest. No product changes or runtime execution. Next after green: bounded text layout (wrapping/alignment/overflow contract before implementation).

## Full roadmap refreshed

User reports latest105-case suite green after HELLO entry update. Expanded development_plan.md with detailed text_next_line -> wrapped measure -> preflight wrapped draw -> alignment -> paging sequence, then input/time/shared UI/original HUD. Proposed APIs/policies, not implemented. Explicit whitespace/newline semantics must be settled before next source lesson; first wrapped-draw overflow policy proposed as reject before writes. Preserved mic/camera/BLE/app/IMU/ring order and concurrent target/optics/power/resource work. Corrected stale top/final roadmap status; historical counts remain labeled. Next lesson: text_layout.h contract/types and text_next_line, source in chat, tests assistant-owned, execution user-owned.

## text_next_line source lesson

Verified user header matches proposed text_line offset/length/consumed. Supplied source in chat only. Valid font required; NULL text allowed only length0; empty returns zeros before width check. Nonempty max_width below font width -> -ERANGE. Skip leading spaces (validate space glyph); trim trailing spaces; LF consumes explicit break including blank line; CR/other controls rejected. Scan at most cell capacity plus one lookahead after leading spaces. Validate each examined printable glyph; track last space and visible length before it, prefer word break, split long word. Space/LF immediately after full line is consumed; earlier wrap leaves remainder for next call. Output independent of input/font, zero on error. Whitespace-only input consumed as one empty span; trailing LF does not synthesize another call/line once remaining length0. Font/text stable borrowed storage, no overlap with result. No source/test edits or execution; next user implements then review and dedicated flat layout tests/CMake wiring.

## text_next_line reviewed — host tests ready

Saved text_layout.h/.c match taught contract; no functional defect found under stable borrowed input/font and independent output preconditions. Added flat tests/text_layout_test.c with8 cases and glass_text_layout library/one test registration in existing tests/CMakeLists.txt. Coverage: null/invalid fonts and cleared errors, empty/minimum width, word breaks/long words/exact fit, spaces/LF, exact nonterminated input and lookahead bounds, all256 bytes/narrow font coverage, multi-call progress, maximum width/long leading spaces. Expected113 cases across7 executables (39graphics,10font,16text,8layout,23preview,6SDL,11entry). Source review and diff whitespace check only; no build/test execution or product edits. User configures/builds/runs verbose CTest next; after green, wrapped measurement contract/source. Current visible preview remains HELLO.

## Layout tests green — wrapped measurement lesson

User reports113 cases green; no raw results or assistant execution. Chat-only proposed text_wrapped_metrics with uint16_t width,height,line_count and text_measure_wrapped(font,text,length,max_width,line_gap,metrics). Reuse text_next_line repeatedly; width is widest visible line, height=N*font_height+(N-1)*line_gap; checked incremental height maxUINT16_MAX, no final gap. Empty validates font through next_line and returns zeros, allowingNULL text and width0. Nonempty whitespace/newline semantics inherited exactly (whitespace-only counts one empty line, trailingLF no synthetic extra line). Error zero output, stop at first error; success validates complete input. Stable borrowed inputs and independent writable output required, no copying/allocation. User implements header then source, assistant reviews/adds tests before user execution. No production/test edits; next after green wrapped draw contract.

## Wrapped measurement review — tests ready

Saved declaration/struct/source match contract; no functional defect found. result !=0U and line_count +=1 are functionally equivalent here; no product/style edits. Added5 cases to existing layout test: errors reset all fields including late-line failures, empty/space/LF semantics, literal word dimensions/gaps/nonterminated input/custom font, height65535 versus overflow, line count65535 versus overflow and width65535. Expected118 cases across7 executables (layout13). Tests unrun; source/diff checks only. User builds/runs verbose CTest next. After green: bounded wrapped drawing with preflight then render.

## Wrapped measurement green — bounded drawing lesson

User reports118 cases green, no raw output or assistant execution. Proposed chat-only text_box (uint16_t x,y,width,height) and text_draw_wrapped(fb,box,font,text,length,line_gap). Require nonzero box wholly inside initialized framebuffer even for empty text. Validate pointers/dimensions, box bounds, whole wrapped measurement/height, full destination storage before writes. Empty text no-op after validation. Left aligned; opaque glyph cells only, line gaps/blank lines/unused box pixels unchanged; caller explicitly clears region when replacing content. Reuse next_line and draw_string; no stored line array/copies. Stable font/text/box/fb metadata, sources/box/metadata outside destination pixels, serialized writes required for preflight guarantee. User implements; assistant next reviews/tests and links glass_text_layout to glass_text for draw dependency. No product/test edits or execution this lesson.

## Wrapped drawing reviewed — tests ready

Saved declaration/box/source/includes match contract; no functional defect found under initialized framebuffer/stable nonoverlapping sources/serialized writes. Added5 cases to existing text_layout_test: invalid inputs/full box/font/late content/height/storage without writes; empty/blank semantics; odd glyphs all8 alignments and repeat with independent pixels/source/metadata/gaps/padding/guards; real font word wrap versus internal space erase; maximumy exact fit with no final gap. Linked host glass_text_layout PUBLIC glass_text (transitive graphics/font). Expected123 cases across7 executables (layout18). No product edits/build/test execution. User configures/builds/runs verbose CTest next; after green show multiline preview source change, update entry fake/link before full build.

## Wrapped tests green — multiline preview lesson

User reports123 cases green, no raw output or assistant execution. Chat-only main edit: include text_layout.h; replace HELLO single-line call with const text_box{272,159,96,32}, static const message[]=HELLO WORLD THIS IS GLASS, text_draw_wrapped(...sizeof(message)-1U,4U); retain error block. Expected lines HELLO WORLD / THIS IS / GLASS, 12cell box,32pixel height. Assistant updated only real preview host link to glass_text_layout. User may build only glass_preview_app and open after edit; entry fake still expects HELLO and must be updated after review before full suite. Product source untouched. Sample26 constant bytes, box8 logical automatic bytes, existing framebuffer/font reused; no runtime tests.

## Multiline preview visually confirmed — entry tests updated

User screenshot shows expected HELLO WORLD / THIS IS / GLASS, left aligned and evenly spaced. Saved main matches proposed box/message/gap. Updated entry fake to text_draw_wrapped, assert box272/159/96/32, gap4, font and25byte message; fixed32x12 screen fixture includes gap/unused zeros and full framebuffer comparison. Wrapped-render implementation tested separately in layout suite.123 cases remain across7 executables; latest entry edits unrun, user next full build/verbose CTest. Product untouched, no runtime execution. After green: horizontal alignment contract/header/source, then paging.

## Multiline suite green — alignment lesson

User reports123-case suite green after multiline entry update. Chat-only proposed enum text_alignment LEFT/CENTER/RIGHT and seventh text_draw_wrapped argument after line_gap. Reject invalid alignment -EINVAL before any draw, including empty text. Per visible line spare=box.width-line.length*font.width; x=box.x plus0/spare/2/spare. Center floors odd spare pixels, extra pixel on right. Wrap/height/opaque-cell semantics unchanged. User updates header, whole method, preview call to CENTER. Assistant next reviews then updates all layout-test calls, entry fake/fixture and adds alignment coverage before user full build. No product/test edits or execution. Preview source currently still old six-argument signature until user saves.

## Alignment source reviewed — tests ready

Saved enum/signature, drawing method and CENTER preview call match lesson; no functional defect found under existing stable descriptor/input contract. Updated existing wrapped test calls to LEFT, entry fake to seventh arg/CENTER, and fixed paragraph fixture offsets4/20/28. Added3 alignment cases: invalid modes preserve pixels including empty input; all modes across4 box widths/all8 bit starts with mixed line lengths, independent offset/pixel expectations, repeat/gaps/padding/guards; exact fit at maximumx. Expected126 cases across7 executables (layout21). Tests unrun; no product edits or execution. User builds/full verbose CTest then opens preview to confirm each line centered. After green/visual confirmation, paging contract next.

## Alignment test report — visual discrepancy pending

User reports green for126-case instructions, but attached screenshot still shows common left edges for all3 lines. Rechecked saved main selects CENTER, method calculates proper offsets and host app links glass_text_layout. Source looks correct; screenshot does not confirm centering. Possible older running preview/binary, not established. Next user closes existing preview, explicitly builds glass_preview_app then launches ./build/host-tests/glass_preview_app. Expected line starts logicalx276/292/300 with common center. If still left aligned, inspect exact build output/path before paging. No product changes or execution.

## Alignment visual check complete

User rebuilt/reopened preview and supplied screenshot showing all3 lines centered correctly. Earlier visual discrepancy resolved; no product fix required and exact cause not independently established. Latest suite126 cases across7 executables user-reported green; centered preview now visually confirmed. No assistant build/test execution. Next: paging contract/header, bounded page selection using existing line breaker, then page rendering and later input navigation. No paging API/source supplied yet.

## Paging header lesson

Supplied header-only text_page {size_t consumed; struct text_wrapped_metrics metrics;} and text_measure_page(font,text,length,max_width,max_height,line_gap,page). No source or header edited by assistant. Select complete lines that fit; stop successfully before next line when vertical space exhausted; reuse line-break rules. Empty validates font then zeros (dimensions may0); nonempty needs at least one cell/line else-ERANGE. Errors clear result; output independent of borrowed stable input/font. Success consumes>0 for nonempty; consumed includes separators; has-more derived consumed<length. Only examined bytes validated, including next_line lookahead, future pages not fully validated. No scan of next line once height cannot fit it. User adds declaration/types; next source lesson after header check.126-case baseline unchanged; no tests/execution.

## Paging header review — declaration order fix needed

User requested header check, C not implemented yet. Header places text_page before full text_wrapped_metrics definition, so by-value metrics field has incomplete type: user must move entire text_page block below text_wrapped_metrics. Function declaration correct. C signature stub exists; implementation pending, not counted complete. No product edits/build/tests. Next user moves block then source lesson for text_measure_page.

## Paging header order corrected

Verified text_wrapped_metrics now precedes text_page; by-value member is valid and declaration matches planned API. C remains a return0 placeholder, not implemented/tested. No product edits or execution. Next: supply full text_measure_page source lesson, then review/add tests before user build.

## text_measure_page source supplied

Chat-only full source supplied to replace placeholder. Validate output/pointers and font through font_get_glyph; empty succeeds zero regardless dimensions; nonempty requires width>=fontwidth,height>=fontheight. Before each next_line call check fontheight plus interline gap against remaining page height, stop successfully if no room. Accumulate consumed/width/height/count locally then publish; zero result on examined input errors. Reuse bounded next_line including lookahead; later pages not completely validated. User implements then assistant reviews/adds page tests. No production/test edits or execution.

## Page measurement reviewed — tests ready, duplicate return cleanup

Saved text_measure_page matches contract functionally. Duplicate unreachable return0 at line308 should be removed by user; first return at306 retained. No product edits. Added5 tests to existing layout suite: arguments/empty/font errors; exact page/gap boundaries and continuation; spaces/blank lines/long-word progress; future-page validation versus lookahead/late errors; maximum height/width/count. Expected131 cases across7 executables (layout26). No CMake change or test execution. User removes duplicate then builds/runs verbose CTest. After green page rendering contract/source next.

## Page measurement green — page drawing lesson

User reports131 cases green; verified duplicate return removed. Supplied chat-only text_draw_page(fb,box,font,text,length,line_gap,alignment,page) declaration/source (8args split2lines). Validate/zero independent output, check fb/pixels/box, measure page into local result then text_draw_wrapped over exactly measured.consumed prefix, publish result only on success. No independent rendering loop; inherited box/alignment/full-storage validation and opaque cells, no implicit clearing. Empty delegated to valid-box wrapped no-op. Stable input/font/box/fb metadata, serialized writes and output disjoint from all input/destination required. Later input not fully validated, line-break lookahead retained. Extra bounded scans accepted baseline; no allocations. User implements then assistant reviews/adds tests before user build. No product/test edits or execution.

## Tentative UI and hardware references reviewed — September14

User supplied Downloads/AR Bluetooth Indicator.dc.html and ar_glasses_hardware_summary.pdf for review only, explicitly no commitment. Read all6 PDF pages/text and rendered page overview; HTML source/design notes/component catalogue reviewed. HTML standalone rendering attempt failed due Chromium sandbox launch, so no interactive/layout-render verification. HTML depends on relative support.js/custom DC components and Google font; document also contains extra closing div around home content, not investigated as repair task. No product/source/test changes, purchases or architecture adoption.

Potential UI direction: sparse monochrome shell, fixed assistant/home locations, bounded favorites dock, notification list and focused app views. Open questions: true1bit typography/icons vs CSS gray/opacity/fractional strokes; black is not guaranteed real-world occlusion;9–12px readability on optics; directional focus/input before ring; distinct connection states vs coarse strength dots; notifications must not obscure active task; contradictory dock-always-on versus clears-in-app behavior. Live object reticle/gesture recognition and service/tank facts are added capabilities or external data integrations, not automatic consequences of camera/assistant.

Hardware PDF is reference, not approved BOM. Historical review used the old2,000,000-byte RAM cap; user superseded it in the subsequent September14 update below. This is no longer an active RAM ceiling.640x4001bit=32,000 bytes,RGB888=768,000,dualRGB=1,536,000 (464,000 remaining before all other RAM); display scanout conversion and timing must be independently budgeted. Vendor page corroborates DMGTX0023WGNA640x400/60Hz,26deg,~12g,parallel24RGB/24or16YCbCr, and incomplete public evaluation-board docs. ST confirms N657 hardware features, not battery superiority. Google Glass donor route is optional Android/USB integration work and cannot validate custom board/power/budget; exact eBay/Ali listings/prices not verified from PDF. Keep phone offload as product path. Next coding remains text_draw_page user implementation/review/tests, not UI overhaul.

## September14 correction — memory and ideas remain provisional

User clarified RAM will increase, possibly two roughly4 MB chips, and asked to record ideas without dwelling on hardware. Superseded old2 MB RAM ceiling in working rules and active docs; no exact parts, pooled8 MB budget or new flash capacity assumed. Added exploratory_ui_hardware.md with portable summary of tentative UI/hardware reference files. This supersedes historical RAM-cap statements above. Current checkout still lacks text_draw_page implementation; next user adds previously supplied header/source, then assistant reviews/adds tests. Latest reported suite131 cases green. No product source/test edits or execution.

## text_draw_page reviewed — tests ready September14

User saved declaration/source; wrapper correctly passes measured.consumed and publishes page only after successful draw. No functional defect found under independent output/stable input/framebuffer contract. Added5 tests to existing layout suite: errors preserve pixels/reset result, actual font continuation and replacement, all alignments and cross-byte boundary, empty/future-page invalid bytes, multiline prefix with gap/unused area preservation. Expected136 cases across7 executables (layout31). No product edits/CMake changes or execution. User builds/runs verbose CTest next; after green, page preview sample. Eight-argument signature is one line in user source; not autoformatted. RAM cap remains superseded/tentative hardware per latest docs.

## Page rendering green — first page visual lesson

User reports136 cases green, no raw output or assistant execution. Chat-only preview replacement: box{272,165,96,20}, same26-byte message, local text_page{0}, call text_draw_page(...gap4,CENTER,&page), retain current error handling. Expected centered HELLO WORLD / THIS IS only, consumed20, metrics88x20/two lines; GLASS remains next page. User may build only glass_preview_app and run after edit; entry fake still wrapped3line and must be updated after source review before full build. No product/test/CMake changes or execution. Next after review/tests/visual: page navigation alongside input actions.

## First-page preview confirmed — entry tests updated

User screenshot shows only centered HELLO WORLD / THIS IS. Saved main calls text_draw_page with box272/165/96/20,25byte input,gap4,CENTER and initialized output. Updated entry fake/signature/error case and20x12 two-line fixture at y165; checks output pointer/initial zeros and supplies consumed20,metrics88x20/2.136 total cases unchanged across7 executables; latest entry changes unrun. User full build/CTest next. Product untouched, no runtime execution. After green: input actions and keyboard adapter for paging/navigation; choose bounded page state/previous-page policy as part of that lesson.

## Initial input scope narrowed — Next / Back / Mic

User reports136-case suite green after first-page entry update. Clarified initial controls are only Next, Back and Mic. Keyboard is host-only simulation of those actions, no keyboard requirement for glasses; actual button/touch/ring implementation remains open. Next/Back first navigate pages. Mic is a request/action only until capture behavior exists; no microphone hardware/service added now. No Select/Home/Up/Down expansion in current batch. Next define this minimal action contract and bounded page state, then tests and preview mapping. No product/test code or execution in this update.

## Input scope correction — Enter included

User added Enter. Current initial action set is Next, Back, Enter (activate/confirm current choice), Mic. This supersedes the three-action note above. Host-only keyboard adapter, physical control independence and deferred capture unchanged. Next define minimal action contract and bounded page navigation. No product/test edits or execution.

## Input header lesson — four device-independent actions

Supplied chat-only src/input/input.h defining enum input_action: INPUT_ACTION_NEXT, BACK, ENTER, MIC. No NONE/Home/Select added. Next/Back initially page forward/back; Enter activates current choice; Mic is request only. No SDL/RTOS/key codes/driver behavior in portable header. No input.c needed for type-only step; events later have separate availability indication, do not treat enum value0 as no input. User creates header then review. Next bounded navigation state/handler before host key adapter; tests with actual behavior, no enum-only tests. Product/test/build unchanged.

## Input header reviewed

Verified src/input/input.h matches four-action enum and include guard, with no platform dependencies. User also created input.c; no implementation required for type-only step. No product edits/build/tests; baseline136 user-reported green unchanged, no behavior introduced by header. Next page-navigation state/API contract; no enum-only tests needed.

## Text pager header lesson

Supplied chat-only src/ui/text_pager.h: text_pager stores borrowed font/text, length, max_width/height,line_gap, absolute offset and current text_page. text_pager_init(pager,font,text,length,max_width,max_height,line_gap) proposed; starts offset0, measures first page, failed init preserves existing state, reinit for changed input/layout. Caller owns immutable input/font for full pager lifetime; object disjoint from inputs and renderer pixels, no manual field changes. Empty follows text_measure_page contract; only first page/lookahead validated, later pages can fail. Next/Back subsequent methods; Back rescans from start to find previous boundary, fixed storage but O(prefix) traversal cost to measure later. No position history, queue, input handler or renderer implemented now. User creates header; next review then init source lesson. Product/tests untouched.

## Text pager header reviewed

Verified src/ui/text_pager.h matches proposed fields/declaration/include guard. Relative graphics header supplies complete text_page and bitmap_font forward declaration; valid for by-value page and borrowed font pointer. No text_pager.c yet. No product edits/build/tests. Next supply text_pager_init source in chat, then review and add flat pager tests/host target before user execution.

## text_pager_init source lesson

Supplied chat-only src/ui/text_pager.c: include text_pager.h/errno.h, rejectNULL pager, measure first page into local text_page, return errors without altering caller state, assign fully initialized text_pager compound literal with borrowed inputs/config, offset0 and measured page. Empty semantics inherited from measure_page (valid font, NULL text only length0, empty mayzero dimensions); later pages unvalidated beyond first-page lookahead. Caller object disjoint from stable borrowed inputs; reinit for changed content/layout. No source/test edits or execution. Next user saves then review/add text_pager_test.c and host glass_text_pager target.

## Pager initializer reviewed — filename correction before build

Found implementation in src/ui/text.pager.c after expected text_pager.c lookup failed. Actual implementation matches contract; no functional issue found. User must rename text.pager.c to text_pager.c before configuring. Assistant added4 init tests and host glass_text_pager target referencing intended underscore filename: borrowed inputs/config/page; failed reinit preserves object; empty/successful reinit; bounded/nonterminated text and deferred future-page validation. Expected140 cases across8 executables. No product edits/build/test execution. Next user renames, configures/builds/runs verbose CTest. Explain initializer measures/stores first page and starts offset0; does not draw or process input. Then Next/Back methods.

## Pager init green — next-page lesson

User reports140 cases green; verified source renamed to text_pager.c. Chat-only text_pager_next(pager): require initialized stable pager/live immutable borrowed inputs; NULL or invalid span/zero-consumption nonempty -> -EINVAL; empty/final page ->0 unchanged; compute next_offset safely, measure candidate using saved config, propagate error preserving all state, then commit offset/page only. Return0 covers moved and endpoint no-op; caller can compare offsets for redraw later. No new buffers/history; no product/test edits or execution. User implements header/source then assistant adds next tests.

## text_pager_next reviewed — tests ready

Saved declaration/source match taught initialized-pager contract; no functional issue found. Added4 pager cases: next offset/metrics/config/source preservation and repeated final no-op; empty/single/long-word/blank-page progress; next-page invalid text or missing glyph preserves current state; explicit bad-span guards preserve corrupted state. Expected144 cases across8 executables (pager8). No product edits/CMake changes/build/test execution. User builds/runs verbose CTest; after green text_pager_back rescanning method.

## Next green — Back source lesson

User reports144 cases green, no raw output or assistant execution. Chat-only text_pager_back declaration/source: require initialized stable pager, NULL->EINVAL, offset0->0 unchanged; nonzero offset>=length invalid; scan from0 with text_measure_page(full remaining input), require consumed>0 and <=distance to current offset, stop at exact previous boundary then commit scan offset/page. Errors preserve all existing state. Full remaining input preserves original wrapping/lookahead; do not truncate measurement at current offset. No history/heap/text copy. User implements then assistant reviews/adds back tests before user build.

## Back implementation review — rename definition before build

User pasted back body under second text_pager_next definition; must rename only second definition to text_pager_back and correct header back comment. Body otherwise matches taught rescan algorithm. Added4 back cases (pager12 total): word pages/config preservation; long-word roundtrips/blank pages; empty/first no-op; invalid offsets and rescan error preserve state. Expected148 cases across8 executables after name fix; currently source has duplicate Next/missing Back and cannot build. No product edits/build/test execution. Explained annotated measure call: scan-offset pointer and remaining length, stable layout, writable previous_page output, result status. User fixes name then builds/runs CTest.

## Back definition name corrected

Verified one init/next/back definition each; Back declaration matches renamed implementation. Algorithm unchanged, explanatory user comments added. Header Back comment still describes Next; optional user comment correction only.148-case/eight-executable suite ready but not yet reported green for this correction; no builds/tests executed. Next user full build/CTest, then host input adapter for four actions and pager preview integration.

## Back suite green — preview input translation lesson

User reports148 cases green; no raw output or assistant execution. Chat-only tools/preview/preview_input.h/.c with preview_input_action(const SDL_Event*,enum input_action*): nonNULL inputs, only KEY_DOWN and repeatfalse; Right->NEXT,Left->BACK,Return/keypadEnter->ENTER,M->MIC; modifiers do not alter mapping. True means output written, false leaves it untouched. No polling/waiting/state mutation/SDLcalls or capture; host-only. Verified key event/keycode API in official SDL3 wiki. Current preview_poll_events still drains/discards input, so translator needs tests then event-loop integration before keys affect display. User creates header/source then assistant reviews/adds focused host tests/wiring.

## Preview input files created — scoped user request

User explicitly requested assistant create the files. Created tools/preview/preview_input.h and preview_input.c with the previously taught translator. This authorization is scoped to these files; normal user implementation/build ownership continues. No event-loop integration, test wiring or execution in this step. Host-only adapter adds no glasses RAM/flash allocation and retains no state. Next add focused translator tests and host CMake wiring, then user builds/runs before integrating page navigation into the preview.

## Preview input reviewed — tests ready

Saved adapter matches the contract; no functional issue found. Verified event/key fields against installed SDL3 headers. Added flat tests/preview_input_test.c with 6 cases covering mappings (including keypad Enter), null arguments, repeated presses, non-key-down events, unmapped keys, modifiers and input preservation. Registered glass_preview_input and its test in tests/CMakeLists.txt using SDL headers only; no SDL initialization/runtime linkage needed by this helper. Expected154 Unity cases across9 executables. Source/diff inspection only, no configure/build/test execution; latest user-reported green remains148. User configures/builds/runs next, then event-loop/pager integration. Product files unchanged during this review; these test/docs changes remain local and uncommitted.

## Preview input suite green — event-loop integration next

User reports green for the expected154-case/nine-executable suite; no assistant execution or raw output verification. Inspected current preview/main: preview_poll_events still discards key events and main draws only the fixed first page. Next integrate action delivery, Next/Back pager updates and redraw into the preview as one coordinated change, including existing poll/entry tests and host links. Preserve event order, process queued actions before sleeping, handle close/wait/render failures and avoid clearing pixels on failed navigation. Enter/Mic remain recognized requests with no app/capture behavior yet. No product/test changes in this update.

## Polling and pager preview integration lesson

Chat-only coordinated changes: preview.h includes portable input.h and replaces poll signature with bool preview_poll_events(enum input_action*,bool*). Valid disjoint outputs required; false on close/invalid arguments, otherwise has_action distinguishes one delivered action from an exhausted poll batch. Poll stops at the first mapped action to preserve order. preview.c includes preview_input.h. Replacement main initializes the borrowed-text pager, drains delivered actions before rendering/waiting, maps Next/Back, leaves Enter/Mic inactive, logs navigation errors and preserves current state, rebuilds pixels only after offset changes (or initially), presents after a poll batch, then SDL_WaitEvent(NULL). Render/clear/wait failures exit through cleanup. Confirmed SDL poll/wait semantics in official docs. No product edits or execution. User saves source next; assistant must update poll/entry tests and CMake links (preview -> preview_input, app -> text_pager, entry headers for ui) before the next full build. Last reported green154 applies to pre-integration code.

## Main integration applied — explicit user request

User requested assistant make the main fixes and keep old code commented. Confirmed user already saved the new preview_poll_events header/source. Updated tools/preview/main.c to the taught pager/event loop and retained the entire previous main, including drawing experiments, as line comments above it. Main edit authorization is scoped to this request. No builds/tests run; source inspection only. Poll/entry test updates and host CMake dependencies are still required before the next full build; do not treat the prior154 green result as validation of this integration. Changes are local and uncommitted.

## Paging integration reviewed — updated suite ready

Saved main/poller match the lesson; no functional issue found under the single-window, main-thread, stable-text contract. Preserved product source and old commented main. Updated host CMake: glass_preview links glass_preview_input; glass_preview_app links glass_text_pager (transitive layout/font/graphics). Adapted poll signatures in deterministic and real-SDL tests, added3 poll cases and1 real-SDL ordered-action case. Updated main lifecycle fakes and added7 entry cases covering pager-init failure, forward/back, queued actions before wait, endpoints, inactive Enter/Mic, recoverable navigation errors and failed redraw without presentation. Corrected duplicate [12] initializer in the old test fixture to [0]. Entry uses controlled pager/render helpers; actual pager/layout behavior remains covered in their own suites. Expected165 cases across9 executables: framebuffer39,font10,text16,layout31,pager12,input6,preview26,realSDL7,entry18. Source/diff checks only; no configure/build/test/preview execution. Next user runs full configure/build/verbose CTest, then preview Right/Left roundtrip and close. Latest reported green154 remains pre-integration. Test/docs changes local and uncommitted.

## Reported arrow-key failure — stale preview executable found

User screenshot shows the expected first page (HELLO WORLD / THIS IS), not two pages; user reports arrow keys do nothing. Saved main/poller/input adapter contain navigation. Local build/host-tests/glass_preview_app timestamp is September14 22:45:52, older than main23:39:24, poller23:36:54 and input23:29:26. Therefore this on-disk executable predates integration. Process inspection unavailable (pgrep cannot get process list), so the running window's executable identity is unconfirmed. No product changes or execution. Next close old preview, configure/build current checkout successfully, run165-case suite, launch exact rebuilt preview and focus its window before Right/Left. Review any build failure before changing logic.


## Page navigation visually confirmed — current roadmap refreshed

User says rebuilt preview works. Record visual Next/Back confirmation, not an implicit165-case full-suite pass. Updated development_plan current status, detailed remaining foundation/HUD steps and superseded stale input/header-pending text; added current module ownership to codebase_structure. Next confirm full regression result then teach portable time/deadline contract header first, followed by tests and host timed wakeups, then original clock/home view. Full order remains foundation/HUD, mic, camera, BLE/phone, transcription, AI/search, active2FPS OCR, directions, translation, reminders, meeting notes, added IMU, ring last. Hardware/display/SDK memory and power feasibility alongside stages; optional video conditional. No product edits or execution.

## Clock initializer lesson — September15

User requested code. Supplied chat-only src/time/clock.h/.c defining struct glass_clock { uint64_t unix_seconds_at_sync; uint64_t monotonic_ms_at_sync; bool is_set; } and glass_clock_init. Caller-owned, serialized access, no globals/allocation/platform reads; NULL returns -EINVAL, success initializes all fields to zero/false; reinit deliberately discards prior sync. Timestamps represent nonnegative Unix seconds and a monotonic millisecond reference from the same running session; reboot/time-source reset requires reinit/resync. Display timezone/calendar conversion and set/read arithmetic are future methods, not implemented. Monotonic deadlines remain independent of wall-clock corrections. Checked Zephyr Kernel Timing/Uptime and SDL_GetTicks official docs for focused reading. Typical struct20 or24 bytes depending ABI (17 field bytes assuming one-byte bool); verify sizeof and target map/stack later. No product/test edits or execution. User saves header/source next; review/add initializer tests before sync/read methods. Full165-case prior regression confirmation still pending.

## Clock initializer reviewed — September16

User saved src/time/clock.h/.c. Initializer matches contract; header has erroneous C++ include <cstdint> at line6 in this C17 project. User must remove that include, keeping stdint.h. Product files not edited. Added3 flat clock tests (NULL rejection, fresh caller storage/adjacent guards, reset/repeatability) and glass_clock host target in tests/CMakeLists.txt; README focused command added. Expected168 cases across10 executables once header is fixed. No configure/build/test execution; diff/source inspection only. User removes include then configures/builds/runs full suite before sync/read lesson. Clock files are currently untracked; docs/test edits local, no commit/push.

## Clock test failure diagnosed from saved log — September16

User requested terminal inspection. App terminal tool reports no attached session; read build/host-tests/Testing/Temporary/LastTest.log and LastTestsFailed.log instead. Clock test was not executed: CTest reports unable to find build/host-tests/clock_test (empty Command field); LastTestsFailed lists6:clock_test. Header now correctly omits cstdint. Build output establishing why executable was not produced is unavailable; do not claim an assertion or clock-logic failure. Next user runs cmake --build build/host-tests --target clock_test followed by focused CTest using &&; if compilation fails, capture that compiler output. No builds/tests executed by assistant, no product/test edits.

Further log inspection: preview_main_test ran only11 cases, while current source registers18. This also indicates stale test binaries. Final guidance therefore uses a full cmake --build build/host-tests && ctest --test-dir build/host-tests -V --no-tests=error to refresh all targets, superseding the focused-only command above. Do not record this mixed stale/missing run as a168-case pass.

## Preview entry test compiler warning fixed — September16

User supplied build error at preview_main_test.c:143: Clang -Wstring-plus-int rejects string-literal pointer addition under -Werror. Replaced the test expression with explicit indexed-element address; same comparison and no warning suppression or product changes. Build had reached93%; full168-case suite remains unverified. No assistant build/test execution. User reruns full build && verbose CTest.

## Clock initialization suite green — setter lesson

User reports green after rebuild, recorded as168 cases across10 executables user-reported (no assistant execution). Saved clock initializer/header reviewed again. Next chat-only glass_clock_set(clock, uint64_t unix_seconds, uint64_t monotonic_ms): NULL returns -EINVAL, otherwise replace both reference timestamps and set is_set=true; zero timestamps valid, all uint64_t values accepted as raw references (no arithmetic/calendar validation). Caller supplies timestamps for the same instant and serializes access; source validity/latency checks belong to adapter. Re-sync replaces reference, may correct wall time backward; deadlines remain on monotonic source. No platform reads, allocation or extra retained state. User adds header declaration/source, then review and tests before read/elapsed arithmetic. No product/test edits or execution this turn.

## Clock setter reviewed — tests ready

Saved glass_clock_set declaration/source match the lesson; no issue found. Added3 cases to tests/clock_test.c: NULL rejection, ordinary/zero/full-width/max reference values, replacement with backward wall-clock correction and reset/independent-object behavior. Clock suite now6, overall171 cases across10 executables. No CMake change needed; no product edits/build/test execution. User rebuilds and runs suite next; after green teach current-time read with unset/backward-monotonic/overflow handling. Resource ledger marked setter implemented with runtime verification pending; no new retained allocation.

## Setter green — combined lesson/test/commands workflow

User reports171-case suite green and requests code plus commands together; "next" advances one method and repeats. Updated AGENTS.md; assistant prepares tests in same lesson, user still implements/runs. Supplied chat-only glass_clock_get(const struct glass_clock*,uint64_t monotonic_ms,uint64_t *unix_seconds): initialized clock required, output live and disjoint from clock; NULL->EINVAL, unset->ENODATA, timestamp before sync->ERANGE, addition overflow->EOVERFLOW. All errors preserve output and clock; success adds whole elapsed seconds (floor delta_ms/1000) without moving reference. Callers use same monotonic source/session, serialize set/get, reinit/resync after source reset. Does not detect every inter-call time regression or prove source accuracy; timezone/sleep/time-source policy remains adapter work. Added5 tests now (clock11, total176 across10 executables) so build requires user to paste declaration/implementation first. No product changes or execution. Next user adds code and runs supplied full build/CTest; review failures before next method.

## Clock read green — next-second delay lesson

User reports176 cases green; inspected saved glass_clock_get and declaration, matching lesson. Chat-only glass_clock_ms_until_next_second(clock,monotonic_ms,uint32_t *delay_ms) next: output nonNULL/disjoint; call get for existing null/unset/backward/current-overflow validation; reject current wall second UINT64_MAX; compute1000-((now-sync)%1000), return1..1000, reject future monotonic boundary overflow before writing. Errors preserve output; clock unchanged. Relative wait aligns with get's reference and skips missed intervals; no sleeping or platform calls. Sample now immediately before future wait; re-read actual time after waking. One-second cadence is initial demo, not a commitment to redraw minute-only home every second. Added5 tests upfront (clock16,total181 across10); user must paste method/header before build. No product edits or execution. Next review result then host timed wait/clock display integration in small lessons.

## Next-second delay green

User reports181 cases across10 executables green (clock16). Saved delay implementation matches supplied method; no assistant execution. Marked resource ledger implemented/host user-reported green. Next requested method will be a host timed-event-wait adapter, preserving queued input and distinguishing normal timeout from SDL failure; verify SDL contract before lesson. Then connect time sampling, clock text and deadline waits to preview. No new method supplied on this acknowledgment; user says "next" to continue with code/tests/commands together.

## Timed preview wait lesson — tests prepared

Chat-only bool preview_wait(uint32_t timeout_ms) in existing preview.h/.c; add stdint.h to header. SDL main thread after successful preview init. Reject >INT32_MAX before cast; clear prior SDL error, call SDL_WaitEventTimeout(NULL,(Sint32)timeout_ms). Event return true -> success without inspecting diagnostic string. False plus empty fresh error -> normal timeout/success; false plus reported error -> log/false. NULL event preserves queued input; zero supported, no indefinite negative timeout. Checked official SDL3 wait/error docs and release3.4.14 SDL_events.c (false can also arise from queue errors). This is handling of SDL-reported diagnostics, not a universal OS-error classification guarantee. Added4 deterministic tests/fakes plus2 real-SDL checks (preview30,realSDL9,total187 across10). User must paste header/source before building; no main-loop change yet. No product edits or execution. Next clock display formatting/time sampling and main deadline integration after green.

## Timed-wait test fixture reset corrected

Saved preview_wait matches lesson. User reported preview_test failure; saved LastTest.log shows all4 wait cases pass, but2 older failure-path cases fail at expected diagnostic substring. Cause: their direct memset(fake) resets cleared new sdl_error pointer after setUp, so fake SDL_GetError returned NULL. Added reset_fake helper restoring default diagnostic and replaced all partial fake resets (including successful-render retry) while preserving their buffer state. Product unchanged.187-case suite remains pending after this test-only fix; no assistant build/test execution. User rebuilds all targets then reruns CTest.

## Timed preview wait suite green

User reports187 cases across10 executables green after test reset fix; no assistant execution. Clock init/set/get/delay and host preview_wait are implemented and host-tested by user. Main still uses its previous event wait and paging sample. Next requested lesson: bounded clock text formatting, then host time sampling and integration of clock display/deadline waits into preview. Continue requirements/header/source, prepared tests and exact commands together; user implements and runs. No new product method supplied in this acknowledgment.

## UI reference revisited — clock text lesson

User asks to match supplied UI. Reread Downloads/AR Bluetooth Indicator.dc.html HOME source:640x350, status row inset20px top/sides, small9:41 clock in right cluster alongside battery, bottom center dock and corner controls. This is the visual direction to approximate, not approval of all reference hardware/features. Reference font IBM Plex Mono11px differs from current8x8; native1bit asset/spacing work remains, no font added. Assumed24-hour H:MM without leading hour zero (9:41 alone does not specify12/24h), no seconds. Proposed user-created src/ui/clock_text.h/.c and clock_text_format(uint8_t hour,uint8_t minute,char *buffer,size_t buffer_size): NULL->EINVAL, hour>23/minute>59->ERANGE, insufficient5/6bytes including NUL->ENOSPC; validate before writes, success0, no writes beyond terminator. No timezone/clock reads; caller supplies already-selected local hour/minute. Added4 tests and host glass_clock_text target ahead of implementation; expected191 cases across11 executables, requires user to create files before configure/build. No product edits or execution. Next clock drawing in reference status area, then host time sampling/timed wait integration; minute-only content should redraw on minute changes, not every second. Preserve old commented preview code on future authorized edits.

## Clock text green — September17

User reports191 cases across11 executables green. Inspected saved clock_text.h/.c; implementation matches supplied formatter. No assistant execution or product edits. Next requested lesson draws the small clock in the reference's top-right status cluster, preserving room for battery/status and20px outer inset; exact native-pixel slot to be specified in that lesson. Host time sampling and timed-wait integration follow. Font remains current8x8 development asset. Continue code, prepared tests and commands together when user says next.

## Status clock drawing lesson — September17

Proposed user-created src/ui/status_bar.h/.c with status_bar_draw_clock(fb,hour,minute). Fixed initial640x350 design:40x8 clock slot at484,20, right edge524, leaving96px through outer status edge620 for future battery/connection. Approximation of reference proportions with existing8x8 font, not pixel-perfect IBM Plex11px reproduction. Format into6-byte local text; for single-digit hour shift5bytes including NUL right and prefix a space; draw exactly5 opaque glyph cells using text_draw_string. Leading space clears the prior hour digit; no whole-frame clear/new allocation. Requires initialized stable framebuffer and existing immutable font; invalid time/destination errors propagate before pixel writes. Added5 fixed-font golden-pixel/guard/error/shorter-replacement tests plus host glass_status_bar target ahead of source; expected196 across12 executables. User creates header/source before configure/build. Main unchanged, no visible preview change yet; next lesson integrates sample9:41 clock in preview, then time source/deadline wiring. No product edits or execution.

## Status clock implementation added — September17

User explicitly requested assistant file changes for this lesson. Added src/ui/status_bar.h/.c with the supplied status_bar_draw_clock implementation; existing five tests and host CMake wiring are ready. Updated resource ledger to implemented, verification pending. This is scoped implementation authorization; user still runs configure/build/tests. Preview integration remains the next step after green. No build, tests, or preview executed by assistant.

## Status clock green — September17

User reports the prepared suite green (expected196 cases across12 executables); no assistant execution or independent log verification. Status clock drawing is implemented and host-tested by user. Next requested lesson connects a fixed9:41 sample to the preview at484,20 to inspect the reference layout, with test/link wiring updated as needed; live time sampling and timed waits follow. Preview currently remains unchanged. Preserve old commented main code; product edits remain user-owned unless newly authorized. Continue requirements, code, prepared tests and commands together on "next".

## Preview status clock integration lesson — September17

Supplied chat-only main.c changes: include status_bar.h, draw fixed9:41 after successful text_draw_page and before clearing needs_redraw; on error log and break to existing cleanup without presenting partial pixels. User pastes into active main only, preserving old commented experiments. Updated host app link to glass_status_bar and entry-point fakes/assertions for clock presence on initial/navigation frames and no extra draws on idle/endpoint actions. Added two clock-failure cleanup tests; expected198 cases across12 executables after user integration. No product source edits or build/test/preview execution. User runs full tests, rebuilds/opens exact glass_preview_app and checks clock at484,20 while paging still works. This is a fixed visual sample; live time sampling and timed waits follow after green/visual confirmation.

## Preview clock visible — September17

User reports "works" after the integration lesson. Saved main.c contains the status_bar include and fixed9:41 drawing/error path. Record preview success as user-reported; no new test output was supplied, so the198-case suite is not independently confirmed. Next requested lesson begins host time sampling for a live clock, followed by timed-wait integration and redraw only when displayed time or page changes. Keep host time/local-time policy outside portable drawing modules. No assistant execution or product edits on this acknowledgment.

## Host local-time adapter lesson — September17

Chat-only tools/preview/preview_time.h/.c proposed with bool preview_get_local_time(uint8_t *hour,uint8_t *minute). Require two distinct writable bytes; reject NULL/alias before querying SDL. Read SDL_GetCurrentTime into temporary SDL_Time, convert via SDL_TimeToDateTime(...,true) into temporary SDL_DateTime, then commit hour/minute only after both succeed. Log and return false on errors; outputs preserved. SDL success guarantees hour0..23 and minute0..59. Re-query each call; this is laptop local civil time, not a monotonic deadline source. Existing portable glass_clock remains available for future phone-synchronized device time; do not feed local hour/minute back into Unix epoch state. Checked official SDL3 docs and installed SDL_time.h. Added five controlled-SDL tests and isolated host target; expected203 cases across13 executables once user creates files. No product edits or execution. Main still displays fixed9:41; next integrate this adapter and preview_wait into the loop, with bounded waits and redraw only when hour/minute or page changes. Raw per-call locals are8+9*sizeof(int) bytes (44 on Mac ABI), not a measured total stack budget; host-only and no added application heap/retained state.

## Host local-time adapter implemented — September17

User explicitly requested direct implementation of the current lesson. Added tools/preview/preview_time.h/.c with the supplied method. Five tests and host CMake wiring were already prepared;203 cases across13 executables await user build/test execution. Updated resource ledger; no build/test/preview execution by assistant. Main remains fixed9:41 until the next integration step. This authorization covers the adapter implementation, not future methods or command execution.

## Host local-time adapter green — September17

User reports the prepared203-case suite across13 executables green; no assistant execution or independent log review. Marked adapter host verification as user-reported green. Next requested lesson integrates preview_get_local_time and preview_wait into active main: display laptop local hour/minute, wake without keyboard input, redraw only on displayed time or page changes, preserve input and checked cleanup. Update entry-point tests and host app linking with that lesson. Current preview still uses fixed9:41. Product changes and command execution remain user-owned unless explicitly authorized for the next step.

## Live preview clock integration lesson — September17

Chat-only replacement active main supplied: include preview_time.h; keep displayed_hour/minute bytes, sample hour/minute after draining queued actions, rebuild pixels if either differs or pager changed; draw sampled time and update cached values only after successful drawing. Replace SDL_WaitEvent with preview_wait(1000U); adapter owns failure logging. Exit through existing cleanup on time/wait failure. Initial needs_redraw handles midnight without a sentinel. Host continues presenting existing framebuffer on every idle batch/wake, so unchanged time avoids rasterization but not texture upload/presentation; exposure-aware presentation and minute-aligned waits remain future optimization. Relative one-second idle waits are host scaffolding, not precise timing or glasses power policy. Updated entry tests/fakes, added five cases for initial/later time failure, minute/hour changes, midnight/backward corrections, and linked host app to glass_preview_time. Expected208 cases across13 executables after user pastes main. No product edits or build/test/preview execution. User runs suite and verifies local clock advances without keys and paging remains functional. Preserve old commented main experiments. After green, review HUD status row's remaining UI elements and event-aware refresh work against reference.

## Live preview clock visually confirmed — September17

User reports "works! also goes next minute." Saved main contains local-time sampling, displayed-time cache and preview_wait(1000U). Record live preview and minute rollover as user-confirmed; the208-case test result was not explicitly supplied. No assistant execution or product edits. Next requested UI lesson: battery indicator in the same status row, beginning with bounded rendering and clearly simulated host values until a hardware battery source exists. Keep remaining connection indicators, home layout and event-aware refresh optimization on the roadmap; the current one-second host wake/presentation behavior is not final glasses power policy.

## Roadmap and UI recap — September17

User requested whole roadmap and reminders of reference-design issues. Reread HTML source, prior review and project plans. Updated development_plan current status, removed stale next-text_next_line direction, and added ordered remaining HUD sequence. Added UI review recap to exploratory_ui_hardware.md. Dock-always-on wording is on HOME; it can reasonably mean home-only while apps hide the dock, so present as a scope clarification rather than a definite contradiction. Source export dependencies and possible nesting issue remain unverified by live render; browser styling/readability, four-action navigation, notification behavior, connection state and external telemetry are unresolved implementation requirements. No product/test edits or execution; next coding step remains battery indicator.

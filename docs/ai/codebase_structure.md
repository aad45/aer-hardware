# Glass codebase structure

Updated 2026-09-11. Target design, introduced incrementally by the user. Current source is the root Zephyr scaffold, `src/graphics/framebuffer.*`, and `tools/preview/preview.*`: initialization, shutdown and polling are committed at `c23d93a`; blank presentation is source-reviewed and committed in `6611473`. Host `tools/preview/main.c` is now present and source-reviewed; seven main tests and the executable target are added; user reports the expanded suite passes and preview opens September 12. Use the handoff for current lesson and commit status.

## Three repositories

| Repo | Owns | Does not own |
| --- | --- | --- |
| `hardware` | Both firmware roles, rendering, sensor capture, transport, device protocol | Recognition models, route calculation, cloud provider clients |
| `app` | Phone BLE lifecycle, time/notification integration, location, permissions, companion UI, reminders/session persistence and backend relay | Firmware drivers or a second authoritative glasses renderer |
| `backend` | Recognition/translation/AI/search, meeting-note generation/storage where selected; development gateway and pixel viewer | Board pins or physical display control |

Keep the three existing repos. The parent `glass/` directory is a local container. Agree on one versioned wire contract and shared test vectors before implementing compatible endpoints; do not assume C structs are a portable wire format.

The ESP32-S3 role assignments below describe the prototype. Production silicon, processor count and packaging remain subject to the [appearance, power and streaming requirements](product_direction.md); retain portable graphics/protocol boundaries through that decision.

## Target firmware tree

```text
hardware/
├── AGENTS.md                  # portable working rules
├── apps/
│   ├── hud/                   # DevKit firmware entry point + build/config
│   │   ├── src/main.c
│   │   ├── CMakeLists.txt
│   │   ├── prj.conf
│   │   └── boards/            # overlays/config for supported HUD boards
│   └── sensor/                # XIAO entry point + its own build/config
├── lib/
│   ├── graphics/              # framebuffer, primitives, bitmap text
│   └── protocol/              # bounded encoding/decoding, shared wire types
├── services/
│   ├── hud/                   # view state, layout, expiry, redraw policy
│   ├── sensor_link/           # inter-board commands, flow/recovery policy
│   ├── audio/                 # capture lifecycle + bounded ownership
│   └── camera/                # capture lifecycle; introduced at camera stage
├── drivers/
│   ├── display/               # physical display or emulator-output adapter
│   ├── transport/             # USB, UART, BLE adapters as needed
│   └── sensors/               # microphone/camera hardware adapters
├── tests/
│   ├── CMakeLists.txt         # all host targets, options and add_glass_test
│   ├── framebuffer_test.c     # sizing, init and clear cases
│   ├── preview_test.c         # deterministic preview cases + local SDL fakes
│   ├── preview_sdl_test.c     # real-SDL headless integration
│   ├── preview_main_test.c    # entry loop and failure exits
│   ├── README.md
│   └── unity/                # upstream source + provenance/license README only
├── .github/workflows/         # planned PR/push host checks; target checks when configured
├── tools/preview/             # host-only SDL window/harness using actual C graphics
├── docs/
│   ├── ai/                    # handoff, structure, active plan, older backlog
│   └── personal/              # memory tables and source references
└── build/                     # ignored, separate output for each target
```

This tree shows ownership, not a request to generate all folders now. Add a directory when it contains useful code. Shared code has one source copy; each firmware image links only what it needs. Put `.h` and `.c` together initially. Add top-level custom `boards/` definitions when a custom board actually exists.

The user added `tools/preview/preview.h` and `preview.c` for setup, cleanup, event polling and blank presentation. Host `tools/preview/main.c` owns one preview state and the event-waiting application loop; it needs no public main declaration and includes `SDL_main.h` only there. It is a separate executable from firmware `src/main.c`; never link both entry points together. Its later framebuffer integration compiles the existing graphics source directly. SDL stays out of Zephyr and the portable framebuffer API. This harness belongs in `hardware` because it exercises that C implementation; gateway/device-frame reception remains development tooling in `backend`. The product host entry file and glass_preview_app target now exist in the single host CMake build; new target startup is user-reported working; preview test targets compile the real helper source.

## Dependency and state ownership

| Layer | Responsibility | Allowed dependencies |
| --- | --- | --- |
| `apps` | Select role, connect services, initialize/start them | Service APIs |
| `services` | Own bounded state, behavior, scheduling and recovery | Portable libraries, driver interfaces, required Zephyr kernel primitives |
| `drivers` | Adapt an actual device or transport to a small interface | Zephyr/vendor APIs, portable data/framing helpers where needed |
| `lib` | Calculate, render, encode/decode independently of hardware | Standard C and other portable helpers; no Zephyr/device/network calls |

Apps do not call device drivers directly. Drivers do not call services; they return results or deliver registered events. A module does not automatically need a thread. Use the fewest execution contexts that satisfy capture/communication timing, and budget their stacks.

The expanded HUD is the user-facing OS shell: home/clock, notifications, launcher, settings and active-app views. Build it on an existing supported RTOS. The `apps/` tree above names firmware role entry points; user-facing applications begin as compiled views/handlers within the HUD/service layer, not separate processes or firmware images. Grow shared time, notifications, input, connection, capture-session, power and settings services only as needed. [System components](system_components.md) owns the full responsibility inventory.

Use one input command interface for keyboard/local controls now and ring/motion later. The Sense has BLE but no onboard IMU; defer external IMU implementation until after core apps, and ring last. If we build a custom ring, its firmware can live in this repo as a separate target when selected; no ring folder, image or budget limit exists yet. Radio ownership remains singular on glasses even if later phone/ring peers need concurrent roles.

| State / storage | Owner |
| --- | --- |
| Active shell/app view, clock state, bounded notifications, focus, content revision, expiry and pixel buffer | HUD service role; DevKit in the current prototype |
| Framebuffer descriptor | Caller; graphics functions borrow it and its pixel storage |
| Captured audio/camera buffers | Sensor service/driver until an explicit transfer/release |
| In-flight transmit/receive storage | Transport until completion; no reuse while DMA/async I/O owns it |
| Recognition history, models, route state, provider requests, durable reminders and meeting notes | Phone/backend |

Device flow: **phone semantic content → HUD service → portable graphics → display adapter**. During development the adapter exports the ESP32-generated pixels to a small viewer in `backend` development tooling. Host renderer tests and device-to-viewer verification are separate checks. The sensor MCU reaches the HUD through `sensor_link`; both stay within the combined memory caps.

## Build boundaries

### Physical display integration

The laptop path is HUD → packed framebuffer → SDL preview → laptop screen. The intended device path is HUD → packed framebuffer → display driver → display module → optics. The lens is the optical component; firmware communicates with the display module/controller. This boundary is planned; physical display integration is not implemented or validated.

| Part | Expected work when adding a physical display |
| --- | --- |
| Portable pixel, shape and text drawing | Reuse; keep controller and transport details out |
| HUD and app logic | Reuse; adapt layouts if resolution changes |
| Packed 1-bit framebuffer | Reuse if suitable for the selected display; changing emitted monochrome color alone needs no extra bits |
| SDL preview | Retain as host development tooling; do not link into firmware |
| Display driver | Add initialization, pixel transfer, brightness/power control and recovery as supported |
| Board configuration | Add verified pins, electrical interface and timing for the selected module |

Before selecting the display and committing its PCB connection, verify the exact controller/module documentation: resolution, pixel format, bit/row ordering, transfer interface and bandwidth, voltage/power requirements, supported refresh behavior and SDK/driver support. Resolve DMA alignment, asynchronous buffer ownership and any required staging buffers. Adapt controller-specific packing at the output boundary where practical; do not promise zero-copy compatibility before these checks.

A different resolution can affect layout and framebuffer size. Grayscale or a controller requiring a different transfer format may add conversion work/storage; calculate it in the [memory ledger](../personal/memory_calculations.md) before implementation. Keep the current simple modules until actual hardware requires an interface; this plan does not authorize scaffolding or product edits. Validate real pixels, orientation, refresh, recovery and power on hardware after host tests.

Each Zephyr application has its own CMake entry, configuration and output directory. Use ordinary CMake targets and explicit source/include dependencies; add Zephyr module packaging only when a reusable module requires it. Keep the SDK/workspace outside the product repos. [Zephyr application model](https://docs.zephyrproject.org/latest/develop/application/index.html).

After the corresponding folders and CMake files exist, these are the intended commands **from the hardware repo root**:

```sh
west build -d build/hud -b esp32s3_devkitc/esp32s3/procpu apps/hud
west build -d build/sensor -b xiao_esp32s3/esp32s3/procpu/sense apps/sensor
```

These are future build entry points, not commands to run on the current layout. They do not flash. Board-specific overlays/memory settings must be verified before device use. Use a pristine rebuild when changing target/configuration in an existing build directory. [Zephyr build options](https://docs.zephyrproject.org/latest/develop/west/build-flash-debug.html).

| Build | Links / checks |
| --- | --- |
| Portable host tests | Unity + actual current `src/graphics` (later `lib/graphics` / `lib/protocol`); CTest and host sanitizers |
| Preview tests | Actual `tools/preview/preview.c`; test-only SDL fakes for deterministic failures, separate executable linked to real SDL |
| HUD firmware | HUD services, graphics, necessary protocol/display/transports |
| Sensor firmware | Capture services/drivers and sensor link; no fonts/HUD rendering |
| Integration | Actual MCU pixels in viewer, then actual media/control round trips |

Both computers must use recorded SDK/compiler/Zephyr/module revisions and comparable configuration. Choose a pinned baseline and later record the resolved west manifest; local paths and `build/` directories remain machine-specific. [West manifests](https://docs.zephyrproject.org/latest/develop/west/manifest.html). Sensor SDK support remains a feasibility check; portable code and service interfaces survive a necessary sensor-specific implementation change.

## Grow it in this order

All seven existing methods now pass 33 Unity cases across three CTest executables with host ASan/UBSan. The September 11 user request explicitly authorized assistant test execution for this catch-up; future execution defaults to the user. Firmware flashing and physical acceptance remain separate.

The complete host test build discovers SDL3 (3.4 or newer); the graphics module itself still has no SDL/Zephyr dependency. Preview fake tests link SDL headers only, while the separate headless integration executable links real SDL. CI remains pending before the first PR/merge; resume the next local product lesson now that the method catch-up passed.

Keep tests private to host targets and sanitizer flags off shipping targets. One `tests/CMakeLists.txt` owns shared options, Unity/module targets and `add_glass_test(name, file, module)`. Module cases sit directly under `tests/`; individual cases use `RUN_TEST` without another CMake line. Unity 2.6.1 source and its full license/provenance README remain tracked under `tests/unity/`.

The September 9 lesson adds host preview setup before the pixel writer; follow the handoff for those function-sized steps. This adds only useful files under `tools/preview` and does not move the current graphics source.

| Step | User implements | Evidence before advancing |
| ---: | --- | --- |
| 0 | Testing setup, all seven existing methods, real-SDL integration and PR automation | 33 host cases passed; CI pending before first PR/merge; target gates await selected board/SDK |
| 1 | Barebones OS: finish screen/preview, framebuffer, drawing and basic event/input/time support | Source review and focused host checks per method; actual MCU pixels at the device milestone |
| 2 | HUD interface: clock/home, notifications, launcher/settings with sample input | Design and implement each surface; measured fonts/storage and predictable view/input behavior |
| 3–4 | Onboard microphone, then camera with bounded protocol/development transport | Real captures, DMA/queue ownership, recovery and simultaneous workload checks |
| 5 | BLE and minimum phone bridge | Pair/reconnect, platform notification/time path and actual payload capacity |
| 6–12 | Transcription → AI/search → OCR → directions → translation → reminders → meeting notes | Bounded shared services added as needed, cancellation/recovery and app-specific evidence in the active plan |
| 13 | External gyroscope/IMU | Added hardware/driver cost, calibration and useful motion behavior |
| 14 | Ring pointer — last feature | Common input commands, usable controls/cursor and concurrent phone/ring connectivity |

Use the [development plan](development_plan.md) for detailed acceptance criteria. Keep phone/backend scaffolding minimal until its first actual connection or provider is needed; mobile framework and backend deployment choices remain open.

## AI continuity

| Change | Update |
| --- | --- |
| Method shown/added/reviewed, test result, next action, local-only work | [AI handoff](README.md) |
| Bytes, new dependency, buffers, target measurements | [Memory budget](../personal/memory_calculations.md) |
| Module ownership or layout decision | This file |
| Feature scope or milestone order | [Development plan](development_plan.md) |
| User working preference | [AGENTS.md](../../AGENTS.md) |

Keep current facts in these designated files and reference them elsewhere. Commit/push the intended changes before switching machines; on the other computer, preserve local work, integrate incoming commits, read the handoff, and verify the actual source before continuing.

September 12: `glass_preview_entry` compiles main under a private test-only symbol for `preview_main_test`. `glass_preview_app` compiles the unchanged entry normally and links real preview/SDL. Both live in the existing tests CMake build to keep this small host harness together; no firmware target or extra CMake file was added.

Font module addition planned: place font.h/font.c beside framebuffer.* in src/graphics for fixed-size glyph metadata/lookup, without SDL/device dependencies. Font assets will have one definition when selected; do not put large definitions in public headers. No new folder or framework needed. Files are lesson-only until user implementation and test wiring review.

Text module lesson: text.h/text.c beside font/framebuffer owns glyph composition and later bounded string measurement/rendering. text.h forward-declares bitmap_font/framebuffer; text.c includes their complete headers. First method is text_draw_char; no new folder or asset data in public text headers. Planned font_8x8.c owns one asset definition with extern const declaration in its header when implemented.

### Text layout added September 13

`src/graphics/text_layout.h/.c` now own text_line and text_next_line. Single-line drawing/measurement remain in text.h/.c. Flat `tests/text_layout_test.c` tests actual layout/font code, registered once through glass_text_layout in the existing tests/CMakeLists.txt. Host wiring only; firmware/preview layout integration pending.

### Proposed input contract — September14

Add src/input/input.h for the four portable action identifiers; no implementation file until behavior needs it. Host key mapping stays in tools/preview; future device adapters emit same actions. Page navigation belongs to UI state, not framebuffer/font rendering. No new thread, queue, driver or SDL dependency selected by this header.

### Proposed pager UI state

src/ui/text_pager.h/.c will own current page position and layout configuration, reusing graphics/text_layout measurement. It borrows text/font; no framebuffer ownership or SDL dependency. Keep navigation state outside input identifiers and drawing primitives. Host maps physical/test input to navigation later. Only init declaration shown; source pending.


### Current input/paging ownership — September14

src/input/input.h defines the four portable actions; tools/preview/preview_input.h/.c translate SDL keys. src/ui/text_pager.h/.c implement init/next/back with borrowed text/font and no allocation/history. tools/preview/main.c connects polling, navigation and conditional pixel redraw; user confirms visible Right/Left navigation. Old main remains commented by request. Next add portable time state and a host deadline adapter, then original HUD views; exact new file/API names follow the header lesson. The165-case host suite is authored, full-run confirmation pending.

### Proposed clock module — September15

src/time/clock.h/.c will own portable glass_clock state and initialization, followed by synchronization/read helpers. Caller supplies timestamps through future APIs; SDL/RTC/phone adapters remain outside this module. Store UTC Unix-seconds and monotonic-milliseconds references plus explicit validity. No thread, heap, platform dependency or timezone database. First lesson is glass_clock_init only; files are not assistant-created.

### Clock presentation lesson — September16

The time module now implements init/set/get/next-second-delay. Proposed src/ui/clock_text.h/.c owns H:MM formatting from supplied local hour/minute; it neither samples time nor applies timezones. This keeps display policy separate from portable clock arithmetic. Tests in flat tests/clock_text_test.c are prepared, product files user-owned and still pending. Host and later phone adapters choose local time; status rendering uses existing graphics.

September17: clock_text is now saved and user-reported green. Proposed src/ui/status_bar.h/.c owns placement/drawing of status items, starting with status_bar_draw_clock. Formatting remains clock_text; clock arithmetic stays src/time. First slot is fixed484,20/40x8 for640x350 preview using shared8x8 font. tests/status_bar_test.c and host target prepared before user source, main integration pending. Avoid a new file per status icon; related later battery/connection drawing belongs in this status module.

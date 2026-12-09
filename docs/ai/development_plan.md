# Glass development plan

Updated December 8, 2026. The user wants open-source firmware and wants to learn the embedded path firsthand. The first product milestone is user-started captions, saved transcripts and questions answered from those transcripts. Keep the original HUD and app ideas in the roadmap. The live clock and paging remain useful host components. The last explicitly reported green suite covered 203 cases across 13 executables. The 208-case suite and target behavior still need verification.

## First release direction

Recommendation: continue in the existing `hardware` repository and publish it after reviewing tracked files, history, third-party notices and contribution rights. Choose a project license and make the build reproducible from a fresh checkout. If the old history needs to stay private, publish a reviewed snapshot in a new repository. Repository visibility and license selection are still open decisions.

| Order | Milestone | Evidence |
| ---: | --- | --- |
| 1 | Reproduce the host preview and bring up one XIAO ESP32-S3 Sense in Zephyr | User can trace `main`, Devicetree, Kconfig and the GPIO driver through a blink. Record the toolchain, image size and RAM baseline. |
| 2 | Capture a short onboard microphone recording and send it to the laptop over the development USB connection | Playback is intelligible. Check sample count, buffer ownership and behavior when the receiver falls behind. |
| 3 | Show live captions in the existing SDL preview, then save a session transcript on the companion | Partial captions can be revised. Final chunks are timestamped and recoverable. Start/stop and capture state are explicit. |
| 4 | Ask the same assistant a question about a selected transcript | Validate structured replies and source references at runtime. Show the cited excerpt/time, and report when the selected transcript has no clear answer. |
| 5 | Add the phone bridge and physical display path | Pair/reconnect, measure bandwidth and power, and check caption latency and readability through the optics. |

Use synthetic transcripts for public demos and fixtures. Keep session data private by default, allow review/export/delete, and make cloud processing optional for the target experience. Keep transcript storage, retrieval and model calls on the companion or backend. The full app roadmap below remains in scope beyond the first release. Resume the rest of the HUD in stages, and use measured capture, display and link requirements to guide custom hardware.

## Full app and hardware roadmap

The user wants an original glasses OS with clock/home, notifications, app launcher, settings and app experiences. Heavy recognition, routing, search and history remain on the phone/backend.

Latest ordering correction: keep BLE early because the XIAO ESP32-S3 Sense includes BLE; defer the gyroscope because the standard board has no onboard IMU; the ring pointer is the last feature. Camera and digital microphone are on the Sense expansion. Board capability is not a successful driver/runtime test. [Seeed specifications](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/).

| Order | Work | Completion evidence |
| ---: | --- | --- |
| 0 | Testing foundation and existing-method coverage | Pinned Unity, CMake/CTest, host sanitizers, all seven existing methods tested and host suite running on PRs; see ordered checks below |
| 1 | Barebones OS foundation | Screen/preview setup, lifecycle/event loop, framebuffer, safe pixels/primitives/text and minimum input/time support |
| 2 | HUD interface | Design and implement clock/home, notifications, launcher/settings and view transitions with sample data/local input |
| 3 | Microphone capture | Actual onboard-mic audio, sample/timestamp checks, bounded buffers and start/stop recovery |
| 4 | Camera capture | Readable real images, bounded encoding/transfer storage and coexistence with microphone |
| 5 | BLE and phone bridge | Pair/reconnect, real time/notification/control updates, measured audio/image feasibility and background behavior |
| 6 | Transcription | Live microphone speech to stable partial/final captions |
| 7 | AI assistant invocation and Google search | Request/cancel/answer flow, actual search when required and accessible sources |
| 8 | OCR at 2 FPS while active | Measured completed OCR rate, readable text, bounded latency/skips and simultaneous audio/control |
| 9 | Directions | Real phone location, route progression, stale-position handling and rerouting |
| 10 | Translation | Reused speech/OCR text, selected languages/fonts and stale-result rejection |
| 11 | Reminders | Durable phone schedule, bounded glasses cache, snooze/dismiss and reboot/disconnect behavior |
| 12 | Meeting notes | Shared microphone/STT, start/pause/finish, phone/backend transcript and summary/action-item storage |
| 13 | Added gyroscope/IMU | Selected external module, driver/pin budget, calibration and useful motion behavior |
| 14 | Ring pointer — last feature | Selected controller/protocol, usable controls/cursor, pairing/reconnect and simultaneous phone link |

The OS grows continuously from stage 1: its screen/input/time foundation supports stage 2's HUD, and each hardware/feature stage adds the services it needs. Use an existing supported RTOS and compiled screens/handlers with one foreground view. Do not create a separate OS-design kickoff or postpone shared-service integration until all peripherals are finished.

Use laptop keyboard/buttons as the initial input adapter. Clock, notifications, menus and applications must work before the IMU/ring exist. A phone-supplied turn instruction does not require a glasses gyroscope. Ring input may use its own sensors and need not depend on the head IMU.

Keep the earlier recipe-step/timer experience as a sample view and application reuse check. Video streaming remains desired but unspecified; define quality, duration, direction, transport and power before promising support.

Initial translation display scope: translated output only, no required original-text view. Start with English-alphabet output and agreed digits/punctuation. Accents and other scripts are outside the initial glyph set; language/fallback policy remains to be selected. No multilingual font pack is currently required.

## Current HUD sequence — September17

| Order | Work | State |
| ---: | --- | --- |
| 1 | Status clock and local-time preview | Implemented; minute rollover user-confirmed |
| 2 | Battery outline/fill/percentage and unknown/charging states | Next; simulated values until a battery source exists |
| 3 | Connection states and unread-notification marker | Pending; simulated link state before BLE |
| 4 | Pixel-aligned icons, font/spacing decisions and selection treatment | Pending; adapt HTML reference to one-bit assets |
| 5 | Home/favorites dock, app launcher, focus/navigation | Pending; explicit Next/Back/Enter/Mic rules |
| 6 | One foreground view, return path, assistant overlay/cancellation | Pending; bounded state and no duplicated renderers |
| 7 | Notification list/detail, paging, dismissal, DND and expiry | Pending; bounded sample data first |
| 8 | Quick settings and recipe/timer sample | Pending; exercise common services before sensors |
| 9 | HUD integration and efficiency acceptance | Pending; transitions/errors, exposure-aware presentation, scheduled wakes, resources and physical display path |

The reference's extra icons do not automatically add messaging, calling, music or weather integrations to the committed app scope. Decide button focus and home/back behavior before implementing shell transitions; the current four-action set remains the baseline.

## Working rules and budgets

Latest pacing update: group closely related methods into small reviewed/tested batches; this supersedes strict single-method wording below. Product implementation and build execution stay user-owned.

- Confirmed ownership: the assistant can write tests and test tooling directly. All product code is supplied in chat for the user to implement, one method at a time, requirements/header first. Execution defaults to the user; the September 11 explicit “run” authorized assistant execution of this catch-up only. Product code and flashing remain user-controlled.
- User writes code; requirements → reference → header declaration → one complete source method → explanation/resource table → user implementation review. Preserve formatting and explicit Boolean comparisons. No public header is needed for an executable main.
- Planning does not authorize assistant source/config edits, builds, flashes, installations or device sessions. September 10 preference: guide focused host tests as each method is added, like Miracle Algorithms. Review actual results before advancing; firmware flashing/device verification remain separate.
- September 11 acceptance: use Unity + CMake/CTest, host AddressSanitizer/UndefinedBehaviorSanitizer, SDL visual/integration checks, PR automation and target resource checks. Add tests for existing methods first. Production methods remain user-written, one at a time. The user subsequently authorized assistant-created tests and focused host wiring. All 33 cases and three executable targets now exist and pass. Unity lives under `tests/unity`; The single `tests/CMakeLists.txt` owns shared options, Unity/module targets and one-line `add_glass_test` registration. Catch-up execution passed; CI remains pending.
- September14: old2 MB RAM cap superseded; tentative two roughly4 MB chips, no selected parts or approved pooled8 MB allocation. Track per-chip usable memory and aggregate concurrent use. Flash/update capacity remains unresolved; old2 MB figure historical/provisional. Continue portable implementation while hardware choices remain open.
- Count RTOS/SDK, stacks/heaps, driver/radio images, fonts, sensor configuration, buffers, bootloader and update layout. Code copied from flash to RAM occupies both budgets. Source length is not binary size.
- Methods share storage: sequential calls do not multiply stack reservations; concurrent capture, display, communication and app state do overlap. Bound every queue and resource owner.
- Phone/backend/laptop are outside the glasses limits. Track a future ring separately; its limit is unspecified.
- Per-method costs and complete-system remaining headroom stay TBD until measured. Maintain [the memory ledger](../personal/memory_calculations.md); do not invent zero costs for new OS services.
- Appearance, comfort, runtime and heat are early feasibility work. The ESP32 boards are development tools; STM32N6 remains provisional and needs exact part/SDK/storage/radio selection.
- Existing Zephyr development-checkout and historical ESP-IDF results are context, not a validated production baseline. Pin a supported reproducible SDK/toolchain before comparing firmware measurements.

## 0. Testing foundation and existing methods first

This is immediate engineering work within the current OS foundation, not a new component-design phase. Finish the seven-method catch-up before host preview `main`, pixel drawing or other new functionality.

### Setup and execution order

| Order | Work | Acceptance |
| --- | --- | --- |
| 0.1 | Pin Unity core to an exact version/commit with license; add a standalone host CMake/CTest target | Compile actual graphics source without Zephyr/SDL; no firmware entry point or test code linked into shipping images |
| 0.2 | Add the first sizing-method test, then sanitizer build configuration | Test runs under Unity/CTest; a deliberately failing assertion produces a failed run; restore it before commit. Enable AddressSanitizer and UndefinedBehaviorSanitizer on owned host code at compile/link time, with sanitizer errors failing the run |
| 0.3 | Cover existing methods in the order below | Meaningful normal, boundary, error and state checks pass; review one method and its results before the next |
| 0.4 | Exercise existing preview lifecycle with real SDL from a test executable | Init → present → event handling → shutdown works on the laptop; errors, close behavior and repeated sessions checked. Test harness supplies its own main; the new product preview main remains pending |
| 0.5 | Add host CI on every pull request and pushes to the development branch | Fresh checkout builds/tests with pinned dependencies, warnings enabled, finite timeouts, nonzero status for failed checks/sanitizer errors and an error if no tests are selected |

Keep test cases grouped by module, adding cases as each method is covered. Suggested useful files: `tests/CMakeLists.txt`, `tests/framebuffer_test.c`, `tests/preview_test.c`, small test-only SDL fakes, and a real-SDL integration test. All three test files now exist: framebuffer_test.c, preview_test.c (fakes in the same file) and preview_sdl_test.c (real SDL, dummy video/software rendering). All pass. User-supplied Unity core/license are present with a provenance README. Start with Unity core and CTest; no additional test-generation or mocking framework is selected.

### Existing-method checklist

All seven rows are **implemented and host-tested**: 12 framebuffer cases, 17 deterministic preview cases and 4 real-SDL headless cases. Deliberate assertion failure produced CTest exit 8; restored clean build passed all 33 with ASan/UBSan. Setup steps 0.1–0.4 are complete for host contracts; 0.5 CI is pending. Visible preview, target memory and physical acceptance remain separate. Expected results come from the API contract, not a duplicate of its implementation.

| Order | Existing method | Required cases |
| ---: | --- | --- |
| 1 | `framebuffer_required_bytes` | Zero width/height → 0; widths 1/8/9 at byte boundaries; 9 × 2 → 4 (each row padded); 640 × 350 → 28,000; 65,535 × 65,535 → 536,862,720. Large arithmetic cases allocate no pixel buffer |
| 2 | `framebuffer_init` | Null descriptor/storage and zero dimensions → `-EINVAL`; capacity one byte short → `-ENOSPC`; exact/extra capacity succeeds; all fields correct; failed calls preserve an existing descriptor; initialization never changes pixel bytes |
| 3 | `framebuffer_clear` | Null descriptor/storage → `-EINVAL`; insufficient declared capacity → `-ENOSPC` without writes; exactly stride × height bytes cleared including row padding; extra capacity and guard bytes unchanged; metadata preserved; clearing twice is safe. Retain initialized-descriptor/live-storage contract |
| 4 | `preview_init` | Null descriptor; either handle already populated; successful setup; injected SDL initialization and window/renderer creation failures; false result and cleanup on failure; existing handles preserved when reuse is rejected |
| 5 | `preview_shutdown` | Null descriptor; empty/partial/fully initialized state; renderer released before window; handles cleared; SDL lifetime ended; repeat shutdown does not destroy a handle twice. Retain single-preview SDL ownership |
| 6 | `preview_poll_events` | Empty queue; unrelated events; quit and window-close events; unrelated events preceding close; false only when stopping is requested. Empty polling is not an SDL error |
| 7 | `preview_present_blank` | Null/incomplete state; opaque-black setup and successful clear/present; injected failure at each SDL stage; false on error with later stages skipped; descriptor remains owned by caller |

Compile real `preview.c` against installed SDL headers and a small test-only fake implementation for deterministic errors/events. Fakes must follow the pinned SDL contracts (including creation failure cleanup); fake handles must never reach real SDL. Reset fake state per case. Compile a separate executable against real SDL to check the integration; a fake-call pass cannot prove visible pixels or graphics-driver behavior. Do not add runtime dependency-injection machinery to shipping firmware just to test this host tool.

The existing firmware `src/main.c` only returns 0; it has no feature behavior to unit-test. Verify it through the selected target build later. The earlier `extra/` experiments are historical tools outside the production hardware repo; their known queue/ACK issues remain tracked in the handoff and must be fixed/tested before reuse. This catch-up scope does not claim those experiments or vendor libraries are fully tested.

### Ongoing tests and release evidence

| Change / milestone | Required evidence |
| --- | --- |
| Every new method | Requirements and ownership/errors first; header then source; focused Unity tests plus affected existing cases; host sanitizer results where supported; concise resource ledger update |
| Drawing/text/HUD change | Exact framebuffer bytes or controlled reference images, clipping/padding/guard checks, state-transition checks and SDL visual review; one authoritative renderer |
| Protocol/queue work | Malformed/truncated/oversized input, stale IDs, bounded queues, cancellation and reconnect; shared vectors across glasses/phone/backend. Add fuzzing when a parser exists |
| Every PR | Full current deterministic host suite and sanitizer job; compiler/dependency/config identifiers recorded. Headless jobs do not silently pass skipped visual checks; retain real-SDL/manual evidence separately |
| First selected target build, then firmware changes | Reproducible target build and map/size baseline; automated occupied/reserved flash and static/reserved RAM checks across all glasses images; fail cap violations. Exact board/SDK still pending, so this gate is not implemented or green |
| Hardware feature | Real captures/events/transfers, fault recovery, concurrent workload, latency and sustained operation; measure stack/heap/DMA high-water use without double-counting reserved pools |
| Product release and after final ring integration | Whole-system and per-chip RAM/flash within selected, measured budgets, per-mode battery/power/heat, readability/optics, restart/update recovery and complete feature round trips |

Host tests and sanitizers stay outside shipping firmware: **0 added glasses RAM / 0 added glasses flash**. Test images and temporary device instrumentation need their own size report; production costs must be measured on the production configuration. Static map totals alone do not establish peak runtime memory. Version-pin dependencies and use repository-relative paths so both laptops and CI can reproduce the checks. CI must be enabled as a required check before treating it as a merge gate.

## Selection checks alongside implementation

Use [system components](system_components.md) as the reference while implementing. Resolve optics before physical-display work and phone platform before mobile integration; neither answer blocks the current portable preview/framebuffer. Ring interaction is deferred and does not block core work.

Select logical pixel format, supported languages/font coverage, typography, maximum notification/text lengths, input actions, time validity, alert interruption rules, idle/wake and disconnect behavior. UTF-8 transport does not supply glyphs or script shaping. Design original screens; Even G2 remains a physical-frame reference only.

Record optical engine/driver, processor/storage, radio/antenna, microphone, camera, power/charging, RTC, local controls, recovery/debug and enclosure dependencies. Record external IMU and ring as later additions. Verify exact Sense camera revision: local older definitions name OV2640, while Seeed documents newer OV3660 units; inspect actual hardware before selecting its driver.

Choose microphone/camera SDK support from evidence. Earlier inspection found no PDM receive path in the installed Zephyr ESP32 I2S driver used by this checkout; generic I2S support does not prove Sense microphone support. Historical ESP-IDF PDM success remains useful. Recheck current target support before board-specific implementation. [Seeed microphone](https://wiki.seeedstudio.com/xiao_esp32s3_sense_mic/), [Espressif PDM](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/i2s.html).

Before committing to the complete hardware architecture, obtain comparable SDK/radio memory baselines and payload/power feasibility. Minimal early link experiments can run alongside design; full BLE integration remains stage 5. A USB prototype cannot establish BLE throughput.

## 1. Barebones OS foundation

The framebuffer, drawing, text layout, paging and four-action input path are implemented. User confirms Next/Back in the rebuilt SDL preview. The165-case regression suite still needs explicit result confirmation; no new build execution is authorized by this roadmap.

| Step | Status / next work |
| --- | --- |
| Screen, framebuffer and safe drawing | Implemented: pixel, horizontal/vertical lines, outline/filled rectangles, bitmap blit |
| Font and text | Implemented: ASCII font, characters/strings, wrapping, alignment, page measurement/drawing |
| Paging and input | Implemented: bounded pager init/next/back, Next/Back/Enter/Mic identifiers, SDL mapping and navigation; Enter/Mic behavior deferred |
| Regression gate | Confirm full165-case/nine-executable CTest run; visual navigation alone is separate evidence |
| Time contract — next code | Separate elapsed/monotonic time from displayed wall time; explicit unset clock state, injected timestamps and bounded state |
| Scheduled wakeups | Wait until input or next deadline; refresh clock without key presses; no idle busy loop |
| First home/clock view | Decide original spacing, typography and status placement in the existing preview; sample/local time first |
| Focus and shell navigation | Next/Back move through current choices/pages; Enter activates; Back returns from detail; no new physical action required |
| Notifications, launcher and settings | Add bounded sample state and reusable rows/icons only when needed; test transitions, expiry and overflow |
| Recipe/timer sample | Reuse pages, input, clock and foreground-view lifecycle before hardware capture |


Specify origin, bit order, coordinate types, stride, clipping and live caller-owned storage. Add pixel/line/rectangle/blit primitives only as required, followed by one budgeted font and shared text layout. Test odd widths, edges, insufficient storage and guard bytes as each relevant method is implemented.

Add minimum shared input events, scheduling/time and clean initialization/error/shutdown behavior as needed. The preview now uses a requested one-second timed wait and samples local time. Pixel rebuilding is conditional, but texture upload/presentation still occurs on each wake; event-aware presentation and more efficient wake scheduling remain. This foundation is the continuation of the screen setup already underway.

One 640 × 350 one-bit buffer costs **28,000 bytes**, plus an estimated 16-byte device descriptor. A native window tests drawing logic. Later export the actual MCU-produced pixels to verify the device path; optical readability/focus/eyebox need separate physical tests. Do not silently replace that requirement with a separately redrawn phone UI.

Use content-driven rendering, one authoritative shell state and shared buffers. Determine one-eye/two-eye physical output before allocating per-eye storage. Defer directory moves until they can be verified.

## 2. HUD interface

Design and implement home/clock, bounded notifications, launcher, quick settings, an active-app surface and system states on the working graphics foundation. Use sample data and the existing Next/Back/Enter/Mic action set first. Next/Back move focus or pages, Enter activates, and Back returns from detail; do not add separate Home/Select/Up/Down controls without a new decision. Define typography, notification priority, back/home behavior, expiry and foreground/overlay restoration while implementing those surfaces. BLE later supplies live phone time/notifications. Reuse one renderer and the minimum shared services; no separate OS-integration phase is required.

## 3–4. Capture before recognition

| Area | Implementation and evidence |
| --- | --- |
| Microphone | Confirm a usable 30-second real recording; inspect sample count, clipping and DC offset. Begin with 16 kHz signed 16-bit mono, 20 ms blocks, sequence/timestamps and bounded pools. Capture cannot wait for a provider or caption ACK. |
| Camera | Identify the sensor, focus and text-reading distance. Start with one image, then a bounded capture session. Prefer a suitable encoded path when it reduces end-to-end storage; actual JPEG size and OCR quality must be measured. |
| Shared use | Keep DMA/transport ownership explicit. Test audio/control during camera capture and congestion. No unbounded queues or a separate full capture pipeline for each future app. |
| Recovery | Stop/restart sessions without leaked buffers; count audio gaps, dropped/expired images, queue age and errors. |

Fix the recorded legacy bridge deadlocks before reusing them: audio enqueue must not block the sole receiver from handling control ACKs; workers must be stopped before closing serial. Preserve onboard microphone capture.

## 5. BLE, protocol and phone bridge

Keep one radio-policy owner in the glasses. Prototype sensor/HUD roles and sensor_link remain current until explicitly changed. Use one maintained gateway and one versioned semantic protocol with message length, type, sequence/session identity, expiry and bounded fragments.

Test pairing/bonding, reconnect, duplicate commands, corrupt/truncated/oversized input, overload and reset recovery. Keep logs separate from binary media. Schedule control/audio independently of bulk images.

Select the phone notification path and validate permission, background and platform restrictions on the actual phone. Implement time sync and notification samples before promising all notification actions. Keep routing/providers/credentials and durable user history off the glasses.

Measure sustained payload rate and latency with concurrent microphone/camera traffic. If the workload does not fit, change the image/codec/transport design explicitly; BLE availability is not proof of 2 FPS OCR transport or video streaming.

Ring hardware remains deferred. Document future role/connection capability when selecting the radio; do not implement a ring driver or require its purchase now.

## Shared services added with their features

Connect shell, input, time/timers, notifications, connection, capture, power, settings, recovery and app lifecycle through small APIs as each stage needs them. This is an ongoing implementation rule, not another phase after BLE. Keep apps from owning drivers or their own renderers.

Define notification priority, DND, foreground/overlay transitions, cancellation, session ownership, low-battery mode and offline behavior. Clock/local timers and input must remain useful during phone loss; remote content must become explicitly stale.

Use bounded settings/history and an explicit firmware update/recovery storage plan. A module does not imply a thread. Measure thread stacks and shared heap pools instead of allocating one task per feature.

## 6–12. Applications, one at a time

| Order / app | Implementation focus | Required result |
| --- | --- | --- |
| 6 Transcription | One loaded off-device STT engine, partial/final revisions, rolling context and gap/overload policy | Sustained real-speech captions with measured partial/final delay and bounded queue age |
| 7 AI assistant/search | Explicit request, reuse STT for voice, bounded context, cancellation and request identity | Short answer; actual search for current-information requests; sources accessible; late responses cannot seize the display |
| 8 OCR | Timestamped camera sessions, recognition off-device, newest-pending overload policy and duplicate suppression | Completed OCR at 2 FPS on stated scenes while audio/control remain responsive; count skips and latency |
| 9 Directions | Phone location and route provider, structured maneuvers, step progression, off-route/stale-position handling | Real walking-route validation and reconnection; simulated routes clearly marked |
| 10 Translation | Reuse stable transcript or selected OCR text; match languages to renderer fonts/layout | Readable supported languages, measured added latency, bounded error/retry state; original text display not required |
| 11 Reminders | Phone owns durable schedule; glasses hold a bounded cache and use time/alerts | Create/sync, due/snooze/dismiss, restart and timezone/clock-change behavior; offline guarantees explicitly defined |
| 12 Meeting notes | Share audio/STT; user start/pause/finish; summaries/action items and storage off-device | Completed session retrievable on phone, clear capture state, bounded device memory and reconnect handling |

Google Search grounding and Google Routes are possible integrations, not selected providers or verified accounts. Verify current API, quotas, attribution and phone behavior when implementing. Spoken assistant replies on the glasses require a separate speaker/output decision; HUD/phone output remains the working baseline.

## 13–14. Motion and ring, last

Add an external glasses IMU only after selecting the useful behavior, pins, driver/configuration cost and operating modes. Calibrate and test drift/recentering; a gyro alone does not establish absolute heading/position or world-anchored AR.

Ring is the final new feature. Select custom/existing hardware and scroll/select versus cursor behavior then. Preserve common input commands so it plugs into existing screens. Test lost/stale input, reconnection, pairing, battery status and simultaneous phone/ring links. If motion pointing is selected, define sensitivity, dead zones, recenter and click/drag; ring sensors can be independent of the glasses IMU.

## Whole-system acceptance and efficiency

Current assessment: an early foundation following useful embedded practices, not a production-ready or performance-verified system. Current host suite has208 cases across13 executables authored; the203-case baseline was explicitly user-reported green. Live clock minute rollover is visually confirmed by the user; latest full test results and target execution/resource evidence remain pending. Boundaries and tests reduce risk, but readiness requires the actual measurements below. For every memory-using method, specify capacity, ownership/lifetime, concurrent peak, allocation/copy behavior, worst-case work/call frequency and overload behavior before coding. Record estimates separately from measured values. Retain reusable bounded storage and add optimization only where workload evidence supports it.

Validate combined workloads throughout development and repeat after the final ring integration. Require independent RAM/flash pass results, actual display readability, per-mode power/runtime/heat/mass and stable capture/control under overload. A working simulator or a small framebuffer does not establish whole-product fit.

Keep common fonts, renderer, capture sessions and provider adapters. Bound history and outstanding work. Use scheduled/interrupt-driven wakeups and content-driven redraws. Measure before adding framework layers, extra buffers, a second radio or accelerated processing.

At the prototype audio settings, raw PCM is **16,000 × 2 = 32,000 bytes/s**. A 20 ms block is 640 bytes; padding it to 1,024 produces 51,200 bytes/s. A 921600-baud 8-N-1 UART has a theoretical **92,160 bytes/s per direction**, leaving at most 20,480 bytes per image at 2 FPS with the padded stream before protocol/control/margin. These are arithmetic limits, not measured UART or BLE throughput. Encoded image sizes vary by scene; native USB is not constrained by the serial application's nominal baud in the same way.

When HUD status work resumes, start with battery indicator rendering in the existing status_bar module and integrate simulated values into the preview. The layout sequence below records completed foundations and remaining HUD responsibilities.

## Current detailed sequence — text layout through HUD

Proposed names below are responsibilities to implement incrementally, not existing APIs or mandatory one-file-per-method structure.

| Order | Work | Contract / acceptance |
| --- | --- | --- |
| L1 | text_layout.h types and text_next_line | Borrow text with explicit length; fixed font cells; return visible span and consumed count; prefer space boundaries; split overlong words; guarantee progress. Define leading/repeated/trailing spaces, LF/CRLF, empty lines and error outputs before source. Existing single-line renderer still rejects control characters |
| L2 | Line-breaking tests | Exact fit, one pixel short, zero/narrow width, spaces, long words, newline boundaries, unsupported bytes, input bounds, no allocation, deterministic progress |
| L3 | text_measure_wrapped | Iterate line spans without retaining a line array; calculate rows/height using checked arithmetic and explicit line gap; validate entire requested input before any eventual drawing |
| L4 | text_draw_wrapped | Preflight text/font/box/full destination capacity, then draw contained lines. First policy rejects text exceeding box height before writes; empty semantics explicit. Reuse text_draw_string; no copied substrings, heap or second framebuffer |
| L5 | Wrapped-render tests and visual demo | Literal/reference pixel checks, outside-box preservation, exact bottom/right fit, invalid late character/overflow with no partial draw, bounded multi-line message visible in SDL |
| L6 | Horizontal alignment | Left then center/right with integer offsets; test odd spare widths, bounds and mixed-length lines |
| L7 | Paging and overflow | Caller-owned current text offset; return next offset/has-more, page forward/back using bounded state or rescan. Ellipsis only if a screen requires it; separate from reject-all initial contract |
| F1 | Input actions | Next/Back/Enter/Mic only initially; keyboard adapter for host testing, bounded events, no ring dependency. Additional actions require a later need/decision. |
| F2 | Time and redraw | Separate monotonic deadlines from wall clock; timed waits, valid/invalid clock state, redraw only for content/time/input changes |
| F3 | Small shared UI elements | Text styles, focus/list rows, dividers and bitmap icons only as screens need them; avoid generic widget framework |
| H1 | Original screen design | Preview-scale home/clock, status, notification list/detail, launcher, quick settings, active app and error/offline states; typography/spacing/interaction decisions |
| H2 | Shell and lifecycle | One foreground view; enter/event/render/exit responsibilities, back/home, overlays and cancellation; bounded state with sample data |
| H3 | Working HUD | Clock/date, notifications and DND, launcher, settings, connection/battery states, recipe steps/timer sample using shared services |
| H4 | HUD acceptance | Input/time/state tests, screenshot/visual checks, empty/full queues, stale/offline content, scheduled wakeups and portable target adapter path |

Layout stays in src/graphics/text_layout.h/.c; existing text.h/.c own single-line measurement/drawing, font files own glyph data/lookup, framebuffer owns pixel primitives. Add tests/text_layout_test.c with one registration in existing tests/CMakeLists.txt. The layout header/source and tests are implemented, including wrapping, alignment and page APIs. Rows L1–L7 and F1 are complete in host source; current acceptance and next steps are listed above. F2 has portable clock helpers and a live host clock; event-aware presentation, efficient wake scheduling and the target adapter remain. F3/H1 are active as the status row grows.

Hardware selection, physical display adapter, first target build/resource baseline, power and enclosure feasibility run alongside relevant stages. Choose exact target/SDK, optics and radio before relying on device fit; do not defer all feasibility to final release. Optional video needs a separate resolution/FPS/latency/transport/power decision after camera/link evidence; it is not an accepted BLE streaming promise.

# Memory budget

Updated 2026-09-11. All sizes in **bytes**. Glasses only; totals cover both MCUs. **TBD = unmeasured, not zero.**

## Total

| Memory | Limit | Measured use | Remaining |
| --- | ---: | ---: | ---: |
| RAM | TBD — old2 MB cap superseded | TBD | TBD |
| Flash | TBD — old2 MB provisional | TBD | TBD |

## Per method

Source: [framebuffer.c](../../src/graphics/framebuffer.c). Helper, initializer and clear are present, source-reviewed and included in the CMake source list; 12 framebuffer host cases now pass under ASan/UBSan; target memory measurement remains pending.

| Method | Added static RAM | Heap/DMA allocated per call | Stack per active call | Flash per image |
| --- | ---: | ---: | ---: | ---: |
| `framebuffer_required_bytes` | 0 | 0 | TBD | TBD |
| `framebuffer_init` | 0 | 0 | TBD | TBD |
| `framebuffer_clear` | 0 | 0 | TBD | TBD |
| `framebuffer_set_pixel` (source-reviewed) | 0 | 0 | TBD | TBD |

The methods allocate neither descriptor nor pixels. Clear reuses the existing buffer: **80 × 350 = 28,000 bytes written per call**, including row padding; extra backing capacity is untouched. No display transfer occurs. Its `memset` code cost is compiler/libc-dependent and counted once per linked image where shared.

Header declarations and includes add **0 bytes runtime RAM / 0 bytes firmware flash** by themselves. The CMake source list is corrected. Retained machine code and stack costs remain **TBD**; compilation may remove unused functions or inline calls.

## Planned HUD storage

640 × 350 pixels, 1 bit/pixel, one logical image. Physical one-eye/two-eye arrangement remains pending; a second distinct eye image would need another allocation. **Storage not yet instantiated.**

| Item | Calculation | RAM | Basis |
| --- | --- | ---: | --- |
| Pixels | `((640 + 7) / 8) × 350 = 80 × 350` | 28,000 | Calculated; integer division |
| Descriptor | `4 pointer + 4 capacity + 6 dimensions/stride + 2 padding` | 16 | Estimated ESP32-S3 ABI |
| **Subtotal** | `28,000 + 16` | **28,016** | **1.4008% of RAM limit** |

Descriptor estimate assumes 4-byte pointers/`size_t` and normal alignment. Verify target `sizeof`. Fonts, code, transfers, and runtime are additional.

## Proposed laptop preview

`preview_init`, `preview_shutdown`, `preview_poll_events` and their declarations are source-reviewed and committed at `c23d93a`. `preview_present_blank` and its declaration are source-reviewed and committed in `6611473`. Host `main` is now present in `tools/preview/main.c` and source-reviewed; user reports all tests pass and preview opens. SDL 3.4.14 is installed locally; all four helpers are compiled/tested by host test targets; the runnable preview target opens according to the user. The ignored `hardware/.vscode` editor configuration uses 0 glasses RAM/flash.

| Host method | Own static RAM | SDL heap / driver allocations per live instance | Peak stack | Host code/constants |
| --- | ---: | ---: | ---: | ---: |
| `preview_init` | 0 | TBD | TBD | TBD |
| `preview_shutdown` | 0 | Releases resources; SDL internals TBD | TBD | TBD |
| `preview_poll_events` | 0 | No owned allocations; SDL internals TBD | 128-byte event; total TBD | TBD |
| `preview_present_blank` | 0 | No owned allocations; SDL/backend internals TBD | TBD | TBD |
| Host `main` (source-reviewed) | 0 | Uses init-owned resources; SDL internals TBD | 20-byte local objects estimated; total TBD | TBD |

Glasses RAM/flash added by each host method: **0 / 0**. Initialize at startup; shut down at exit. Shutdown adds no owned buffers/state and releases the renderer, window and SDL subsystems; bytes reclaimed are unmeasured. The existing caller-owned descriptor is counted once below and is not freed by shutdown. Repeated sequential calls do not multiply stack storage.

Polling reuses one automatic `SDL_Event` per call: **128 bytes**, from the installed SDL 3.4.14 header's padding and size assertion. This is object size, not measured total stack. No persistent event array or new dependency; existing SDL queue/platform costs remain TBD.

Blank presentation reuses the existing renderer: **0 bytes of new owned buffers/state**. It does not instantiate the planned framebuffer or 32-bit display image below. Driver commands/backbuffers remain part of unmeasured SDL/backend storage.

Host `main` owns the **16-byte preview descriptor below + 4-byte exit status = 20 bytes** of local objects (Mac ABI estimate). Count the descriptor once, not again for each helper; nested polling's existing 128-byte event overlaps its lifetime. Full stack includes arguments, padding and callees and remains TBD. `SDL_main.h` platform entry code is host-only and part of the unmeasured host executable cost.

| Item | Laptop bytes | Added glasses RAM | Added glasses flash |
| --- | ---: | ---: | ---: |
| Preview state, two 64-bit pointers | `8 + 8 = 16` estimated | 0 | 0 |
| Host exit status, one `int` | 4 estimated | 0 | 0 |
| Host framebuffer pixels | 28,000 | 0 | 0 |
| One 32-bit display image | `640 × 350 × 4 = 896,000` | 0 | 0 |
| SDL/window/texture overhead, framebuffer descriptor and executable | TBD | 0 | 0 |
| Later MCU-to-laptop USB export | TBD | TBD | TBD |

The 896,000-byte image is one pixel plane, not total viewer memory. GPU/driver copies are additional. Native preview uses laptop storage; the planned device framebuffer above is still counted once when instantiated on the glasses.

## Host tests — verified September 11

33 Unity cases, 3/3 CTest executables pass. Apple Clang 21.0.0, arm64 macOS, Debug C17, ASan/UBSan, SDL 3.4.14 and Unity 2.6.1. All tests/instrumentation are excluded from shipping firmware.

| Built executable | Laptop file bytes, measured | Added glasses RAM | Added glasses flash |
| --- | ---: | ---: | ---: |
| `framebuffer_test` | 140,240 | 0 | 0 |
| `preview_test` | 179,376 | 0 | 0 |
| `preview_sdl_test` | 138,720 | 0 | 0 |
| **Total executable files** | **458,336** | **0** | **0** |

File sizes include host instrumentation but exclude external SDL/sanitizer/system libraries; they are not peak RAM or target flash measurements. Complete host runtime/stack/driver allocation costs remain TBD. CI is not implemented.

| Test-owned storage | Bytes | Lifetime / basis |
| --- | ---: | --- |
| Largest framebuffer test pixel array | 32,002 | Automatic within one case; 32,000 capacity plus guards |
| Maximum-width init test pixel array | 8,192 | Separate case; not concurrent with array above |
| Sizing-only cases | 0 pixel allocation | Maximum 536,862,720 is a calculated value, not allocated memory |
| Preview fake state + two handle tokens | 296 estimated | Host static objects; reset per case; Mac ABI estimate, framework state additional |
| Real-SDL preview descriptor | 16 estimated | Host static object; SDL-owned allocations additional |
| Polling event | 128 | Existing automatic object per active call; not multiplied by event count |
| Complete stack / Unity shared state / SDL allocations | TBD | Do not add object estimates on top of an already-counted stack/heap reservation |

| Vendored source / license | Laptop disk bytes | Shipping glasses RAM / flash |
| --- | ---: | ---: |
| `unity.c` | 80,805 | 0 / 0 |
| `unity.h` | 94,225 | 0 / 0 |
| `unity_internals.h` | 97,587 | 0 / 0 |
| README including full license | 2,266 | 0 / 0 |
| **Total tests/unity folder** | **274,883** | **0 / 0** |

Vendor file bytes are source footprint, not compiled size. Production target code/stack costs remain TBD. Future device instrumentation needs its own test-image accounting.

## September 12 main test / app addition — user reports passing

| Item | Laptop bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| Main test trace + log buffers | 64 + 128 = 192 | 0 / 0 |
| Main test counters, owner pointer, flags and handle tokens | TBD including alignment | 0 / 0 |
| Main test heap / framebuffer allocations | 0 owned | 0 / 0 |
| Main test stack, framework state and executable | TBD | 0 / 0 |
| Standalone preview app code / SDL runtime | TBD; reuses main/preview costs above | 0 / 0 |

Fake state is static, reset per test and reused across all seven cases; its owner pointer borrows main's local descriptor only while main is active. Fake handles own no external resources. The app and tests are separate processes: do not sum their storage into a single app instance. Earlier executable sizes above are the September 11 baseline, not measurements of this addition; updated executable sizes and runtime memory remain unmeasured.

## Costs still to measure

| Component | Owner | RAM | Flash |
| --- | --- | ---: | ---: |
| RTOS, libc, startup, stacks, heaps | Each MCU separately | TBD | TBD |
| Graphics code, fonts, icons, text state | HUD | TBD | TBD |
| OS shell, clock/timers, notification cache, input and app state | HUD; shared services counted once | TBD | TBD |
| BLE, USB, wired link, queues | Assigned MCU; each retained copy | TBD | TBD |
| Microphone, camera, DMA buffers | Sensor; relay buffers on HUD | TBD | TBD |
| External IMU driver/configuration/FIFO processing — deferred | Assigned glasses MCU | TBD | TBD |
| Ring link/input integration — last feature | Glasses radio/input owner | TBD | TBD |
| Bootloaders, settings, calibration, OTA | Each MCU separately | TBD | TBD |

Component/OS planning adds **0 executable RAM / 0 executable flash bytes**. Actual shell, reminder and meeting-session firmware costs remain TBD; durable reminders/transcripts/notes live on the phone/backend. The onboard BLE capability does not make its stack/queues free. A future ring has a separate accessory RAM/flash/battery ledger with limit/use TBD; its glasses-side integration stays inside the existing glasses caps.

## Counting rules

| Item | Count |
| --- | --- |
| Repeated sequential calls | Reuse stack/storage; do not multiply by lifetime call count |
| Overlapping calls | Peak call-chain use; fit within reserved thread/interrupt stacks |
| Buffer or queue | Full capacity × simultaneous instances, plus metadata/alignment |
| Reserved stack or heap pool | Count once; allocations inside it are not extra |
| Same code on two MCUs | Count emitted code in both images |
| Initialized writable data | RAM storage + flash initialization image |
| Flash total | Programmed images/assets + layout/OTA reservations; report occupied and reserved separately |
| Physical limits | Check each MCU and internal RAM/PSRAM/DMA region as well as the total |

## Measurement log

| Date | Board / build + config | RAM before → after | Flash before → after | Peak stack / heap | Evidence |
| --- | --- | ---: | ---: | ---: | --- |
| — | No target baseline yet | TBD | TBD | TBD | — |

Use target map/size reports and runtime high-water measurements. Keep build/config identifiers with each result; update these tables per method. [Zephyr size tools](https://docs.zephyrproject.org/latest/develop/optimizations/tools.html).

## Pixel setter — source-reviewed; user reports tests passing

| Item | Bytes / work | Basis |
| --- | ---: | --- |
| New persistent RAM / owned heap / DMA | 0 / 0 / 0 | Borrows existing descriptor/pixels |
| Existing logical screen storage | 28,000 | Reused; do not allocate/count again per pixel |
| Named local objects | 9 estimated on 32-bit target | 2 size_t + 1 uint8_t; not measured stack size |
| Full active stack / retained flash code | TBD / TBD | Target toolchain and map/high-water evidence needed |
| Successful call | One pixel byte read/modified; O(1) | No frame copy, allocation or display transfer |

Initialized, cleared storage remains caller-owned for the entire call; dimensions/stride stay unchanged and access is serialized. Source-defined working format: row-packed MSB first, 1 on / 0 off. No automatic continuous call schedule: invoke for requested drawing; workload timing remains unmeasured. Failure returns without pixel writes. Method and header are now implemented; actual retained target code and stack costs remain unmeasured.

| New pixel-test storage | Host bytes | Added shipping RAM / flash |
| --- | ---: | ---: |
| Corner-test backing array | 28,002 | 0 / 0 |
| Maximum-width backing array | 8,194 | 0 / 0 |
| Other pixel-case storage / total stack / executable growth | TBD | 0 / 0 |

Cases execute sequentially and reuse stack capacity; do not sum their backing arrays. Largest new array is smaller than the existing 32,002-byte clear-test array. This does not measure actual host or target peak stack. Eight cases added; user reports all 48 suite cases green. No new target memory or binary-size measurement supplied.

## September 13 texture ownership — user reports tests passing

| Addition | Laptop bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| One texture handle in preview | +8 estimated; descriptor 16 → 24 | 0 / 0 |
| Main named objects after header change | 24 descriptor + 4 status = 28 estimated | 0 / 0 |
| New pixel storage allocated by this cleanup step | 0 | 0 / 0 |
| Future streaming RGBA plane | 640 × 350 × 4 = 896,000 logical bytes | 0 / 0 |
| SDL pitch padding, driver/GPU copies, code and total stack | TBD | 0 / 0 |

User added the third handle and fixed its semicolon; inspected in source. The resulting descriptor is estimated at 24 bytes on this Mac, not yet measured. Preview will own the texture for one successful initialization lifetime, reused across frames, released before renderer destruction. Pointer is cleared after release; null fields are skipped. No new local buffers, allocation or framebuffer copies in shutdown; backend cleanup work/stack is unmeasured. The future logical texture plane is the previously planned 896,000-byte plane, not an additional second conversion buffer. Source bits remain caller-owned and unchanged by presentation.

| Texture-test addition | Host bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| Fake texture identity token | 4 estimated | 0 / 0 |
| Real test texture logical pixels | 1 × 1 × 4 = 4 | 0 / 0 |
| Real test SDL/driver allocation, emitted code and stack | TBD | 0 / 0 |

The real test owns one tiny texture through its preview descriptor; cleanup releases it before the renderer. The fake token is static and owns no SDL allocation. The 640 × 350 texture is still future init work. User reports all 50 tests green; no revised binary-size or runtime memory measurements supplied.

## Texture initialization — source implemented; CTest pass supplied

| Addition per live preview | Laptop bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| RGBA streaming texture logical pixel plane | 640 × 350 × 4 = 896,000 | 0 / 0 |
| Additional owned CPU conversion array | 0 | 0 / 0 |
| Additional descriptor fields beyond cleanup lesson | 0 | 0 / 0 |
| Pitch padding, SDL/GPU copies, code and stack | TBD | 0 / 0 |

This is the previously budgeted texture plane, counted once, not another image. SDL allocates during init; preview owns the handle until shutdown and reuses the allocation across frames. New creation/scale/blend failures log then release all initialized resources. Scale/blend setup adds no project-owned buffer; internal overhead is unmeasured. The source framebuffer remains a separate future 28,000-byte host allocation. Zero new named locals in init is not a claim of zero stack or executable growth. Implementation is present; user supplied a passing four-executable CTest summary. No new memory measurements exist.

| Init-test update | Host cost | Added glasses RAM / flash |
| --- | ---: | ---: |
| Real init-owned texture logical plane | 896,000 bytes per live preview | 0 / 0 |
| Extra manually created texture in cleanup test | Removed | 0 / 0 |
| Main fake texture identity token | +4 bytes estimated | 0 / 0 |
| Reuse-test descriptors | 7 × 24 = 168 bytes estimated; previously 72 | 0 / 0 |
| Full host stack, SDL/driver allocations and new binaries | TBD | 0 / 0 |

The real integration test now uses the same full-size texture allocated by init rather than replacing its handle with a second tiny texture. Sequential sessions release before reinitialization. No separate CPU conversion array was added; logical plane is counted once and SDL backing copies/padding remain unmeasured. Existing tiny-texture figures above describe the previous cleanup-only test.

## Framebuffer presentation — source corrected, test execution pending

| Per call / live allocation | Laptop bytes / work | Added glasses RAM / flash |
| --- | ---: | ---: |
| New owned static / heap / conversion buffer | 0 / 0 / 0 | 0 / 0 |
| Existing logical RGBA texture plane | 896,000 reused | 0 / 0 |
| Caller source at stride 80 | 28,000 borrowed; main allocation still pending | 0 / 0 |
| Named local objects, 64-bit Mac ABI estimate | 50; actual stack including callees TBD | 0 / 0 |
| Logical texture bytes written per presentation | 896,000 | 0 / 0 |
| Pixel iterations | 640 × 350 = 224,000; O(width × height) | — |
| SDL lock/upload/draw overhead, code and runtime stack | TBD | 0 / 0 |

Borrow source for the complete call without concurrent mutation; borrow SDL lock pointer only until unlock. Every valid pixel must be rewritten; destination pitch padding is not image data and stays untouched. Source stays unchanged on every return. A rendering failure after unlock can leave the texture updated; caller retains resources for retry/shutdown. Existing source/texture allocations are counted once; no second staging plane added. Planned calls occur on requested redraws; latency and SDL internal allocation behavior are unmeasured. User implementation now includes all three reviewed corrections; tests await user execution. The estimates above describe the intended corrected method, not verified execution.

## Future physical display — selection pending

| Resource | Glasses bytes | Status |
| --- | ---: | --- |
| One 640 × 350 packed 1-bit framebuffer | ceil(640 / 8) × 350 = 28,000 | Existing design allocation; count once |
| Changing only the emitted monochrome color | +0 framebuffer bytes | Same dimensions and 1-bit representation |
| General row-packed framebuffer | ceil(width × bits_per_pixel / 8) × height | Before extra controller alignment/padding |
| Driver code/constants and SDK additions | TBD flash; RAM if applicable | Exact module/toolchain needed |
| Transfer/DMA/staging buffers and descriptors | TBD RAM | Interface, alignment and lifetime needed |
| Additional framebuffer, if required | TBD RAM | Not assumed or allocated by this plan |
| Driver/task stack and runtime state | TBD RAM | Measure overlapping peak usage |
| SDL texture/conversion infrastructure | 0 on glasses | Host only; 896,000 logical texture bytes is not total SDL memory |

Physical display costs are not yet included in a measured system total. September14: old2 MB RAM cap is superseded; per-chip RAM and flash/update budgets remain pending. Verify the controller before PCB commitment; account for concurrent transfer ownership before allowing framebuffer reuse. See [display integration](../ai/codebase_structure.md#physical-display-integration).

## Presentation tests — host only, unrun

| Added test storage | Host bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| Fake destination, row padding and two guards | (640 × 4 + 16) × 350 + 2 = 901,602 | 0 / 0 |
| Fake padded source and preserved copy | 82 × 350 × 2 = 57,400 | 0 / 0 |
| Real-SDL source buffer | 28,000 | 0 / 0 |
| One live readback surface | Format/pitch dependent; SDL allocation TBD | 0 / 0 |
| Test code, stack and other SDL state | TBD | 0 / 0 |

Fake arrays have static test-process lifetime. Real readback surfaces are released between frames and on failure in teardown; reuse the init-owned texture. Test-only readback is not part of the production presentation path. Measurements remain pending.

## Host main framebuffer wiring — lesson only

| Addition | Laptop bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| Static pixel array, one per process | ((640 + 7) / 8) × 350 = 28,000 | 0 / 0 |
| Local framebuffer descriptor | 24 estimated on 64-bit Mac; sizeof pending | 0 / 0 |
| Local graphics result | 4 estimated; complete stack TBD | 0 / 0 |
| New heap / extra conversion plane | 0 / 0 | 0 / 0 |
| Existing SDL logical texture plane | 896,000 reused | 0 / 0 |
| Combined source plus logical texture pixels | 924,000; excludes SDL overhead | 0 / 0 |
| Host executable, stack and SDL overhead | TBD | 0 / 0 |

This realizes the previously planned host source buffer; do not add another 28,000 bytes to a total already reserving it. Static source storage lives for the process, descriptor for main's call; presentation borrows both synchronously. Initialize, clear and set one pixel once before SDL startup; failures return without owning SDL resources. Render on event-driven redraws, no allocation per frame. This is a host-only lesson, not new target firmware storage or a measured peak.

## Main wiring review and test update

| Item | Host bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| Main static pixel array | 28,000, now implemented; already budgeted above | 0 / 0 |
| Entry fake framebuffer and pixel pointers | 2 × 8 = 16 estimated on 64-bit Mac | 0 / 0 |
| Entry fake graphics failure selector | 1; struct padding/compiler layout TBD | 0 / 0 |
| Additional test-owned pixel buffer | 0; fakes borrow main's array during calls | 0 / 0 |
| New test code and stack | TBD | 0 / 0 |

Entry fakes establish controlled fixtures and inject errors; actual graphics correctness remains covered separately. Fake descriptor pointers are never dereferenced after main returns; repeated-session test retains only the static pixel-array pointer. Host application links actual graphics. Runtime verification of this wiring remains pending user execution.

## framebuffer_draw_hline — proposed method

| Resource / work | Increment | Status |
| --- | ---: | --- |
| Static RAM / heap / new pixel storage | 0 / 0 / 0 bytes | Reuses caller framebuffer |
| Existing source buffer at 640 × 350 | 28,000 bytes, counted once | No change |
| Stack including ABI/callees | TBD bytes | Target compiler measurement needed |
| Emitted code in each linking firmware image | TBD flash bytes | Map/size delta needed |
| Pixel iterations per call | length | O(length); no per-pixel helper call |
| Distinct bytes touched | floor((x + length - 1) / 8) - floor(x / 8) + 1 | Valid nonempty line |

Caller owns initialized live descriptor/storage throughout synchronous call; stable metadata and serialized writes required. All validation precedes writes, so rejected calls preserve storage. No allocation/copy or retained ownership. Intended calls occur while drawing changed HUD content, not on a separate periodic task. CPU time, stack and whole-glasses remaining headroom are unmeasured. Method shown only; not implemented or tested.

## Hline review — source present, tests pending execution

| Item | Bytes / work | Status |
| --- | ---: | --- |
| New product static RAM / heap | 0 / 0 | Reuses framebuffer |
| Product code / stack | TBD / TBD | Target measurement pending |
| Small-span test storage + expected bytes | 16 + 16 = 32 | Automatic, per iteration; reused |
| Full-screen test storage | 28,002 | Host-only automatic storage |
| Maximum-width test storage | 8,194 | Separate sequential test |
| Added glasses RAM / flash from tests | 0 / 0 | Host-only |

Tests run sequentially; do not sum their local arrays as simultaneous storage. These are source counts, not measured test stack totals. Translation font scope is now basic English alphabet initially; no font selected or allocation added.

## Vertical line and rectangle outline — proposed batch

| Method | New static / heap bytes | Pixel work | Stack / flash bytes |
| --- | ---: | --- | --- |
| framebuffer_draw_vline | 0 / 0 | length | TBD / TBD |
| framebuffer_draw_rect | 0 / 0 | width when height=1; otherwise 2×width + (height-2)×min(width,2) | TBD / TBD |

Both borrow existing initialized storage synchronously; no retained ownership or allocation. Validate complete geometry/capacity before writes. Rectangle calls existing hline/new vline with nonoverlapping edges; stack peak includes rectangle plus one active helper, not all sequential helper frames summed. Shared hline code is counted once per image. Target build/stack measurements remain pending, current framebuffer unchanged at 28,000 bytes for 640×350. User-reported hline suite green; this new batch is shown only.

## Vertical-line / rectangle test addition — unrun

| Test storage | Host bytes | Added glasses RAM / flash |
| --- | ---: | ---: |
| Maximum-height guarded array, static | 65,537 | 0 / 0 |
| Full-screen guarded array, automatic | 28,002 | 0 / 0 |
| Maximum-width guarded array, automatic | 8,194 | 0 / 0 |
| Small geometry actual + expected arrays | 20 + 20 = 40 | 0 / 0 |
| Invalid-input actual + expected arrays per test | 8 + 8 = 16 | 0 / 0 |
| Complete host stack and test code | TBD | 0 / 0 |

Automatic arrays belong to separate sequential cases; maximum-height static storage remains resident for the test process and overlaps active stack. Production methods add no static/heap allocation; emitted code and call-stack costs still await target measurement. Implementations source-reviewed, new tests not executed.

## framebuffer_fill_rect — proposed

| Resource / work | Increment | Status |
| --- | ---: | --- |
| Static RAM / heap / new pixel storage | 0 / 0 / 0 bytes | Reuses existing framebuffer |
| Pixel operations | width × height | Existing hline implementation |
| Horizontal helper calls | height | One per row |
| Stack / emitted flash code | TBD / TBD bytes | Target measurement required |

Caller retains stable initialized descriptor/storage; no concurrent modification. All input validation before writes. Existing hline code counted once per image; peak call stack is fill plus one active hline, not all rows summed. Rectangular clearing uses on=false; source allocation remains 28,000 bytes at 640×350. Shown only, not implemented/tested; whole-glasses headroom remains unmeasured.

## Fill tests — written, unrun

| Addition | Host bytes | Glasses RAM / flash |
| --- | ---: | ---: |
| Max-dimension test static array | 65,537 | 0 / 0 |
| Full-screen test automatic array | 28,002 | 0 / 0 |
| Shared small-shape actual/expected arrays | 40 per active helper call | 0 / 0 |
| Invalid-input arrays | 16 per test | 0 / 0 |
| Actual code/stack totals | TBD | 0 / 0 |

New static test array overlaps the existing max-height static test allocation; automatic arrays in separate cases are sequential. Production fill still adds zero static/heap storage and borrows the existing buffer. Target stack/code size remain unmeasured; implementation source-reviewed only.

## framebuffer_draw_bitmap — proposed

| Resource / work | Bytes / work | Status |
| --- | ---: | --- |
| New owned static / heap / screen storage | 0 / 0 / 0 | Synchronous borrowing |
| Caller bitmap bytes | ceil(width / 8) × height | Asset/storage budget separate |
| Example 8×8 monochrome asset | 8 | Illustrative, not added |
| Existing 640×350 framebuffer | 28,000 | Reused, counted once |
| Pixel operations | width × height | O(area) |
| Method stack / emitted flash | TBD / TBD | Target build needed |

Source must not overlap destination storage and must remain readable/stable during the call; no retained pointer or full-image copy. Source padding ignored, outside destination bits preserved, opaque set/clear. Constant assets may reside in flash depending on target placement; confirm map rather than assume RAM cost. No actual asset included in this lesson.

## Bitmap tests — written, unrun

| Test storage | Host bytes | Glasses RAM / flash |
| --- | ---: | ---: |
| Maximum-dimension static source + destination | 65,535 + 65,537 = 131,072 | 0 / 0 |
| Alignment source + preserved source + destination + expected | 11 + 11 + 23 + 23 = 68 | 0 / 0 |
| Full test code/stack overhead | TBD | 0 / 0 |

Static arrays overlap other resident test arrays; automatic scratch reused by sequential iterations. No product memory changes. Bitmap source remains uncorrected at review; no test execution evidence.

## Font descriptor and lookup — proposed

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Printable ASCII8×8 bitmap set | 95 × 8 = 760 | Proposed, not imported |
| One bitmap_font descriptor | 12 typical32-bit / 24 typical64-bit | ABI estimates; verify sizeof/map |
| font_get_glyph new owned static / heap / copies | 0 / 0 / 0 | Borrowed source pointer |
| Caller output pointer | 4 typical32-bit / 8 typical64-bit | Storage lifetime chosen by caller |
| Lookup work | O(1) | Direct offset, no search |
| Method code / complete stack | TBD / TBD | Target measurement pending |

Font contains equal-sized glyphs with row stride ceil(width/8); glyph bytes=stride×height. Whole-font capacity checked before pointer arithmetic. Caller supplies independent writable output pointer, receives NULL on failure, keeps font bytes alive while using success pointer. Const placement in flash must be verified; descriptor/asset may incur RAM depending on target link/load model. Existing framebuffer unchanged. No asset/code implemented or target headroom measured in this lesson.

## Font tests — authored, unrun

| Test storage | Host bytes | Glasses RAM / flash |
| --- | ---: | ---: |
| Maximum glyph-size constant fixture | 16,320 | 0 / 0 |
| Full-code-range local fixture | 256 | 0 / 0 |
| Padded glyph data + preserved copy | 20 + 20 = 40 | 0 / 0 |
| Other descriptors/pointers/stack and emitted code | TBD | 0 / 0 |

Separate automatic fixtures are sequential; static constant fixture remains resident. Actual font implementation present but not linked into firmware; no font asset imported. Lookup target code/stack and descriptor placement remain unmeasured.

## text_draw_char — proposed

| Item | Increment | Status |
| --- | ---: | --- |
| Owned static / heap / glyph-copy buffer | 0 / 0 / 0 bytes | Borrowed font bitmap |
| Font asset | 0 added in this lesson | Actual asset still pending |
| Pixel work | font width × height | Existing bitmap renderer |
| Method flash / complete stack | TBD / TBD | Target measurement pending |

Glyph pointer stays within font storage; font bytes must not overlap framebuffer, remain readable/stable and outlive draw. Caller retains descriptor/storage ownership. Peak stack includes text plus currently active lookup or bitmap helper, not both sequential helpers summed. Font/bitmap code shared per image, framebuffer unchanged. No fallback glyph allocation; errors propagate without writes under valid ownership contracts.

## Character test wiring — unrun

| Test item | Host bytes | Glasses RAM / flash |
| --- | ---: | ---: |
| Shared two-glyph constant fixture | 4 | 0 / 0 |
| Unaligned destination + expected + font copy | 14 + 14 + 4 = 32 | 0 / 0 |
| Odd-width glyph + destination + expected | 4 + 8 + 8 = 20 | 0 / 0 |
| Test descriptors, stack and code | TBD | 0 / 0 |

Host-only tests link actual text/font/framebuffer code. No product font asset or new screen storage. text_draw_char implementation now source-reviewed, target code/stack remains unmeasured. Fixtures in sequential tests do not sum as simultaneous automatic storage.

## Printable ASCII asset — shown only

| Object | Bytes | Status |
| --- | ---: | --- |
| Flat constant pixels | 760 | Converted payload count verified, not target-built |
| Constant bitmap_font | 12 typical32-bit / 24 typical64-bit | ABI estimate |
| Logical asset + descriptor | 772 typical32-bit / 784 typical64-bit | Excludes alignment/link overhead |
| New heap / runtime conversion | 0 / 0 | Preconverted data |

Const placement/possible RAM load remains target-map dependent. Static lifetime, single definition, borrowed via font lookup. Conversion SHA256 f5ed4e3cc75031fe0feefca2efbe7b11ddac82d89edb52ff3b1f79ba66194bb5. No binary memory totals measured.

## Asset source verification and host tests

760 font pixel bytes and converted SHA256 verified against user source; public descriptor12/24-byte ABI estimate remains unmeasured. Host glass_font now includes asset source; firmware build unchanged. Tests reuse actual const asset, with32 bytes of representative glyph fixtures and20 bytes of real-draw actual/expected storage, plus unmeasured descriptors/stack/code. Tests add0 glasses RAM/flash; no project builds or runtime measurements performed.

### Proposed text_measure_string

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Caller-owned text_metrics | 4 per instance (two uint16_t fields) | Logical member total; confirm sizeof on target |
| New heap / persistent module buffers | 0 | Design |
| Input text / font | Borrowed, no copy | Do not double-count existing storage |
| Code / peak call stack | Unmeasured | Includes overlapping font_get_glyph call |
| Work per call | O(length) | Only on measurement/layout request |

### Proposed text_draw_string

| Item | Bytes / work | Status |
| --- | ---: | --- |
| New heap / persistent buffers | 0 | Design |
| Local metrics members | 4 | Part of stack, not additional to stack reservation |
| Font / input / framebuffer | Existing borrowed storage | No copy; input must not overlap destination |
| Code / peak call stack | Unmeasured | Account for deeper measurement or character/bitmap call path |
| Work per call | O(length × glyph width × glyph height) | Validate first, then draw on content change |

### Proposed text_next_line

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Caller text_line members | 3 × sizeof(size_t):12 target32 /24 host64 | Verify target sizeof |
| Heap / persistent module buffers / input copies | 0 | Design |
| Code / peak stack | Unmeasured | Includes overlapping font_get_glyph call; locals belong to reserved stack |
| Work | O(examined bytes) | Leading spaces plus at most cell capacity+1 lookahead |

### Proposed text_measure_wrapped

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Caller text_wrapped_metrics members | 6 (three uint16_t) | Verify target sizeof |
| New heap / persistent buffers / input copies | 0 | Design |
| Local result / text_line members | 6 + 3*sizeof(size_t) | Included in stack reservation; not separate RAM allocations |
| Code / peak stack | Unmeasured | Includes next_line -> font_get_glyph overlap |
| Work | Repeated bounded line scans | Some bytes rescanned at word boundaries; no stored line array |

### Proposed text_draw_wrapped

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Caller text_box members | 8 (four uint16_t) | Confirm target sizeof |
| Heap / persistent buffers / copied input / line arrays | 0 | Design |
| Code / peak stack | Unmeasured | Includes deepest measurement or drawing call chain; do not sum sequential paths |
| Existing framebuffer / font | Reused | No extra instance |
| Work | Full measurement then line scans and glyph drawing | On content/layout change, not mandated every frame |

### Proposed multiline host preview sample

| Item | Bytes | Scope |
| --- | ---: | --- |
| HELLO WORLD THIS IS GLASS plus terminator | 26 | Host constant data; replaces6-byte HELLO literal |
| Local text_box members | 8 | Host stack, actual frame size unmeasured |
| Additional framebuffer / heap | 0 | Existing storage reused |
| Added glasses storage from host sample | 0 | Host-only entry point |

### Proposed horizontal alignment

| Item | Added cost | Status |
| --- | ---: | --- |
| Heap / persistent buffers / font assets | 0 bytes | Reuse current renderer |
| Enum argument / automatic offsets | ABI/compiler dependent | Part of peak stack/register use; unmeasured |
| Code | Unmeasured | Validate mode and calculate per-line offset |
| Work | O(1) extra per line | No extra text scan |

### Proposed text_page result

| Item | Bytes | Status |
| --- | ---: | --- |
| consumed plus wrapped metrics members | sizeof(size_t)+6 | Logical members |
| Typical32-bit struct including padding | 12 | Estimate; target sizeof pending |
| Typical64-bit host struct including padding | 16 | Estimate; sizeof pending |
| Heap / copied text / per-page framebuffer | 0 | Design |
| Measurement code / peak stack | Unmeasured | Source pending |

### Proposed text_draw_page

| Item | Bytes / work | Status |
| --- | ---: | --- |
| New heap / framebuffer / copied text | 0 | Reuse existing data |
| Caller page result | Typically12 target32 /16 host64 | Existing result type; confirm sizeof |
| Local page result | Typically12 target32 /16 host64 | Within reserved stack, not extra pool |
| Code / peak stack | Unmeasured | Measure deeper of page measurement / wrapped rendering call paths |
| Work | Page selection plus wrapped prefix measurement/drawing | Extra bounded scans; benchmark before optimizing |

### Proposed first-page host preview

| Item | Added bytes | Status |
| --- | ---: | --- |
| Local text_page result | Typically16 on64-bit host | Stack; sizeof/frame unmeasured |
| Message / text_box / framebuffer | 0 additional | Existing objects reused; box height changes |
| Heap / added glasses allocations | 0 | Host-only sample |

### Proposed input_action declaration

| Item | Added bytes | Status |
| --- | ---: | --- |
| Enum declaration alone | 0 RAM /0 executable or asset bytes | No object/function defined |
| Future stored enum/action | ABI dependent | Measure when an instance exists |
| Queue / heap / task stack | 0 | None introduced |

### Proposed text_pager state

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Pager object typical32-bit ABI | 36 | Estimate including padding and embedded page; sizeof pending |
| Pager object typical64-bit ABI | 56 | Estimate including padding and embedded page; sizeof pending |
| Heap / copied text / page history | 0 | Borrow stable inputs, no growing history |
| Next work | One page measurement | Planned |
| Back work | Rescan preceding pages | Planned fixed-storage tradeoff; benchmark bounded content |
| Code / peak stack | Unmeasured | Source pending |

### Proposed text_pager_init

| Item | Added cost | Status |
| --- | ---: | --- |
| Persistent storage | Existing caller pager only | No additional instance retained |
| Heap / copied text or font | 0 bytes | Borrowed for pager lifetime |
| Local text_page members | sizeof(size_t)+6 | Stack; padding/compound assignment temporaries compiler dependent |
| Compiled code / peak stack | Unmeasured | Includes page measurement and glyph lookup call chain |
| Work | Measure first page | On initialization or content/layout replacement |

### Proposed text_pager_next

| Item | Added cost | Status |
| --- | ---: | --- |
| Persistent state / heap / text copies | 0 bytes | Existing pager reused |
| Local next-page result | Typically12 target32 /16 host64 | Within reserved stack; sizeof pending |
| Code / peak stack | Unmeasured | Includes measure_page call chain |
| Work | One next-page measurement; endpoint O(1) | On Next action |

### Proposed text_pager_back

| Item | Added cost | Status |
| --- | ---: | --- |
| Persistent storage / heap / page history | 0 bytes | Rescan using existing pager config |
| Local measured page | Typically12 target32 /16 host64 | Within reserved stack; target sizeof pending |
| Code / peak stack | Unmeasured | Includes measure_page call chain |
| Work | Scan pages before current offset | First-page no-op O(1); measure latency for bounded real content |

### Implemented preview_input_action (host only; runtime verification pending)

| Item | Added cost | Status |
| --- | ---: | --- |
| Glasses RAM / flash | 0 bytes | SDL adapter excluded from firmware |
| Heap / event queue / retained state | 0 bytes | Borrows one caller-supplied event, writes one action |
| Host code / stack | Unmeasured | Constant bounded translation, no SDL runtime calls |

### Implemented host paging integration (runtime verification pending)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Added glasses RAM / flash | 0 | Preview-only integration |
| Existing packed framebuffer | 28,000 | Reused, no second buffer |
| Pager in host main | 56 | Typical 64-bit layout estimate; includes current page metadata |
| Poll event scratch | sizeof(SDL_Event) | Existing per-call storage reused |
| New heap / text copy / page history | 0 | Borrowed static text and font |
| Control locals / nested stack / emitted code | Unmeasured | Compiler/build dependent |
| Next work | Next-page scan | Existing pager method |
| Back work | Scan from paragraph start | Existing pager method, no history allocation |
| Pixel rebuild | On initial frame or changed page | Existing buffer cleared and drawn; presentation also follows other event batches |

### Implemented glass_clock_init (host suite user-reported green)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Two uint64_t fields | 16 | Exact on supported 8-bit-byte targets |
| bool is_set | 1 | Typical; confirm sizeof(bool) |
| Clock object including alignment | 20 or24 | Typical ABI estimates; confirm sizeof(struct glass_clock) |
| Heap / module globals | 0 | Caller owns and reuses one object |
| Added buffers / dependencies | 0 | No platform calls |
| Code / peak stack | Unmeasured | Includes compiler handling of compound assignment |
| Work / frequency | O(1), init or reset | No work per frame in this method |

### Implemented glass_clock_set (host suite user-reported green)

| Item | Added bytes / work | Status |
| --- | ---: | --- |
| Retained RAM | 0 | Reuses existing caller-owned clock |
| Heap / buffers / dependencies | 0 | Values supplied by caller |
| Code / peak stack | Unmeasured | Includes parameters and compiler-generated assignment |
| Work / frequency | O(1), on synchronization | No loop or time conversion |

### Implemented glass_clock_get (host suite user-reported green)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Added retained RAM / heap | 0 | Reads existing clock |
| Caller-owned result | 8 | One reusable uint64_t; storage class chosen by caller |
| Local elapsed-seconds value | 8 logical | Compiler may keep in register; not measured stack |
| Code / peak stack | Unmeasured | Includes 64-bit arithmetic and any target compiler helpers |
| Work / frequency | O(1), when time is needed | No ticking thread, sleep or allocation |

### Implemented glass_clock_ms_until_next_second (host suite user-reported green)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Added retained RAM / heap | 0 | Reads existing clock |
| Caller-owned delay output | 4 | Reusable uint32_t |
| Local values | 8 + 4 + sizeof(int) | Current seconds, delay, result; not a measured stack total |
| Code / peak stack | Unmeasured | Includes nested glass_clock_get and target arithmetic helpers |
| Work / frequency | O(1), before a clock wait | No loops or new runtime dependency |

### Implemented preview_wait (host only; suite user-reported green)

| Item | Added bytes / work | Status |
| --- | ---: | --- |
| Glasses RAM / flash | 0 | SDL adapter excluded from firmware |
| Own retained state / heap / event copy | 0 | Leaves input in SDL's existing queue |
| Local error pointer | sizeof(const char *) | Borrowed only while reporting failure |
| Host code / stack / SDL internals | Unmeasured | Existing SDL dependency; OS wait may exceed requested timeout |

### Implemented clock_text_format (host suite user-reported green)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Caller-owned output | 6 maximum | H:MM/HH:MM plus NUL; reused per update |
| New retained state / heap | 0 | No globals, copies or allocation |
| Local required-size / index | 2 × sizeof(size_t) logical | Registers/stack depend on compiler |
| Code / peak stack | Unmeasured | Fixed digit conversion; no printf or locale dependency |
| Work / frequency | O(1), at most6 writes | Format on displayed minute or clock-setting change |

### Implemented status_bar_draw_clock (host suite user-reported green)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Local formatted text | 6 | Per call, borrowed by renderer during call only |
| Retained RAM / heap | 0 added | Uses existing framebuffer and shared font |
| Font asset | 0 added | Reuses760-byte font_8x8 pixels already counted |
| Pixel area rewritten | 40 × 8 = 320 pixels | Slot484,20; neighboring bits unchanged |
| Code / peak stack | Unmeasured | Includes nested format/text/font/framebuffer calls |
| Work / frequency | 5 glyph cells per update | Draw when clock text or screen contents change |

### Implemented preview main clock integration (preview user-reported working)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| New persistent RAM / heap / framebuffer | 0 | Reuses main's existing framebuffer and result variable |
| Clock local text | 6 per call, already counted above | Same status_bar_draw_clock call chain; do not add a second buffer |
| Work per rebuilt frame | 5 glyphs / 320 pixels added | Initial frame and page changes; idle cycles reuse pixels |
| Host code / diagnostic storage / peak stack | Unmeasured | Host app now links existing clock drawing modules |
| Glasses image change from preview integration | 0 | Host main and test wiring are excluded from firmware |

### Implemented preview_get_local_time (host only; suite user-reported green)

| Item | Bytes | Status |
| --- | ---: | --- |
| Caller output storage | 2 | Two separate writable uint8_t values, reused by caller |
| Local SDL_Time | 8 | Per call |
| Local SDL_DateTime | 9 × sizeof(int) = 36 on Mac ABI | Per call; SDL header has nine int fields |
| New application retained RAM / heap | 0 | No caching or allocation in adapter |
| Host code / full stack / SDL and OS internals | Unmeasured | Local44-byte payload is not total stack usage |
| Shipping glasses RAM / flash | 0 | Host adapter excluded from firmware |

One system-time read and one local-time conversion per successful call. Main-loop call frequency remains pending integration; no busy polling.

### Implemented live-time integration in preview main (minute rollover user-confirmed)

| Item | Bytes / work | Status |
| --- | ---: | --- |
| Cached displayed hour/minute | 2 | Automatic storage for main session |
| Sampled hour/minute | 2 | Automatic storage per idle batch |
| New heap / framebuffer | 0 | Existing buffers reused |
| Adapter local payload | 44 on Mac ABI, already counted above | Nested call; not a second adapter allocation |
| Requested idle wait | 1,000 ms | Input can wake early; OS scheduling may delay wake |
| Pixel redraw | Initial frame, changed hour/minute or page | Full existing frame cleared and rebuilt |
| Host presentation | Each idle batch/wake | Includes unchanged frames; optimization pending |
| Code / total stack / library internals | Unmeasured | Four added logical byte variables do not equal total stack growth |
| Shipping glasses RAM / flash | 0 added | Integration is host-only |

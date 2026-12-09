# Project context and references

Reviewed September 7, 2026. This note keeps earlier decisions available without relying on an assistant remembering a different chat. The user's latest instructions override older plans, examples, and assistant suggestions.

For current implementation status and the next step, use [the AI handoff](../ai/README.md); portable working rules live in [hardware/AGENTS.md](../../AGENTS.md). This file retains reference/history context.

## Current decisions

- Latest workflow/UI clarification: build/flash once the framebuffer screen is ready for laptop virtual-display testing; continue portable function lessons and source reviews meanwhile. Runtime checks remain pending. Design our own HUD; Even G2 is a physical-frame reference only, and the user dislikes its HUD layout.
- Latest product priority: attractive, discreet everyday glasses resembling Even G2 first, with low battery consumption and useful tasks such as recipes. Streaming video is desirable but not specified; older exclusions are historical. See [product direction and chip comparison](../ai/product_direction.md) for verified sources, unresolved requirements and the distinction between prototype ESP32-S3 and production silicon.
- Glasses are a small HUD, communication endpoint, input/sensor capture device, and local power/state controller. Phone/backend own recognition, translation, routing, search, AI, and their large models/history.
- The current prototype uses the XIAO ESP32-S3 Sense for microphone/camera and the ESP32-S3 DevKit N16R8 for HUD/global state, with a replaceable wired `sensor_link`. The HUD owns one outward BLE connection. Production processor selection remains open; the current two-board choice is already established.
- No physical display was available in the earlier setup. Start with a 640 × 350, 1-bit framebuffer. The ESP32 renders it; the Mac emulator displays those exact pixels. A host build of the same C renderer is useful for tests, but a separate redraw of phone commands does not prove the ESP32 display path. Blue simulator pixels do not lock the eventual optical emitter color.
- The intended layering is `apps → services → drivers/Zephyr → hardware`, with portable graphics/protocol/types in `lib`. Apps compose services; drivers do not call services. Keep pin/peripheral configuration in Devicetree/Kconfig/adapters. Introduce structure when real code needs it; do not create a framework of empty modules or a thread per method.
- The onboard microphone/caption/ACK path worked historically under ESP-IDF. The later reset to a Zephyr scaffold means that old device result does not demonstrate the current firmware path. Preserve the onboard microphone requirement; laptop audio is not a substitute.
- Current limits are 2,000,000 bytes RAM and 2,000,000 bytes flash across the glasses. Older 1/4/8 MB discussions and development-board capacities do not override them. See [the memory ledger](memory_calculations.md).
- HUD first; no Wednesday deadline. Required scope includes transcription, OCR at 2 FPS while active, translation, directions, and assistant/Google search. Earlier camera-burst ideas remain context; do not silently turn this into always-on recording or retain every captured frame.
- The user adds code. Requirements first, one complete method at a time, then explanation/resource costs and review. Preserve single-line calls/signatures; more than seven parameters may use two balanced lines. Same-line braces, four spaces, a blank line after the opening brace, existing pointer spacing, simple inline comments, explicit Boolean comparisons. Provide source provenance and a brief call flow when useful. No assistant builds, flashes, or device sessions unless requested. Use logs for bring-up status; old blinky/LED-strip experiments are not product dependencies.

## Local documents and chat coverage

Read the workspace `AGENTS.md`, parent README, hardware README, `docs/ai/development_plan.md`, the complete `docs/ai/v0_ideation1.md`, the complete `docs/ai/todo.md`, the previously empty personal README, and the old blinky README. Generated build/cache text is build evidence, not a new product plan.

Reviewed the available project-chat history for **Rebuild smart glasses architecture** (`01a028da-cdc0-7b90-9309-2b9ab812750c`, 109 returned turns) and **Fix west workspace setup** (`01a05bcf-9d30-7d41-b9b4-b2905344d864`, 16 returned turns), plus the current **Inspect codebase** discussion. The other returned project chat contained an unrelated application screenshot. Also read the explicitly referenced **Smart Glasses Architecture** ChatGPT conversation (`6a896b68-eb1c-83e8-896d-87e61853baa8`, 15 returned turns).

The earlier architecture conversation refers to an `optical_waveguide.md` generated attachment. Its full attachment contents were not available in the local document inventory or returned chat text. The visible discussion and local architecture document were reviewed; the missing attachment is not claimed as read. Old screenshots and missing attachment bodies are not current hardware measurements.

The previous plan review used local files but had not revisited all these chats/videos. This review recovered the context and corrected the plan accordingly.

## Videos selected in the earlier chats

| Reference | Review status | Application here |
| --- | --- | --- |
| [Zephyr/STM32 setup, Part 1](https://www.youtube.com/watch?v=hkYtD_JjzIY) | Full available English transcript reviewed this session | Understand the environment, west, board selection, and a first sample; use the ESP32/macOS setup from matching official docs |
| [ZephyrOS and STM32 for Dummies Part 2 — CMake, Device Tree, and SPI](https://www.youtube.com/watch?v=MeiG3HboXec) | Full available English transcript reviewed this session | Preserve application/service/driver boundaries and learn how configuration and datasheets lead to API calls; verify tutorial code against official APIs |
| [I kept coding until an RTOS was inevitable](https://www.youtube.com/watch?v=i_eU16X67qU) | Full available English transcript reviewed this session | Separate time-sensitive work from blocking transfers, use bounded communication, and account for each thread's stack and synchronization cost |
| [Earlier ESP-IDF blank-project tutorial](https://www.youtube.com/watch?v=oHHOCdmLiII) | Recovered from the older setup chat; not freshly reviewed | Historical ESP-IDF editor setup; not a source for the current Zephyr build configuration |

Transcript review is not a claim that every on-screen code snippet or schematic was visually inspected. Tutorials guide learning; our board documentation, installed SDK headers, and measured behavior determine implementation. No tutorial's STM32 pin assignment, floating-point logging option, or incidental dependency is automatically part of Glass.

## Important documentation

For implementation examples, use [embedded code references](embedded_references.md): Frame, InfiniTime, U8g2, Zephyr, and Nanopb, with exact files/functions and their fit for Glass.

| Source | Use and evidence boundary |
| --- | --- |
| [Zephyr getting started](https://docs.zephyrproject.org/latest/develop/getting_started/index.html) | Explicitly requested in the earlier setup chat; reopened in this review. Use instructions matching the installed revision and macOS environment |
| [Zephyr device-driver model](https://docs.zephyrproject.org/latest/kernel/drivers/index.html) | Reopened for hardware boundaries; portable graphics should not require board-specific APIs |
| [Zephyr footprint tools](https://docs.zephyrproject.org/latest/develop/optimizations/tools.html) and [thread analyzer](https://docs.zephyrproject.org/latest/services/debugging/thread-analyzer.html) | Reopened for the memory ledger; distinguish linked image reports, reservations, runtime usage, and diagnostic overhead |
| [Even community firmware documentation](https://github.com/kalanihelekunihi/evenRealities-openCFW/tree/main/docs) | Explicitly selected in the earlier chat. Revisited its documentation index and methodology, and inspected layout/build references and the opening of its G2 memory map. This is community reconstruction of another product, not a verified Glass BOM or a transferable memory budget |
| [Community methodology](https://github.com/kalanihelekunihi/evenRealities-openCFW/blob/main/docs/methodology.md) | Useful discipline: distinguish artifact-backed claims from unresolved gaps; do not import its firmware-reconstruction procedures as our implementation requirements |
| [Seeed Sense documentation](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) and [microphone guide](https://wiki.seeedstudio.com/xiao_esp32s3_sense_mic/) | Board and onboard-microphone references already used in this task; validate the actual camera revision before capture work |
| [Espressif I2S/PDM documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/i2s.html) | Sensor-path feasibility reference; an ESP-IDF success is not evidence that the corresponding Zephyr PDM driver path exists |

Reopen relevant vendor/API references when implementing that subsystem. Reading an index does not mean every external document linked from it was read; remaining device-specific details must be verified before use.

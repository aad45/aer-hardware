# Product direction and hardware comparison

Updated 2026-09-10. The user is leaning toward STM32N6 as the board direction. Exact board/part, SDK and migration steps remain unselected; no firmware configuration has changed. The expanded component/OS scope and latest ordering are in [system components](system_components.md) and [the development plan](development_plan.md).

## Product priorities

| Priority | Requirement / status |
| --- | --- |
| 1 | Attractive, discreet everyday eyewear, with Even G2 as the visual reference; appearance comes first |
| HUD design | Full original OS interface: clock/home, notifications, launcher, quick settings and app views. User dislikes Even Realities' HUD; Even remains a physical-frame reference only |
| 2 | Comfort and low battery consumption; weight, temple dimensions and runtime targets still need selection |
| 3 | Reliable everyday assistance: recipes, timers/checklists, captions, translation, directions, OCR, assistant/search, reminders and meeting notes |
| Peripheral order | Current Sense has BLE/microphone/camera; no onboard IMU. Keep BLE early, add IMU after core apps, and implement ring pointer last; keyboard/local input supports the initial OS |
| Camera | OCR at 2 FPS while active remains required; video streaming is newly requested as desirable, with direction, duration, resolution and frame rate unresolved |
| Computation | Glasses capture inputs and show a small HUD; phone/backend perform the heavy work |
| Memory | September14: old 2 MB RAM cap superseded. Tentative two chips with roughly4 MB RAM each; exact parts/per-chip budgets TBD. Storage budget unresolved; no new flash capacity specified |
| Hardware direction | STM32N6 is now the user's preferred direction, not a finalized board/part selection. The existing checkout still targets the two ESP32-S3 prototype roles; retain portable module boundaries |

Older statements ruling out continuous streaming are historical: streaming is now under evaluation, not silently excluded or promised. Questions about intended streaming use and desired daily battery duration are pending. Short outward camera sessions are a working recommendation, not an accepted requirement. Video playback on the HUD would require a separate display/codec decision.

## What the reference products actually use

| Platform | Evidence | Implication for Glass |
| --- | --- | --- |
| Ray-Ban Meta | Qualcomm Snapdragon AR1 Gen 1, confirmed by [Meta](https://about.fb.com/news/2023/09/new-ray-ban-meta-smart-glasses/) and [Qualcomm](https://www.qualcomm.com/news/onq/2023/10/qualcomm-and-meta-are-expanding-your-reality-heres-how); not ESP32 | Camera/voice platform with dedicated image processing; selecting it would require separate SDK, supply, board and whole-system budget validation |
| Meta-Bounds / STM32N6 | [ST's customer case study](https://www.st.com/content/st_com/en/about/customer-success-stories/how-meta-bounds-transforms-AR-glasses-with-edge-AI.html) explicitly names STM32N6 and reports roughly 35 g / 10 hours for the glasses | Add N6 to the camera/video shortlist; this is the Meta-Bounds example, not evidence that Ray-Ban Meta uses STM32. Runtime is a case-study claim, not a measured result for our workload |
| Even G2 | [Firsthand community firmware research](https://github.com/AM-Guru/evenRealities-webflasher#current-firmware-model) identifies Apollo510B; the [manufacturer engineering article](https://www.evenrealities.com/en-MC/blogs/even-insider/how-we-rebuilt-g2-from-the-inside-out) describes a processor swap but does not name the part | Treat the exact chip identification as research-derived, not an official Even BOM |
| Ambiq Apollo510B | [Ambiq specifications](https://ambiq.com/product/apollo510b/): Cortex-M55 up to 250 MHz, BLE 5.4, graphics/display support, 4 MB NVM and 3.75 MB RAM | Candidate class for a low-power HUD; these capacities are not G2's measured use or our allowed budget. No integrated Wi-Fi is listed |
| Current ESP32-S3 | [Espressif specifications](https://documentation.espressif.com/esp32_s3_datasheet_en.pdf): dual-core LX7 up to 240 MHz, Wi-Fi and BLE; [video support](https://docs.espressif.com/projects/esp-gmf/en/latest/gmf-framework/gmf-elements/gmf-video.html) uses software H.264 on S3 | Continue learning and testing with it; compare measured complete-device energy before choosing production hardware |

Even lists G2 at **36 g**, with **no camera**, and a **192 mAh / 0.744 Wh** glasses battery. Its two-day claim covers intermittent typical use. Meta lists Gen 2 at up to eight hours typical use with 3K video capture capability. These are different whole-product workloads, not an apples-to-apples chip efficiency benchmark or continuous-streaming runtime. [Even product](https://www.evenrealities.com/smart-glasses), [Even battery](https://support.evenrealities.com/hc/en-us/articles/13499279151375-Battery-Charging), [Meta Gen 2](https://about.fb.com/news/2025/09/ray-ban-meta-gen-2-better-battery-life-video-capture/).

## STM32N6 candidate assessment

For the feature-rich STM32N657, ST lists an 800 MHz Cortex-M55, 600 GOPS NPU, ISP, hardware H.264 encoder and 4.2 MB SRAM. These make it a credible camera/video candidate; they do not establish lower total energy than Ambiq for a simple HUD. Exact variant and encoder operating limits must be selected and verified. [ST part specifications](https://www.st.com/en/microcontrollers-microprocessors/stm32n657l0.html), [datasheet](https://www.st.com/resource/en/datasheet/stm32n657b0.pdf).

| Constraint | N6 implication |
| --- | --- |
| Phone connection | Budget an external radio and its firmware; N6 is not an integrated Wi-Fi/BLE SoC. ST supplies a separate [wireless coprocessor expansion](https://www.st.com/en/evaluation-tools/x-nucleo-67w61m1.html) for N6 and other hosts |
| Stored code | N6 is flashless; account for external program storage, boot requirements and any code copied into RAM. [ST memory guidance](https://wiki.st.com/stm32mcu/wiki/Getting_started_with_External_memory_Manager_and_External_memory_loader) |
| RAM budget | New per-chip and system budgets pending; count code, image buffers and radio-side allocations against actual usable memory. Two chips are not one shared heap |
| Battery / frame | Measure the processor, camera, radio, storage and power circuitry together in the intended enclosure; the case study does not specify enough workload detail to transfer its 10-hour claim |
| Offloading | The NPU is optional value for this project; heavy AI remains on the phone/backend. Benchmark whether local preprocessing saves overall energy before adding it |

The user supplied [ST's Edge AI case study](https://www.st.com/content/st_com/en/st-edge-ai-suite/case-studies/how-ultralight-ar-glasses-are-redefined-with-edge-ai.html), the customer story above, [a YouTube short](https://www.youtube.com/shorts/aVRCzW9WP3Y), and [a third-party processor guide](https://dymesty.com/blogs/articles/smart-glasses-processor-chip-guide). Both ST pages were reviewed. The short could not be retrieved and was not watched; technical conclusions use ST's own documentation rather than the third-party guide. The customer story says “4.2-megabit”; use the datasheet's **4.2 Mbytes** specification for hardware comparison.

Also read the user's [Exploring STM32N6](https://medium.com/@pkusolruangchai/exploring-stm32n6-f41df8e2e516), Phantira Ku, August 28, 2025. Retain it as a learning overview of accelerator offload; ST's specifications support the N657 CPU, memory, ISP, NPU and encoder features. Its general power/concurrency claims are not workload measurements. Parallel engines still require a bounded memory/transfer design; an external radio and program storage remain necessary for our wireless product. The article's camera development module is not a selected wearable camera. Heavy AI offloading remains the project direction.

## Power budget example

Illustration only: use G2's 744 mWh capacity as a reference, with a provisional 20% allowance for unusable capacity, conversion loss and margin: **744 × 0.8 = 595.2 mWh**. This is not our selected battery or a measured efficiency.

| Desired runtime | Maximum average load power with that allowance |
| ---: | ---: |
| 8 h | 74.4 mW |
| 12 h | 49.6 mW |
| 16 h | 37.2 mW |

`Runtime (h) = usable energy (mWh) / average load power (mW)`. Budget the entire glasses: both processors, radios, display/optics electronics, microphones, camera, memory and power circuitry. Record mode power, minutes per day, peak load and start/stop energy; idle specifications alone do not predict daily runtime.

## Recommended operating model

| Mode | Proposed behavior |
| --- | --- |
| Everyday HUD | Short text/icons, content-driven rendering, low-duty communication, sleep unused hardware |
| Recipe assistance | Phone holds the recipe and session; HUD shows current step, quantities and timer; tap/voice advances it |
| Captions / navigation | Activate required capture/location services for the session; communicate bounded updates |
| OCR / visual question | Wake camera on request; 2 FPS OCR during its active session; power down when finished |
| Video exploration | Benchmark short sensor-JPEG streams first; higher-quality sustained video requires an explicit codec/radio/power feasibility decision |

Sensor-generated JPEG can avoid retaining full uncompressed images on the MCU; [Espressif's camera driver](https://github.com/espressif/esp32-camera) documents JPEG capture/streaming and buffer tradeoffs. This does not prove our memory or battery targets. One uncompressed 1280 × 720 RGB565 image alone is **1,843,200 bytes**; two are **3,686,400 bytes**, exceeding the RAM cap before runtime/HUD costs. Encoded image size varies with the scene.

## Effect on the roadmap

- Continue the barebones OS/screen setup first, build the HUD interface on it, then add microphone/camera/BLE and applications. Design/select components and integrate shared services as each implementation needs them; neither upfront planning nor a later second OS phase is required. External IMU and ring follow the apps, ring last. Seeed's [Sense specification](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) confirms BLE and the camera/mic sensor set; firmware support/performance still require validation.
- Continue the one-method-at-a-time framebuffer/HUD work. No source migration or chip replacement is authorized by this comparison.
- September 10 update: test methods incrementally on the laptop, following the user's Miracle Algorithms workflow. Firmware flashing and physical-display verification remain separate. Host success does not establish target RAM/flash or device behavior; keep those measurements pending.
- Move industrial-design feasibility alongside the earliest firmware work: frame silhouette, weight distribution, optical engine, battery volume, antenna placement, prescription fit and heat must be considered together.
- Define streaming use and daily operating time before selecting production silicon. Compare candidates on the same workload and full board-level energy, SDK/driver support, memory use, supply and packaging.
- Validate a recipe-step/timer view with sample data during the HUD milestone; use the same bounded text/view system as the other features.
- The user now expects to use an STM32N6 board and wants to continue portable firmware lessons. Confirm the exact board, SDK, processor count and radio ownership before any board-specific migration; the existing two ESP32 configurations are current checkout state, not a requirement to retain both in the final product.

# Glass system components and OS

Updated September 11, 2026. First complete the existing-method test catch-up and accepted tooling in [development-plan stage 0](development_plan.md#0-testing-foundation-and-existing-methods-first). This is a reference inventory, not a separate planning phase, selected bill of materials or implemented system. Corrected order: barebones OS foundation (current screen/preview and framebuffer work) → HUD interface → microphone → camera → BLE/phone → applications → added IMU → ring last. Design/select each component when its implementation needs it; there is no second OS phase after hardware. The head IMU/ring remain deferred.

## Scope and ownership

The HUD means a complete original glasses interface: clock/home, notifications, launcher, quick settings and application screens. First finish its barebones OS/graphics foundation, then design and implement the interface on it. Build on a supported existing RTOS and add shared services/app lifecycle when needed. Use laptop keyboard/local controls first so ring/IMU hardware does not block the interface.

| Lives on | Responsibilities |
| --- | --- |
| Glasses | Display and shell, local clock/timers, bounded notifications/app state, microphone/camera/IMU capture, input, communication, power, settings and recovery |
| Ring | Input sensing/controls, its radio/firmware, battery and charging; custom versus existing hardware undecided |
| Phone | Connection/session owner, permissions, notification integration, time sync, location/routing, reminder scheduling, durable user data and backend access |
| Backend or capable phone | Transcription, assistant/search, OCR, translation and meeting-note generation; provider/runtime choices remain open |
| Laptop | Development display and capture/gateway tools; outside the wearable budgets |

All requested capabilities remain in scope: HUD/OS, microphone, camera, gyroscope, BLE, ring pointer, transcription, AI assistant invocation/search, OCR at 2 FPS while active, directions, translation, reminders and meeting notes. Preserve the earlier recipe/step/timer use case. Video streaming remains an unquantified desired capability, with feasibility to establish.

## Physical component inventory

Exact parts, quantities and current ownership must be confirmed before a purchasing list.

### What the existing Sense provides

| XIAO ESP32-S3 Sense capability | Manufacturer evidence | Scheduling decision |
| --- | --- | --- |
| BLE | Integrated Bluetooth LE 5.0 | Keep early, after camera bring-up; driver/link performance still needs testing |
| Gyroscope/IMU | No onboard IMU in the standard board's documented sensor set | Add an external module later, after core applications |
| Microphone/camera | Digital microphone and camera on Sense expansion | Keep early; verify camera revision and SDK support |
| Ring pointer | Separate accessory; not supplied by the board | Last feature, explicitly requested by user |
| Physical HUD optics | Not supplied by the Sense | Continue laptop preview and select optics separately |

Verified against [Seeed's specifications](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) and [BLE guide](https://wiki.seeedstudio.com/xiao_esp32s3_bluetooth/). This is board-model evidence, not inspection or runtime testing of the user's physical unit. It does not select which prototype MCU owns the product BLE link.

| Component | Required role | Interface / decision before selection |
| --- | --- | --- |
| Optical engine, lens/combiner and display driver | Readable, discreet HUD | One eye or two, eyebox, focus, prescription fit, brightness, resolution, display format, power and mechanical envelope |
| Main processor and runtime | Render, coordinate services and communicate | STM32N6 remains preferred but provisional; choose exact board/part, supported SDK, boot/storage path and driver support |
| Program storage | Firmware, fonts, assets, settings and update/recovery data | Internal/external flash and execution mode; include every programmed image and code copied into RAM |
| BLE radio, antenna and matching | Phone connection and ring input | Supported roles, concurrent links, bonding, antenna placement and measured payload capacity; radio firmware also counts |
| Microphone(s) and acoustic ports | Speech capture | Digital mic interface, actual speaker scenario, placement/wind noise and DMA support; retain onboard-mic prototype path |
| Camera sensor, lens and capture interface | Text/scene capture | Readable text distance, focus, resolution, JPEG/encoding path, frame sizes, ISP needs, DMA and power switching |
| Six-axis IMU proposal — deferred | Gyroscope plus accelerometer for motion/orientation | External module required; sample rate, FIFO, interrupts, calibration, drift and driver cost; no absolute-position or world-tracking promise |
| Ring controller — last feature | Select/back/scroll and/or pointer input | Interaction model pending; custom/existing ring, input sensor, protocol, radio roles, battery, pairing and disconnect behavior |
| Power subsystem | Wearable operation and charging | Battery, protection, charger/power path, regulators, battery measurement, optional fuel-gauge IC and power switches |
| Timekeeping | Clock, timers and cached reminder deadlines | MCU RTC/low-speed clock and phone time sync; backup behavior and drift; separate RTC chip only if required |
| Local control and feedback | Wake/back/pair/reset and capture/status indication | Button/touch input and indicators; usable recovery when phone/ring is absent |
| Debug, charging and interconnect | Bring-up, update/recovery and physical connectivity | USB/SWD or board equivalent, connectors/flex, any prototype inter-MCU link, enclosure strain relief |
| Optional output/sensing | Spoken replies, tactile feedback, automatic brightness/wear detection | Speaker/amplifier, haptics, ambient-light/proximity sensing only if a concrete experience needs them |

ST's N6 documentation describes external boot/memory interfaces, and ST identifies N6 as flashless. An N6 design also needs a separate wireless solution; its evaluation expansion is a development reference, not a wearable module selection. [N657 specifications](https://www.st.com/en/microcontrollers-microprocessors/stm32n657l0.html), [ST flashless clarification](https://stcommunity.st.com/t5/stm32-mcus-products/stm32n6-with-built-in-flash/td-p/781651), [wireless expansion](https://www.st.com/en/evaluation-tools/x-nucleo-67w61m1.html).

A wearable IMU such as Bosch BMI270 demonstrates the combined accelerometer/gyroscope category; it is not a selected part. Check its driver, configuration storage, interface and measured mode power before adoption. [Bosch specifications](https://www.bosch-sensortec.com/en/products/motion-sensors/imus/bmi270).

## Software components

These are responsibilities, not a request to create a folder, task or thread for each row.

| Component | Owns | Bounded contract needed |
| --- | --- | --- |
| RTOS/platform | Scheduling, timers, synchronization, interrupts and device APIs | Supported pinned SDK; explicit stacks, queues and memory reservations |
| Board adapters | Display, audio, camera, IMU, radio, power, RTC and settings I/O | Capabilities, initialization/errors, async buffer ownership and teardown |
| Graphics | Pixels, one chosen font/glyph set, icons, text layout and presentation | Dimensions, clipping, supported scripts, one-bit format and frame ownership |
| Shell | Home, launcher, notification center, settings and view transitions | One foreground view; overlays, focus and restoration rules |
| Input service | Ring, button/touch and selected IMU actions | Common select/back/scroll/home commands; optional cursor movement; stale input cancellation |
| Time/timer service | Local time, monotonic durations and wake deadlines | Time-sync validity, timezone, clock changes and reconnect behavior |
| Notification service | Bounded inbox, unread state, priorities, dismiss and DND | Maximum count/text bytes, replacement/expiry, supported remote actions and eviction |
| Connection service | Phone/ring discovery, pairing, state and reconnection | Versioned messages, timeouts, bounded fragments/queues and session identity |
| Capture/session service | Microphone and camera use across applications | Shared pools, active-session ownership, start/stop, timestamps and overload policy |
| Motion service | IMU sampling/calibration and selected gestures | Sample rate, FIFO age, thresholds and recentering if a cursor is used |
| Power service | Sleep/wake, brightness, battery state and peripheral duty cycles | Activity/inactivity policy, low-battery behavior and measured mode budgets |
| Settings/update/recovery | Small persistent settings, boot verification, watchdog and recovery | Flash-write limits, atomic updates and explicit firmware/update storage layout |
| App lifecycle | Activate, update, cancel, suspend/resume and close views | Bounded per-app state; resource claims and stale-response rejection |
| Phone/backend adapters | Notifications, STT, AI/search, OCR, routes, translation and durable storage | Replaceable provider interface, errors, latency and cancellation |

Zephyr already supplies kernel services; our existing checkout uses it, but an STM32 board migration still requires exact SDK/driver verification. The plan does not authorize implementing a new kernel. [Zephyr kernel services](https://docs.zephyrproject.org/latest/kernel/services/index.html).

For the first firmware, applications are compiled screens/handlers sharing services and buffers. A launcher does not require a process per app, independent rendering engines, or downloadable application packages. Revisit those capabilities only if required and budgeted.

## Initial OS screen map to design

This is information architecture; no final visual design or optics validation is claimed.

| Surface | Content | Interaction / state |
| --- | --- | --- |
| Home | Clock/date, battery, phone/ring status, next reminder or active-session summary | Wake/home entry; invalid time shown explicitly; idle timeout to select |
| Notification center | Short inbox list, source/time, unread status and detail | Open, scroll, dismiss; full history stays on phone; actions depend on platform support |
| App launcher | Compact list of available experiences | Consistent focus, select and back; no need for an icon-heavy grid |
| Quick settings | Brightness, DND, connection/pairing, capture controls and battery | Clear current values, confirmation of changes and offline behavior |
| Active application | Caption, answer, OCR text, next turn, translation, reminder or note session | Shared typography, scroll/paging, cancel/back and visible capture state |
| System states | First setup, pairing, connection loss, low battery, errors and recovery | Predictable exit/home path; connection failure must not freeze input |

Proposed interaction baseline: select opens, back returns one level, home returns to clock/home, scroll moves focus or content. Implement these through laptop keyboard/local controls first. Ring controls versus cursor remains pending and is deferred to the final feature; no ring or head-motion implementation is required for the core OS. If pointer mode is selected later, define relative versus absolute movement, recentering, click/drag, dead zones and focus visibility before choosing ring sensors.

Define notification interruption rules alongside the screens: bounded transient alerts, no silent replacement of an active session, a way to resume the prior view, and user-controlled DND. Clock/notification timers need scheduled wakeups; the current static preview's indefinite event wait will need a deliberate time/content wake-up path.

## Application dependencies

| Experience | Reuses on glasses | Work/data on phone or backend |
| --- | --- | --- |
| Transcription | Microphone session and caption view | STT, partial/final revisions and transcript history |
| AI assistant/search | Request controls, microphone/STT and answer view | Agent/provider call, actual search, context and source links; spoken playback location undecided |
| OCR, 2 FPS active | Camera session and text view | Image decode/recognition, deduplication and completed-result throughput |
| Directions | Maneuver view, connection and controls | Phone position, route computation, step progression and rerouting |
| Translation | Existing transcript/OCR text and text view | Translation; selected languages determine required local glyphs/layout |
| Reminders | Clock, bounded cached deadlines and alerts | Persistent scheduling, sync, calendar/reminder integration and rescheduling |
| Meeting notes | Existing audio/STT session plus start/pause/finish/status view | Transcript storage, summaries and action items; no full meeting recording/history on glasses |
| Recipe assistance | Shared text/step view, controls and timers | Recipe data and session progression |

Notification access depends on phone platform. Android exposes a notification-listener service with permission and platform restrictions. Apple documents ANCS for Bluetooth accessories; its newer Accessory Notifications framework has deployment/region restrictions. Choose and validate the actual path before promising cross-app notification coverage or actions. [Android API](https://developer.android.com/reference/android/service/notification/NotificationListenerService), [Apple ANCS](https://developer.apple.com/library/archive/documentation/CoreBluetooth/Reference/AppleNotificationCenterServiceSpecification/Specification/Specification.html), [Apple Accessory Notifications](https://developer.apple.com/documentation/accessorynotifications).

## Connection and concurrency design

- The glasses have one owner for radio/connection policy. A phone link plus a direct ring link may mean concurrent central/peripheral roles and two peer connections; the older one-phone-link prototype assumption does not prove this capability.
- Proposed ring path is direct to glasses for responsive local controls; phone-relayed input is an alternative. Select after interaction/protocol and radio-role evidence.
- Keep semantic commands/text over the product phone link. USB export of actual MCU framebuffer bytes remains a separate development check.
- A fast wired prototype does not prove BLE can carry simultaneous microphone audio and camera frames. Measure payload throughput, latency and retransmissions early. Video may need a different transport; no BLE video promise.
- Share capture: captions, assistant requests and meeting notes should subscribe to one owned audio pipeline where concurrency is supported. Define supported simultaneous modes explicitly rather than allocating a separate capture pipeline per app.
- Phone disconnect: local clock/timers, input and cached UI remain usable; remote results become stale/unavailable. Restarted sessions reject replies from older sessions.

## Resource accounting

| Budget / known storage | Bytes | Status |
| --- | ---: | --- |
| Glasses peak RAM ceiling | TBD | Old2 MB cap superseded; tentative two roughly4 MB chips, no selected configuration |
| Glasses flash/storage ceiling | TBD | Old2 MB figure historical/provisional; no new capacity specified |
| Planned 640 × 350 one-bit framebuffer | 28,000 | Calculated, not instantiated |
| Planned device framebuffer descriptor | 16 | Estimated 32-bit ABI; verify on chosen target |
| RTOS, radio, sensors, shell, fonts, queues and apps | TBD | No complete-system measurements |
| Ring RAM/flash and battery | TBD | Separate accessory ledger; no ring limit specified |
| Added executable bytes from this planning update | 0 | Documentation only |

Do not assign invented per-feature byte totals. Before each implementation/dependency choice, account for compiled code/constants, persistent state, peak overlapping stacks and every buffer/queue. Include radio images and sensor configuration blobs; count code copied from flash into RAM in both places. Language/font coverage and firmware update layout can materially change the totals. Maintain the actual ledger in [memory calculations](../personal/memory_calculations.md).

For every physical candidate record part/revision, dimensions, mass, interface/pins, voltage/current by mode, burst current, duty cycle, driver/SDK availability, RAM/flash evidence and source. Compare complete-system energy with a stated daily workload and battery budget.

## Decisions pending

| Decision | Current status |
| --- | --- |
| Ring interaction | Asked but now deferred by user; ring last, no answer required for current core work |
| Display arrangement | Asked: one eye, matching two-eye HUD, or keep undecided; no answer recorded yet |
| First phone platform | Asked: Android, iPhone, or both; no answer recorded yet |
| Hardware inventory | Sense has BLE/microphone/camera, no onboard IMU. Exact camera revision and future add-ons still need confirmation before purchases |
| Final optics and board/SDK | Not selected; STM32N6 is a preference, not a complete BOM |
| Battery/weight/temple envelope | User prioritizes discreet eyewear; numerical targets pending |
| Audio input/output | Wearer versus nearby conversation capture and spoken-reply hardware need a concrete use case |
| Languages, notification limits and supported concurrent modes | Select before allocating fonts, histories and queues |
| Streaming | Direction, resolution, FPS, duration and latency still unspecified |

Next: continue the barebones screen/preview and framebuffer work already underway; review the pending host main when the user adds it. Design home/clock, notifications, launcher and settings as the graphics foundation supports them. Resolve optics and phone platform when their implementations require those choices; they do not block portable screen setup. Follow [the development plan](development_plan.md) and one-method, header-before-source rules.

# Smart Glasses Architecture and V0 Design

> **Latest product clarification — September 7, 2026:** Appearance-first everyday eyewear, inspired by Even G2, takes priority. Video streaming is now desirable but unspecified; older statements excluding it below are historical, not a current prohibition. Production chip choice remains open. Read [product direction](product_direction.md) for the comparison, power implications and pending requirements.

> **Testing update — September 11, 2026:** Complete Unity/CTest setup, host sanitizers, tests for all seven existing framebuffer/preview methods, real-SDL checks and PR automation before new feature work. See stage 0 of [the development plan](development_plan.md); target memory/power/device checks follow at the relevant milestones.

> **Scope update — September 10, 2026:** Start with barebones OS/screen/graphics building blocks, then full HUD interface (clock, notifications, launcher/settings), microphone/camera/BLE and apps for transcription, AI/search, 2 FPS OCR, directions, translation, reminders and meeting notes. Design components as needed within implementation; added IMU follows apps and ring is last. Follow [the development plan](development_plan.md); [system components](system_components.md) is a reference inventory. No separate upfront design phase, second OS phase or deadline. Earlier phase order, caption-only gates, camera deferrals and conflicting interface/hardware assumptions below are historical reference.

This document consolidates the product, hardware, firmware, optics, power, transport, and prototype decisions from the earlier architecture discussions.

It updates the original design for:

- Zephyr RTOS.
- Two physical ESP32-S3 microcontrollers.
- A modular firmware architecture.
- Future replacement of either MCU, sensor, display, transport, or board without rewriting the entire system.

## Decision labels

- **LOCKED** — The team has explicitly decided this.
- **CURRENT** — The hardware or approach used by the current prototype.
- **TARGET** — The intended direction, subject to physical validation.
- **LATER** — Deliberately outside the current milestone.
- **TBD** — Not decided yet. Do not silently assume an answer.

---

# 1. Product direction

## 1.1 Product definition

**LOCKED**

The product is a pair of lightweight companion display glasses.

The glasses are not intended to become:

- A self-contained Android computer.
- A general-purpose spatial-computing headset.
- A replacement for a phone.
- A continuous video-streaming device.
- A platform that runs large speech, navigation, vision, or language models locally.

The glasses should provide a minimal, readable HUD for:

- Live speech-to-text captions.
- Live translation later.
- Navigation instructions:
  - Next maneuver.
  - Directional arrow.
  - Distance to the maneuver.
  - Street name.
  - ETA.
- Notifications.
- Timers.
- Checklists.
- Calendar reminders.
- Teleprompter content.
- Short AI responses.
- Battery and connectivity status.
- Later, user-triggered camera-based contextual features.

## 1.2 Thin-peripheral principle

**LOCKED**

Heavy processing belongs on the laptop, phone, or backend.

The glasses should primarily:

- Capture microphone and camera data.
- Render simple text, icons, and status information.
- Process local buttons, touch, and future motion sensors.
- Buffer and transport data.
- Maintain reliable communication.
- Manage local battery and power state.
- Remain predictable under connection loss.

The glasses should not contain:

- Cloud API secrets.
- Full navigation routing.
- Large AI models.
- Full speech-to-text models.
- User account credentials.
- A general application runtime such as Android.

---

# 2. Team

## Current team

- **Software/firmware**
  - ESP32 and Zephyr firmware.
  - Low-level C/C++.
  - Communication protocols.
  - Networking.
  - Backend integration.
- **Electrical/PCB**
  - Circuit design.
  - PCB design.
  - Power design.
  - Hardware integration.
  - Signal and hardware debugging.
- **Third teammate**
  - Responsibilities remain **TBD**.

## Prototype philosophy

**LOCKED**

Early prototypes may be large, wired, taped, externally powered, or mounted on adjustable fixtures.

The team will prioritize:

1. Correct behavior.
2. Measurable performance.
3. Debuggability.
4. Modular interfaces.
5. Physical miniaturization later.

---

# 3. Repository boundaries

The project consists of three repositories under the `eadih-glass` organization.

```text
glass/
├── hardware/
├── backend/
└── app/
```

## `hardware`

Owns:

- Zephyr firmware.
- MCU applications.
- Board definitions and Devicetree overlays.
- Microphone and camera interfaces.
- HUD/display interfaces.
- Inter-MCU communication.
- BLE device protocol.
- USB development transport.
- Buttons, touch, and sensor integration.
- Power and battery telemetry.
- Device-side logging.
- Firmware architecture documentation.
- Hardware test utilities.

It must not own:

- Cloud provider credentials.
- Full speech transcription.
- User accounts.
- Navigation routing.
- General mobile UI.

## `backend`

Owns:

- Speech-to-text provider integrations.
- Translation.
- AI and vision processing.
- Provider-independent service interfaces.
- Authentication and accounts.
- Cloud API credentials.
- Backend WebSocket and HTTPS services.
- Device/app service APIs.
- Firmware distribution infrastructure.
- Development gateways and simulators when appropriate.

## `app`

Owns:

- Phone-to-glasses BLE lifecycle.
- Phone internet connectivity.
- GPS and location.
- Maps and navigation route state.
- Phone notifications.
- User settings.
- Authentication tokens.
- Local caching.
- Mobile UX.
- OTA orchestration.
- Relaying audio, captions, camera requests, and semantic UI commands.

---

# 4. System architecture

```text
                         CLOUD / BACKEND
              ┌────────────────────────────────┐
              │ Speech-to-text                 │
              │ Translation                    │
              │ AI and vision                  │
              │ Accounts and authentication    │
              │ Device and firmware services   │
              └───────────────┬────────────────┘
                              │
                         HTTPS / WSS
                              │
                    ┌─────────▼─────────┐
                    │ PHONE OR LAPTOP   │
                    │                   │
                    │ BLE/USB gateway   │
                    │ GPS and maps      │
                    │ Notifications     │
                    │ Audio pipeline    │
                    │ Camera gateway    │
                    │ Secrets/auth      │
                    │ OTA orchestration │
                    └─────────┬─────────┘
                              │
                  one external BLE link
                    or USB during V0
                              │
                ┌─────────────▼─────────────┐
                │ ESP32-S3 DEVKIT N16R8     │
                │ HUD / MAIN CONTROLLER     │
                │                           │
                │ HUD rendering             │
                │ Binocular synchronization │
                │ Global device state       │
                │ BLE and USB gateway       │
                │ Inputs and telemetry      │
                └─────────────┬─────────────┘
                              │
                    replaceable wired
                       sensor_link
                              │
                ┌─────────────▼─────────────┐
                │ XIAO ESP32-S3 SENSE       │
                │ SENSOR CONTROLLER         │
                │                           │
                │ Microphone capture        │
                │ Camera capture later      │
                │ Sensor packetization      │
                │ Local sensor health       │
                └───────────────────────────┘
```

---

# 5. Current development hardware

## 5.1 Sensor controller

**CURRENT**

Seeed Studio XIAO ESP32-S3 Sense.

Zephyr target:

```text
xiao_esp32s3/esp32s3/procpu/sense
```

Current responsibilities:

- Capture microphone audio.
- Maintain audio buffers.
- Timestamp and packetize sensor data.
- Send sensor data to the HUD controller.
- Receive start, stop, and configuration commands.
- Report health and error information.
- Own the camera interface when camera development begins.

The Sense variant includes:

- ESP32-S3.
- OV2640 camera.
- Digital microphone.
- microSD support.
- USB.
- Wi-Fi and BLE.
- External antenna support.

The XIAO radio should not normally be used as a second external BLE connection in the current architecture.

References:

- [Zephyr XIAO ESP32-S3 documentation](https://docs.zephyrproject.org/latest/boards/seeed/xiao_esp32s3/doc/index.html)
- [Seeed XIAO ESP32-S3 Sense documentation](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)

## 5.2 HUD/main controller

**CURRENT**

ESP32-S3-DevKit-style N16R8 development board:

- ESP32-S3.
- 16 MB flash.
- 8 MB PSRAM.
- USB Type-C.
- Wi-Fi and BLE.

Zephyr target:

```text
esp32s3_devkitc/esp32s3/procpu
```

The N16R8 memory configuration should be represented using the applicable Zephyr Espressif flash and PSRAM snippets.

Current responsibilities:

- Own the one external BLE connection.
- Own the primary USB development connection.
- Receive audio from the sensor controller.
- Forward audio to the laptop or phone.
- Receive partial and final captions.
- Own global device state.
- Own HUD state and rendering.
- Synchronize the left and right display outputs.
- Route commands to the sensor controller.
- Aggregate battery, connection, and sensor telemetry.
- Report system errors.

Reference:

- [Zephyr ESP32-S3-DevKitC documentation](https://docs.zephyrproject.org/latest/boards/espressif/esp32s3_devkitc/doc/index.html)

## 5.3 Production processor

**TBD**

ESP32-S3 is a prototype platform, not a locked production processor.

The firmware must help measure the actual production requirements:

- Required RAM.
- Required nonvolatile storage.
- Camera bandwidth.
- Display bandwidth.
- Audio bandwidth.
- BLE throughput.
- Wi-Fi duty cycle.
- Wake latency.
- Idle and active power.
- Thermal behavior.
- Required hardware interfaces.
- Physical PCB area.

The eventual product may use:

- Two identical processors.
- Two identical PCBs with different firmware roles.
- One main processor and one lower-power sensor controller.
- A custom multi-chip architecture.
- A different supported SoC.

The application architecture must not depend directly on the current development-board pinout.

---

# 6. Two-MCU responsibility split

## 6.1 Sensor controller ownership

The XIAO sensor firmware owns:

- Microphone initialization.
- Microphone capture.
- Camera initialization later.
- Camera capture later.
- Sensor-local buffers.
- Sensor-local timestamps.
- Sensor start/stop state.
- Sensor error detection.
- Packaging sensor data for transport.

It does not own:

- BLE pairing with the phone.
- Cloud connections.
- Caption state.
- HUD views.
- Navigation state.
- User authentication.
- Global power policy.
- AI or speech recognition.

## 6.2 HUD controller ownership

The DevKit HUD firmware owns:

- External BLE.
- USB development transport.
- Global device state.
- HUD view state.
- Caption state.
- Navigation state received from the phone.
- Binocular output synchronization.
- Sensor-controller commands.
- System telemetry.
- Connection recovery.
- Display brightness and presentation policy.

It does not own:

- Low-level microphone capture.
- Low-level camera capture.
- Cloud speech-to-text.
- Cloud vision processing.
- Route calculation.
- Cloud credentials.

## 6.3 Single source of truth

The HUD controller is the authoritative source for:

- Current operating mode.
- Active HUD view.
- Current caption.
- Current connection state.
- Whether audio capture is requested.
- Whether camera capture is requested.
- System-wide error and recovery state.

The sensor controller is authoritative only for:

- Sensor readiness.
- Sensor configuration actually applied.
- Sensor timestamps.
- Sensor buffer state.
- Sensor-local failures.

This prevents both MCUs from independently believing they control the product.

---

# 7. Firmware modularity

## 7.1 Required structure

> **Current layout:** follow [codebase_structure.md](codebase_structure.md). The `subsys/` tree below is an earlier sketch; current ownership uses `apps`, portable `lib`, `services`, and `drivers`, introduced incrementally. Read [the AI handoff](README.md) for actual implementation status.

The firmware should contain two Zephyr applications and shared libraries.

```text
hardware/
├── apps/
│   ├── hud/
│   │   ├── CMakeLists.txt
│   │   ├── prj.conf
│   │   ├── src/
│   │   └── boards/
│   └── sensor/
│       ├── CMakeLists.txt
│       ├── prj.conf
│       ├── src/
│       └── boards/
├── lib/
│   ├── glass_protocol/
│   ├── glass_transport/
│   ├── glass_state/
│   └── glass_common/
├── subsys/
│   ├── audio/
│   ├── camera/
│   ├── hud/
│   ├── power/
│   └── telemetry/
├── boards/
│   └── future custom-board definitions/
├── tests/
│   ├── protocol/
│   ├── transport/
│   ├── state/
│   └── integration/
└── docs/
```

This is the target structure. It should be introduced incrementally rather than through one large unverified rewrite.

## 7.2 Hardware-independent application logic

Application logic must not use hard-coded GPIO numbers.

Bad:

```c
gpio_pin_set(gpio0, 38, 1);
```

Preferred design:

```c
status_led_set(true);
```

The implementation behind `status_led_set()` may use:

- A Devicetree alias.
- A Zephyr LED driver.
- A board-specific adapter.
- No physical LED on a future board.

The same rule applies to:

- UART.
- SPI.
- I2S/PDM.
- Camera.
- Displays.
- Buttons.
- Battery measurement.
- Charging.
- Power enable signals.

## 7.3 Stable subsystem interfaces

The application should depend on small interfaces such as:

```c
int sensor_audio_start(const struct audio_config *config);
int sensor_audio_stop(void);

int sensor_camera_capture(const struct camera_request *request);

int hud_show_caption(const struct caption *caption);
int hud_clear(void);
int hud_set_status(const struct hud_status *status);

int sensor_link_send(const struct glass_message *message);
int sensor_link_receive(struct glass_message *message);
```

These are architectural examples, not final API declarations.

## 7.4 Replaceable implementations

```text
application logic
       │
       ▼
stable subsystem API
       │
       ├── XIAO implementation
       ├── DevKit implementation
       ├── future custom PCB implementation
       └── host/mock implementation
```

Changing the board should normally change:

- Devicetree.
- Board overlays.
- Kconfig.
- A hardware adapter or driver.

It should not require rewriting:

- Caption state.
- Navigation state.
- Protocol message handling.
- Retry logic.
- HUD view rules.
- Backend interfaces.

Zephyr supports out-of-tree custom board definitions, allowing custom-PCB support to remain in this repository:

- [Zephyr custom board definitions](https://docs.zephyrproject.org/latest/develop/application/index.html#custom-board-devicetree-and-soc-definitions)
- [Zephyr board porting guide](https://docs.zephyrproject.org/latest/hardware/porting/board_porting.html)
- [Zephyr device-driver model](https://docs.zephyrproject.org/latest/kernel/drivers/index.html)

---

# 8. Internal wired connection

## 8.1 Initial transport

**TARGET FOR V0**

Use a wired UART connection between the two development boards.

Target configuration:

```text
baud:          921600
data bits:     8
parity:        none
stop bits:     1
flow control:  hardware RTS/CTS when available
```

Required electrical connections:

```text
XIAO TX   → DevKit RX
XIAO RX   ← DevKit TX
XIAO RTS  → DevKit CTS
XIAO CTS  ← DevKit RTS
GND       ↔ GND
```

Exact pins are **TBD** and must be selected from the board schematics and represented in Devicetree overlays.

## 8.2 Why UART first

At 16 kHz, 16-bit mono:

```text
16,000 samples/second × 2 bytes/sample
= 32,000 bytes/second
```

A 921600-baud 8-N-1 UART provides approximately:

```text
921,600 / 10
= 92,160 payload bytes/second
```

This is enough for:

- V0 microphone audio.
- Commands.
- Captions.
- Acknowledgements.
- Telemetry.

It is not assumed to be sufficient for every future camera use case.

## 8.3 Transport abstraction

The wired transport must be hidden behind `sensor_link`.

```text
sensor/hud logic
       │
       ▼
sensor_link
       │
       ├── UART now
       ├── SPI later
       ├── USB test transport
       └── host/mock transport
```

Changing UART to SPI must not require rewriting microphone, camera, caption, or HUD logic.

## 8.4 Camera transport later

**LATER**

The camera should produce compressed JPEG frames, not raw RGB/YUV frames.

When camera work begins:

1. Measure actual JPEG size and latency.
2. Test camera bursts over the current wired link.
3. Keep UART if it meets the measured requirement.
4. Introduce SPI if UART does not meet it.
5. Keep the `sensor_link` message API unchanged.
6. Do not enable continuous video streaming.

---

# 9. Message and protocol model

## 9.1 Separation of concerns

Protocol messages must be independent of:

- UART.
- SPI.
- USB.
- BLE.
- JSON.
- A future binary codec.

```text
logical message
      │
      ▼
message codec
      │
      ▼
packet framing
      │
      ▼
physical transport
```

## 9.2 Minimal logical envelope

Every command or event should contain:

```json
{
  "version": 1,
  "type": "display.caption",
  "seq": 42,
  "payload": {
    "text": "hello"
  }
}
```

Required fields:

- `version` — protocol compatibility.
- `type` — semantic message name.
- `seq` — sequence number for matching acknowledgements.
- `payload` — message-specific content.

The transport may add:

- Payload length.
- Checksum or CRC.
- Framing bytes.
- Fragment number.
- Stream identifier.

## 9.3 Minimal V0 message set

### Device lifecycle

```text
device.hello
device.ready
device.ping
device.pong
device.status
device.error
ack
```

### Sensor control

```text
audio.configure
audio.start
audio.stop
audio.frame
audio.status

camera.configure
camera.capture
camera.burst
camera.stop
camera.frame
camera.status
```

Camera messages may exist in the protocol before the camera feature is enabled.

### HUD

```text
display.caption
display.clear
display.status
display.brightness
```

### Later semantic UI

```text
nav.update
notification.show
notification.dismiss
timer.update
checklist.update
ai.response
translation.update
```

## 9.4 Acknowledgements

Commands that modify device state require an acknowledgement.

Example:

```json
{
  "version": 1,
  "type": "ack",
  "seq": 43,
  "payload": {
    "ack_seq": 42,
    "ok": true
  }
}
```

Errors must identify the failed request:

```json
{
  "version": 1,
  "type": "device.error",
  "seq": 44,
  "payload": {
    "request_seq": 42,
    "code": "AUDIO_NOT_READY"
  }
}
```

## 9.5 Encoding decision

**TBD**

JSON Lines is acceptable for early USB debugging because it is human-readable.

The inter-MCU audio path may later require:

- A binary frame format.
- CBOR.
- Protobuf.
- A custom fixed header.

Application code must not depend on the selected codec.

---

# 10. V0 scope

## 10.1 Goal

**LOCKED**

V0 proves the full caption loop:

```text
XIAO microphone
       │
       ▼
XIAO sensor firmware
       │
 wired sensor_link
       │
       ▼
DevKit HUD firmware
       │
 USB to laptop
       │
       ▼
laptop gateway / STT
       │
 partial and final captions
       │
       ▼
DevKit HUD firmware
       │
       ▼
physical or simulated binocular HUD
```

Speech recognition does not run on either ESP32-S3.

## 10.2 V0 acceptance criteria

V0 is complete only when:

- Both boards boot reliably.
- Each board identifies its role in logs.
- The wired link recovers after either board resets.
- The HUD controller can command audio start and stop.
- The XIAO captures microphone audio.
- Audio crosses the wired link without silent corruption.
- The DevKit forwards audio to the laptop.
- The laptop produces partial and final captions.
- Captions return to the DevKit.
- The DevKit parses the caption message.
- The HUD interface renders or simulates the caption.
- The binocular output contract is represented.
- Sequence numbers and acknowledgements work.
- Disconnects and buffer overruns are logged.
- No secrets are stored in firmware.
- The complete path can be demonstrated repeatedly.

## 10.3 Explicit V0 non-goals

V0 does not require:

- Camera capture.
- Translation.
- Navigation routing.
- A mobile application.
- A custom PCB.
- Custom waveguides.
- Production batteries.
- OTA updates.
- Continuous Wi-Fi.
- On-device speech recognition.
- On-device AI.
- Finished industrial design.

The earlier Sunday deadline was historical planning context and is not treated as a current deadline in this document.

---

# 11. Laptop and phone gateways

## 11.1 Laptop during development

The laptop may provide:

- USB device connection.
- Audio reception.
- Audio recording and inspection.
- Speech-to-text.
- Mock captions.
- Caption return.
- Browser HUD simulation.
- Logs and protocol inspection.
- Backend development.
- Camera simulation using the laptop webcam.

## 11.2 Phone in the wearable prototype

The phone should eventually provide:

- BLE connection management.
- Cellular and Wi-Fi internet.
- GPS.
- Maps and route calculation.
- Notification access.
- Audio forwarding.
- Camera-request forwarding.
- Authentication.
- API secrets.
- User preferences.
- Firmware update orchestration.
- Local caching.
- Reconnection behavior.

## 11.3 Backend

The backend should expose provider-independent interfaces.

Example:

```text
Transcriber
├── MockTranscriber
├── LocalWhisperTranscriber
├── OpenAITranscriber
├── AwsTranscriber
├── DeepgramTranscriber
├── GoogleTranscriber
└── AzureTranscriber
```

The practical STT challenges include:

- Audio capture.
- Resampling.
- Voice-activity detection.
- Chunking.
- Partial versus final caption replacement.
- Reconnection.
- Latency measurement.
- Error handling.
- Provider failover.

Provider credentials must never be stored in MCU firmware.

---

# 12. HUD and binocular display

## 12.1 Binocular requirement

**LOCKED**

The intended product is binocular.

Early optical experiments may test one eye first to reduce cost and isolate alignment problems, but the firmware and system architecture must represent two eyes from the beginning.

## 12.2 Semantic rendering

The phone should not normally transmit full framebuffers for captions, navigation, and notifications.

It should transmit semantic commands:

```json
{
  "version": 1,
  "type": "nav.update",
  "seq": 103,
  "payload": {
    "maneuver": "turn_left",
    "distance_m": 120,
    "street": "Lincoln Blvd",
    "eta_minutes": 8
  }
}
```

The HUD controller renders the icon and text locally.

Possible rendering primitives:

```text
clear
draw_text
draw_icon
draw_line
set_brightness
show_view
dismiss_view
```

Possible views:

```text
captions
translation
navigation
notifications
timer
teleprompter
checklist
short AI response
calendar reminder
status
```

## 12.3 Logical display target

**TARGET**

The software should support a compact logical HUD around the class of:

```text
approximately 640 × 350
binocular
simple 2D text and icons
event-driven updates
```

The actual physical resolution remains dependent on the selected optical module.

A browser simulator may use a smaller logical viewport such as 640 × 200 during early development.

## 12.4 Left/right synchronization

The HUD controller owns binocular synchronization.

The system should expose one logical HUD update:

```text
hud_present(frame_or_view)
```

The display implementation is responsible for applying the update consistently to both eyes.

This follows the lesson from the Even G2 architecture, which uses a thin wired FPC between the two sides to avoid relying on wireless left/right synchronization:

- [Even G2 internal communication architecture](https://www.evenrealities.com/de-US/blogs/even-insider/how-we-rebuilt-g2-from-the-inside-out)

---

# 13. Optical architecture

## 13.1 Core optical requirement

A normal display placed directly beside the eye is not sufficient because the eye cannot focus comfortably at that distance.

A near-eye display generally requires:

```text
microdisplay or projector
          │
          ▼
collimating optics
          │
          ▼
combiner or waveguide
          │
          ▼
eye
```

The optical system must provide:

- A virtual image at a comfortable apparent distance.
- Transparency to the real world.
- Adequate eye relief.
- A usable eyebox.
- Readable brightness.
- Minimal ghosting and distortion.
- Binocular alignment.

## 13.2 Product optical direction

**TARGET**

The product direction is closer to Even Realities than Snap Spectacles:

- Compact HUD.
- Text and icons.
- High readability.
- Binocular.
- Transparent.
- Low power.
- Approximately 25–30° class FoV.
- No requirement for large full-color spatial AR.
- No requirement for continuous environmental mapping.

## 13.3 Blue/white design versus emitter color

**LOCKED**

The prototype industrial design and simulated UI may use:

- White frame.
- Blue accents.
- Blue and white digital UI.

**TBD**

The final optical emitter color is not locked.

Monochrome green remains attractive because human vision is highly sensitive in the green region, producing strong perceived brightness for limited optical power.

Monochrome blue is possible but may require more optical power for equivalent perceived readability.

White or RGB introduces additional:

- Optical complexity.
- Power consumption.
- Calibration.
- Chromatic behavior.
- Waveguide complexity.
- Cost.

Brand color and emitter color are separate decisions.

## 13.4 Optics progression

### Optics V0 — reflection HUD

- One-eye optical bench first.
- Microdisplay.
- Collimating lens.
- Beam splitter or transparent combiner.
- Fully adjustable mechanical fixture.
- Measure focus, FoV, eye relief, distortion, and brightness.

### Optics V0.5 — binocular reflection prototype

- Duplicate the adjustable optical path.
- Add interpupillary-distance adjustment.
- Add horizontal, vertical, rotational, and focus adjustment.
- Test binocular comfort and alignment.

### Optics V1 — purchased optical modules

- Buy a complete matched projector/light-engine and waveguide subsystem.
- Do not combine a random projector with a random bare waveguide.
- Validate one module before purchasing a matched pair.
- Integrate two modules for binocular operation.

### Optics V1.5 — integrated wearable prototype

- Purchased waveguide modules.
- Custom frame and mounts.
- Binocular calibration.
- Driver and FPC integration.
- Power and thermal measurement.

### Optics V2 — custom waveguide research

- Simulate a monochrome waveguide.
- Begin with one wavelength.
- Study coupling, total internal reflection, pupil expansion, uniformity, efficiency, and distortion.
- Do not block product development on custom optics.

### Optics V2.5/V3 — fabrication and production research

- Fabrication partners.
- Lithography or nanoimprint processes.
- Optical coatings.
- High-index materials.
- Metrology.
- Manufacturing tolerances.
- Yield.
- Custom binocular optical engine.

The first wearable product does not require the company to fabricate its own waveguides.

---

# 14. Microphone architecture

## 14.1 Current microphone

**CURRENT**

Use the XIAO ESP32-S3 Sense microphone for initial development.

Initial audio target:

```text
sample rate:  16 kHz
sample type:  signed 16-bit PCM
channels:     mono
frame size:   selected and documented during implementation
```

## 14.2 Product microphone questions

The team must later clarify which speech source is most important:

- The wearer speaking to an assistant.
- A person standing in front of the wearer.
- A conversation around a table.
- General environmental sound.

These require different microphone placement and beamforming strategies.

## 14.3 Production direction

**LATER**

Investigate a deliberately placed two-to-four microphone array.

Measure:

- Directionality.
- Wind sensitivity.
- Frame vibration.
- Mechanical noise.
- Beamforming usefulness.
- Latency.
- Power.
- Cable and FPC complexity.

Audio quality is a primary product risk because live captions are the first core feature.

---

# 15. Camera architecture

## 15.1 Schedule

**LOCKED**

Camera functionality is deferred until the caption system and HUD path work.

The XIAO owns the camera interface now so that the system boundary does not need to change later.

## 15.2 Camera behavior

**LOCKED FOR CAMERA MILESTONE**

The camera is normally off.

The intended interaction is:

```text
user requests visual context
          │
          ▼
camera wakes
          │
          ▼
capture at 2 FPS
          │
          ▼
run for approximately 3 seconds
          │
          ▼
maximum approximately 6 JPEG frames
          │
          ▼
phone/backend vision
          │
          ▼
short semantic result
          │
          ▼
HUD
```

There is no continuous video-streaming requirement.

## 15.3 Initial camera targets

Targets to validate later:

```text
format:       JPEG
resolution:   begin around 320 × 240
frame rate:   2 FPS
frame buffers: one initially
```

Possible later experiment:

```text
640 × 480 at 2 FPS
```

The exact camera configuration remains subject to physical testing.

## 15.4 Camera safety and privacy

A later wearable design should provide:

- Camera normally off.
- Visible capture indicator.
- Explicit user action.
- Clear capture duration.
- Physical cover or similarly unambiguous privacy control if feasible.
- No covert continuous recording.
- No safety-critical navigation or obstacle avoidance based on the ESP32 camera.

Adding a camera changes:

- Power.
- Heat.
- Bandwidth.
- Privacy.
- Mechanical layout.
- RF behavior.
- Product trust.

---

# 16. Battery and power

## 16.1 Product direction

**TARGET**

Use removable magnetic rear-temple battery modules inspired by Raven-style hot swapping while retaining an Even-like glasses form factor.

Concept:

```text
left rear temple                 right rear temple
┌─────────────────┐             ┌─────────────────┐
│ removable pack │             │ removable pack │
│ magnets        │             │ magnets        │
│ pogo contacts  │             │ pogo contacts  │
└─────────────────┘             └─────────────────┘
```

## 16.2 Mechanical and electrical principles

- Magnets provide alignment and retention.
- Spring or pogo contacts provide electrical connection.
- Magnets must not be used as the only electrical contact.
- Contacts should be keyed or arranged to prevent reverse polarity.
- Battery packs require protection circuitry.
- The glasses require safe power-path control.
- Contact bounce must not reset the system.
- Exposed contacts need corrosion and short-circuit consideration.
- Mechanical retention must survive head movement and accidental impact.
- Left/right mass must remain balanced.

## 16.3 Hot-swap target

**TARGET, NOT YET PROVEN**

Removing one pack should not shut down the glasses while the other pack remains connected.

This may require:

- Dual power paths.
- Ideal-diode or power-mux behavior.
- Hold-up capacitance.
- Pack-presence detection.
- Controlled current sharing.
- Brownout handling.
- Safe charging logic.
- Firmware-visible pack telemetry.

## 16.4 Development rule

Do not optimize battery capacity before measuring:

- Sensor active current.
- HUD current.
- BLE current.
- Wi-Fi current.
- Camera burst current.
- Idle current.
- Sleep current.
- Peak current.
- Thermal behavior.

---

# 17. Roadmap

## B0 — software-only simulator

- Laptop microphone.
- Laptop webcam when camera simulation is useful.
- Backend or local STT.
- Browser-based constrained HUD.
- Mock captions, navigation, and notifications.
- No physical glasses required.

## B0.5 — MCU protocol bring-up

- Both ESP32-S3 boards boot.
- Roles are identifiable.
- Wired UART works.
- `device.hello`, ping, acknowledgement, and errors work.
- Mock audio frames cross the link.
- DevKit communicates with the laptop over USB.
- No physical microphone or camera required initially.

## V0 — wired caption prototype

- XIAO microphone.
- Wired XIAO-to-DevKit audio.
- USB DevKit-to-laptop gateway.
- Laptop/backend STT.
- Partial and final captions returned.
- DevKit parses captions.
- Physical or simulated HUD output.
- Binocular interface represented.
- Camera disabled.

## V1 — phone-gateway prototype

- One external BLE device.
- Phone BLE lifecycle.
- Phone internet gateway.
- Notifications.
- GPS and navigation state.
- Authentication.
- Caption relay.
- User settings.
- Initial OTA strategy.
- Glasses remain a thin peripheral.

## V1.5 — wearable binocular optics

- Purchased optical modules.
- Binocular physical display.
- Calibration.
- Custom mechanical frame.
- Initial power measurement.
- Initial custom PCB spins.

## V2 — camera bursts and contextual vision

- XIAO camera integration.
- JPEG capture.
- 2 FPS for approximately 3 seconds.
- Privacy indicator.
- Phone/backend vision.
- Short semantic result displayed on HUD.
- No continuous video.

## V3 — product engineering

- Custom board revision.
- Processor re-evaluation.
- Production microphone array.
- Production optics or optical partner.
- Detachable batteries.
- Thermal, RF, reliability, and safety validation.
- Manufacturing and test fixtures.
- OTA hardening.
- Security hardening.

---

# 18. Major risks

## Firmware and communication

- Audio buffer overruns.
- UART framing loss.
- Reset recovery.
- Message duplication.
- Partial-message handling.
- BLE reconnect behavior.
- Codec migration.
- Cross-version compatibility.

## Audio

- Wind.
- Mechanical vibration.
- Poor microphone placement.
- Directionality.
- Noise.
- Partial-caption latency.
- Conversation turn detection.

## Camera

- Power spikes.
- Heat.
- JPEG latency.
- Bandwidth.
- Privacy.
- User trust.
- Poor low-light performance.

## Display and optics

- Eyebox.
- Eye relief.
- Focus.
- Brightness.
- Outdoor readability.
- Ghosting.
- Distortion.
- Binocular disparity.
- Prescription-lens integration.
- Supplier availability.
- Optical-module cost.

## Power

- Brownouts.
- Peak radio current.
- Battery contact bounce.
- Charging safety.
- Hot-swap behavior.
- Uneven battery discharge.
- Thermal comfort.

## Product

- Trying to add camera, navigation, translation, and AI before captions work.
- Treating prototype hardware as the production design.
- Locking the product to a specific optical module too early.
- Locking the firmware to ESP32-specific details.
- Moving cloud logic into the glasses.
- Storing secrets in firmware.
- Optimizing appearance before measuring the system.

---

# 19. Open decisions

The following remain intentionally unresolved:

- Exact UART pins.
- Exact UART frame size.
- Inter-MCU wire codec.
- CRC selection.
- Final microphone frame duration.
- Physical HUD module.
- Display driver interface.
- Final logical resolution.
- Final emitter color.
- Final optical supplier.
- Final camera resolution and JPEG quality.
- Whether SPI is required for camera bursts.
- Production processor.
- Production PCB count and physical arrangement.
- Final microphone count and placement.
- Battery chemistry and capacity.
- Power-path and hot-swap circuit.
- Third teammate’s responsibilities.
- Final product schedule.

These decisions must be resolved through measurement or explicit team agreement, not assumption.

---

# 20. Architectural rules

1. Keep speech recognition, AI, routing, secrets, and accounts off the MCUs.
2. Keep the glasses a thin sensor/display peripheral.
3. Keep one external BLE owner in the current prototype.
4. Keep the HUD controller authoritative for global state.
5. Keep the sensor controller authoritative for sensor state.
6. Keep transport separate from message semantics.
7. Keep board pins and peripherals in Devicetree and adapters.
8. Keep shared protocol code in one library.
9. Build two separate Zephyr firmware applications.
10. Do not duplicate common files between applications.
11. Test each subsystem using mocks before connecting real hardware.
12. Measure bandwidth, power, latency, and errors before redesigning.
13. Do not begin the camera milestone before the caption loop is reliable.
14. Do not design custom waveguides before validating purchased optics.
15. Treat every current board and sensor as replaceable.

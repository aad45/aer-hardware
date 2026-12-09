# Smart Glasses Implementation Order

> **Active development plan — September 11, 2026:** First complete stage 0 in [the development plan](development_plan.md): Unity/CTest, host sanitizers, tests for all seven existing framebuffer/preview methods, real-SDL integration and PR automation. Then continue: barebones OS/screen foundation, HUD interface, microphone, camera, BLE/phone, transcription, AI/search, 2 FPS OCR, directions, translation, reminders, meeting notes, added IMU, ring last. Design/select components during implementation; [system components](system_components.md) is a reference, not a separate upfront stage. No second OS phase or deadline. This supersedes the historical detailed backlog below; unchecked items are not completed work.

This document defines the implementation order for the smart-glasses hardware repository.

The order is designed to produce small, testable vertical slices while keeping the hardware, transport, sensors, and processors replaceable.

## Rules

- Do one numbered phase at a time.
- Do not start the next phase until the current phase’s exit criteria pass.
- Do not mark an item complete because it compiled.
- Record what was physically tested.
- Record exact board targets, pins, rates, frame sizes, errors, and measurements.
- Keep disposable experiments separate from production firmware.
- Do not implement camera functionality before the V0 caption path works.
- Do not introduce a custom PCB before the development-board requirements are measured.
- Never store API keys in firmware.
- Keep unrelated Git changes separate.

---

# Phase 0 — Confirm the Zephyr environment

## Tasks

- [ ] Confirm the Python virtual environment is active.
- [ ] Confirm the Zephyr workspace is located under `~/Developer`.
- [ ] Confirm the Zephyr SDK is installed.
- [ ] Confirm the hardware repository remains a separate Git repository.
- [ ] Confirm `west` can locate the Zephyr workspace.
- [ ] Record the active Zephyr version.
- [ ] Record the active SDK version.
- [ ] Fetch required Espressif binary blobs if they are not already present.
- [ ] Do not hard-code a USB device path in committed files.

## Exit criteria

- [ ] A standard Zephyr sample builds for the XIAO target.
- [ ] A standard Zephyr sample builds for the DevKit target.
- [ ] The exact toolchain and Zephyr versions are recorded.

---

# Phase 1 — Establish the modular repository structure

## Target structure

> **Current layout:** [codebase_structure.md](codebase_structure.md) supersedes this earlier `subsys/` sketch. Actual implementation and the next teaching step are in [the AI handoff](README.md).

```text
hardware/
├── apps/
│   ├── hud/
│   └── sensor/
├── lib/
│   ├── glass_common/
│   ├── glass_protocol/
│   ├── glass_state/
│   └── glass_transport/
├── subsys/
│   ├── audio/
│   ├── camera/
│   ├── hud/
│   ├── power/
│   └── telemetry/
├── boards/
├── tests/
└── docs/
```

## Tasks

- [ ] Create the `sensor` Zephyr application.
- [ ] Create the `hud` Zephyr application.
- [ ] Create a shared `glass_common` library.
- [ ] Create a shared `glass_protocol` library.
- [ ] Create a shared `glass_transport` library.
- [ ] Ensure neither application depends on the other application’s source files.
- [ ] Keep board-specific configuration out of shared protocol code.
- [ ] Add a host-testable protocol target if practical.

## Exit criteria

- [ ] Sensor application builds independently.
- [ ] HUD application builds independently.
- [ ] Both applications link at least one shared library.
- [ ] No source file is copied into both applications.

---

# Phase 2 — Bring up both boards independently

## Sensor board

Target:

```text
xiao_esp32s3/esp32s3/procpu/sense
```

### Tasks

- [ ] Boot Zephyr.
- [ ] Print firmware name and version.
- [ ] Print role: `sensor`.
- [ ] Verify logging.
- [ ] Verify reset behavior.
- [ ] Verify the board can be flashed repeatedly.
- [ ] Verify the correct Sense target is used.
- [ ] Verify the addressable status LED through a proper Zephyr-supported interface if needed.

## HUD board

Target:

```text
esp32s3_devkitc/esp32s3/procpu
```

Memory:

```text
16 MB flash
8 MB PSRAM
```

### Tasks

- [ ] Boot Zephyr.
- [ ] Print firmware name and version.
- [ ] Print role: `hud`.
- [ ] Verify logging.
- [ ] Verify reset behavior.
- [ ] Verify the board can be flashed repeatedly.
- [ ] Apply the correct 16 MB flash configuration.
- [ ] Apply the correct 8 MB PSRAM configuration.
- [ ] Confirm detected memory matches the physical N16R8 board.

## Exit criteria

- [ ] Both boards boot independently.
- [ ] Logs clearly distinguish `sensor` from `hud`.
- [ ] Both can be reset and reflashed without manual recovery.

---

# Phase 3 — Define the shared protocol

## Start with logical messages

Implement message definitions for:

```text
device.hello
device.ready
device.ping
device.pong
device.status
device.error
ack

audio.configure
audio.start
audio.stop
audio.frame
audio.status

display.caption
display.clear
display.status
```

Reserve, but do not implement fully:

```text
camera.configure
camera.capture
camera.burst
camera.stop
camera.frame
camera.status
```

## Tasks

- [ ] Define a protocol version.
- [ ] Define sequence-number behavior.
- [ ] Define acknowledgement behavior.
- [ ] Define error codes.
- [ ] Define maximum logical payload size.
- [ ] Define how unknown message types are handled.
- [ ] Define how unsupported protocol versions are handled.
- [ ] Separate logical messages from encoding.
- [ ] Separate encoding from UART framing.
- [ ] Add encode/decode round-trip tests.
- [ ] Add malformed-message tests.
- [ ] Add duplicate-sequence tests.
- [ ] Add unknown-message tests.

## Exit criteria

- [ ] Protocol tests run without either development board.
- [ ] Encoding and decoding produce identical logical messages.
- [ ] Invalid data produces a controlled error.
- [ ] No protocol module directly accesses UART, BLE, USB, camera, or display hardware.

---

# Phase 4 — Bring up the wired sensor link

## Initial physical transport

```text
UART
921600 baud
8 data bits
no parity
1 stop bit
RTS/CTS when available
common ground
```

Exact pins remain undecided until the schematics and pin conflicts are checked.

## Implement in this order

### 4.1 Basic electrical link

- [ ] Select non-conflicting UART pins.
- [ ] Record the selected pins in documentation.
- [ ] Add the pins through Devicetree overlays.
- [ ] Connect TX to RX in both directions.
- [ ] Connect grounds.
- [ ] Add RTS/CTS if the selected pins permit it.
- [ ] Confirm correct 3.3 V logic levels.

### 4.2 Link handshake

- [ ] Sensor sends `device.hello`.
- [ ] HUD replies with `ack`.
- [ ] HUD sends `device.ready`.
- [ ] Sensor replies with `ack`.
- [ ] Both sides log the negotiated protocol version.

### 4.3 Health and recovery

- [ ] Add ping/pong.
- [ ] Add receive timeout.
- [ ] Add invalid-frame counting.
- [ ] Add sequence-gap counting.
- [ ] Add buffer-overrun counting.
- [ ] Reset only the sensor and confirm reconnection.
- [ ] Reset only the HUD and confirm reconnection.
- [ ] Disconnect and reconnect the wire.
- [ ] Confirm neither board enters an unrecoverable loop.

## Exit criteria

- [ ] The boards exchange at least 10,000 valid test messages.
- [ ] Corrupted frames are detected.
- [ ] Either board can reset without requiring the other to be reflashed.
- [ ] Link statistics can be printed or requested.
- [ ] No sensor or HUD feature depends directly on the UART driver.

---

# Phase 5 — Send mock audio frames

Do not begin with the microphone driver.

First prove that the transport can sustain the planned audio rate.

## Tasks

- [ ] Generate deterministic fake 16-bit audio samples on the sensor.
- [ ] Package samples in `audio.frame` messages.
- [ ] Include a sample counter or timestamp.
- [ ] Send at the intended real-time rate.
- [ ] Reconstruct the sample stream on the HUD controller.
- [ ] Detect dropped, duplicate, and out-of-order frames.
- [ ] Forward the fake stream to the laptop over USB.
- [ ] Verify the laptop receives the expected pattern.
- [ ] Run for at least several minutes.
- [ ] Record throughput and error counts.

## Exit criteria

- [ ] Sustained payload rate exceeds 32,000 bytes/second.
- [ ] No silent corruption occurs.
- [ ] Dropped frames are observable.
- [ ] Backpressure behavior is defined.
- [ ] The system recovers after a cable or board reset.

---

# Phase 6 — Integrate the XIAO microphone

## Initial audio target

```text
sample rate: 16 kHz
sample size: signed 16-bit
channels: mono
```

## Tasks

- [ ] Read the XIAO Sense microphone schematic and Zephyr board definition.
- [ ] Confirm the microphone interface.
- [ ] Enable the required Zephyr driver and Devicetree nodes.
- [ ] Capture a small static buffer.
- [ ] Validate that samples change with sound.
- [ ] Determine DC offset.
- [ ] Determine clipping behavior.
- [ ] Implement continuous capture using bounded buffers.
- [ ] Keep the driver behind `sensor_audio_*`.
- [ ] Packetize captured audio using the already-tested protocol path.
- [ ] Detect and report microphone buffer overruns.
- [ ] Add `audio.start`.
- [ ] Add `audio.stop`.
- [ ] Add `audio.status`.

## Laptop validation

- [ ] Reconstruct PCM on the laptop.
- [ ] Save a short recording.
- [ ] Listen to the recording.
- [ ] Inspect waveform amplitude.
- [ ] Verify sample rate and sample count.
- [ ] Verify there are no repeated or missing regions.
- [ ] Record end-to-end audio latency.

## Exit criteria

- [ ] Speech is intelligible in the reconstructed recording.
- [ ] Audio runs continuously without unreported loss.
- [ ] Start and stop work repeatedly.
- [ ] Microphone errors are visible to the HUD controller.
- [ ] Microphone code does not know whether transport is UART or SPI.

---

# Phase 7 — Build the laptop gateway

## Responsibilities

The laptop gateway should:

- Receive audio from the HUD controller.
- Validate sequence numbers.
- Convert frames into the STT input format.
- Produce mock, partial, and final captions.
- Send captions back.
- Log timestamps at every stage.
- Avoid embedding the gateway inside MCU-specific code.

## Implement in this order

- [ ] USB connection and reconnect.
- [ ] Device identification.
- [ ] Mock caption command.
- [ ] Audio-frame reception.
- [ ] Audio reconstruction.
- [ ] Mock transcriber.
- [ ] Real transcriber adapter.
- [ ] Partial-caption output.
- [ ] Final-caption output.
- [ ] Caption acknowledgement.
- [ ] Latency metrics.
- [ ] Error reporting.

## Exit criteria

- [ ] Gateway survives MCU reconnect.
- [ ] Gateway distinguishes partial and final captions.
- [ ] Transcriber implementation can be replaced without changing the device protocol.
- [ ] Secrets remain outside firmware.

---

# Phase 8 — Implement caption state on the HUD controller

## Tasks

- [ ] Define a caption model.
- [ ] Distinguish partial from final captions.
- [ ] Replace partial text rather than appending duplicates.
- [ ] Preserve final captions according to a documented policy.
- [ ] Define maximum caption length.
- [ ] Define truncation behavior.
- [ ] Define UTF-8 behavior.
- [ ] Handle duplicate sequence numbers.
- [ ] Add `display.caption`.
- [ ] Add `display.clear`.
- [ ] Add caption timeout behavior.
- [ ] Add a mock HUD implementation.
- [ ] Add a browser or serial-based display simulator.
- [ ] Represent both left and right eyes through one logical HUD update.

## Exit criteria

- [ ] Partial captions update cleanly.
- [ ] Final captions do not duplicate partial captions.
- [ ] Invalid text does not crash the MCU.
- [ ] The same caption is presented to both logical eyes.
- [ ] Caption logic does not depend on a particular physical display.

---

# Phase 9 — Complete the V0 vertical slice

## End-to-end path

```text
speech
  ↓
XIAO microphone
  ↓
sensor firmware
  ↓
wired sensor_link
  ↓
HUD controller
  ↓
USB
  ↓
laptop speech-to-text
  ↓
partial/final caption
  ↓
USB
  ↓
HUD controller
  ↓
logical binocular display
```

## Required tests

- [ ] Quiet-room speech.
- [ ] Normal conversational speech.
- [ ] Several minutes of continuous audio.
- [ ] Repeated start/stop.
- [ ] Sensor reset during capture.
- [ ] HUD reset during capture.
- [ ] Laptop gateway restart.
- [ ] Temporary wire disconnection.
- [ ] Buffer overrun simulation.
- [ ] Invalid protocol frame.
- [ ] Duplicate caption.
- [ ] Long caption.
- [ ] Empty caption.
- [ ] Non-ASCII text.
- [ ] Partial-to-final replacement.

## Measure

- [ ] Microphone-to-laptop latency.
- [ ] STT partial-caption latency.
- [ ] STT final-caption latency.
- [ ] Caption-return latency.
- [ ] Total speech-to-HUD latency.
- [ ] UART payload throughput.
- [ ] Dropped audio frames.
- [ ] Buffer high-water marks.
- [ ] Current consumption where practical.
- [ ] MCU memory usage.

## V0 exit criteria

- [ ] Complete demonstration succeeds repeatedly.
- [ ] No manual reboot is required during normal use.
- [ ] All known failures are visible in logs.
- [ ] V0 limitations are documented.
- [ ] Camera remains disabled.
- [ ] No cloud secret exists in either firmware image.

---

# Phase 10 — Add a physical display interface

Do not begin by writing directly against one purchased optical module throughout the application.

## Tasks

- [ ] Define a display-independent HUD interface.
- [ ] Keep logical coordinates separate from physical-panel coordinates.
- [ ] Implement a simulated display backend.
- [ ] Select a basic physical display for electrical bring-up.
- [ ] Create a board-specific display adapter.
- [ ] Render captions locally.
- [ ] Add brightness control.
- [ ] Add clear and status views.
- [ ] Measure display-update latency.
- [ ] Measure active current.
- [ ] Document refresh limitations.

## Exit criteria

- [ ] Simulated and physical backends use the same HUD API.
- [ ] The caption system requires no changes when display backends switch.
- [ ] Display failure does not stop audio capture or communication.

---

# Phase 11 — Build the optics prototypes

## 11.1 One-eye reflection bench

- [ ] Select a microdisplay.
- [ ] Select a collimating lens.
- [ ] Select a transparent combiner or beam splitter.
- [ ] Build an adjustable mount.
- [ ] Establish comfortable focus.
- [ ] Measure approximate FoV.
- [ ] Measure eye relief.
- [ ] Record usable eye position.
- [ ] Record brightness and ghosting.

## 11.2 Binocular reflection bench

- [ ] Duplicate the optical path.
- [ ] Add IPD adjustment.
- [ ] Add horizontal adjustment.
- [ ] Add vertical adjustment.
- [ ] Add rotational adjustment.
- [ ] Add focus adjustment.
- [ ] Test identical content in both eyes.
- [ ] Record alignment settings.
- [ ] Do not glue the first adjustable assembly permanently.

## 11.3 Purchased waveguide module

- [ ] Buy or evaluate one complete matched optical engine.
- [ ] Confirm display input and controller availability.
- [ ] Confirm FoV, eyebox, eye relief, brightness, and color.
- [ ] Verify it physically before buying a second unit.
- [ ] Obtain a matched left/right pair.
- [ ] Integrate using the existing HUD API.

## Exit criteria

- [ ] The firmware remains independent of the optical technology.
- [ ] Binocular alignment can be adjusted and measured.
- [ ] Optical-module replacement does not affect caption logic.

---

# Phase 12 — Build the phone gateway

## Tasks

- [ ] Define the BLE service and characteristics.
- [ ] Keep BLE behind a transport adapter.
- [ ] Advertise one logical glasses device.
- [ ] Pair and reconnect reliably.
- [ ] Relay captions.
- [ ] Relay sensor status.
- [ ] Relay battery state.
- [ ] Handle notification permissions.
- [ ] Handle GPS permissions.
- [ ] Add semantic navigation messages.
- [ ] Store credentials only on the phone/backend.
- [ ] Add local caching.
- [ ] Define firmware-update ownership.
- [ ] Define behavior when the internet is unavailable.

## Exit criteria

- [ ] The phone replaces the laptop gateway for normal use.
- [ ] The laptop gateway remains available for development.
- [ ] Firmware does not need separate builds for laptop versus phone operation.
- [ ] BLE reconnect does not require reflashing.

---

# Phase 13 — Add semantic product features

Implement individually, in this order:

## 13.1 Notifications

- [ ] `notification.show`.
- [ ] `notification.dismiss`.
- [ ] Truncation and timeout behavior.
- [ ] Phone permission handling.

## 13.2 Navigation

- [ ] Phone calculates route.
- [ ] Phone sends only the next semantic maneuver.
- [ ] HUD renders arrow, distance, street, and ETA.
- [ ] No maps or routing engine on the MCU.

## 13.3 Timers and checklists

- [ ] Timer state.
- [ ] Checklist state.
- [ ] Simple local presentation.
- [ ] Phone remains authoritative for persistent state.

## 13.4 Translation

- [ ] Reuse the audio pipeline.
- [ ] Add translation backend abstraction.
- [ ] Distinguish source transcript from translated caption.
- [ ] Measure added latency.

## 13.5 Short AI responses

- [ ] Phone/backend receives the request.
- [ ] Backend produces a short response.
- [ ] HUD receives semantic text.
- [ ] Enforce display-length limits.
- [ ] No general AI model on the MCU.

---

# Phase 14 — Add the camera burst feature

Do not start this phase before V0 and the basic phone gateway are reliable.

## Tasks

### Camera bring-up

- [ ] Confirm Zephyr support for the XIAO Sense camera path.
- [ ] Keep camera code behind `sensor_camera_*`.
- [ ] Capture one JPEG.
- [ ] Validate JPEG integrity.
- [ ] Measure capture time.
- [ ] Measure JPEG size.
- [ ] Measure active current.
- [ ] Measure temperature.

### Privacy and state

- [ ] Camera defaults to off.
- [ ] Require an explicit capture command.
- [ ] Add a visible capture indicator.
- [ ] Add capture timeout.
- [ ] Add `camera.stop`.
- [ ] Confirm reset returns camera to off.
- [ ] Record privacy behavior.

### Burst mode

- [ ] Implement 2 FPS.
- [ ] Limit burst to approximately 3 seconds.
- [ ] Limit output to approximately six JPEG frames.
- [ ] Timestamp every frame.
- [ ] Report dropped frames.
- [ ] Turn camera off after the burst.

### Transport decision

- [ ] Measure burst performance over UART.
- [ ] Keep UART if it meets the actual requirement.
- [ ] Add an SPI implementation only if measurements justify it.
- [ ] Keep the same `sensor_link` API.
- [ ] Do not add continuous video streaming.

### Vision path

- [ ] Phone receives the JPEG burst.
- [ ] Phone/backend selects useful frames.
- [ ] Backend performs vision processing.
- [ ] Backend returns a short semantic result.
- [ ] HUD presents the result.

## Exit criteria

- [ ] Camera remains off outside explicit captures.
- [ ] Burst length is enforced.
- [ ] Capture status is visible.
- [ ] Camera transport does not break caption transport.
- [ ] No continuous video path exists.

---

# Phase 15 — Measure power and design the first custom PCB

## Before schematic design

Measure:

- [ ] XIAO idle current.
- [ ] XIAO audio-capture current.
- [ ] XIAO camera-capture current.
- [ ] DevKit idle current.
- [ ] DevKit BLE current.
- [ ] DevKit HUD current.
- [ ] Peak simultaneous current.
- [ ] Brownout behavior.
- [ ] Thermal behavior.
- [ ] Required flash.
- [ ] Required PSRAM.
- [ ] Actual peripheral usage.
- [ ] Actual GPIO usage.

## Custom-board architecture

- [ ] Decide whether both sides use identical PCBs.
- [ ] Decide whether both sides use identical processors.
- [ ] Decide whether one side remains the system coordinator.
- [ ] Preserve the `sensor` and `hud` application boundaries.
- [ ] Add an out-of-tree Zephyr board definition.
- [ ] Put pins and buses in Devicetree.
- [ ] Keep custom-board code out of shared protocol libraries.
- [ ] Build both applications for the custom board.
- [ ] Run the same protocol and integration tests.

## Exit criteria

- [ ] Existing application logic builds for the custom board.
- [ ] Changes are limited primarily to board configuration and hardware adapters.
- [ ] No shared protocol or caption code is duplicated.
- [ ] The development boards remain usable as reference platforms.

---

# Phase 16 — Prototype detachable batteries

## Electrical work

- [ ] Select protected battery cells.
- [ ] Define pack voltage.
- [ ] Design reverse-polarity protection.
- [ ] Design short-circuit protection.
- [ ] Select safe spring/pogo contacts.
- [ ] Design power-path selection.
- [ ] Design brownout protection.
- [ ] Evaluate hold-up capacitance.
- [ ] Detect pack insertion and removal.
- [ ] Measure individual pack voltage.
- [ ] Define charging architecture.

## Mechanical work

- [ ] Select magnet size and placement.
- [ ] Prevent incorrect orientation.
- [ ] Test retention under movement.
- [ ] Test accidental impact.
- [ ] Protect exposed contacts.
- [ ] Test corrosion and wear.
- [ ] Balance left/right weight.

## Firmware work

- [ ] Expose left-pack state.
- [ ] Expose right-pack state.
- [ ] Detect removal.
- [ ] Detect low battery.
- [ ] Define controlled shutdown.
- [ ] Verify hot swap.
- [ ] Log power transitions.

## Exit criteria

- [ ] Removing one pack does not reset the device when the other pack is healthy.
- [ ] Contact bounce does not corrupt firmware state.
- [ ] Charging and discharge behavior are safe.
- [ ] Battery temperature and voltage limits are enforced.

---

# Phase 17 — Production migration

## Tasks

- [ ] Re-evaluate the ESP32-S3 using measured requirements.
- [ ] Compare candidate processors.
- [ ] Compare radio power.
- [ ] Compare camera and display interfaces.
- [ ] Compare available RAM and storage.
- [ ] Compare Zephyr support.
- [ ] Compare package and PCB area.
- [ ] Compare long-term availability.
- [ ] Select production microphone architecture.
- [ ] Select optical partner.
- [ ] Select final display engine.
- [ ] Complete RF validation.
- [ ] Complete thermal validation.
- [ ] Complete battery-safety validation.
- [ ] Harden BLE security.
- [ ] Add signed OTA updates.
- [ ] Add manufacturing tests.
- [ ] Add calibration fixtures.
- [ ] Add fault-injection testing.

## Final migration requirement

Changing processors or boards must preserve these logical interfaces:

```text
sensor_audio
sensor_camera
sensor_link
glass_protocol
hud
power
telemetry
```

A production processor change may require new drivers and board support, but it should not require rewriting the product state machine, captions, navigation messages, or backend protocol.

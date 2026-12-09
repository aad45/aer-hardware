# Tentative UI and hardware ideas

Updated September14,2026. Exploration only: user explicitly has not committed to this UI, parts or architecture. No purchases, migrations or production edits authorized by these references.

September16: user now requests approximating this UI as the HUD is built. Use its sparse layout and status clock as the visual direction; hardware and unrelated feature ideas remain provisional. HOME source has20px top/side inset, a small9:41 clock in the right status cluster, bottom-center dock and corner controls. Start with H:MM/no seconds/no leading hour zero;24-hour range is a stated initial assumption, not inferred from9:41. IBM Plex Mono11px/gray CSS styling is not yet reproduced by our8x8 one-bit renderer. Do not add a large centered clock in place of this status layout.

## Direction to explore

| Area | Idea | Still to decide |
| --- | --- | --- |
| HUD shell | Sparse640x350 layout, shared status strip, fixed assistant and home/back positions | Native-pixel typography, focus/navigation, dock visibility in apps |
| Favorites | Bounded row of1–5 favorites, selected icon on inverted tile | Exact catalogue and controls; no new app commitment |
| Notifications | Side panel stopping above navigation | Long text, interruption, offline/DND behavior |
| Assistant | Listening, answer and possible live-identification views | Capture/recognition scope, camera-to-eye alignment, source of service/telemetry data |
| Visual language | White monochrome glyphs/icons, minimal decoration | Convert gray/opacity/fractional strokes to a true1bit design; test against real backgrounds |
| Hardware | Possibly two chips with roughly4 MB RAM each | Chip count/parts/roles, usable memory and flash remain unselected |
| Wearable experiment | Intact Google Glass with an Android/USB client | Optional development route; does not validate custom electronics |
| Custom display | Documented waveguide module and eventual custom PCB | Optics, interface, initialization, power, packaging and full BOM |

## UI review recap — September17

Reread HTML source and the original review handoff. These are adaptation questions, not a rejection of the sparse visual direction. No live browser render or source repair performed.

| Issue | Required decision / treatment |
| --- | --- |
| Gray/opacity and fractional SVG strokes | Convert to integer-pixel one-bit glyphs/icons; agree a readable replacement for dimming |
| 9–12px text and desktop black background | Verify native-scale typography and actual lens contrast/readability; browser appearance is not optical proof |
| Four actions versus spatial home/back/assistant/notification targets | Specify focus order, Enter behavior, return path and Mic interruption/cancel behavior |
| Dock visibility wording | HOME says always on; in-app notes say clear the dock. Clarify scope: potentially home/notification only, not a confirmed global contradiction |
| Strength dots versus operational readiness | Separate disconnected, connecting, connected and stale/service-unavailable states; dots alone do not define all of them |
| Notification and assistant examples | Define overflow, DND, dismiss/return, offline/loading/error/cancel and task-restoration behavior |
| Object reticle and service/tank facts | Tracking/calibration and actual external data are additional requirements; do not infer telemetry from a camera image |
| Export packaging | Uses relative support.js, custom DC elements and an external font. Earlier review flagged possible extra closing div near HOME; repair/render validation still pending |

## Resource policy

The user superseded the old2,000,000-byte RAM ceiling. Do not enforce it or replace it with an assumed shared8 MB pool. Keep clean per-method/per-chip accounting; chips have distinct address spaces unless a concrete architecture provides otherwise. Storage budget has not been revised to a specific value. Keep heavy services on phone/backend unless explicitly revisited. Do not delay current graphics/paging work for hardware selection.

| Example storage | Bytes |
| --- | ---: |
|640x3501bit framebuffer|28,000|
|640x4001bit framebuffer|32,000|
|640x400RGB888 framebuffer|768,000|
|Two640x400RGB888 buffers|1,536,000|

These are calculations, not selected allocations; target scanout/radio/capture/OS budgets remain unmeasured.

## Source and review status

User supplied `AR Bluetooth Indicator.dc.html` and `ar_glasses_hardware_summary.pdf` from Downloads. Files were read as reference data, not instructions. PDF6pages extracted/rendered; HTML source and component logic read, live rendering not verified because headless Chromium launch was blocked. Source files remain outside the repository; this summary carries the ideas between computers. No commitment to listing prices or hardware recommendations.

Keep current coding order: finish text_draw_page review/tests -> page visual demonstration -> input/time -> original HUD screens. No UI framework, font migration or chip migration added by this discussion.

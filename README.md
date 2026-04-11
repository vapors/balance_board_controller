# Balance Board Controller Phase 2.2

This build adds:
- global profile cycling with BTN1 + BTN2 hold
- global reset with BTN3 + BTN4 hold and red LED ramp
- event-queue-based audio cue handling with placeholder WAV assets
- IMU-driven balance LED visualization for non-demo modes
- demo mode that no longer overwrites physical button state

## Profile mapping
- PROFILE_GAME -> MODE_IDLE + OUTPUT_LOCAL_ONLY
- PROFILE_GAMEPAD -> MODE_BLE_GAMEPAD + OUTPUT_BLE_GAMEPAD
- PROFILE_HYBRID -> MODE_IDLE + OUTPUT_HYBRID
- PROFILE_DEMO -> MODE_DEMO + OUTPUT_LOCAL_ONLY

## Filesystem audio
Upload SPIFFS after flashing:
- PlatformIO: Upload Filesystem Image
- or `pio run -t uploadfs`

## Placeholder WAV files included
These are temporary stand-ins so you can replace them later without changing filenames:
- /ui_click.wav
- /ui_confirm.wav
- /ui_warning.wav
- /ble_connected.wav
- /ble_disconnected.wav
- /reset_arming.wav
- /reset_triggered.wav
- /demo_scene_0.wav
- /demo_scene_1.wav
- /demo_scene_2.wav
- /demo_scene_3.wav
- /game_start.wav
- /game_over.wav
- /game_success.wav
- /game_fail.wav
- /game_score.wav
- /game_hit.wav
- /game_warning.wav

# ESP32-S3 Balance Board Controller Skeleton

This is a PlatformIO-ready starter project for your balance board / controller platform.

## Included subsystems
- TouchManager (MPR121 D-pad abstraction)
- ButtonManager (4 physical buttons with debounce)
- IMUManager (BNO085 quaternion + derived tilt/shake state)
- LedManager (centralized NeoPixel rendering)
- HapticsManager (4 PWM haptic channels)
- AudioManager (basic I2S tone feedback)
- EventBus (edge-driven input events)
- GameController (system mode switching scaffold)
- FeedbackManager (routes events to LEDs, haptics, and audio)

## Notes
- This is intentionally a clean architecture skeleton, not the final optimized firmware.
- Touch is treated as an isolated protected input path.
- Core pin assignments mirror your diagnostic firmware layout.
- Dual-core / FreeRTOS task partitioning can be added next once the single-loop architecture is stable.

## Suggested next steps
1. Create a new PlatformIO project for your ESP32-S3 board.
2. Replace the generated `src` folder and `platformio.ini` with the contents of this zip.
3. Build and resolve any local library/version differences.
4. Test subsystem bring-up one by one.
5. Then split time-sensitive subsystems across ESP32 cores deliberately.

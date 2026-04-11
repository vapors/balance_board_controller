#pragma once

enum class SystemMode {
  MODE_BOOT = 0,
  MODE_IDLE,
  MODE_BLE_GAMEPAD,
  MODE_DEMO,
};

enum class ControllerOutputMode {
  OUTPUT_LOCAL_ONLY = 0,
  OUTPUT_BLE_GAMEPAD,
  OUTPUT_HYBRID,
};

enum class RuntimeProfile {
  PROFILE_GAME = 0,
  PROFILE_GAMEPAD,
  PROFILE_HYBRID,
  PROFILE_DEMO,
};

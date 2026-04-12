#pragma once

#include <Arduino.h>

namespace BoardConfig {
static constexpr int PIN_IMU_INT = 38;
static constexpr int PIN_IMU_RST = 37;

static constexpr int PIN_LED1_DATA = 2;
static constexpr int PIN_LED2_DATA = 1;

static constexpr int PIN_BTN_1 = 11;//11
static constexpr int PIN_BTN_2 = 10;//10
static constexpr int PIN_I2S_DOUT = 5;
static constexpr int PIN_I2S_BCLK = 6;
static constexpr int PIN_I2S_LRC = 7;
static constexpr int PIN_I2C_SDA = 8;
static constexpr int PIN_I2C_SCL = 9;
static constexpr int PIN_BTN_3 = 4;//4
static constexpr int PIN_BTN_4 = 3;//3

static constexpr int PIN_MOTOR_FL = 12;
static constexpr int PIN_MOTOR_FR = 13;
static constexpr int PIN_MOTOR_RL = 14;
static constexpr int PIN_MOTOR_RR = 15;

//web BLE service/characteristic UUIDs
static constexpr const char* WEBBLE_SERVICE_UUID = "7d940001-8f91-4d3d-bb8a-6c8f4a7a0001";
static constexpr const char* WEBBLE_COMMAND_CHAR_UUID = "7d940002-8f91-4d3d-bb8a-6c8f4a7a0001";

static constexpr uint32_t I2C_CLOCK_HZ = 100000;
static constexpr uint32_t TOUCH_UPDATE_MS = 10;
static constexpr uint32_t BUTTON_UPDATE_MS = 10;
static constexpr uint32_t BUTTON_DEBOUNCE_MS = 18;  // NEW
static constexpr uint32_t IMU_UPDATE_MS = 10;
static constexpr uint32_t LOGIC_UPDATE_MS = 16;
static constexpr uint32_t LED_UPDATE_MS = 16;
static constexpr uint32_t HAPTICS_UPDATE_MS = 10;
static constexpr uint32_t AUDIO_UPDATE_MS = 10;
static constexpr uint32_t BLE_UPDATE_MS = 12;
static constexpr uint32_t STATUS_UPDATE_MS = 1000;

// Center ring and outer perimeter are separate strips.
static constexpr int LED_CENTER_COUNT = 60;
static constexpr int LED_EDGE_COUNT = 295;
static constexpr int LED_BRIGHTNESS = 48;

static constexpr uint8_t TOUCH_THRESHOLD = 10;
static constexpr uint8_t RELEASE_THRESHOLD = 6;
static constexpr uint16_t TOUCH_MASK = 0x003F; // electrodes 0..4 for d-pad + center
static constexpr uint8_t TOUCH_ADDR = 0x5A;





static constexpr int AUDIO_SAMPLE_HZ = 22050;
static constexpr int MOTOR_PWM_FREQ = 20000;
static constexpr int MOTOR_PWM_RES = 8;
static constexpr int MOTOR_PWM_MAX = 255;

static constexpr float TILT_DEADZONE_DEG = 4.0f;

static constexpr float TILT_MAX_DEG = 15.0f;

static constexpr float TILT_PITCH_MAX_DEG = 12.0f;
static constexpr float TILT_ROLL_MAX_DEG  = 25.0f;
static constexpr float TILT_PITCH_DEADZONE_DEG = 2.0f;
static constexpr float TILT_ROLL_DEADZONE_DEG  = 3.0f;

static constexpr float LED_PITCH_VIS_MAX_DEG = 10.0f;
static constexpr float LED_ROLL_VIS_MAX_DEG  = 25.0f;
static constexpr float LED_OUTER_ANGLE_OFFSET_DEG = -90.0f;
static constexpr float SHAKE_GYRO_THRESHOLD = 2.8f;

static constexpr uint32_t DEMO_STEP_MS = 1200;
static constexpr uint32_t MODE_CHORD_HOLD_MS = 350;
static constexpr uint32_t RESET_HOLD_MS = 3000;
static constexpr uint32_t RESET_REARM_LOCKOUT_MS = 1000;

static constexpr const char* BLE_DEVICE_NAME = "BalanceLab-RB";
static constexpr const char* BLE_MANUFACTURER = "Scott-Milich";


static constexpr float AUDIO_MASTER_GAIN = 0.10f;

static constexpr const char* AUDIO_GAME_MODE = "/game_mode.wav";
static constexpr const char* AUDIO_GAMEPAD_MODE = "/gamepad_mode.wav";
static constexpr const char* AUDIO_HYBRID_MODE = "/hybrid_mode.wav";
static constexpr const char* AUDIO_DEMO_MODE = "/demo_mode.wav";

static constexpr const char* AUDIO_UI_CLICK = "/ui_click.wav";
static constexpr const char* AUDIO_UI_CONFIRM = "/ui_confirm.wav";
static constexpr const char* AUDIO_UI_WARNING = "/ui_warning.wav";
static constexpr const char* AUDIO_BLE_CONNECTED = "/ble_connected.wav";
static constexpr const char* AUDIO_BLE_SUBPROFILE_MENU_ENTER = "/ble_connected.wav";
static constexpr const char* AUDIO_BLE_SUBPROFILE_CHANGED = "/ui_warning.wav";
static constexpr const char* AUDIO_BLE_DISCONNECTED = "/ble_disconnected.wav";
static constexpr const char* AUDIO_RESET_ARMING = "/reset_arming.wav";
static constexpr const char* AUDIO_RESET_TRIGGERED = "/reset_triggered.wav";
static constexpr const char* AUDIO_DEMO_SCENE_0 = "/demo_scene_0.wav";
static constexpr const char* AUDIO_DEMO_SCENE_1 = "/demo_scene_0.wav";
static constexpr const char* AUDIO_DEMO_SCENE_2 = "/demo_scene_0.wav";
static constexpr const char* AUDIO_DEMO_SCENE_3 = "/demo_scene_2.wav";
static constexpr const char* AUDIO_GAME_START = "/game_start.wav";
static constexpr const char* AUDIO_GAME_OVER = "/game_over.wav";
static constexpr const char* AUDIO_GAME_SUCCESS = "/game_success.wav";
static constexpr const char* AUDIO_GAME_FAIL = "/game_fail.wav";
static constexpr const char* AUDIO_GAME_SCORE = "/game_score.wav";
static constexpr const char* AUDIO_GAME_HIT = "/game_hit.wav";
static constexpr const char* AUDIO_GAME_WARNING = "/game_warning.wav";
} // namespace BoardConfig

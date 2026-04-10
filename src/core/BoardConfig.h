#pragma once

#include <Arduino.h>

namespace BoardConfig {

// IMU
static constexpr int PIN_IMU_INT = 38;
static constexpr int PIN_IMU_RST = 37;

// LEDs
static constexpr int PIN_LED1_DATA = 1;
static constexpr int PIN_LED2_DATA = 2;
static constexpr int LEDS_PER_STRIP = 325;
static constexpr int LED_BRIGHTNESS = 48;

// Buttons
static constexpr int PIN_BTN_1 = 3;
static constexpr int PIN_BTN_2 = 4;
static constexpr int PIN_BTN_3 = 10;
static constexpr int PIN_BTN_4 = 11;

// Audio
static constexpr int PIN_I2S_DOUT = 5;
static constexpr int PIN_I2S_BCLK = 6;
static constexpr int PIN_I2S_LRC  = 7;
static constexpr int AUDIO_SAMPLE_HZ = 22050;

// I2C
static constexpr int PIN_I2C_SDA = 8;
static constexpr int PIN_I2C_SCL = 9;
static constexpr uint32_t I2C_CLOCK_HZ = 100000;

// Haptics / motors
static constexpr int PIN_MOTOR_FL = 12;
static constexpr int PIN_MOTOR_FR = 13;
static constexpr int PIN_MOTOR_RL = 14;
static constexpr int PIN_MOTOR_RR = 15;
static constexpr int MOTOR_PWM_FREQ = 20000;
static constexpr int MOTOR_PWM_RES = 8;
static constexpr int MOTOR_PWM_MAX = 255;

// Touch
static constexpr uint8_t TOUCH_ADDRESS = 0x5A;
static constexpr uint8_t TOUCH_THRESHOLD = 4;
static constexpr uint8_t RELEASE_THRESHOLD = 3;
static constexpr uint16_t TOUCH_MASK = 0x001F; // electrodes 0-4 => up/down/left/right/center

// Task/update rates
static constexpr uint32_t TOUCH_UPDATE_MS = 10;
static constexpr uint32_t BUTTON_UPDATE_MS = 10;
static constexpr uint32_t IMU_UPDATE_MS = 10;
static constexpr uint32_t LOGIC_UPDATE_MS = 10;
static constexpr uint32_t LED_UPDATE_MS = 16;
static constexpr uint32_t HAPTICS_UPDATE_MS = 10;
static constexpr uint32_t AUDIO_UPDATE_MS = 5;

} // namespace BoardConfig

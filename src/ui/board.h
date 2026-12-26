#pragma once

#include <Arduino.h>

// JC3248W535C_I_Y: AXS15231B QSPI display and capacitive touch.
constexpr uint8_t DISPLAY_BACKLIGHT_PIN = 1;
constexpr uint8_t DISPLAY_BACKLIGHT_LEDC_CHANNEL = 0;
constexpr uint32_t DISPLAY_BACKLIGHT_PWM_FREQUENCY = 10000;
constexpr uint8_t DISPLAY_BACKLIGHT_PWM_RESOLUTION = 8;
constexpr uint8_t DISPLAY_BACKLIGHT_MAX_LEVEL = 255;
constexpr float DISPLAY_BACKLIGHT_INPUT_PER_LEVEL = 0.1f;
constexpr int8_t DISPLAY_QSPI_CS = 45;
constexpr int8_t DISPLAY_QSPI_SCK = 47;
constexpr int8_t DISPLAY_QSPI_D0 = 21;
constexpr int8_t DISPLAY_QSPI_D1 = 48;
constexpr int8_t DISPLAY_QSPI_D2 = 40;
constexpr int8_t DISPLAY_QSPI_D3 = 39;

// Display touch controller I2C; external sensors use a separate bus.
constexpr uint8_t BOARD_I2C_SDA = 4;
constexpr uint8_t BOARD_I2C_SCL = 8;
constexpr uint8_t TOUCH_I2C_ADDRESS = 0x3B;
constexpr uint8_t BOARD_BATTERY_ADC_PIN = 5;
constexpr float BOARD_BATTERY_DIVIDER_RATIO = 1.70f;

bool display_board_init();
void display_board_set_backlight(uint8_t brightness);
float display_board_read_battery_voltage(float* adc_voltage = nullptr);

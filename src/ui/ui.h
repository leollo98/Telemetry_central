
#pragma once

#include <lvgl.h>

void ui_init();
void ui_loop();

void ui_update_sensors(
	float temperature,
	float humidity,
	float pressure,
	float co2,
	float light1,
	float light2);
void ui_update_diagnostics(const float measured[6], const float temperatures[2],
	uint16_t backlight, uint8_t bmp_address, const char* ip_address,
	float battery_adc_voltage, float battery_voltage, uint8_t battery_percent,
	bool battery_valid);

void ui_set_status(bool online, int8_t rssi);
void ui_set_ip_address(const char* ip_address);
void ui_set_battery_status(uint8_t percent, bool valid);
void ui_set_sensor_status(uint8_t index, bool healthy);
void ui_show_message(const char* message);
void ui_clear_message();
void ui_update_begin();
void ui_update_progress(uint8_t percent);
void ui_update_error(const char* message);
void ui_update_finish_error();

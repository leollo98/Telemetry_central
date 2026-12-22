#include <main.h>

#include <math.h>
#include <esp_system.h>

#include <sensors/sensors.h>

namespace {
#ifdef SIMULATED_MODE
constexpr uint16_t SENSOR_UPDATE_INTERVAL_MS = SIMULATED_UPDATE_INTERVAL_MS;
#else
constexpr uint16_t SENSOR_UPDATE_INTERVAL_MS = 100;
#endif

uint64_t schedule_ms[4] = {};
uint64_t health_failure_count = 0;
uint8_t display_brightness = DISPLAY_BACKLIGHT_MAX_LEVEL;
bool reboot_at_night = false;
String device_ip_address;

void resetOnTime(const tm& current_time) {
  if (current_time.tm_hour == 4 && current_time.tm_min == 0 &&
      current_time.tm_sec >= 5 && reboot_at_night) {
    espRestartSafe();
  }
}

void wifiInit() {
  WiFi.mode(WIFI_STA);
  delay(10);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  for (uint8_t attempt = 0; !WiFi.isConnected() && attempt < MAX_ITER;
       ++attempt) {
    if (attempt == 0) {
      ui_show_message("Conectando ao Wi-Fi...");
    }
    ui_loop();
    Serial.print('.');
    delay(50);
  }

  Serial.println();
  ui_clear_message();
  const bool wifi_ok = WiFi.isConnected();
  ui_set_status(wifi_ok, wifi_ok ? WiFi.RSSI() : -127);
  if (!wifi_ok) {
    espRestartSafe();
  } else {
    device_ip_address = WiFi.localIP().toString();
    ui_set_ip_address(device_ip_address.c_str());
  }
}

void timerInit() {
  const uint64_t now = millis();
  for (uint8_t i = 0; i < 4; ++i) {
    schedule_ms[i] = now;
  }
}

void updateBacklight() {
  float light_sum = medido[2] + medido[3];
  if (!isfinite(light_sum) || light_sum < 0.0f) {
    light_sum = 0.0f;
  } else if (light_sum > DISPLAY_BACKLIGHT_MAX_LEVEL) {
    light_sum = DISPLAY_BACKLIGHT_MAX_LEVEL;
  }
  const uint8_t target_brightness = static_cast<uint8_t>(light_sum + 0.5f);

  if (display_brightness < target_brightness) {
    ++display_brightness;
  } else if (display_brightness > target_brightness) {
    --display_brightness;
  }
  display_board_set_backlight(display_brightness);
}

void updateUiSensors() {
  ui_update_sensors(medido[0], medido[5], medido[1] / 1e2, medido[4],
                    medido[3], medido[2]);
  ui_update_diagnostics(medido, tempetura, display_brightness,
                        sensorsBmpAddress(), device_ip_address.c_str());
}

void checkSystemHealth() {
  const bool wifi_ok = WiFi.isConnected();
  ui_set_status(wifi_ok, wifi_ok ? WiFi.RSSI() : -127);
  health_failure_count += !wifi_ok + sensorsCheck();
  if (health_failure_count >= MAX_ITER) {
    espRestartSafe();
  }
}

void updateBatteryStatus() {
  const float voltage = display_board_read_battery_voltage();
  const bool valid = voltage > 0.5f;
  if (!valid) {
    ui_set_battery_status(0, false);
    return;
  }

  const float min_voltage = SUPERCAP_MIN_VOLTAGE;
  const float max_voltage = SUPERCAP_MAX_VOLTAGE;
  float energy_fraction =
      (voltage * voltage - min_voltage * min_voltage) /
      (max_voltage * max_voltage - min_voltage * min_voltage);
  if (energy_fraction < 0.0f) {
    energy_fraction = 0.0f;
  } else if (energy_fraction > 1.0f) {
    energy_fraction = 1.0f;
  }
  ui_set_battery_status((uint8_t)(energy_fraction * 100.0f + 0.5f), true);
}
}  // namespace

/// @brief Leituras compartilhadas com a interface e o servidor.
float medido[6] = {};
float tempetura[2] = {};
bool update = false;

void setup() {
  Serial.begin(115200);
  Serial.println("(┛ಠ_ಠ)┛彡┻━┻");

  if (!display_board_init()) {
    while (true) {
      delay(1000);
    }
  }

  ui_init();
  ui_set_status(false, -127);
  ui_set_battery_status(0, false);
  display_board_set_backlight(display_brightness);

  wifiInit();
  ArduinoOTAInit();
  serverSetup();
  sensorsInit();
  fastledinit();
  timerInit();
  Serial.println("init OK");
}

void loop() {
  const uint64_t now = millis();

  ArduinoOTA.handle();
  if (schedule_ms[0] + 15 <= now) {
    updateBacklight();
    schedule_ms[0] += 15;
  }

  if (schedule_ms[1] + SENSOR_UPDATE_INTERVAL_MS <= now) {
    ArduinoOTA.handle();
    sensorsRead();
    updateUiSensors();
    schedule_ms[1] += SENSOR_UPDATE_INTERVAL_MS;
  }

  if (schedule_ms[2] + 500 <= now) {
    ArduinoOTA.handle();
    sensorsReadLight();
    updateBatteryStatus();
    onTimer();
    resetOnTime(localTime());
    checkSystemHealth();
    schedule_ms[2] += 500;
  }

  if (schedule_ms[3] + 600000 <= now) {
    ArduinoOTA.handle();
    reboot_at_night = true;
    schedule_ms[3] += 600000;
  }

  while (update) {
    ArduinoOTA.handle();
    ui_loop();
    delay(5);
  }

  ui_loop();
  delay(5);
}

#include <main.h>

#include <math.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <sensors/sensors.h>

namespace {
#ifdef SIMULATED_MODE
constexpr uint16_t SENSOR_UPDATE_INTERVAL_MS = SIMULATED_UPDATE_INTERVAL_MS;
#else
constexpr uint16_t SENSOR_UPDATE_INTERVAL_MS = 100;
#endif

uint64_t schedule_ms[4] = {};
uint64_t health_failure_count = 0;
volatile uint8_t display_brightness = DISPLAY_BACKLIGHT_MAX_LEVEL;
volatile uint8_t backlight_target = DISPLAY_BACKLIGHT_MAX_LEVEL;
bool reboot_at_night = false;
String device_ip_address;
float battery_adc_voltage = 0.0f;
float battery_voltage = 0.0f;
uint8_t battery_percent = 0;
bool battery_voltage_valid = false;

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

void updateBacklightTarget() {
  float light_sum = medido[2] + medido[3];
  if (!isfinite(light_sum) || light_sum < 0.0f) {
    light_sum = 0.0f;
  }
  const float target_level = light_sum / DISPLAY_BACKLIGHT_INPUT_PER_LEVEL;
  const uint8_t target_brightness = target_level >= DISPLAY_BACKLIGHT_MAX_LEVEL
      ? DISPLAY_BACKLIGHT_MAX_LEVEL
      : static_cast<uint8_t>(target_level + 0.5f);
  backlight_target = target_brightness;
}

void backlightTask(void*) {
  TickType_t last_wake = xTaskGetTickCount();
  const TickType_t interval = pdMS_TO_TICKS(10);
  for (;;) {
    const uint8_t target_brightness = backlight_target;
    if (display_brightness < target_brightness) {
      ++display_brightness;
    } else if (display_brightness > target_brightness) {
      --display_brightness;
    }
    display_board_set_backlight(display_brightness);
    vTaskDelayUntil(&last_wake, interval);
  }
}

void startBacklightTask() {
  xTaskCreatePinnedToCore(backlightTask, "backlight", 2048, nullptr, 2,
                          nullptr, 1);
}

void updateUiSensors() {
  ui_update_sensors(medido[0], medido[5], medido[1] / 1e2, medido[4],
                    medido[3], medido[2]);
  ui_update_diagnostics(medido, tempetura, display_brightness,
                        sensorsBmpAddress(), device_ip_address.c_str(),
                        battery_adc_voltage, battery_voltage, battery_percent,
                        battery_voltage_valid);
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
  static uint32_t last_battery_log_ms = 0;
  const uint32_t now = millis();
  const bool should_log = now - last_battery_log_ms >= 5000;
  battery_voltage = display_board_read_battery_voltage(&battery_adc_voltage);
  battery_voltage_valid = battery_voltage > 0.5f;
  if (!battery_voltage_valid) {
    battery_percent = 0;
    ui_set_battery_status(0, false);
    if (should_log) {
      Serial.printf("[BATERIA] leitura invalida: Vadc=%.3f V, Vbat=%.3f V\n",
                    battery_adc_voltage, battery_voltage);
      last_battery_log_ms = now;
    }
    return;
  }

  const float min_voltage = SUPERCAP_MIN_VOLTAGE;
  const float max_voltage = SUPERCAP_MAX_VOLTAGE;
  float energy_fraction =
      (battery_voltage * battery_voltage - min_voltage * min_voltage) /
      (max_voltage * max_voltage - min_voltage * min_voltage);
  if (energy_fraction < 0.0f) {
    energy_fraction = 0.0f;
  } else if (energy_fraction > 1.0f) {
    energy_fraction = 1.0f;
  }
  battery_percent = (uint8_t)(energy_fraction * 100.0f + 0.5f);
  ui_set_battery_status(battery_percent, true);
  if (should_log) {
    Serial.printf("[BATERIA] Vadc=%.3f V | Vbat=%.3f x %.2f = %.3f V | carga=%u%%\n",
                  battery_adc_voltage, battery_adc_voltage,
                  BOARD_BATTERY_DIVIDER_RATIO, battery_voltage, battery_percent);
    last_battery_log_ms = now;
  }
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
  updateBatteryStatus();
  ui_set_status(false, -127);
  display_board_set_backlight(display_brightness);

  wifiInit();
  ArduinoOTAInit();
  serverSetup();
  sensorsInit();
  fastledinit();
  timerInit();
  startBacklightTask();
  Serial.println("init OK");
}

void loop() {
  const uint64_t now = millis();

  if (schedule_ms[2] + 500 <= now) {
    updateBatteryStatus();
    onTimer();
    resetOnTime(localTime());
    checkSystemHealth();
    schedule_ms[2] += 500;
  }

  ArduinoOTA.handle();
  if (schedule_ms[1] + SENSOR_UPDATE_INTERVAL_MS <= now) {
    ArduinoOTA.handle();
    sensorsRead();
    updateBacklightTarget();
    updateUiSensors();
    schedule_ms[1] += SENSOR_UPDATE_INTERVAL_MS;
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

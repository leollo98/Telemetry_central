#include "board.h"

#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <lvgl.h>

#include <config.h>

namespace {
constexpr uint16_t PANEL_NATIVE_WIDTH = 320;
constexpr uint16_t PANEL_NATIVE_HEIGHT = 480;
constexpr uint16_t DISPLAY_WIDTH = 480;
constexpr uint16_t DISPLAY_HEIGHT = 320;
constexpr uint8_t TOUCH_READ_LENGTH = 8;
constexpr uint8_t TOUCH_COMMAND_LENGTH = 11;
constexpr uint8_t DRAW_BUFFER_LINES = 24;
constexpr uint8_t BATTERY_ADC_SAMPLES = 16;

Arduino_DataBus* qspi = new Arduino_ESP32QSPI(
    DISPLAY_QSPI_CS,
    DISPLAY_QSPI_SCK,
    DISPLAY_QSPI_D0,
    DISPLAY_QSPI_D1,
    DISPLAY_QSPI_D2,
    DISPLAY_QSPI_D3);

Arduino_GFX* panel = new Arduino_AXS15231B(
    qspi,
    GFX_NOT_DEFINED,
    0,
    false,
    PANEL_NATIVE_WIDTH,
    PANEL_NATIVE_HEIGHT);

// The AXS15231B needs a full-frame canvas for stable QSPI updates.
Arduino_Canvas* canvas = new Arduino_Canvas(
    PANEL_NATIVE_WIDTH,
    PANEL_NATIVE_HEIGHT,
    panel,
    0,
    0,
    0);

lv_color_t draw_buffer[DISPLAY_WIDTH * DRAW_BUFFER_LINES];
lv_point_t last_touch_point = {0, 0};
#ifdef LOGS
lv_point_t last_logged_touch_point = {-1, -1};
bool touch_active = false;

void log_touch_release() {
  if (!touch_active) {
    return;
  }
  Serial.printf("TOUCH,RELEASE,%d,%d\n", last_touch_point.x, last_touch_point.y);
  touch_active = false;
  last_logged_touch_point = {-1, -1};
}
#endif

uint32_t lvgl_tick() { return millis(); }

void flush_display(lv_display_t* display, const lv_area_t* area,
                   uint8_t* pixels) {
  const uint16_t width = area->x2 - area->x1 + 1;
  const uint16_t height = area->y2 - area->y1 + 1;
  const uint16_t* source = reinterpret_cast<const uint16_t*>(pixels);

  // The AXS15231B only renders reliably in its native portrait orientation.
  // Rotate LVGL's landscape pixels into the portrait canvas in software.
  for (uint16_t y = 0; y < height; ++y) {
    for (uint16_t x = 0; x < width; ++x) {
      const uint16_t landscape_x = area->x1 + x;
      const uint16_t landscape_y = area->y1 + y;
      const uint16_t panel_x = landscape_y;
      const uint16_t panel_y = PANEL_NATIVE_HEIGHT - 1 - landscape_x;
      canvas->drawPixel(panel_x, panel_y, source[y * width + x]);
    }
  }

  if (lv_display_flush_is_last(display)) {
    canvas->flush();
  }
  lv_display_flush_ready(display);
}

void read_touch(lv_indev_t*, lv_indev_data_t* data) {
  uint8_t response[TOUCH_READ_LENGTH] = {0};
  const uint8_t command[TOUCH_COMMAND_LENGTH] = {
      0xB5, 0xAB, 0xA5, 0x5A, 0x00, 0x00,
      0x00, TOUCH_READ_LENGTH, 0x00, 0x00, 0x00};

  Wire.beginTransmission(TOUCH_I2C_ADDRESS);
  Wire.write(command, sizeof(command));
  if (Wire.endTransmission() != 0 ||
      Wire.requestFrom(TOUCH_I2C_ADDRESS, TOUCH_READ_LENGTH) != TOUCH_READ_LENGTH) {
    data->state = LV_INDEV_STATE_RELEASED;
    data->point = last_touch_point;
#ifdef LOGS
    log_touch_release();
#endif
    return;
  }

  for (uint8_t i = 0; i < TOUCH_READ_LENGTH; ++i) {
    response[i] = Wire.read();
  }

  // The panel driver in DEMO_LVGL accepts exactly one valid touch point.
  // Values such as 0xFF are invalid frames, not a pressed touch.
  if (response[1] != 1) {
    data->state = LV_INDEV_STATE_RELEASED;
    data->point = last_touch_point;
#ifdef LOGS
    log_touch_release();
#endif
    return;
  }

  const uint16_t raw_x = ((response[2] & 0x0F) << 8) | response[3];
  const uint16_t raw_y = ((response[4] & 0x0F) << 8) | response[5];
  if (raw_x >= PANEL_NATIVE_WIDTH || raw_y >= PANEL_NATIVE_HEIGHT) {
    data->state = LV_INDEV_STATE_RELEASED;
    data->point = last_touch_point;
#ifdef LOGS
    log_touch_release();
#endif
    return;
  }

  // Inverse of the landscape-pixel to portrait-panel mapping above.
  last_touch_point.x = PANEL_NATIVE_HEIGHT - 1 - raw_y;
  last_touch_point.y = raw_x;
  data->point = last_touch_point;
  data->state = LV_INDEV_STATE_PRESSED;

#ifdef LOGS
  if (!touch_active) {
    touch_active = true;
    Serial.printf("TOUCH,PRESS,%d,%d\n", last_touch_point.x, last_touch_point.y);
  } else if (last_touch_point.x != last_logged_touch_point.x ||
             last_touch_point.y != last_logged_touch_point.y) {
    Serial.printf("TOUCH,MOVE,%d,%d\n", last_touch_point.x, last_touch_point.y);
  }
  last_logged_touch_point = last_touch_point;
#endif

}
}  // namespace

bool display_board_init() {
  Wire.begin(BOARD_I2C_SDA, BOARD_I2C_SCL);
  Wire.setClock(100000);

  analogReadResolution(12);
  analogSetPinAttenuation(BOARD_BATTERY_ADC_PIN, ADC_11db);
  pinMode(BOARD_BATTERY_ADC_PIN, INPUT);

  pinMode(DISPLAY_BACKLIGHT_PIN, OUTPUT);
  if (ledcSetup(DISPLAY_BACKLIGHT_LEDC_CHANNEL,
                DISPLAY_BACKLIGHT_PWM_FREQUENCY,
                DISPLAY_BACKLIGHT_PWM_RESOLUTION) == 0) {
    Serial.println("Falha ao configurar PWM LEDC do backlight");
    return false;
  }
  ledcAttachPin(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_LEDC_CHANNEL);

  if (!canvas->begin()) {
    Serial.println("JC3248W535C display initialization failed");
    return false;
  }

  lv_init();
  lv_tick_set_cb(lvgl_tick);

  lv_display_t* display = lv_display_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(
      display,
      draw_buffer,
      nullptr,
      sizeof(draw_buffer),
      LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, flush_display);

  lv_indev_t* touch = lv_indev_create();
  lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(touch, read_touch);
  lv_indev_set_gesture_min_distance(touch, 30);
  lv_indev_set_gesture_min_velocity(touch, 0);
  return true;
}

void display_board_set_backlight(uint8_t brightness) {
	if (brightness > DISPLAY_BACKLIGHT_MAX_LEVEL) {
		brightness = DISPLAY_BACKLIGHT_MAX_LEVEL;
	}
	ledcWrite(DISPLAY_BACKLIGHT_LEDC_CHANNEL, brightness);
}

float display_board_read_battery_voltage(float* adc_voltage_out) {
  uint32_t millivolts_sum = 0;
  for (uint8_t i = 0; i < BATTERY_ADC_SAMPLES; ++i) {
    millivolts_sum += analogReadMilliVolts(BOARD_BATTERY_ADC_PIN);
  }
  const float adc_voltage = millivolts_sum /
      (1000.0f * BATTERY_ADC_SAMPLES);
  if (adc_voltage_out != nullptr) {
    *adc_voltage_out = adc_voltage;
  }
  return adc_voltage * BOARD_BATTERY_DIVIDER_RATIO;
}

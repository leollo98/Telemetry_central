
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <config.h>
#include <ui/board.h>
#include "ui.h"

// =====================================================
// CONFIGURAÇÃO DA TELA
// =====================================================

#define SCREEN_W 480
#define SCREEN_H 320

#define CARD_W 145
#define CARD_H 78

#define CARD_X1 10
#define CARD_X2 167
#define CARD_X3 324

#define CARD_Y1 82
#define CARD_Y2 185

#define HISTORY_INTERVAL 300000UL
#define DETAIL_HISTORY_POINTS 73
#define DYNAMIC_RANGE_READY_POINTS 37
#define DYNAMIC_RANGE_POINTS 25
#define WEATHER_SAMPLE_INTERVAL HISTORY_INTERVAL
#define WEATHER_TREND_SAMPLES 37

// =====================================================
// CORES
// =====================================================

#define COLOR_BG 0x0B1220
#define COLOR_CARD 0x19283B
#define COLOR_WHITE 0xFFFFFF
#define COLOR_GRAY 0x94A3B8

#define COLOR_TEMP 0xF59E0B
#define COLOR_HUMID 0x38BDF8
#define COLOR_PRESS 0xA78BFA
#define COLOR_CO2 0x34D399
#define COLOR_LIGHT1 0xFBBF24
#define COLOR_LIGHT2 0x22D3EE

// =====================================================
// LIMITES DOS GRÁFICOS
// =====================================================

static const float default_history_min[6] = {
	0,	  // Temperatura
	0,	  // Umidade
	900,  // Pressão (hPa)
	0,	  // CO2
	0,	  // Luz 1
	0	  // Luz 2
};

static const float default_history_max[6] = {
	50,	   // Temperatura
	100,   // Umidade
	1100,  // Pressão (hPa)
	3000,  // CO2
	2000,  // Luz 1
	2000   // Luz 2
};

// =====================================================
// OBJETOS LVGL
// =====================================================

static lv_obj_t* screen;

static lv_obj_t* sensor_value[6];
static lv_obj_t* sensor_title[6];
static lv_obj_t* sensor_unit[6];

static lv_obj_t* sensor_status[6];
static lv_obj_t* sensor_icon[6];
static lv_obj_t* thermometer_stem;
static lv_obj_t* thermometer_bulb;
static lv_obj_t* thermometer_mercury;

static lv_obj_t* detail_view;
static lv_obj_t* diagnostic_view;
static lv_obj_t* diagnostic_values;
static lv_obj_t* ota_view;
static lv_obj_t* ota_error_label;
static uint8_t last_ota_percent = 255;
static lv_obj_t* detail_title;
static lv_obj_t* detail_value;
static lv_obj_t* detail_stats;
static lv_obj_t* weather_label;
static lv_obj_t* detail_sensor_status;
static lv_obj_t* detail_chart;
static lv_chart_series_t* detail_series;
static int8_t selected_sensor = -1;
static float current_values[6] = {};
static bool has_sensor_values = false;
static bool sensor_healthy[6] = {};
static float history_values[6][DETAIL_HISTORY_POINTS] = {};
static uint8_t history_count = 0;
static uint8_t history_next = 0;
static float pressure_trend_history[WEATHER_TREND_SAMPLES] = {};
static uint8_t pressure_trend_count = 0;
static uint8_t pressure_trend_next = 0;
static uint32_t pressure_trend_last_sample = 0;
static bool pressure_trend_started = false;
static char weather_summary[96] = "Tendencia: coletando dados por ate 3 h";
static uint32_t weather_summary_color = COLOR_GRAY;

static lv_obj_t* status_label;
static lv_obj_t* wifi_arcs[3];
static lv_obj_t* wifi_dot;
static lv_obj_t* battery_body;
static lv_obj_t* battery_terminal;
static lv_obj_t* battery_fill;
static lv_obj_t* battery_label;
static lv_obj_t* message_label;
static lv_obj_t* footer_label;
static lv_obj_t* date_label;
static lv_obj_t* time_label;
static lv_obj_t* update_bar;
static bool update_active = false;
static uint32_t last_clock_update = 0;

static const char* sensor_names[6] = {
	"TEMPERATURA", "UMIDADE", "PRESSAO", "CO2", "LUZ LATERAL", "LUZ SUPERIOR"};
static const char* sensor_units[6] = {"C", "%", "hPa", "ppm", "lux", "lux"};
static const uint32_t sensor_colors[6] = {
	COLOR_TEMP, COLOR_HUMID, COLOR_PRESS, COLOR_CO2, COLOR_LIGHT1, COLOR_LIGHT2};
static const char* sensor_icons[6] = {
	"", LV_SYMBOL_TINT, LV_SYMBOL_UP LV_SYMBOL_DOWN, "CO2",
	LV_SYMBOL_EYE_OPEN, LV_SYMBOL_EYE_OPEN};

static uint32_t sensor_value_color(uint8_t index, float value) {
	if (!isfinite(value)) {
		return sensor_colors[index];
	}
	if (index == 0) {
		if (value < 22.0f) return 0x22D3EE;
		if (value > 26.0f) return 0xF97316;
		return 0x34D399;
	}
	if (index == 1) {
		if (value < 35.0f) return 0xF97316;
		if (value > 80.0f) return 0x3B82F6;
		return 0x34D399;
	}
	return sensor_colors[index];
}

static void update_condition_icon(uint8_t index, float value) {
	if (index > 1 || sensor_icon[index] == nullptr || index == 0) {
		return;
	}
	if (!isfinite(value)) {
		lv_label_set_text(sensor_icon[index], "");
		return;
	}

	if (value < 35.0f) {
		lv_label_set_text(sensor_icon[index],
						  LV_SYMBOL_BULLET LV_SYMBOL_BULLET LV_SYMBOL_BULLET);
	} else {
		lv_label_set_text(sensor_icon[index], LV_SYMBOL_TINT);
	}
}

static void show_sensor_detail(uint8_t index);
static void update_detail_values();

static void create_section_label(const char* text, uint16_t x, uint16_t y) {
	lv_obj_t* label = lv_label_create(screen);
	lv_label_set_text(label, text);
	lv_obj_set_pos(label, x, y);
	lv_obj_set_style_text_color(label, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
}

static void diagnostic_gesture_event(lv_event_t* event) {
	LV_UNUSED(event);
	if (update_active) {
		return;
	}

	lv_indev_t* indev = lv_indev_active();
	const lv_dir_t direction = lv_indev_get_gesture_dir(indev);
	if (lv_obj_has_flag(diagnostic_view, LV_OBJ_FLAG_HIDDEN)) {
		if (selected_sensor < 0 && direction == LV_DIR_LEFT) {
			lv_obj_clear_flag(diagnostic_view, LV_OBJ_FLAG_HIDDEN);
			lv_obj_move_foreground(diagnostic_view);
			lv_indev_wait_release(indev);
		}
	} else if (direction == LV_DIR_RIGHT) {
		lv_obj_add_flag(diagnostic_view, LV_OBJ_FLAG_HIDDEN);
		lv_indev_wait_release(indev);
	}
}

static void detail_gesture_event(lv_event_t* event) {
	LV_UNUSED(event);
	if (selected_sensor < 0 || update_active) {
		return;
	}

	lv_indev_t* indev = lv_indev_active();
	const lv_dir_t direction = lv_indev_get_gesture_dir(indev);
	if (direction == LV_DIR_LEFT || direction == LV_DIR_RIGHT) {
		selected_sensor = -1;
		lv_obj_add_flag(detail_view, LV_OBJ_FLAG_HIDDEN);
		lv_indev_wait_release(indev);
	}
}

static void sensor_card_event(lv_event_t* event) {
	if (lv_event_get_code(event) == LV_EVENT_PRESSED) {
		const uint8_t index = (uint8_t)(uintptr_t)lv_event_get_user_data(event);
		show_sensor_detail(index);
	}
}

static void make_sensor_object_clickable(lv_obj_t* object, uint8_t index) {
	lv_obj_add_flag(object, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_add_flag(object, LV_OBJ_FLAG_GESTURE_BUBBLE);
	lv_obj_add_event_cb(object, sensor_card_event, LV_EVENT_PRESSED,
						(void*)(uintptr_t)index);
	lv_obj_add_event_cb(object, diagnostic_gesture_event, LV_EVENT_GESTURE, nullptr);
}

// =====================================================
// CRIA CARTÃO DE SENSOR
// =====================================================

static void create_sensor_card(
	uint8_t index,
	const char* title,
	const char* unit,
	uint16_t x,
	uint16_t y,
	uint32_t color) {
	// Cartão
	lv_obj_t* card = lv_obj_create(screen);
	make_sensor_object_clickable(card, index);

	lv_obj_set_size(card, CARD_W, CARD_H);
	lv_obj_set_pos(card, x, y);

	lv_obj_set_style_bg_color(
		card, lv_color_hex(COLOR_CARD), 0);

	lv_obj_set_style_bg_opa(
		card, LV_OPA_COVER, 0);

	lv_obj_set_style_radius(card, 12, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, 0, 0);

	lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

	// Indicador de funcionamento do sensor.
	sensor_status[index] = lv_obj_create(card);
	make_sensor_object_clickable(sensor_status[index], index);
	lv_obj_set_size(sensor_status[index], 8, 8);
	lv_obj_set_pos(sensor_status[index], CARD_W - 18, 8);
	lv_obj_set_style_radius(sensor_status[index], LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(sensor_status[index], lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_bg_opa(sensor_status[index], LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(sensor_status[index], 0, 0);
	lv_obj_set_style_pad_all(sensor_status[index], 0, 0);
	lv_obj_clear_flag(sensor_status[index], LV_OBJ_FLAG_SCROLLABLE);

	// Título
	sensor_title[index] = lv_label_create(card);
	make_sensor_object_clickable(sensor_title[index], index);

	lv_label_set_text(
		sensor_title[index], title);

	lv_obj_set_pos(
		sensor_title[index], 10, 8);

	lv_obj_set_style_text_color(
		sensor_title[index],
		lv_color_hex(color), 0);

	lv_obj_set_style_text_font(
		sensor_title[index],
		&lv_font_montserrat_12, 0);

	if (index == 0) {
		// Desenha o termômetro com formas LVGL para não depender de um glifo
		// que pode não existir na fonte de símbolos instalada.
		sensor_icon[index] = lv_obj_create(card);
		make_sensor_object_clickable(sensor_icon[index], index);
		lv_obj_set_size(sensor_icon[index], 35, 40);
		lv_obj_set_pos(sensor_icon[index], CARD_W - 43, 27);
		lv_obj_set_style_bg_opa(sensor_icon[index], LV_OPA_TRANSP, 0);
		lv_obj_set_style_border_width(sensor_icon[index], 0, 0);
		lv_obj_set_style_pad_all(sensor_icon[index], 0, 0);
		lv_obj_clear_flag(sensor_icon[index], LV_OBJ_FLAG_SCROLLABLE);

		thermometer_stem = lv_obj_create(sensor_icon[index]);
		make_sensor_object_clickable(thermometer_stem, index);
		lv_obj_set_size(thermometer_stem, 9, 25);
		lv_obj_set_pos(thermometer_stem, 13, 2);
		lv_obj_set_style_radius(thermometer_stem, LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_bg_opa(thermometer_stem, LV_OPA_TRANSP, 0);
		lv_obj_set_style_border_width(thermometer_stem, 2, 0);
		lv_obj_set_style_border_color(thermometer_stem, lv_color_hex(color), 0);
		lv_obj_set_style_pad_all(thermometer_stem, 0, 0);

		thermometer_bulb = lv_obj_create(sensor_icon[index]);
		make_sensor_object_clickable(thermometer_bulb, index);
		lv_obj_set_size(thermometer_bulb, 17, 17);
		lv_obj_set_pos(thermometer_bulb, 9, 19);
		lv_obj_set_style_radius(thermometer_bulb, LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_bg_color(thermometer_bulb, lv_color_hex(color), 0);
		lv_obj_set_style_bg_opa(thermometer_bulb, LV_OPA_COVER, 0);
		lv_obj_set_style_border_width(thermometer_bulb, 0, 0);
		lv_obj_set_style_pad_all(thermometer_bulb, 0, 0);

		thermometer_mercury = lv_obj_create(sensor_icon[index]);
		make_sensor_object_clickable(thermometer_mercury, index);
		lv_obj_set_size(thermometer_mercury, 3, 13);
		lv_obj_set_pos(thermometer_mercury, 16, 10);
		lv_obj_set_style_radius(thermometer_mercury, LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_bg_color(thermometer_mercury, lv_color_hex(color), 0);
		lv_obj_set_style_bg_opa(thermometer_mercury, LV_OPA_COVER, 0);
		lv_obj_set_style_border_width(thermometer_mercury, 0, 0);
		lv_obj_set_style_pad_all(thermometer_mercury, 0, 0);
	} else {
		sensor_icon[index] = lv_label_create(card);
		make_sensor_object_clickable(sensor_icon[index], index);
		lv_obj_set_pos(sensor_icon[index], CARD_W - 43, 29);
		lv_obj_set_width(sensor_icon[index], 35);
		lv_obj_set_style_text_align(sensor_icon[index], LV_TEXT_ALIGN_CENTER, 0);
		lv_obj_set_style_text_color(sensor_icon[index], lv_color_hex(color), 0);
		lv_obj_set_style_text_font(sensor_icon[index], &lv_font_montserrat_20, 0);
		lv_label_set_text(sensor_icon[index], sensor_icons[index]);
	}

	// Valor
	sensor_value[index] = lv_label_create(card);
	make_sensor_object_clickable(sensor_value[index], index);

	lv_label_set_text(
		sensor_value[index], "--");

	lv_obj_set_pos(
		sensor_value[index], 10, 28);

	lv_obj_set_width(
		sensor_value[index], 78);

	lv_obj_set_style_text_color(
		sensor_value[index],
		lv_color_hex(COLOR_WHITE), 0);

	lv_obj_set_style_text_font(
		sensor_value[index],
		&lv_font_montserrat_20, 0);

	// Unidade
	sensor_unit[index] = lv_label_create(card);
	make_sensor_object_clickable(sensor_unit[index], index);

	lv_label_set_text(
		sensor_unit[index], unit);

	lv_obj_set_pos(
		sensor_unit[index], 10, 58);

	lv_obj_set_style_text_color(
		sensor_unit[index],
		lv_color_hex(color), 0);

	lv_obj_set_style_text_font(
		sensor_unit[index],
		&lv_font_montserrat_12, 0);

}

static void create_diagnostic_view() {
	diagnostic_view = lv_obj_create(screen);
	lv_obj_add_event_cb(diagnostic_view, diagnostic_gesture_event,
						 LV_EVENT_GESTURE, nullptr);
	lv_obj_set_size(diagnostic_view, SCREEN_W, SCREEN_H);
	lv_obj_set_pos(diagnostic_view, 0, 0);
	lv_obj_set_style_bg_color(diagnostic_view, lv_color_hex(COLOR_BG), 0);
	lv_obj_set_style_bg_opa(diagnostic_view, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(diagnostic_view, 0, 0);
	lv_obj_set_style_radius(diagnostic_view, 0, 0);
	lv_obj_set_style_pad_all(diagnostic_view, 0, 0);
	lv_obj_clear_flag(diagnostic_view, LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_clear_flag(diagnostic_view, LV_OBJ_FLAG_GESTURE_BUBBLE);

	lv_obj_t* title = lv_label_create(diagnostic_view);
	lv_label_set_text(title, "DIAGNOSTICO");
	lv_obj_set_pos(title, 16, 12);
	lv_obj_set_style_text_color(title, lv_color_hex(COLOR_WHITE), 0);
	lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);

	lv_obj_t* hint = lv_label_create(diagnostic_view);
	lv_label_set_text(hint, "Deslize para a direita para voltar");
	lv_obj_set_pos(hint, 18, 40);
	lv_obj_set_style_text_color(hint, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, 0);

	diagnostic_values = lv_label_create(diagnostic_view);
	lv_obj_set_pos(diagnostic_values, 18, 66);
	lv_obj_set_width(diagnostic_values, SCREEN_W - 36);
	lv_obj_set_style_text_color(diagnostic_values, lv_color_hex(COLOR_WHITE), 0);
	lv_obj_set_style_text_font(diagnostic_values, &lv_font_montserrat_12, 0);
	lv_label_set_long_mode(diagnostic_values, LV_LABEL_LONG_WRAP);

	lv_obj_add_flag(diagnostic_view, LV_OBJ_FLAG_HIDDEN);
}

static void create_ota_view() {
	ota_view = lv_obj_create(screen);
	lv_obj_set_size(ota_view, SCREEN_W, SCREEN_H);
	lv_obj_set_pos(ota_view, 0, 0);
	lv_obj_set_style_bg_color(ota_view, lv_color_hex(COLOR_BG), 0);
	lv_obj_set_style_bg_opa(ota_view, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(ota_view, 0, 0);
	lv_obj_set_style_radius(ota_view, 0, 0);
	lv_obj_set_style_pad_all(ota_view, 0, 0);
	lv_obj_clear_flag(ota_view, LV_OBJ_FLAG_SCROLLABLE);

	lv_obj_t* title = lv_label_create(ota_view);
	lv_label_set_text(title, "ATUALIZACAO OTA");
	lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 64);
	lv_obj_set_style_text_color(title, lv_color_hex(COLOR_WHITE), 0);
	lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);

	status_label = lv_label_create(ota_view);
	lv_label_set_text(status_label, "Preparando atualizacao...");
	lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 120);
	lv_obj_set_style_text_color(status_label, lv_color_hex(COLOR_LIGHT1), 0);
	lv_obj_set_style_text_font(status_label, &lv_font_montserrat_20, 0);

	update_bar = lv_bar_create(ota_view);
	lv_obj_set_size(update_bar, 400, 18);
	lv_obj_align(update_bar, LV_ALIGN_TOP_MID, 0, 174);
	lv_bar_set_range(update_bar, 0, 100);
	lv_bar_set_value(update_bar, 0, LV_ANIM_OFF);
	lv_obj_set_style_bg_color(update_bar, lv_color_hex(COLOR_CARD), LV_PART_MAIN);
	lv_obj_set_style_bg_color(update_bar, lv_color_hex(COLOR_CO2), LV_PART_INDICATOR);
	lv_obj_set_style_radius(update_bar, 9, LV_PART_MAIN);
	lv_obj_set_style_radius(update_bar, 9, LV_PART_INDICATOR);

	ota_error_label = lv_label_create(ota_view);
	lv_obj_set_width(ota_error_label, 420);
	lv_obj_align(ota_error_label, LV_ALIGN_TOP_MID, 0, 218);
	lv_obj_set_style_text_align(ota_error_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_color(ota_error_label, lv_color_hex(0xEF4444), 0);
	lv_obj_set_style_text_font(ota_error_label, &lv_font_montserrat_12, 0);
	lv_label_set_long_mode(ota_error_label, LV_LABEL_LONG_WRAP);
	lv_obj_add_flag(ota_error_label, LV_OBJ_FLAG_HIDDEN);

	lv_obj_add_flag(ota_view, LV_OBJ_FLAG_HIDDEN);
}

static void create_detail_view() {
	detail_view = lv_obj_create(screen);
	lv_obj_add_event_cb(detail_view, detail_gesture_event, LV_EVENT_GESTURE, nullptr);
	lv_obj_set_size(detail_view, SCREEN_W, SCREEN_H);
	lv_obj_set_pos(detail_view, 0, 0);
	lv_obj_set_style_bg_color(detail_view, lv_color_hex(COLOR_BG), 0);
	lv_obj_set_style_bg_opa(detail_view, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(detail_view, 0, 0);
	lv_obj_set_style_radius(detail_view, 0, 0);
	lv_obj_set_style_pad_all(detail_view, 0, 0);
	lv_obj_clear_flag(detail_view, LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_clear_flag(detail_view, LV_OBJ_FLAG_GESTURE_BUBBLE);

	detail_title = lv_label_create(detail_view);
	lv_obj_set_pos(detail_title, 22, 10);
	lv_obj_set_style_text_font(detail_title, &lv_font_montserrat_20, 0);
	lv_obj_set_style_text_color(detail_title, lv_color_hex(COLOR_WHITE), 0);

	detail_sensor_status = lv_label_create(detail_view);
	lv_obj_set_pos(detail_sensor_status, 350, 19);
	lv_obj_set_style_text_font(detail_sensor_status, &lv_font_montserrat_12, 0);

	detail_value = lv_label_create(detail_view);
	lv_obj_set_pos(detail_value, 22, 51);
	lv_obj_set_style_text_font(detail_value, &lv_font_montserrat_32, 0);
	lv_obj_set_style_text_color(detail_value, lv_color_hex(COLOR_WHITE), 0);

	detail_stats = lv_label_create(detail_view);
	lv_obj_set_pos(detail_stats, 24, 108);
	lv_obj_set_width(detail_stats, 430);
	lv_obj_set_style_text_font(detail_stats, &lv_font_montserrat_12, 0);
	lv_obj_set_style_text_color(detail_stats, lv_color_hex(COLOR_GRAY), 0);

	weather_label = lv_label_create(detail_view);
	lv_obj_set_pos(weather_label, 24, 126);
	lv_obj_set_width(weather_label, 430);
	lv_obj_set_style_text_font(weather_label, &lv_font_montserrat_12, 0);
	lv_obj_set_style_text_color(weather_label, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_add_flag(weather_label, LV_OBJ_FLAG_HIDDEN);

	detail_chart = lv_chart_create(detail_view);
	lv_obj_set_size(detail_chart, 442, 153);
	lv_obj_set_pos(detail_chart, 19, 154);
	lv_chart_set_type(detail_chart, LV_CHART_TYPE_LINE);
	lv_obj_clear_flag(detail_chart, LV_OBJ_FLAG_SCROLLABLE);
	lv_chart_set_point_count(detail_chart, DETAIL_HISTORY_POINTS);
	lv_chart_set_div_line_count(detail_chart, 4, 0);
	lv_chart_set_update_mode(detail_chart, LV_CHART_UPDATE_MODE_SHIFT);
	lv_obj_set_style_bg_color(detail_chart, lv_color_hex(COLOR_CARD), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(detail_chart, LV_OPA_COVER, LV_PART_MAIN);
	lv_obj_set_style_border_width(detail_chart, 0, LV_PART_MAIN);
	lv_obj_set_style_radius(detail_chart, 10, LV_PART_MAIN);
	lv_obj_set_style_pad_all(detail_chart, 12, LV_PART_MAIN);
	lv_obj_set_style_line_color(detail_chart, lv_color_hex(COLOR_GRAY), LV_PART_MAIN);
	lv_obj_set_style_line_opa(detail_chart, LV_OPA_20, LV_PART_MAIN);
	lv_obj_set_style_line_width(detail_chart, 2, LV_PART_ITEMS);
	lv_obj_set_style_size(detail_chart, 0, 0, LV_PART_INDICATOR);

	detail_series = lv_chart_add_series(
		detail_chart, lv_color_hex(COLOR_TEMP), LV_CHART_AXIS_PRIMARY_Y);
	lv_chart_set_all_values(detail_chart, detail_series, 0);

	lv_obj_add_flag(detail_view, LV_OBJ_FLAG_HIDDEN);
}

static int32_t detail_chart_value(float value) {
	return (int32_t)lroundf(value * 10.0f);
}

static void detail_chart_range(uint8_t index, float* minimum, float* maximum) {
	*minimum = default_history_min[index];
	*maximum = default_history_max[index];
	if (history_count < DYNAMIC_RANGE_READY_POINTS) {
		return;
	}

	const uint8_t first = (history_next + DETAIL_HISTORY_POINTS -
						DYNAMIC_RANGE_POINTS) % DETAIL_HISTORY_POINTS;
	bool found_value = false;
	for (uint8_t i = 0; i < DYNAMIC_RANGE_POINTS; ++i) {
		const float value = history_values[index][(first + i) % DETAIL_HISTORY_POINTS];
		if (!isfinite(value)) {
			continue;
		}
		if (!found_value || value < *minimum) {
			*minimum = value;
		}
		if (!found_value || value > *maximum) {
			*maximum = value;
		}
		found_value = true;
	}
	if (!found_value) {
		*minimum = default_history_min[index];
		*maximum = default_history_max[index];
	} else if (*minimum == *maximum) {
		const float padding = fmaxf(fabsf(*minimum) * 0.05f, 1.0f);
		*minimum -= padding;
		*maximum += padding;
	}
}

static void refresh_detail_chart() {
	if (selected_sensor < 0 || detail_chart == nullptr) {
		return;
	}

	const uint8_t index = (uint8_t)selected_sensor;
	float minimum;
	float maximum;
	detail_chart_range(index, &minimum, &maximum);
	lv_chart_set_range(
		detail_chart, LV_CHART_AXIS_PRIMARY_Y,
		detail_chart_value(minimum), detail_chart_value(maximum));
	lv_chart_set_point_count(detail_chart, DETAIL_HISTORY_POINTS);
	lv_chart_set_all_values(
		detail_chart, detail_series, detail_chart_value(minimum));

	const uint8_t point_count = history_count < DETAIL_HISTORY_POINTS
		? history_count
		: DETAIL_HISTORY_POINTS;
	const uint8_t oldest = (history_next + DETAIL_HISTORY_POINTS - point_count) %
					   DETAIL_HISTORY_POINTS;
	for (uint8_t i = 0; i < point_count; ++i) {
		const uint8_t point = (oldest + i) % DETAIL_HISTORY_POINTS;
		if (!isfinite(history_values[index][point])) {
			continue;
		}
		lv_chart_set_next_value(
			detail_chart, detail_series,
			detail_chart_value(history_values[index][point]));
	}
	lv_chart_refresh(detail_chart);
}

static void update_detail_values() {
	if (selected_sensor < 0) {
		return;
	}

	const uint8_t index = (uint8_t)selected_sensor;
	if (weather_label != nullptr && index == 2) {
		lv_label_set_text(weather_label, weather_summary);
		lv_obj_set_style_text_color(weather_label, lv_color_hex(weather_summary_color), 0);
	}
	const float value = has_sensor_values ? current_values[index] : NAN;
	const uint32_t value_color = sensor_value_color(index, value);
	lv_obj_set_style_text_color(detail_title, lv_color_hex(value_color), 0);
	lv_obj_set_style_text_color(detail_value, lv_color_hex(value_color), 0);
	lv_chart_set_series_color(detail_chart, detail_series, lv_color_hex(value_color));
	if (!has_sensor_values) {
		lv_label_set_text(detail_value, "--");
		lv_label_set_text(detail_stats, "Aguardando amostras do sensor...");
		return;
	}
	if (isfinite(current_values[index])) {
		lv_label_set_text_fmt(detail_value, "%.1f %s", current_values[index],
							  sensor_units[index]);
	} else {
		lv_label_set_text(detail_value, "--");
	}

	float minimum = current_values[index];
	float maximum = current_values[index];
	float total = 0.0f;
	uint8_t valid_count = 0;
	for (uint8_t i = 0; i < history_count; ++i) {
		const uint8_t point = (history_next + DETAIL_HISTORY_POINTS - history_count + i) %
						  DETAIL_HISTORY_POINTS;
		const float value = history_values[index][point];
		if (!isfinite(value)) {
			continue;
		}
		if (valid_count == 0 || value < minimum) minimum = value;
		if (valid_count == 0 || value > maximum) maximum = value;
		total += value;
		++valid_count;
	}

	if (valid_count > 0) {
		lv_label_set_text_fmt(detail_stats,
						  "MIN %.1f   MEDIA %.1f   MAX %.1f   |   %u PONTOS, 5 MIN CADA",
						  minimum, total / valid_count, maximum, valid_count);
	} else {
		lv_label_set_text(detail_stats, "Aguardando amostras do sensor...");
	}
}

static void show_sensor_detail(uint8_t index) {
	if (index >= 6 || update_active) {
		return;
	}
	selected_sensor = index;
	if (index == 2) {
		lv_obj_clear_flag(weather_label, LV_OBJ_FLAG_HIDDEN);
	} else {
		lv_obj_add_flag(weather_label, LV_OBJ_FLAG_HIDDEN);
	}
	lv_label_set_text(detail_title, sensor_names[index]);
	lv_obj_set_style_text_color(
		detail_title, lv_color_hex(sensor_colors[index]), 0);
	lv_obj_set_style_text_color(
		detail_sensor_status,
		lv_color_hex(sensor_healthy[index] ? COLOR_CO2 : 0xEF4444), 0);
	lv_label_set_text(detail_sensor_status,
					  sensor_healthy[index] ? "SENSOR OK" : "SEM SINAL");
	lv_chart_set_series_color(detail_chart, detail_series,
							  lv_color_hex(sensor_colors[index]));
	update_detail_values();
	refresh_detail_chart();
	lv_obj_clear_flag(detail_view, LV_OBJ_FLAG_HIDDEN);
	lv_obj_move_foreground(detail_view);
}

// =====================================================
// INICIALIZA INTERFACE
// =====================================================

void ui_init() {
	screen = lv_screen_active();

	lv_obj_set_style_bg_color(
		screen,
		lv_color_hex(COLOR_BG), 0);

	lv_obj_set_style_bg_opa(
		screen,
		LV_OPA_COVER, 0);

	lv_obj_clear_flag(
		screen,
		LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_add_event_cb(screen, diagnostic_gesture_event, LV_EVENT_GESTURE, nullptr);

	// CABEÇALHO

	lv_obj_t* title = lv_label_create(screen);

	lv_label_set_text(
		title, "SENSOR MONITOR");

	lv_obj_set_pos(title, 10, 12);

	lv_obj_set_style_text_color(
		title, lv_color_hex(COLOR_WHITE), 0);

	lv_obj_set_style_text_font(
		title, &lv_font_montserrat_20, 0);

	lv_obj_t* subtitle = lv_label_create(screen);

	lv_label_set_text(
		subtitle, "ESTACAO AMBIENTAL");

	lv_obj_set_pos(subtitle, 12, 43);

	lv_obj_set_style_text_color(
		subtitle, lv_color_hex(COLOR_GRAY), 0);

	lv_obj_set_style_text_font(
		subtitle, &lv_font_montserrat_12, 0);

	// O próprio símbolo Wi-Fi representa a intensidade: cada arco acende
	// progressivamente do centro para fora conforme o RSSI.
	const uint8_t arc_sizes[3] = {12, 18, 24};
	for (uint8_t i = 0; i < 3; ++i) {
		wifi_arcs[i] = lv_arc_create(screen);
		const uint8_t size = arc_sizes[i];
		lv_obj_set_size(wifi_arcs[i], size, size);
		lv_obj_set_pos(wifi_arcs[i], 461 - size / 2, 36 - size);
		lv_arc_set_bg_angles(wifi_arcs[i], 210, 330);
		lv_arc_set_angles(wifi_arcs[i], 210, 330);
		lv_obj_set_style_arc_color(wifi_arcs[i], lv_color_hex(0x475569), LV_PART_MAIN);
		lv_obj_set_style_arc_opa(wifi_arcs[i], LV_OPA_COVER, LV_PART_MAIN);
		lv_obj_set_style_arc_width(wifi_arcs[i], 3, LV_PART_MAIN);
		lv_obj_set_style_arc_color(wifi_arcs[i], lv_color_hex(COLOR_CO2), LV_PART_INDICATOR);
		lv_obj_set_style_arc_opa(wifi_arcs[i], LV_OPA_COVER, LV_PART_INDICATOR);
		lv_obj_set_style_arc_width(wifi_arcs[i], 3, LV_PART_INDICATOR);
		lv_obj_set_style_opa(wifi_arcs[i], LV_OPA_TRANSP, LV_PART_KNOB);
		lv_obj_set_style_transform_pivot_x(wifi_arcs[i], size / 2, 0);
		lv_obj_set_style_transform_scale_x(wifi_arcs[i], 384, 0);
		lv_obj_set_style_bg_opa(wifi_arcs[i], LV_OPA_TRANSP, 0);
		lv_obj_set_style_border_width(wifi_arcs[i], 0, 0);
		lv_obj_set_style_pad_all(wifi_arcs[i], 0, 0);
		lv_obj_clear_flag(wifi_arcs[i], LV_OBJ_FLAG_CLICKABLE);
		lv_obj_clear_flag(wifi_arcs[i], LV_OBJ_FLAG_SCROLLABLE);
	}
	wifi_dot = lv_obj_create(screen);
	lv_obj_set_size(wifi_dot, 4, 4);
	lv_obj_set_pos(wifi_dot, 459, 34);
	lv_obj_set_style_bg_color(wifi_dot, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_bg_opa(wifi_dot, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(wifi_dot, 0, 0);
	lv_obj_set_style_radius(wifi_dot, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_all(wifi_dot, 0, 0);
	lv_obj_clear_flag(wifi_dot, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_clear_flag(wifi_dot, LV_OBJ_FLAG_SCROLLABLE);

	battery_body = lv_obj_create(screen);
	lv_obj_set_size(battery_body, 22, 13);
	lv_obj_set_pos(battery_body, 385, 14);
	lv_obj_set_style_bg_opa(battery_body, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_color(battery_body, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_border_width(battery_body, 1, 0);
	lv_obj_set_style_radius(battery_body, 2, 0);
	lv_obj_set_style_pad_all(battery_body, 0, 0);
	lv_obj_clear_flag(battery_body, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_clear_flag(battery_body, LV_OBJ_FLAG_SCROLLABLE);

	battery_terminal = lv_obj_create(screen);
	lv_obj_set_size(battery_terminal, 3, 6);
	lv_obj_set_pos(battery_terminal, 407, 17);
	lv_obj_set_style_bg_color(battery_terminal, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_bg_opa(battery_terminal, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(battery_terminal, 0, 0);
	lv_obj_set_style_radius(battery_terminal, 1, 0);
	lv_obj_set_style_pad_all(battery_terminal, 0, 0);
	lv_obj_clear_flag(battery_terminal, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_clear_flag(battery_terminal, LV_OBJ_FLAG_SCROLLABLE);

	battery_label = lv_label_create(screen);
	lv_label_set_text(battery_label, "--%");
	lv_obj_set_pos(battery_label, 412, 14);
	lv_obj_set_width(battery_label, 32);
	lv_obj_set_style_text_color(battery_label, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_text_font(battery_label, &lv_font_montserrat_12, 0);

	battery_fill = lv_obj_create(screen);
	lv_obj_set_size(battery_fill, 0, 7);
	lv_obj_set_pos(battery_fill, 388, 17);
	lv_obj_set_style_bg_color(battery_fill, lv_color_hex(COLOR_CO2), 0);
	lv_obj_set_style_bg_opa(battery_fill, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(battery_fill, 0, 0);
	lv_obj_set_style_radius(battery_fill, 1, 0);
	lv_obj_set_style_pad_all(battery_fill, 0, 0);
	lv_obj_clear_flag(battery_fill, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_clear_flag(battery_fill, LV_OBJ_FLAG_SCROLLABLE);

	message_label = lv_label_create(screen);
	lv_label_set_text(message_label, "");
	lv_obj_set_pos(message_label, 12, 56);
	lv_obj_set_width(message_label, 456);
	lv_obj_set_style_text_color(message_label, lv_color_hex(0xEF4444), 0);
	lv_obj_set_style_text_font(message_label, &lv_font_montserrat_12, 0);
	lv_obj_add_flag(message_label, LV_OBJ_FLAG_HIDDEN);

	// GRUPOS DE MEDICAO E CARTOES
	create_section_label("CLIMA", 10, 62);
	create_section_label("QUALIDADE DO AR", 10, 165);
	create_section_label("ILUMINACAO", CARD_X2, 165);

	create_sensor_card(
		0, "TEMPERATURA", "C",
		CARD_X1, CARD_Y1, COLOR_TEMP);

	create_sensor_card(
		1, "UMIDADE", "%",
		CARD_X2, CARD_Y1, COLOR_HUMID);

	create_sensor_card(
		2, "PRESSAO", "hPa",
		CARD_X3, CARD_Y1, COLOR_PRESS);

	create_sensor_card(
		3, "CO2", "ppm",
		CARD_X1, CARD_Y2, COLOR_CO2);

	create_sensor_card(
		4, "LUZ LAT.", "lux",
		CARD_X2, CARD_Y2, COLOR_LIGHT1);

	create_sensor_card(
		5, "LUZ SUP.", "lux",
		CARD_X3, CARD_Y2, COLOR_LIGHT2);

	create_detail_view();
	create_diagnostic_view();
	create_ota_view();

	// RODAPÉ

	footer_label = lv_label_create(screen);

	lv_label_set_text(
		footer_label, "ESP32-S3 | conectando...");

	lv_obj_align(
		footer_label,
		LV_ALIGN_BOTTOM_MID,
		0, -15);

	lv_obj_set_style_text_color(
		footer_label, lv_color_hex(COLOR_GRAY), 0);

	lv_obj_set_style_text_font(
		footer_label, &lv_font_montserrat_12, 0);

	date_label = lv_label_create(screen);
	lv_label_set_text(date_label, "--/--/----");
	lv_obj_align(date_label, LV_ALIGN_BOTTOM_LEFT, 10, -15);
	lv_obj_set_style_text_color(date_label, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_text_font(date_label, &lv_font_montserrat_12, 0);

	time_label = lv_label_create(screen);
	lv_label_set_text(time_label, "--:--:--");
	lv_obj_align(time_label, LV_ALIGN_BOTTOM_RIGHT, -10, -15);
	lv_obj_set_style_text_color(time_label, lv_color_hex(COLOR_GRAY), 0);
	lv_obj_set_style_text_font(time_label, &lv_font_montserrat_12, 0);
}

// =====================================================
// ATUALIZA HISTÓRICO
// =====================================================

static void add_history_sample(
	const float values[6]) {
	const uint8_t sample_index = history_next;
	for (uint8_t i = 0; i < 6; ++i) {
		history_values[i][sample_index] = values[i];
	}
	history_next = (history_next + 1) % DETAIL_HISTORY_POINTS;
	if (history_count < DETAIL_HISTORY_POINTS) {
		++history_count;
	}

	if (selected_sensor >= 0) {
		if (history_count >= DYNAMIC_RANGE_READY_POINTS) {
			refresh_detail_chart();
		} else {
			const uint8_t index = (uint8_t)selected_sensor;
			lv_chart_set_next_value(
				detail_chart, detail_series,
				isfinite(values[index]) ? detail_chart_value(values[index])
										: LV_CHART_POINT_NONE);
		}
		update_detail_values();
	}
}

static void add_pressure_trend_sample(float pressure_hpa, float humidity) {
	const uint32_t now = lv_tick_get();
	if (pressure_trend_started &&
		(uint32_t)(now - pressure_trend_last_sample) < WEATHER_SAMPLE_INTERVAL) {
		return;
	}

	pressure_trend_history[pressure_trend_next] = pressure_hpa;
	pressure_trend_next = (pressure_trend_next + 1) % WEATHER_TREND_SAMPLES;
	if (pressure_trend_count < WEATHER_TREND_SAMPLES) {
		++pressure_trend_count;
	}
	pressure_trend_last_sample = now;
	pressure_trend_started = true;

	if (pressure_trend_count < WEATHER_TREND_SAMPLES) {
		snprintf(weather_summary, sizeof(weather_summary),
				 "Tendencia: coletando dados por ate 3 h (%u/37 amostras)",
				 pressure_trend_count);
		weather_summary_color = COLOR_GRAY;
		return;
	}

	const float oldest_pressure = pressure_trend_history[pressure_trend_next];
	const float pressure_change = pressure_hpa - oldest_pressure;
	if (pressure_change <= -3.0f) {
		if (isfinite(humidity) && humidity >= 75.0f) {
			snprintf(weather_summary, sizeof(weather_summary),
						 "Sinal de chuva: pressao caiu %.1f hPa/3 h; umidade %.0f%%",
					 -pressure_change, humidity);
			weather_summary_color = 0xEF4444;
		} else {
			snprintf(weather_summary, sizeof(weather_summary),
					 "Pressao caiu %.1f hPa/3 h; chuva incerta", -pressure_change);
			weather_summary_color = 0xF59E0B;
		}
	} else if (pressure_change <= -1.5f) {
		snprintf(weather_summary, sizeof(weather_summary),
					 "Pressao caindo %.1f hPa/3 h; observe o tempo", -pressure_change);
		weather_summary_color = 0xF59E0B;
	} else if (pressure_change >= 1.5f) {
		snprintf(weather_summary, sizeof(weather_summary),
					 "Pressao subindo %.1f hPa/3 h", pressure_change);
		weather_summary_color = COLOR_CO2;
	} else {
		snprintf(weather_summary, sizeof(weather_summary),
					 "Pressao estavel nas ultimas 3 h");
		weather_summary_color = COLOR_GRAY;
	}
}

// =====================================================
// ATUALIZA SENSORES
// =====================================================

void ui_update_sensors(
	float temperature,
	float humidity,
	float pressure,
	float co2,
	float light1,
	float light2) {
	float values[6] = {
		temperature,
		humidity,
		pressure,
		co2,
		light1,
		light2};
	memcpy(current_values, values, sizeof(current_values));
	has_sensor_values = true;
	if (isfinite(pressure)) {
		add_pressure_trend_sample(pressure, humidity);
	}

	// Valores numéricos
	for (uint8_t i = 0; i < 6; i++) {
		const uint32_t value_color = sensor_value_color(i, values[i]);
		lv_obj_set_style_text_color(sensor_value[i], lv_color_hex(value_color), 0);
		lv_obj_set_style_text_color(sensor_title[i], lv_color_hex(value_color), 0);
		lv_obj_set_style_text_color(sensor_unit[i], lv_color_hex(value_color), 0);
		if (i == 0) {
			lv_obj_set_style_border_color(thermometer_stem, lv_color_hex(value_color), 0);
			lv_obj_set_style_bg_color(thermometer_bulb, lv_color_hex(value_color), 0);
			lv_obj_set_style_bg_color(thermometer_mercury, lv_color_hex(value_color), 0);
		} else {
			lv_obj_set_style_text_color(sensor_icon[i], lv_color_hex(value_color), 0);
		}
		update_condition_icon(i, values[i]);
		if (isfinite(values[i])) {
			lv_label_set_text_fmt(
				sensor_value[i],
				"%.1f",
				values[i]);
		} else {
			lv_label_set_text(
				sensor_value[i],
				"--");
		}
	}

	// Histórico a cada segundo
	static uint32_t last_sample = 0;
	static bool first_sample = true;

	uint32_t now = lv_tick_get();

	if (first_sample ||
		(uint32_t)(now - last_sample) >= HISTORY_INTERVAL) {
		add_history_sample(values);

		last_sample = now;
		first_sample = false;
	}
	update_detail_values();
}

void ui_update_diagnostics(const float measured[6], const float temperatures[2],
							  uint16_t backlight, uint8_t bmp_address,
							  const char* ip_address, float battery_adc_voltage,
							  float battery_voltage, uint8_t battery_percent,
							  bool battery_valid) {
	if (diagnostic_values == nullptr || update_active || measured == nullptr ||
		temperatures == nullptr) {
		return;
	}

	lv_label_set_text_fmt(
		diagnostic_values,
		"IP: %s\n"
		"I2C sensores: SDA %u / SCL %u | BMP 0x%02X\n"
		"I2C tela/touch: SDA %u / SCL %u\n"
		"MH-Z19 UART: RX %u / TX %u | 9600 baud\n\n"
		"Temperatura BMP: %.1f C | AHT: %.1f C\n"
		"Umidade: %.1f %% | Pressao: %.1f hPa\n"
		"CO2: %.0f ppm\n"
		"Luz lateral: %.1f lux | Luz superior: %.1f lux\n"
		"Bateria ADC GPIO %u: %.3f V\n"
		"Vbat = %.3f x %.2f = %.3f V | carga %u%% %s\n\n"
		"Backlight: GPIO %u | nivel %u/255",
		(ip_address != nullptr && ip_address[0] != '\0') ? ip_address : "--",
		SENSOR_I2C_SDA, SENSOR_I2C_SCL, bmp_address,
		BOARD_I2C_SDA, BOARD_I2C_SCL,
		MHZ19_RX_PIN, MHZ19_TX_PIN,
		temperatures[0], temperatures[1], measured[5], measured[1] / 100.0f,
		measured[4], measured[3], measured[2], BOARD_BATTERY_ADC_PIN,
		battery_adc_voltage, battery_adc_voltage, BOARD_BATTERY_DIVIDER_RATIO,
		battery_voltage, battery_percent, battery_valid ? "OK" : "INVALIDA",
		DISPLAY_BACKLIGHT_PIN, backlight);
}

// =====================================================
// STATUS
// =====================================================

void ui_set_status(bool online, int8_t rssi) {
	if (update_active) {
		return;
	}

	uint8_t active_arcs = 0;
	if (online) {
		active_arcs = rssi >= -67 ? 3 : rssi >= -75 ? 2 : 1;
	}

	const uint32_t active_color = online ? COLOR_CO2 : COLOR_GRAY;
	lv_obj_set_style_bg_color(wifi_dot, lv_color_hex(active_color), 0);
	for (uint8_t i = 0; i < 3; ++i) {
		const uint32_t color = online && i < active_arcs ? active_color : 0x475569;
		lv_obj_set_style_arc_color(wifi_arcs[i], lv_color_hex(color), LV_PART_INDICATOR);
	}
}

void ui_set_ip_address(const char* ip_address) {
	if (footer_label == nullptr || ip_address == nullptr) {
		return;
	}
	lv_label_set_text_fmt(footer_label, "ESP32-S3 | %s", ip_address);
}

void ui_set_battery_status(uint8_t percent, bool valid) {
	if (battery_label == nullptr || update_active) {
		return;
	}
	if (!valid) {
		lv_label_set_text(battery_label, "--%");
		lv_obj_set_style_text_color(battery_label, lv_color_hex(COLOR_GRAY), 0);
		lv_obj_set_size(battery_fill, 0, 7);
		lv_obj_set_style_border_color(battery_body, lv_color_hex(COLOR_GRAY), 0);
		lv_obj_set_style_bg_color(battery_terminal, lv_color_hex(COLOR_GRAY), 0);
		return;
	}
	if (percent > 100) {
		percent = 100;
	}
	const uint32_t color = percent <= 15 ? 0xEF4444 :
	                       percent <= 35 ? COLOR_LIGHT1 : COLOR_CO2;
	lv_label_set_text_fmt(battery_label, "%u%%", percent);
	lv_obj_set_style_text_color(battery_label, lv_color_hex(color), 0);
	lv_obj_set_style_border_color(battery_body, lv_color_hex(color), 0);
	lv_obj_set_style_bg_color(battery_terminal, lv_color_hex(color), 0);
	lv_obj_set_style_bg_color(battery_fill, lv_color_hex(color), 0);
	lv_obj_set_size(battery_fill, (15 * percent + 50) / 100, 7);
}

void ui_set_sensor_status(uint8_t index, bool healthy) {
	if (index >= 6 || sensor_status[index] == nullptr) {
		return;
	}
	sensor_healthy[index] = healthy;
	lv_obj_set_style_bg_color(
		sensor_status[index],
		lv_color_hex(healthy ? COLOR_CO2 : 0xEF4444), 0);
	if (selected_sensor == (int8_t)index) {
		lv_obj_set_style_text_color(
			detail_sensor_status,
			lv_color_hex(healthy ? COLOR_CO2 : 0xEF4444), 0);
		lv_label_set_text(detail_sensor_status, healthy ? "SENSOR OK" : "SEM SINAL");
	}
}

void ui_show_message(const char* message) {
	if (message_label == nullptr || update_active) {
		return;
	}
	lv_label_set_text(message_label, message);
	lv_obj_clear_flag(message_label, LV_OBJ_FLAG_HIDDEN);
}

void ui_clear_message() {
	if (message_label != nullptr) {
		lv_label_set_text(message_label, "");
		lv_obj_add_flag(message_label, LV_OBJ_FLAG_HIDDEN);
	}
}

void ui_update_begin() {
	update_active = true;
	selected_sensor = -1;
	lv_obj_add_flag(detail_view, LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(diagnostic_view, LV_OBJ_FLAG_HIDDEN);
	ui_clear_message();
	lv_obj_clear_flag(ota_view, LV_OBJ_FLAG_HIDDEN);
	lv_obj_move_foreground(ota_view);
	lv_obj_clear_flag(update_bar, LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(ota_error_label, LV_OBJ_FLAG_HIDDEN);
	lv_bar_set_value(update_bar, 0, LV_ANIM_OFF);
	last_ota_percent = 255;
	lv_label_set_text(status_label, "Aguardando dados...");
	lv_obj_set_style_text_color(status_label, lv_color_hex(COLOR_LIGHT1), 0);
}

void ui_update_progress(uint8_t percent) {
	if (!update_active) {
		ui_update_begin();
	}
	if (percent > 100) {
		percent = 100;
	}
	if (percent == last_ota_percent) {
		return;
	}
	last_ota_percent = percent;
	lv_bar_set_value(update_bar, percent, LV_ANIM_OFF);
	lv_label_set_text_fmt(status_label, "Gravando firmware: %u%%", percent);
}

void ui_update_error(const char* message) {
	update_active = true;
	lv_obj_add_flag(update_bar, LV_OBJ_FLAG_HIDDEN);
	lv_label_set_text(status_label, "FALHA NA ATUALIZACAO");
	lv_obj_set_style_text_color(status_label, lv_color_hex(0xEF4444), 0);
	lv_label_set_text(ota_error_label, message);
	lv_obj_clear_flag(ota_error_label, LV_OBJ_FLAG_HIDDEN);
}

void ui_update_finish_error() {
	update_active = false;
	lv_obj_add_flag(ota_view, LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(detail_view, LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(diagnostic_view, LV_OBJ_FLAG_HIDDEN);
}

void ui_loop() {
	const uint32_t tick = lv_tick_get();
	if (date_label != nullptr && time_label != nullptr &&
		(tick - last_clock_update >= 1000 || last_clock_update == 0)) {
		last_clock_update = tick;
		const time_t now = time(nullptr);
		if (now >= 1700000000) {
			struct tm local_time;
			if (localtime_r(&now, &local_time) != nullptr) {
				lv_label_set_text_fmt(date_label, "%02d/%02d/%04d",
									  local_time.tm_mday, local_time.tm_mon + 1,
								  local_time.tm_year + 1900);
				lv_label_set_text_fmt(time_label, "%02d:%02d:%02d",
									  local_time.tm_hour, local_time.tm_min,
								  local_time.tm_sec);
			}
		} else {
			lv_label_set_text(date_label, "--/--/----");
			lv_label_set_text(time_label, "--:--:--");
		}
	}
	lv_timer_handler();
}

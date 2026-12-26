#include "sensors.h"

#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <BH1750.h>
#include <MHZ19.h>
#include <Wire.h>
#include <esp_system.h>
#include <time.h>

#include <config.h>
#include <failsafe/failsafe.h>
#include <globals.h>
#include <ui/board.h>
#include <ui/ui.h>

namespace {
TwoWire sensorWire(1);
BH1750 light_meter_1(0x23);
BH1750 light_meter_2(0x5C);
MHZ19 co2_sensor;
Adafruit_AHTX0 temperature_humidity_sensor;
Adafruit_BMP280 pressure_temperature_sensor(&sensorWire);
uint8_t bmp280_address = BMP280_ADDRESS;

bool beginBmp280() {
  if (pressure_temperature_sensor.begin(BMP280_ADDRESS)) {
    bmp280_address = BMP280_ADDRESS;
    return true;
  }

  if (pressure_temperature_sensor.begin(BMP280_ADDRESS_ALT)) {
    bmp280_address = BMP280_ADDRESS_ALT;
    return true;
  }

  return false;
}

void logBmp280I2cProbe(uint8_t address) {
  sensorWire.beginTransmission(address);
  const uint8_t bus_error = sensorWire.endTransmission();
  if (bus_error != 0) {
    Serial.printf("[BMP280] I2C 0x%02X sem resposta (erro %u)\n", address,
                  bus_error);
    return;
  }

  sensorWire.beginTransmission(address);
  sensorWire.write(0xD0);  // Registrador de identificacao do chip.
  if (sensorWire.endTransmission(false) != 0 ||
      sensorWire.requestFrom(static_cast<uint8_t>(address),
                             static_cast<size_t>(1)) != 1) {
    Serial.printf("[BMP280] I2C 0x%02X respondeu, mas nao leu o CHIP_ID\n",
                  address);
    return;
  }

  const uint8_t chip_id = sensorWire.read();
  Serial.printf("[BMP280] I2C 0x%02X respondeu; CHIP_ID=0x%02X (esperado 0x58)\n",
                address, chip_id);
}

bool i2cDeviceResponds(uint8_t address) {
  sensorWire.beginTransmission(address);
  return sensorWire.endTransmission() == 0;
}

template <typename BeginFunction>
bool retrySensorInit(const char* error_message, uint16_t retry_delay_ms,
                     BeginFunction begin_function) {
  bool showed_error = false;
  for (uint8_t attempt = 0; attempt < MAX_ITER; ++attempt) {
    if (begin_function()) {
      if (showed_error) {
        ui_clear_message();
      }
      return true;
    }

    Serial.printf("[SENSOR] %s: tentativa %u/%u falhou\n", error_message,
                  attempt + 1, MAX_ITER);
    if (!showed_error) {
      ui_show_message(error_message);
      showed_error = true;
    }
    ui_loop();
    delay(retry_delay_ms);
  }
  return false;
}

#ifdef SIMULATED_MODE
float simulatedValue(float value, float min_value, float max_value,
                     float step) {
  value += (random(-100, 101) / 100.0f) * step;
  return constrain(value, min_value, max_value);
}

void initSimulatedSensors() {
  randomSeed(esp_random());
  tempetura[0] = 25.0f;
  tempetura[1] = 24.0f;
  medido[0] = tempetura[1];
  medido[1] = 101325.0f;
  medido[2] = 540.0f;
  medido[3] = 720.0f;
  medido[4] = 680.0f;
  medido[5] = 52.0f;

  for (uint8_t sensor = 0; sensor < 6; ++sensor) {
    ui_set_sensor_status(sensor, true);
  }
  Serial.println("SIMULATED_MODE ativo: usando valores sinteticos");
}
#endif
}  // namespace

void sensorsInit() {
#ifdef SIMULATED_MODE
  initSimulatedSensors();
#else
  Serial1.begin(9600, SERIAL_8N1, MHZ19_RX_PIN, MHZ19_TX_PIN);
  co2_sensor.begin(Serial1);
  co2_sensor.autoCalibration();

  if (!retrySensorInit("Falha no barramento I2C", 50, []() {
        return sensorWire.begin(SENSOR_I2C_SDA, SENSOR_I2C_SCL);
      })) {
    espRestartSafe();
    return;
  }
  Serial.printf("[I2C sensores] Barramento ativo em SDA=%u, SCL=%u\n",
                SENSOR_I2C_SDA, SENSOR_I2C_SCL);
  logBmp280I2cProbe(BMP280_ADDRESS_ALT);
  logBmp280I2cProbe(BMP280_ADDRESS);

  if (!retrySensorInit("Falha no sensor BMP280", 100, beginBmp280)) {
    espRestartSafe();
    return;
  }
  Serial.printf("BMP280 iniciado no endereco I2C 0x%02X\n", bmp280_address);
  pressure_temperature_sensor.setSampling(
      Adafruit_BMP280::MODE_NORMAL,
      Adafruit_BMP280::SAMPLING_X2,
      Adafruit_BMP280::SAMPLING_X16,
      Adafruit_BMP280::FILTER_X16,
      Adafruit_BMP280::STANDBY_MS_1);

  if (!retrySensorInit("Falha no sensor AHT", 100,
                       []() { return temperature_humidity_sensor.begin(&sensorWire); })) {
    espRestartSafe();
    return;
  }

  if (!retrySensorInit("Falha no sensor de luz 1", 100, []() {
        return light_meter_1.begin(BH1750::CONTINUOUS_HIGH_RES_MODE_2, 0x23,
                                   &sensorWire);
      })) {
    espRestartSafe();
    return;
  }

  if (!retrySensorInit("Falha no sensor de luz 2", 100, []() {
        return light_meter_2.begin(BH1750::CONTINUOUS_HIGH_RES_MODE_2, 0x5C,
                                   &sensorWire);
      })) {
    espRestartSafe();
    return;
  }

  ui_set_sensor_status(3, true);
#endif

  const char* ntp_servers[] = {"192.168.1.10", "pool.ntp.org", "ntp.br"};
  configTime(-10800, 0, ntp_servers[0], ntp_servers[1], ntp_servers[2]);
}

void sensorsRead() {
#ifdef SIMULATED_MODE
  tempetura[0] = simulatedValue(tempetura[0], 20.0f, 30.0f, 0.18f);
  tempetura[1] = simulatedValue(tempetura[1], 18.0f, 32.0f, 0.14f);
  medido[0] = tempetura[1];
  medido[1] = simulatedValue(medido[1] / 100.0f, 985.0f, 1045.0f, 0.8f) * 100.0f;
  medido[2] = simulatedValue(medido[2], 50.0f, 1800.0f, 24.0f);
  medido[3] = simulatedValue(medido[3], 50.0f, 1800.0f, 28.0f);
  medido[4] = simulatedValue(medido[4], 420.0f, 1800.0f, 18.0f);
  medido[5] = simulatedValue(medido[5], 30.0f, 80.0f, 0.5f);
#else
  sensors_event_t humidity, temperature;
  temperature_humidity_sensor.getEvent(&humidity, &temperature);
  tempetura[0] = pressure_temperature_sensor.readTemperature();
  tempetura[1] = temperature.temperature;
  medido[0] = tempetura[1];
  medido[1] = pressure_temperature_sensor.readPressure();
  if (light_meter_1.measurementReady()) {
    medido[3] = light_meter_1.readLightLevel();
  }
  if (light_meter_2.measurementReady()) {
    medido[2] = light_meter_2.readLightLevel();
  }
  medido[4] = co2_sensor.getCO2();
  medido[5] = humidity.relative_humidity;
#endif
}

void sensorsReadLight() {
#ifndef SIMULATED_MODE
  if (light_meter_1.measurementReady()) {
    medido[3] = light_meter_1.readLightLevel();
  }
  if (light_meter_2.measurementReady()) {
    medido[2] = light_meter_2.readLightLevel();
  }
#endif
}

uint8_t sensorsBmpAddress() {
#ifdef SIMULATED_MODE
  return 0;
#else
  return bmp280_address;
#endif
}

uint8_t sensorsCheck() {
#ifdef SIMULATED_MODE
  for (uint8_t sensor = 0; sensor < 6; ++sensor) {
    ui_set_sensor_status(sensor, true);
  }
  return 0;
#else
  const bool bmp_ok = beginBmp280();
  const bool aht_ok = temperature_humidity_sensor.begin(&sensorWire);
  // Do not call BH1750::begin() here: it restarts the continuous conversion
  // and its readiness timer. This health check runs every 500 ms, so probing
  // the I2C addresses avoids interrupting normal light measurements.
  const bool light_1_ok = i2cDeviceResponds(0x23);
  const bool light_2_ok = i2cDeviceResponds(0x5C);

  ui_set_sensor_status(0, aht_ok);
  ui_set_sensor_status(1, aht_ok);
  ui_set_sensor_status(2, bmp_ok);
  ui_set_sensor_status(4, light_1_ok);
  ui_set_sensor_status(5, light_2_ok);

  return !bmp_ok + !aht_ok + !light_1_ok + !light_2_ok;
#endif
}

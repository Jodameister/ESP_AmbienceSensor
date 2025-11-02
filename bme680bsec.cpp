#include "bme680bsec.h"

#include <Wire.h>

Bsec iaqSensor;

void bme680Setup(void)
{
  Wire.begin();

  iaqSensor.begin(BME68X_I2C_ADDR_HIGH, Wire);
  iaqSensor.setTemperatureOffset(5.5f);
  checkIaqSensorStatus();

  bsec_virtual_sensor_t sensorList[] = {
    BSEC_OUTPUT_RAW_TEMPERATURE,
    BSEC_OUTPUT_RAW_PRESSURE,
    BSEC_OUTPUT_RAW_HUMIDITY,
    BSEC_OUTPUT_RAW_GAS,
    BSEC_OUTPUT_IAQ,
    BSEC_OUTPUT_STATIC_IAQ,
    BSEC_OUTPUT_CO2_EQUIVALENT,
    BSEC_OUTPUT_BREATH_VOC_EQUIVALENT,
    BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE,
    BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY,
  };

  iaqSensor.updateSubscription(sensorList, sizeof(sensorList) / sizeof(sensorList[0]), BSEC_SAMPLE_RATE_LP);
  checkIaqSensorStatus();
}

uint8_t homekitIAQ(int score) {
  uint8_t index;
  if      (score >= 351)                  index = 5; // POOR
  else if (score >= 251 && score <= 350 ) index = 4; // INFERIOR
  else if (score >= 151 && score <= 250 ) index = 3; // FAIR
  else if (score >=  51 && score <= 150 ) index = 2; // GOOD
  else if (score >=   0 && score <=  50 ) index = 1; // EXCELLENT
  return index;
}

void checkIaqSensorStatus(void)
{
  if (iaqSensor.bsecStatus != BSEC_OK) {
    if (iaqSensor.bsecStatus < BSEC_OK) {
      errLeds();
    }
  }

  if (iaqSensor.bme68xStatus != BME68X_OK) {
    if (iaqSensor.bme68xStatus < BME68X_OK) {
      errLeds();
    }
  }
}

void errLeds(void)
{
  pinMode(LED_BUILTIN, OUTPUT);
  while (true) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(200);
    digitalWrite(LED_BUILTIN, LOW);
    delay(200);
  }
}

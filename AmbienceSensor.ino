/******************************************************
 * Parameters
 ******************************************************/
// Version
const char* const sketchVersion PROGMEM = "v0.4 27.01.2024";

#include "constants.h"
#include <WiFiManager.h>
#include <math.h>
#ifdef MQTT
#include <PubSubClient.h>
#endif
#ifdef OTA
#include <ArduinoOTA.h>
#endif
#ifdef LUX
#include <BH1750.h>
#endif
#include <ArduinoJson.h>
#include "bme680bsec.h"

#ifdef ESP8266
ADC_MODE(ADC_VCC);
#endif

static constexpr float HUM_OFFSET = -3.9f;
static constexpr float ALTITUDE_METERS = 72.0f;
static const float PRESSURE_CORRECTION = 1.0f / powf(1.0f - ALTITUDE_METERS / 44330.0f, 5.255f);
static const uint8_t BOOT_BUTTON_PIN = 0;

float raw;
#ifdef LUX
float lux;
#endif
float   temperature, humidity, pressure;
uint8_t airQuality;
int     airIndex;
int     bmeCo2ppm;

WiFiClient espClient;
#ifdef MQTT
PubSubClient client(espClient);
bool          MQTTstatus;
unsigned long lastLiveMessage      = 0;
unsigned long lastMessage          = 0;
unsigned long sendingInterval      = 60UL;
unsigned long sendingIntervalLive  = 10UL;
char  kanalData[64];
char  kanalInfo[64];
#endif

#ifdef LUX
BH1750 lightSensor(0x23);
#endif

StaticJsonDocument<512> docLive;
StaticJsonDocument<384> docInfo;

void measureSensorData();
void publishLiveData();
void publishInfoData();
bool isBootButtonHeld();
#ifdef OTA
void otaSetup();
#endif
#ifdef MQTT
void reconnect();
#endif

void setup()
{
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  Serial.begin(115200);
#ifdef ESP32
  WiFi.setHostname(ESPNAME);
#else
  WiFi.hostname(ESPNAME);
#endif
  WiFi.mode(WIFI_STA);

  WiFiManager wifiManager;
  wifiManager.setWiFiAutoReconnect(true);
  bool wifiConnected = false;

  if (isBootButtonHeld()) {
    wifiConnected = wifiManager.startConfigPortal(ESPNAME, "12345678");
  } else {
    wifiConnected = wifiManager.autoConnect(ESPNAME, "12345678");
  }

  if (wifiConnected) {
    Serial.println("Wifi Connected");
  } else {
    Serial.println("Wifi failed.");
  }

#ifdef OTA
  otaSetup();
#endif

#ifdef MQTT
  client.setServer(SERVER, PORT);
  sendingInterval *= 1000UL;
  sendingIntervalLive *= 1000UL;
#endif

  bme680Setup();

#ifdef LUX
  if (lightSensor.begin(BH1750::CONTINUOUS_HIGH_RES_MODE_2)) {
    lightSensor.setMTreg(254);
    Serial.println(F("BH1750 Advanced begin"));
  } else {
    Serial.println(F("Error initialising BH1750"));
  }
#endif

  Serial.println(WiFi.BSSIDstr());
}

void measureSensorData()
{
  temperature = iaqSensor.temperature;
  raw = iaqSensor.humidity;
  humidity = raw + HUM_OFFSET;
#ifdef LUX
  lux = lightSensor.readLightLevel();
#endif
  float pressureRaw = iaqSensor.pressure / 100.0f;
  pressure = pressureRaw * PRESSURE_CORRECTION;
  airIndex   = iaqSensor.iaq;
  airQuality = homekitIAQ(airIndex);
  bmeCo2ppm  = iaqSensor.co2Equivalent;
}

void publishLiveData()
{
  docLive.clear();
  JsonObject root = docLive.to<JsonObject>();
  root["temperature"] = temperature;
  root["humidity"]    = humidity;
#ifdef LUX
  root["light"]       = lux;
#endif
  root["pressure"]    = pressure;
  root["airQuality"]  = airQuality;
  root["airIndex"]    = airIndex;
  root["co2ppm"]      = bmeCo2ppm;
  root["vocBreath"]   = iaqSensor.breathVocEquivalent;
  root["iaqAccuracy"] = iaqSensor.iaqAccuracy;
  root["gasR"]        = iaqSensor.gasResistance / 1000.0f;
  char buffer[384];
  serializeJson(root, buffer, sizeof(buffer));
#ifdef MQTT
  client.publish(kanalData, buffer, true);
#endif
}

void publishInfoData()
{
  checkIaqSensorStatus();
  docInfo.clear();
  JsonObject root = docInfo.to<JsonObject>();
  JsonObject esp = root.createNestedObject("espInfo");
#ifdef ESP32
  esp["esp"] = "ESP32";
#else
  esp["esp"] = "ESP8266";
#endif
  esp["cpuspeed"]    = String(ESP.getCpuFreqMHz()) + " MHz";
  esp["sketchSpace"] = ESP.getFreeSketchSpace();
  esp["flashSize"]   = ESP.getFlashChipSize();
  esp["heap"]        = ESP.getFreeHeap();

  JsonObject wifi = root.createNestedObject("wifiInfo");
#ifdef ESP32
  wifi["hostname"] = WiFi.getHostname();
#else
  wifi["hostname"] = WiFi.hostname();
#endif
  wifi["localIp"]  = WiFi.localIP().toString();
  wifi["rssi"]     = WiFi.RSSI();

  JsonObject bme = root.createNestedObject("bme680");
  bme["version"]    = String(iaqSensor.version.major) + "." + String(iaqSensor.version.minor) + "." + String(iaqSensor.version.major_bugfix) + "." + String(iaqSensor.version.minor_bugfix);
  bme["statusBme"]  = iaqSensor.bme68xStatus;
  bme["status"]     = iaqSensor.bsecStatus;
  bme["iaqAccuracy"] = iaqSensor.iaqAccuracy;

  char buffer[320];
  serializeJson(root, buffer, sizeof(buffer));
#ifdef MQTT
  client.publish(kanalInfo, buffer, true);
#endif
}

bool isBootButtonHeld()
{
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    delay(50);
    return digitalRead(BOOT_BUTTON_PIN) == LOW;
  }
  return false;
}

#ifdef MQTT
void reconnect()
{
  int retryCount = 0;
  const long baseDelay = 500;
  const long maxDelay  = 60000;
  while (!client.connected()) {
    String clientId = String(ESPNAME) + String(random(99999));
    if (client.connect(clientId.c_str())) {
      sprintf(kanalData, "%s/%s/data", RAUM, DEVICE);
      sprintf(kanalInfo, "%s/%s/info", RAUM, DEVICE);
      break;
    }
    long waitTime = baseDelay * (1 << min(retryCount, 6));
    waitTime = min(waitTime, maxDelay);
    delay(waitTime);
    retryCount++;
  }
}
#endif

#ifdef OTA
void otaSetup()
{
  ArduinoOTA.setHostname(ESPNAME);
  ArduinoOTA.begin();
}
#endif

void loop()
{
#ifdef OTA
  ArduinoOTA.handle();
#endif

#ifdef MQTT
  if (!client.connected()) {
    MQTTstatus = false;
    reconnect();
  } else {
    MQTTstatus = true;
  }
  client.loop();
#endif

  if (iaqSensor.run()) {
    measureSensorData();
  }

#ifdef MQTT
  if (millis() - lastLiveMessage > sendingIntervalLive) {
    publishLiveData();
    lastLiveMessage = millis();
  }
  if (millis() - lastMessage > sendingInterval) {
    publishInfoData();
    lastMessage = millis();
  }
#endif
}

// Hardware & Functions
#define   OTA
#define   LUX
//#define   ESP32

#define   ESPNAME       "AmbienceSensor-Wohnzimmer"
#define   TEMP_OFFSET_C 5.5f

// MQTT
#define   MQTT
#define   SERVER        IPAddress(10,0,0,2)
#define   PORT          1883
#define   RAUM          "wohnzimmer"               // Name des Kanals über dem die Werte an den Broker gesendet werden
#define   DEVICE        "ambienceSensor"            // Name des Sensors

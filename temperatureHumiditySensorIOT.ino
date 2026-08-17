#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>
#include <Wire.h>
#include "DHT20.h"
#include "secrets.h"

const char *ssid = WIFI_SSID;
const char *password = WIFI_PASSWORD;

ESP8266WebServer server(80);
DHT20 DHT;

float currentTemperature = NAN;
float currentHumidity = NAN;

const uint16_t HISTORY_SIZE = 1440; // 24h at 1 sample/minute
const uint16_t HISTORY_CHUNKS = 16; // JSON blocks per history array
const int16_t HISTORY_NO_DATA = INT16_MIN;
int16_t temperatureHistory[HISTORY_SIZE];
int16_t humidityHistory[HISTORY_SIZE];
uint16_t historyIndex = 0;

const unsigned long SENSOR_READ_INTERVAL_MS = 2000;
unsigned long lastSensorReadMillis = 0;

const unsigned long HISTORY_INTERVAL_MS = 60000;
unsigned long lastHistoryMillis = 0;

void handleApi()
{
  String json = "{\"temperature\":";
  json += isnan(currentTemperature) ? String("null") : String(currentTemperature, 1);
  json += ",\"humidity\":";
  json += isnan(currentHumidity) ? String("null") : String(currentHumidity, 1);
  json += "}";
  server.send(200, "application/json", json);
}

// Streams one scaled int16 history buffer as a JSON array, oldest entry first.
// Samples are batched into HISTORY_CHUNKS blocks so sendContent runs a handful of
// times per array instead of once per sample.
void sendHistoryArray(int16_t *history)
{
  const uint16_t chunkSamples = HISTORY_SIZE / HISTORY_CHUNKS;
  String chunk;
  chunk.reserve(chunkSamples * 8);

  server.sendContent("[");
  for (uint16_t i = 0; i < HISTORY_SIZE; i++)
  {
    uint16_t idx = (historyIndex + 1 + i) % HISTORY_SIZE;
    if (i > 0)
      chunk += ',';

    int16_t value = history[idx];
    if (value == HISTORY_NO_DATA)
    {
      chunk += F("null");
    }
    else
    {
      if (value < 0)
      {
        chunk += '-';
        value = -value;
      }
      chunk += value / 10;
      chunk += '.';
      chunk += value % 10;
    }

    if ((i + 1) % chunkSamples == 0)
    {
      server.sendContent(chunk);
      chunk.remove(0);
    }
  }

  if (chunk.length() > 0)
    server.sendContent(chunk);
  server.sendContent("]");
}

void handleApiHistory()
{
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  server.sendContent("{\"temperature\":");
  sendHistoryArray(temperatureHistory);
  server.sendContent(",\"humidity\":");
  sendHistoryArray(humidityHistory);
  server.sendContent("}");
  server.sendContent("");
}

void setup()
{
  Serial.begin(115200);

  Wire.begin();
  DHT.begin();

  for (uint16_t i = 0; i < HISTORY_SIZE; i++)
  {
    temperatureHistory[i] = HISTORY_NO_DATA;
    humidityHistory[i] = HISTORY_NO_DATA;
  }

  if (!LittleFS.begin())
  {
    Serial.println("LittleFS mount failed - did you run 'Upload LittleFS'?");
  }
  else
  {
    Serial.println("LittleFS mounted, contents:");
    Dir dir = LittleFS.openDir("/");
    while (dir.next())
    {
      Serial.print("  ");
      Serial.print(dir.fileName());
      Serial.print(" (");
      Serial.print(dir.fileSize());
      Serial.println(" bytes)");
    }
  }

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected, IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/api", HTTP_GET, handleApi);
  server.on("/api/history", HTTP_GET, handleApiHistory);
  server.serveStatic("/", LittleFS, "/");
  server.begin();
  Serial.println("Webserver started");

  ArduinoOTA.setHostname("temperatuursensor");
  ArduinoOTA.onStart([]()
                     {
    String type = (ArduinoOTA.getCommand() == U_FLASH) ? "sketch" : "filesystem";
    Serial.println("Start updating: " + type); });
  ArduinoOTA.onEnd([]()
                   { Serial.println("\nEnd"); });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                        { Serial.printf("Progress: %u%%\r", (progress / (total / 100))); });
  ArduinoOTA.onError([](ota_error_t error)
                     {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR)
      Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR)
      Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR)
      Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR)
      Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR)
      Serial.println("End Failed"); });
  ArduinoOTA.begin();
  Serial.println("OTA ready");
}

void loop()
{
  ArduinoOTA.handle();
  server.handleClient();

  unsigned long now = millis();

  if (now - lastSensorReadMillis >= SENSOR_READ_INTERVAL_MS)
  {
    lastSensorReadMillis = now;
    if (DHT.read() == DHT20_OK)
    {
      currentTemperature = DHT.getTemperature();
      currentHumidity = DHT.getHumidity();
    }
  }

  if (now - lastHistoryMillis >= HISTORY_INTERVAL_MS)
  {
    lastHistoryMillis = now;
    if (!isnan(currentTemperature) && !isnan(currentHumidity))
    {
      historyIndex = (historyIndex + 1) % HISTORY_SIZE;
      temperatureHistory[historyIndex] = (int16_t)round(currentTemperature * 10);
      humidityHistory[historyIndex] = (int16_t)round(currentHumidity * 10);
    }
  }
}

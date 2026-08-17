# temperatureHumiditySensorIOT

ESP8266 + DHT20 temperature and humidity sensor with a small web dashboard.
Serves live readings and a 24h history chart over WiFi, updatable over OTA.

## Hardware

- ESP8266 board
- DHT20 sensor on I2C

## Setup

1. Copy `secrets.example.h` to `secrets.h` and fill in your WiFi credentials (gitignored).
2. Install the libraries: `ESP8266WiFi`, `ESP8266WebServer`, `ArduinoOTA`, `LittleFS`, `Wire`, `DHT20`.
3. Flash the sketch, then upload the web files with **Tools → ESP8266 LittleFS Data Upload** (the `data/` folder).
4. Open the IP printed on the serial monitor (115200 baud).

Later updates can go over the air to hostname `temperatuursensor`.

## Endpoints

| Path            | Returns                                                        |
| --------------- | -------------------------------------------------------------- |
| `/`             | Dashboard (`data/index.html`)                                    |
| `/api`          | Latest reading: `{"temperature":21.4,"humidity":47.5}`           |
| `/api/history`  | 24h of samples, oldest first, one per minute; `null` = no data   |

## How it works

The sketch reads the sensor every 2s and appends to a 1440-slot ring buffer once a
minute, storing values as tenths in an `int16_t`. The dashboard polls `/api` every
5s for the readouts and `/api/history` every minute to redraw the Chart.js graphs.

# ESP32 garden environment dashboard

An ESP32 sensor node that reads a DHT11 and a soil moisture probe and writes the
readings to InfluxDB Cloud, plus a single-file HTML dashboard that shows them.

| Path | What it is |
|---|---|
| [`firmware/esp32_garden/esp32_garden.ino`](firmware/esp32_garden/esp32_garden.ino) | Arduino sketch for the ESP32 |
| [`dashboard/esp32_garden_iot_environment_dashboard.html`](dashboard/esp32_garden_iot_environment_dashboard.html) | The whole dashboard, one HTML file |

Nothing is hosted. The HTML file is opened locally in a browser, and it shows
live data only when it can reach your InfluxDB (or when you feed it a file).

Full write-up of the firmware, the dashboard internals and the limits:
[DETAILS.md](DETAILS.md).
Without that it runs on simulated readings, which is what it does by default.

## Hardware and pins

The sketch defines exactly two sensor pins:

| Signal | ESP32 pin | In the sketch |
|---|---|---|
| DHT11 data | GPIO 4 | `DHT_PIN`, type `DHT11` |
| Soil moisture analog out | GPIO 34 | `SOIL_PIN`, read with `analogRead()` |

GPIO 34 is an input-only ADC1 pin, which is why the soil probe is on it. The
sketch reads the probe as a raw number from 0 to 4095 and does no conversion;
the dry/wet calibration lives in the dashboard (defaults: dry 3500, wet 1200,
both editable). A DHT11 module also needs 3V3 and GND; most breakout modules
already carry the pull-up resistor.

## What the device sends

- InfluxDB Cloud, v2 API, over HTTPS with `InfluxDbCloud2CACert`
- organization and bucket are set in the `#define` block, along with the URL
- measurement `environment`, tag `device=esp32-garden`
- fields: `temperature` (°C), `humidity` (%), `soil_raw` (ADC counts)
- one point every 5 seconds (`delay(5000)`), which matches the dashboard's
  refresh interval
- `temperature` and `humidity` are left out of a point when the DHT read comes
  back NaN; `soil_raw` is always written
- the clock is synced over NTP before the first write, and the connection is
  checked once at boot; there is no reconnect logic in the loop

## What you need to run the sketch

1. An ESP32 board, a DHT11, and an analog soil moisture probe.
2. Arduino IDE with the ESP32 board package installed.
3. Two libraries: **DHT sensor library** (Adafruit, plus Adafruit Unified
   Sensor) and **InfluxDB** by tobiasschuerg (`InfluxDbClient`).
4. Your own credentials. The published sketch has placeholders:
   `WIFI_SSID`, `WIFI_PASSWORD` and `INFLUXDB_TOKEN`. The original file had a
   live InfluxDB token and a WiFi password in it; both were removed before this
   was published, so the copy here cannot connect to anyone's bucket until you
   fill in your own.
5. Serial monitor at 115200 baud; the sketch prints each reading and whether
   the InfluxDB write went through.

Use a write-scoped token on the device. The dashboard needs a read token, and
it should be a different one.

## The dashboard

One HTML file, no build step, no framework beyond CDN copies of Tailwind,
Chart.js and Lucide, plus Google Fonts. It needs an internet connection for
those, and it runs entirely in the browser.

Three ways it gets data:

1. **Simulation** (default). A new point every 5 seconds around 26.5 °C, 58 %
   humidity and an ADC value of 1850, with sliders for each value, three
   presets (normal, dry soil, heat wave) and a button to push a reading
   straight onto the charts.
2. **InfluxDB**. The InfluxDB button opens a dialog with the URL, org and
   bucket prefilled; paste a read token and it queries
   `/api/v2/query` every 5 seconds with Flux: last 30 minutes, measurement
   `environment`, tag `device=esp32-garden`, pivoted on field. If the request
   fails it shows the error and drops back to simulation.
3. **CSV / JSON import**. A file with `temperature`, `humidity` and `soil_raw`
   columns, for example an InfluxDB export.

What it shows:

- three KPI cards: temperature (with min/max in the window and a status
  badge), humidity, and soil moisture as a percentage with the raw ADC value
- an environment chart with temperature and humidity on two y-axes
- a soil moisture chart
- a readings table of the last 300 points with time, all three values and a
  status badge
- an alert banner when temperature goes above 35 °C or soil moisture below
  30 %, both editable in the Thresholds card
- CSV export of what is on screen, and a clear button

The interface is Arabic, right to left, with an EN / AR toggle in the header
that switches every label.

Two things worth knowing about the token: the page queries InfluxDB straight
from the browser, so a read token typed into the dialog sits in the page's
memory and shows up in the network tab, which is another reason to use a
read-only token there. It is not saved anywhere, so it has to be entered again
after a reload.

## State of the project

Built as a working pair, not a product:

- the sketch has no reconnect or retry logic, and no OTA update
- the soil percentage depends entirely on the two calibration values in the
  dashboard; they are defaults, not measured against this probe
- the dashboard keeps the last 300 readings in memory only

# DETAILS: ESP32 garden environment dashboard

## What it is

Two halves of one small IoT build: an ESP32 sketch that reads a DHT11 and a soil
moisture probe and writes the readings to InfluxDB Cloud, and a single HTML file
that charts them. It was built as a working pair, not a product: nothing is
hosted, and the page shows live data only when it can reach an InfluxDB account
it is given a token for.

## Repo layout

| Path | Lines | What it holds |
|---|---:|---|
| `firmware/esp32_garden/esp32_garden.ino` | 130 | The Arduino sketch |
| `dashboard/esp32_garden_iot_environment_dashboard.html` | 1103 | The whole dashboard: markup, styles, logic |

## How it works inside

**Firmware.** Four blocks: configuration, sensor setup, a write function, and
the loop.

- configuration is a set of `#define`s: the InfluxDB URL, organization, bucket
  and token, plus the WiFi name and password, and the two sensor pins
- `setup()` starts serial at 115200, initialises the DHT, sets the soil pin to
  input, connects to WiFi in a blocking `while` loop with a 500 ms delay, syncs
  the clock over NTP, tags the shared `Point` with `device=esp32-garden`, and
  validates the InfluxDB connection once
- `sendToInflux()` clears the point's fields, adds `temperature` and `humidity`
  only when the DHT read is not NaN, always adds `soil_raw`, and writes the
  point, printing the result or the client's error message
- `loop()` reads the DHT11 and `analogRead(34)`, prints all three values, writes
  the point, and waits 5000 ms

That 5-second cadence is what the dashboard's own refresh interval assumes.

**Dashboard.** A single file, no build step. Dependencies are CDN copies of
Tailwind, Chart.js and Lucide, plus Google Fonts, so it needs an internet
connection to look right. All state lives in one `state` object in memory:
language, mode, streaming flag, window size, the readings array, the two ADC
calibration values, the InfluxDB settings and the simulation target.

- **Simulation mode** (the default): every 5 seconds it generates a point that
  drifts around 26.5 °C, 58 % and ADC 1850. Sliders set the target for each
  value, three presets (normal, dry soil, heat wave) push the targets, and a
  button injects a reading immediately.
- **InfluxDB mode**: the dialog takes the URL, org, bucket and a token (URL, org
  and bucket are prefilled), then every 5 seconds it POSTs a Flux query to
  `/api/v2/query`: `range(start: -30m)`, measurement `environment`, tag
  `device == "esp32-garden"`, pivoted on `_field`. The CSV response is parsed by
  a small hand-written parser that looks for `_time`, `temperature`, `humidity`
  and `soil_raw` headers. On failure it shows the error and falls back to
  simulation.
- **CSV/JSON import**: a file with the same three columns, for an InfluxDB
  export or anything else with that shape.

Soil moisture is derived from the raw ADC reading by linear interpolation
between two calibration values, dry 3500 and wet 1200, clamped to 0 to 100 %.
The thresholds card holds the alert limits (35 °C and 30 % by default) and the
banner appears when either is crossed. The readings array is capped at 300
points and the table shows the selected window (last 30 readings by default).
Export writes what is on screen to CSV.

The interface is Arabic and right to left, with an EN/AR toggle that swaps every
label through a dictionary of translation keys.

## How to run it

Firmware:

1. Arduino IDE with the ESP32 board package, the Adafruit **DHT sensor library**
   (plus Adafruit Unified Sensor) and the **InfluxDB** client by tobiasschuerg.
2. Fill in `WIFI_SSID`, `WIFI_PASSWORD` and `INFLUXDB_TOKEN` at the top of the
   sketch. The published copy has placeholders.
3. Wire the DHT11 data pin to GPIO 4 and the soil probe's analog output to
   GPIO 34, power both, flash, and watch the serial monitor at 115200.

Dashboard: open the HTML file in a browser. It runs on simulated data
immediately; to see the real device, open the InfluxDB dialog and paste a read
token for the same bucket.

## Data and hardware

- ESP32 board, DHT11 sensor, analog soil moisture probe
- an InfluxDB Cloud account with a bucket, and two tokens: a write token for the
  device and a read token for the dashboard
- WiFi with internet access on the device, and internet in the browser for the
  CDN assets

The original sketch carried a live InfluxDB token and a WiFi password in plain
text. Both were replaced with placeholders before this was published, and the
committed tree contains no credentials. If that file was ever shared publicly,
rotate the token.

## What is specific to this project and what is standard

Specific:

- the measurement and schema choice: `environment` with a `device` tag and
  three fields, matched exactly by the dashboard's Flux query
- the dashboard itself: the RTL Arabic interface with an English toggle, the
  three input modes in one page, the ADC-to-percentage calibration held in the
  UI rather than on the device, and the 300-point in-memory buffer
- the 5-second cadence on both sides

Standard:

- the sketch follows the usual InfluxDB Arduino example shape: `#define` block,
  `Point` with a tag, `writePoint` in the loop, `validateConnection` in setup
- the dashboard's layout is a standard Tailwind dashboard grid: KPI cards, two
  Chart.js charts, a table

## Known limitations

- the sketch has no reconnect logic: if WiFi or InfluxDB drops after boot, writes
  fail silently apart from the serial message
- no OTA update, no deep sleep, no retry or backoff, and no batching: one point
  per write, every 5 seconds
- the soil percentage depends entirely on the two calibration values, which are
  defaults rather than measurements for this probe
- the dashboard keeps readings in memory only, so a reload loses everything and
  the token has to be entered again
- the browser queries InfluxDB directly, so the read token is visible in the
  network tab; it should be a read-only token
- the dashboard needs the CDNs to be reachable for its styling and charts to
  render
- the CSV parser is deliberately simple: comma-separated, no quoting rules
  beyond stripping surrounding quotes

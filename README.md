# Smart Exercise Sleeve

A wearable sleeve for older adults that **counts reps, scores exercise form, and monitors heart rate and blood oxygen** during strength exercises. It runs on an ESP32-S3 and gives feedback on the device itself (LED and OLED), on a live web dashboard, and in a Google Sheet.

Built for the **ECE 198 first-year design project at the University of Waterloo** (Fall 2026). The course professor selected it to be shared with **CCCare**, a community care organization.

<p align="center">
  <img src="docs/images/sleeve.jpg" alt="The sleeve worn on a forearm, with the OLED showing the arm angle and heart-rate prompt" width="600">
</p>

## Demo

<p align="center">
  <img src="docs/images/demo.gif" alt="Live dashboard during a set of bicep curls: the angle graph rises and falls with each curl and the rep count goes from 4 to 5" width="720">
</p>

The live dashboard during a set of bicep curls. The large wave is the arm angle, rising and falling with each curl, and the rep count goes from 4 to 5. Each completed rep gets its quality score, peak angle, lifting and lowering times, and the heart rate and SpO2 measured during it. On the right, the same data arrives in the Google Sheet.

## Features

- **Rep counting** for the bicep curl and the lateral raise. Half reps and small swings are not counted.
- **Form score (0–100)** for every rep, with instant LED feedback that fades from green to red as form gets worse.
- **Heart rate and SpO2** from a pulse-oximeter sensor, logged alongside each rep.
- **Automatic exercise selection**: a Bluetooth (BLE) beacon at each exercise station tells the sleeve which exercise you are doing.
- **Live web dashboard** served by the sleeve over Wi-Fi, updated in real time through WebSockets.
- **Google Sheets logging** of heart rate, SpO2 and rep count every 4 seconds.

## Hardware

| Part | Connection |
|---|---|
| ESP32-S3 dev board (4 MB flash, 2 MB PSRAM) | — |
| Analog 3-axis accelerometer | X → GPIO 7, Y → GPIO 6, Z → GPIO 5 |
| MAX30105 pulse-oximeter sensor (I2C) | SDA → GPIO 3, SCL → GPIO 4 |
| SSD1306 OLED display (I2C) | SDA → GPIO 3, SCL → GPIO 4 |
| RGB LED (NeoPixel, on the board) | GPIO 48 |
| Touch pad (shows the IP address on the OLED) | GPIO 11 |
| Second ESP32 as a BLE beacon | `beacon_emitter/` |

## How the motion tracking works

![Signal pipeline](docs/images/1_pipeline.png)

**1. Measuring the arm angle.** The accelerometer measures which way gravity is pulling. The ESP32 reads it 50 times a second, averages 4 readings per axis, and low-pass filters the result. At the start, the user lets their arm hang still for about one second, and the sleeve saves that as the resting position.

As the arm lifts, the sensor tilts, so gravity pulls on it from a different direction. The angle between the current gravity vector and the resting one is how far the arm has rotated.

![Arm angle from gravity](docs/images/2_angle.png)

![Equations](docs/images/3_equations.png)

The sleeve measures **angle, not position**: position would need the acceleration integrated twice, and the error grows within seconds. That is why both exercises are rotations.

**2. Counting reps.** A state machine follows the arm through each rep. A rep only counts once the arm has lifted, reached the top and come back down. On the lateral raise, the sleeve learns where the user's arm actually rests and also counts the rep if the arm settles below halfway.

![Rep state machine](docs/images/4_rep_states.png)

**3. Scoring form.** A live score starts at 100 and loses points for poor form during the rep. The final score combines it with range of motion.

![Form scoring](docs/images/5_scoring.png)

## Software design

The firmware uses both cores of the ESP32-S3 (FreeRTOS):

- **Core 1** (main loop): motion tracking every 20 ms (sampling, angle, rep state machine, form score, LED), beacon check every 100 ms, web dashboard updates every 50 ms, and the web server.
- **Core 0** (background tasks): BLE beacon scanning, pulse-oximeter reading and the OLED display, and Google Sheets uploads.
- Shared data is protected with a mutex (the beacon list) and `std::atomic` variables (rep count, baseline heart rate).

| File | Purpose |
|---|---|
| `198test.ino` | Main loop, motion tracking, rep counting, form scoring, web server |
| `config.h` | Pins, constants and shared data types |
| `beacon_detector.h` | BLE beacon scanning and exercise selection |
| `pulse_ox.h` | Heart rate, SpO2 and Google Sheets logging |
| `oled_display.h` | OLED screens |
| `webpage.h` | Web dashboard (HTML, CSS, JavaScript) |
| `perf_metrics.h` | CPU and memory debug output |
| `beacon_emitter/` | Firmware for the BLE beacon boards |

## Setup

**1. Install the tools:** [Arduino CLI](https://arduino.github.io/arduino-cli/) with the ESP32 core, and these libraries:

```sh
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit SSD1306" "Adafruit GFX Library" "SparkFun MAX3010x Pulse and Proximity Sensor Library" "WebSockets"
```

**2. Add your Wi-Fi and Sheets settings.** These stay out of git:

```sh
cp secrets.example.h secrets.h
```

Then edit `secrets.h` with your Wi-Fi name and password, and your Google Apps Script URL (leave it empty to turn off Sheets logging).

**3. Build and flash:**

```sh
make compile      # build only
make flash        # build and upload to the sleeve
make monitor      # open the serial monitor (115200 baud)
```

**4. Flash the beacons** (one board per exercise station):

```sh
make flash-beacon BEACON=curl
make flash-beacon BEACON=raise
```

## Using it

1. Power on the sleeve and let your arm hang still while it calibrates.
2. Stand near a beacon. The LED breathes **cyan** for the curl or **purple** for the lateral raise, or pulses **amber** if no beacon is found.
3. Do your reps. The LED shows form live, then flashes **green** for a good rep or **orange** for a poor one.
4. Open the sleeve's IP address in a browser to see the dashboard (touch the pad on GPIO 11 to show the IP on the OLED).

Serial commands (115200 baud): `c` calibrate, `e` switch exercise, `r` reset reps, `b` beacon status, `o` pulse-oximeter status, `g` toggle Sheets logging, `w` Wi-Fi status, `p` plotter mode, `h` help.

## Limitations

- An accelerometer alone measures tilt, not position, so exercises without rotation (such as a shoulder press) cannot be tracked reliably. A gyroscope (6-axis IMU) would fix this.
- Rep and form thresholds were tuned by hand during testing and have not been validated clinically.

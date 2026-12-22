# ECE 445L: Embedded Systems Design Lab

Lab work from ECE 445L at UT Austin, Spring 2026. The labs run on the TI TM4C123GH6PM, an Arm Cortex-M4F microcontroller. They start with a switch and an LED. They end with a wearable heart monitor on a custom PCB design with a live web dashboard.

## Final project: wearable heart and motion monitor

Labs 7 and 10. The TM4C samples an ECG signal, estimates heart rate, and reads posture and motion from an IMU. An ESP8266 publishes the data over MQTT. A browser dashboard plots it live.

```mermaid
flowchart LR
  ECG[AD8232 ECG front end] -->|ADC, PE4| MCU[TM4C123]
  IMU[BNO085 IMU] -->|UART1| MCU
  MCU -->|CSV over UART2| ESP[ESP8266]
  ESP -->|Wi-Fi, MQTT| BROKER[MQTT broker]
  BROKER -->|WebSocket, port 9001| WEB[Web dashboard]
```

- ECG sampling: about 250 Hz
- Telemetry: one CSV line with 12 fields after every 25 ECG samples
- IMU: BNO085 by default, with a BMI270 driver as a compile-time option in `imu_config.h`
- Tests: ECG and IMU driver tests run on your computer without hardware

Wiring, protocol, and MQTT topics are in the [firmware README](lab-7-and-10-ibm-uber-cirrus-logic-mcdonalds/sw/src/README.md).

This is a class project. Do not use it for medical decisions.

## Labs

| Lab | Project | What it does | Main topics |
| --- | --- | --- | --- |
| [1](lab-1-amc22254-oss) | Switch and LED | Toggles an LED with an 8-state FSM and a debounced switch | GPIO, FSM |
| [2](lab-2-andrew-and-rubayat) | ADC noise and jitter | Captures 1000 samples at 1 kHz, then computes SNR, sampling jitter, and a histogram | ADC, timers, statistics |
| [3](lab-3-andrew-and-rubayat) | Alarm clock | Draws analog and digital clocks on an LCD, with an alarm and three alarm tones | ST7735R LCD, interrupts, debouncing |
| [4](lab-4-andrew-and-rubayat) | Web-controlled clock | Adds Wi-Fi to the Lab 3 clock, with control from a web page | ESP8266, UART, MQTT, JavaScript |
| [5](lab-5-andrew-and-rubayat) | Audio player | Plays flute and trumpet waveforms at 20 kHz, with buttons to switch instrument | TLV5616 DAC, SSI, mailbox |
| [6](lab-6-amc22254-oss) | PCB design | Schematic and layout for a LaunchPad board with LCD, ECG, and IMU connections | KiCad |
| [7 and 10](lab-7-and-10-ibm-uber-cirrus-logic-mcdonalds) | Heart and motion monitor | Final project, described above | ADC, UART, I2C, MQTT, KiCad |
| [8](lab-8-ibm-uber-cirrus-logic-mcdonalds) | Motor speed control | Holds the speed of two RSLK robot motors with a 100 Hz PI controller, tuned over a serial CLI | PWM, tachometers, PI control |
| [9](lab-9-ibm-uber-cirrus-logic-mcdonalds-1) | Audio robot remote | Sends joystick commands as audio tones to drive an RSLK robot | DAC, ADC, DFT |

### Lab 3 and 4 clock buttons

| Pin | Action |
| --- | --- |
| PE0 | Add one hour |
| PE1 | Add one minute, or change the tone while the alarm rings |
| PE2 | Arm or disarm the alarm |
| PE3 | Switch between setting the time and setting the alarm |
| PE4 | Stop the alarm |
| PE5 | Switch between light and dark background |

### Lab 8 serial commands

Connect at 115200 baud and type `help` for the full list.

```text
mode pi        select the PI controller
setrpm 100     set both motors to 100 RPM
kp 1 10        set Kp to 1/10
ki 1 100       set Ki to 1/100
status         print speeds, errors, and gains
dump           print the speed log
```

### Lab 9 tones

The receiver samples at 8 kHz and runs a 16-point DFT. Each command maps to one DFT bin.

| Command | Tone |
| --- | --- |
| Stop | 500 Hz |
| Forward | 1000 Hz |
| Left | 1500 Hz |
| Right | 2000 Hz |
| Backward | 2500 Hz |

## Repository layout

Most lab folders follow this structure:

```text
lab-N-.../
  LabNN.docx        lab handout
  LabNNReport.docx  report template
  hw/               KiCad schematics and board files
  sw/               firmware and other software
```

Three labs split their software:

- Lab 4: `src_TM4C` for firmware, `src_ESP` for the Wi-Fi bridge, `src_HTML` for the web page
- Labs 7 and 10: `sw/src` for firmware, bridge, and dashboard, `sw/test` for tests
- Lab 9: `src_send` for the transmitter, `src_recv` for the robot receiver

## Getting started

### Requirements

- EK-TM4C123GXL LaunchPad
- Keil uVision 5 for the `.uvprojx` projects
- Arduino IDE with ESP8266 board support and the PubSubClient library, for Labs 4, 7, and 10
- The Blynk library, for Lab 4
- An MQTT broker with WebSocket support, such as Mosquitto, for Labs 4, 7, and 10
- KiCad 9 for the Lab 6 and Lab 7 boards

### Add the course drivers

This repository does not include the course driver folder, `inc`. The firmware does not build without it. Get the drivers from the ECE 445L course materials and place them here in each lab:

```text
lab-N-.../sw/inc/
```

### Build and flash a lab

1. Clone the repository.
2. Add `sw/inc` to the lab you want to build.
3. Open the `.uvprojx` file in Keil. Lab 5, for example, uses `sw/src/Lab5.uvprojx`.
4. Build the project and download it to the LaunchPad.

The final project has no Keil project file. Create one with the source list in the [firmware README](lab-7-and-10-ibm-uber-cirrus-logic-mcdonalds/sw/src/README.md).

### Run the web dashboard

1. Start your MQTT broker with a standard listener on port 1883 and a WebSocket listener on port 9001.
2. Set your Wi-Fi name, password, broker address, and `eid` in `heart_monitor_bridge.ino`. Do not commit these values.
3. Flash the sketch to the ESP8266.
4. Set the same `eid` and your broker address in `sw/src/web/app.js`.
5. Open `sw/src/web/index.html` in a browser.

### Run the driver tests

With `sw/inc` in place:

```bash
cd lab-7-and-10-ibm-uber-cirrus-logic-mcdonalds/sw/test
gcc -std=c99 -Wall -Wextra -I. -o test_drivers test_drivers.c
./test_drivers
```

## Known limitations

- Three of the 40 driver tests fail. All three cover ECG baseline tracking and heart rate calculation.
- The BMI270 driver needs the Bosch configuration file, which this repository does not include.

## Contributors

- Andrew Choi: Labs 1 and 6
- Andrew Choi and Rubayat Areen: Labs 2 to 5
- Four-person team: Labs 7 to 10

## Credits

The course staff wrote the starter code, handouts, and reference boards, including Jonathan Valvano, Daniel Valvano, and Mark McDermott. Their files keep their original copyright notices.

If you are taking ECE 445L, follow the course academic integrity policy. Do not submit this work as your own.

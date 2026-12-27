# Home-Control-System-Embedded-Project

CSE 322 - Introduction to Embedded Systems (Fall 2026)  
Ain Shams University, Faculty of Engineering - Team 9

A smart-home prototype built around the **TM4C123GH6PM LaunchPad**. The board controls a 220 V lamp and a power plug through relays, monitors room temperature (LM35) and a magnetic door switch, and communicates with an Android phone over Bluetooth (HC-05). The firmware also includes the bonus features: light sensing (LDR), a 0.96" OLED status screen, HC-05 connection-status LEDs, and an alarm buzzer.

## Demo

[Watch Demo Video](https://drive.google.com/file/d/1biFyr61ZqYsuLGTxBqQcrY-CKHOOJbdR/view?usp=drive_link)

## Features

### Core
- **Lamp relay** on `PA2` and **plug relay** on `PA3` (active-low relay module inputs).
- **Door sensor** on `PA4`: GPIO edge interrupt with 50 ms debounce; sends `DOOR:OPEN` / `DOOR:CLOSED` after every confirmed change.
- **LM35 temperature sensor** on `PE3` (`AIN0`): 16-sample ADC average once per second, reported with 0.1 °C resolution as `TEMP:x.x`.
- **HC-05 Bluetooth** on `UART1` (`PB0` / `PB1`, 9600 8N1) using newline-terminated ASCII commands.
- **Temperature alarm** with a configurable limit (default 30 °C); `ALARM:1` / `ALARM:0` is sent whenever the alarm state changes. The alarm is active while the temperature is above the limit.
- **Android app** for live temperature, alarm notification, limit setting, relay control, door status, and door history.

### Bonus
- **LDR light sensor** on `PE2` (`AIN1`): brightness percentage, DARK / BRIGHT state with hysteresis, and raw ADC value on the OLED.
- **0.96" SSD1306 OLED** on `I2C1` (`PA6` / `PA7`, address `0x3C`): live dashboard refreshed about every 100 ms.
- **Bluetooth status LEDs**: white LED (`PC4`, via BD135) when the HC-05 `STATE` pin (`PA5`) reports a steady connection; red LED (`PC5`) when disconnected.
- **Active buzzer** on `PD2` (via BD135): 500 ms on / 500 ms off while the alarm is active; silent otherwise.

The core system is initialized first and keeps working if any bonus part is missing. If the OLED does not respond at start-up (or is later unplugged), the firmware retries it every 3 s without blocking the main loop.

## Repository Structure

```
Project/
|-- Application code/                  Android app source
|   |-- AndroidManifest.xml
|   |-- res/
|   `-- src/com/smarthome/control/MainActivity.java
|-- Tiva code/                         IAR EWARM 9.0 firmware project
|   |-- HomeAppliancesControl.eww      IAR workspace
|   |-- main.c                         Main loop and initialization
|   `-- HomeAppliancesControl/
|       |-- Application/               Protocol parser, app logic, display formatting
|       |-- Drivers/                   DIO, SysTick, UART1, ADC, I2C1
|       |-- HAL/                       Relay, door, LM35, Bluetooth, LDR, OLED, buzzer, status LEDs
|       |-- Configuration/             tm4c123gh6pm.h register definitions
|       `-- Startup/                   Startup vector table
|-- HomeControl.apk                    Prebuilt Android app
`-- README.md
```

## Hardware Pin Map

### Core (graded pin assignment - unchanged)

| Function | Signal | Tiva pin | Notes |
| :--- | :--- | :--- | :--- |
| Lamp relay | Relay input | `PA2` | Output, active-low (LOW = ON) |
| Plug relay | Relay input | `PA3` | Output, active-low (LOW = ON) |
| Door switch | Reed switch | `PA4` | Input with pull-up, edge interrupt; HIGH = OPEN, LOW = CLOSED |
| LM35 | VOUT | `PE3` (`AIN0`) | Analog input, ADC0 SS3; 10 mV/°C |
| HC-05 | TXD -> board U1Rx | `PB0` | UART1 RX; 9600 8N1 |
| HC-05 | board U1Tx -> RXD | `PB1` | UART1 TX; 9600 8N1 |

### Bonus

| Part | Signal | Tiva pin | Notes |
| :--- | :--- | :--- | :--- |
| LDR module | `AO` | `PE2` (`AIN1`) | ADC0 SS2, 16-sample average; module VCC = 3.3 V, `DO` not connected |
| OLED SSD1306 | `SCL` | `PA6` | I2C1 SCL, 100 kHz |
| OLED SSD1306 | `SDA` | `PA7` | I2C1 SDA, open-drain |
| HC-05 | `STATE` | `PA5` | Input with pull-down; HIGH = connected |
| White LED (connected) | Base via 1 kΩ (BD135) | `PC4` | HIGH = ON; LED fed from +5 V through 330 Ω |
| Red LED (not connected) | Anode via 330 Ω | `PC5` | HIGH = ON |
| Active buzzer | Base via 1 kΩ (BD135) | `PD2` | HIGH = ON; buzzer fed from +5 V with a 1N4148 flyback diode |

### Wiring Notes
- Keep the graded core pins unchanged, and do not use `PC0`-`PC3` (JTAG) or `PD7`.
- Power the LDR module and OLED from **3.3 V only**. Never connect them to the 5 V rail.
- The relays, white LED, and buzzer use the external **+5 V** rail. All grounds must be common with the LaunchPad.
- The HC-05 communicates at 9600 8N1 in data mode. Pair it from the phone with PIN `1234` or `0000`.
- If the OLED stays blank, add 10 kΩ pull-up resistors from `SCL` and `SDA` to 3.3 V.

## Build and Run

### Firmware (Tiva)
1. Open `Tiva code/HomeAppliancesControl.eww` with IAR Embedded Workbench for ARM (EWARM 9.0).
2. Select the `Debug` configuration and build. The output is `Tiva code/Debug/Exe/HomeAppliancesControl.out` (device `TM4C123GH6PM`).
3. Connect the LaunchPad over USB, then download and debug the firmware with IAR using the on-board ICDI debugger.
4. Connect the HC-05 and external 5 V supply as described in the pin map (power the LaunchPad over USB first).

The firmware uses direct register access and does not require TivaWare.

### Android App
1. Install `HomeControl.apk` on an Android phone.
2. Open the app, tap **Connect**, allow Bluetooth / Nearby devices permission (and notifications for temperature alerts), and pair/select the HC-05.
3. Once connected, the app sends `STATUS?` and shows temperature, alarm state, door status and history, the alert limit, and the relay controls.

The app source is in `Application code/`; the UI and Bluetooth logic are in `src/com/smarthome/control/MainActivity.java`.

## Bluetooth Protocol

All messages are ASCII lines ending with `\n` (`\r` is ignored). UART1 settings: 9600 baud, 8 data bits, no parity, 1 stop bit.

### App -> Board

| Command | Description | Response |
| :--- | :--- | :--- |
| `LAMP:1` / `LAMP:0` | Turn the lamp relay on / off | `ACK:LAMP:1` / `ACK:LAMP:0` |
| `PLUG:1` / `PLUG:0` | Turn the plug relay on / off | `ACK:PLUG:1` / `ACK:PLUG:0` |
| `LIMIT:n` | Set the alert limit to n °C (signed integer) | `ACK:LIMIT:n`; then `ALARM:1` / `ALARM:0` if the alarm state changes |
| `STATUS?` | Request the current state | `LAMP`, `PLUG`, `DOOR`, `TEMP`, and `ALARM` lines, in that order |
| Any other line | Invalid command; relays are not changed | `ERR:<received line>` |

### Board -> App

| Message | When it is sent |
| :--- | :--- |
| `TEMP:x.x` | Every 1 s (and in response to `STATUS?`) |
| `DOOR:OPEN` / `DOOR:CLOSED` | At start-up, after a debounced door change, and in response to `STATUS?` |
| `ALARM:1` / `ALARM:0` | When the alarm state changes (temperature > limit), after `LIMIT:n` changes it, and in response to `STATUS?` |
| `ACK:<cmd>` | After an accepted `LAMP`, `PLUG`, or `LIMIT` command |
| `ERR:<line>` | After an invalid or unknown command |

Example session:

```
App   -> LAMP:1
Board -> ACK:LAMP:1
App   -> LIMIT:28
Board -> ACK:LIMIT:28
Board -> TEMP:29.3
Board -> ALARM:1
App   -> STATUS?
Board -> LAMP:1
Board -> PLUG:0
Board -> DOOR:CLOSED
Board -> TEMP:29.3
Board -> ALARM:1
```

## OLED Display

The 128x64 OLED shows eight rows:

```
HOME APPLIANCES
TEMP:25.0C LIM:30C
LAMP:OFF PLUG:OFF
DOOR:CLOSED
LIGHT:BRIGHT 65%
BT:CONNECTED
ALARM:OFF
LDR RAW:2662
```

- `BT:CONNECTED` follows the HC-05 `STATE` pin (`PA5`) after it stays HIGH steadily, which ignores the blinking state while unconnected. The white LED is on when connected; the red LED is on otherwise.
- `LIGHT` reads `DARK` below 30 % and returns to `BRIGHT` above 40 % (hysteresis). `LDR RAW` is the 12-bit ADC value for calibration. If brightness moves in the wrong direction when light shines on the sensor, set `LDR_INVERT` to `1` in `Tiva code/HomeAppliancesControl/HAL/ldr.h`.
- While `ALARM` is on, the buzzer beeps at 500 ms on / 500 ms off.

## Report

The full project report is being finalized separately and will be added to this repository once the final edits are complete.
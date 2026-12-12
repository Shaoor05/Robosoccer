# RoboSoccer ESP32 Firmware

Dual-control (FlySky iBUS RC + Wi-Fi Web Dashboard) 4WD RoboSoccer firmware for ESP32 with dual BTS7960 motor drivers and Johnson 600 RPM DC motors.

## Features
- **Dual-Source Control:** FlySky iBUS RC receiver (`Serial2`) automatically overrides the Wi-Fi SoftAP web controller.
- **Independent Failsafes:** Auto-stops if iBUS signal drops (`250 ms`) or Wi-Fi commands stop (`300 ms`).
- **20 kHz PWM + Asymmetric Ramping:** Smooth acceleration (`ACCEL_STEP = 8`) and fast braking (`DECEL_STEP = 25`) at 100 Hz, with `MIN_PWM = 40` deadzone compensation.
- **ESP32 Core 2.x & 3.x Compatible:** Automatically selects `ledcAttach` or `ledcSetup` / `ledcAttachPin`.
- **Web Dashboard:** Virtual joystick, D-pad with timed 90° turns, boost hold, power slider, and keyboard (`WASD` / Arrows / `Space`) support.

## Pinout (ESP32)

| Function | GPIO | Notes |
| :--- | :---: | :--- |
| Left Forward (`RPWM`) | `23` | BTS7960 Left |
| Left Backward (`LPWM`) | `22` | BTS7960 Left |
| Right Forward (`RPWM`) | `19` | BTS7960 Right |
| Right Backward (`LPWM`) | `21` | BTS7960 Right |
| FlySky iBUS RX | `16` | UART2 RX |
| FlySky iBUS TX | `17` | UART2 TX |

> Tie `R_EN` and `L_EN` on both BTS7960 drivers to `5V` (or `3.3V`).

## Dependencies
- **ESP32 Arduino Core** (2.x or 3.x)
- **IBusBM** library (install via Arduino Library Manager)

## Usage
1. Select `ROLE_ATTACKER` or `ROLE_DEFENDER` in `config.h` and flash `Robosoccer.ino`.
2. Connect via FlySky iBUS transmitter **or** join Wi-Fi `My_Soccer_Bot` (password: `12345678`) and open `http://192.168.4.1`.

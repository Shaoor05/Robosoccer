#pragma once
#include <Arduino.h>

// ============================================================================
// BOT ROLE SELECTION (Optional: switch SSID/channel per bot)
// ============================================================================
#define ROLE_ATTACKER 1
#define ROLE_DEFENDER 2
#define BOT_ROLE ROLE_ATTACKER

// ============================================================================
// 1. WI-FI CONFIGURATION
// ============================================================================
#if BOT_ROLE == ROLE_ATTACKER
  static const char* WIFI_SSID = "My_Soccer_Bot";
  static const char* WIFI_PASS = "12345678";
  static constexpr uint8_t WIFI_CHANNEL = 6;
#elif BOT_ROLE == ROLE_DEFENDER
  static const char* WIFI_SSID = "My_Soccer_Defender";
  static const char* WIFI_PASS = "12345678";
  static constexpr uint8_t WIFI_CHANNEL = 11;
#endif

// ============================================================================
// 2. HARDWARE PINS
// ============================================================================
// BTS7960 Motor Driver Pins (tie R_EN and L_EN to 5V/3.3V on hardware)
static constexpr int PIN_L_FWD = 23; // Left RPWM
static constexpr int PIN_L_BWD = 22; // Left LPWM
static constexpr int PIN_R_FWD = 19; // Right RPWM
static constexpr int PIN_R_BWD = 21; // Right LPWM

// FlySky iBUS UART2 Pins
static constexpr int PIN_IBUS_RX = 16;
static constexpr int PIN_IBUS_TX = 17;

// ============================================================================
// 3. PWM, TIMING & RC TUNING
// ============================================================================
static constexpr uint32_t PWM_FREQ_HZ  = 20000;
static constexpr uint8_t  PWM_RES_BITS = 8;
static constexpr int      MIN_PWM      = 40;

// Timing & Failsafes
static constexpr uint32_t WIFI_FAILSAFE_MS  = 300;
static constexpr uint32_t IBUS_FAILSAFE_MS  = 250;
static constexpr uint32_t RAMP_INTERVAL_MS  = 10;
static constexpr uint32_t DEBUG_INTERVAL_MS = 250;

// Ramp & RC Tuning
static constexpr int ACCEL_STEP       = 8;
static constexpr int DECEL_STEP       = 25;
static constexpr int IBUS_CENTER_US   = 1500;
static constexpr int IBUS_DEADBAND_US = 35;
static constexpr int IBUS_MIN_VALID   = 900;
static constexpr int IBUS_MAX_VALID   = 2100;
static constexpr int IBUS_BOOST_CH    = 4; // CH5 (0-indexed): >1750 = Boost

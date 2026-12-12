#include <WiFi.h>
#include <WebServer.h>
#include <IBusBM.h>
#include "config.h"
#include "web_ui.h"

// ============================================================================
// GLOBALS & STATE
// ============================================================================
enum class ControlSource : uint8_t {
  NONE = 0,
  WIFI_WEB,
  RC_IBUS
};

WebServer server(80);
IBusBM IBus;

int targetL  = 0, targetR  = 0;
int currentL = 0, currentR = 0;
int wifiTargetL = 0, wifiTargetR = 0;

uint32_t lastWifiCmdMs  = 0;
uint32_t lastIbusPktMs  = 0;
uint32_t lastRampMs     = 0;
uint32_t lastDebugMs    = 0;
uint8_t  lastIbusCntRec = 0;

ControlSource activeSource = ControlSource::NONE;

// ============================================================================
// PWM & MOTOR DRIVER ABSTRACTION (ESP32 Core 2.x & 3.x compatible)
// ============================================================================
void pwmInit(int pin, int channel) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcAttach(pin, PWM_FREQ_HZ, PWM_RES_BITS);
#else
  ledcSetup(channel, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcAttachPin(pin, channel);
#endif
}

inline void pwmWrite(int pin, int channel, int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcWrite(pin, duty);
#else
  ledcWrite(channel, duty);
#endif
}

inline int scalePwm(int value) {
  if (value <= 0) return 0;
  return map(value, 1, 255, MIN_PWM, 255);
}

void driveSide(int fwdPin, int fwdCh, int bwdPin, int bwdCh, int speedVal) {
  if (speedVal > 0) {
    pwmWrite(bwdPin, bwdCh, 0);
    pwmWrite(fwdPin, fwdCh, scalePwm(speedVal));
  } else if (speedVal < 0) {
    pwmWrite(fwdPin, fwdCh, 0);
    pwmWrite(bwdPin, bwdCh, scalePwm(-speedVal));
  } else {
    pwmWrite(fwdPin, fwdCh, 0);
    pwmWrite(bwdPin, bwdCh, 0);
  }
}

int rampToward(int current, int target) {
  bool slowing = (abs(target) < abs(current)) ||
                 (current != 0 && ((current > 0) != (target > 0)));
  int step = slowing ? DECEL_STEP : ACCEL_STEP;
  if (current < target) return min(current + step, target);
  if (current > target) return max(current - step, target);
  return current;
}

void applyMotors() {
  driveSide(PIN_L_FWD, 2, PIN_L_BWD, 3, currentL);
  driveSide(PIN_R_FWD, 0, PIN_R_BWD, 1, currentR);
}

void hardStop() {
  targetL = targetR = 0;
  wifiTargetL = wifiTargetR = 0;
  currentL = currentR = 0;
  activeSource = ControlSource::NONE;
  applyMotors();
}

// ============================================================================
// iBUS RC PROCESSING
// ============================================================================
float normalizeIbusStick(int rawUs) {
  if (rawUs < IBUS_MIN_VALID || rawUs > IBUS_MAX_VALID) return 0.0f;
  int delta = rawUs - IBUS_CENTER_US;
  if (abs(delta) <= IBUS_DEADBAND_US) return 0.0f;

  float span = 500.0f - (float)IBUS_DEADBAND_US;
  float mag = (float)(abs(delta) - IBUS_DEADBAND_US) / span;
  mag = constrain(mag, 0.0f, 1.0f);
  return (delta > 0) ? mag : -mag;
}

bool readIbusTargets(uint32_t nowMs, int& outL, int& outR) {
  IBus.loop();

  if (IBus.cnt_rec != lastIbusCntRec) {
    lastIbusCntRec = IBus.cnt_rec;
    lastIbusPktMs = nowMs;
  }

  if (nowMs - lastIbusPktMs > IBUS_FAILSAFE_MS) {
    return false;
  }

  int chSteer    = IBus.readChannel(0);
  int chThrottle = IBus.readChannel(1);
  int chBoost    = IBus.readChannel(IBUS_BOOST_CH);

  if (chSteer < IBUS_MIN_VALID || chSteer > IBUS_MAX_VALID ||
      chThrottle < IBUS_MIN_VALID || chThrottle > IBUS_MAX_VALID) {
    return false;
  }

  float x = normalizeIbusStick(chSteer);
  float y = normalizeIbusStick(chThrottle);

  if (x == 0.0f && y == 0.0f) {
    return false;
  }

  float l = y + x;
  float r = y - x;
  float m = max(1.0f, max(fabsf(l), fabsf(r)));
  l /= m;
  r /= m;

  float scale = (chBoost > 1750 && chBoost <= IBUS_MAX_VALID) ? 1.0f : 0.85f;
  outL = constrain((int)lroundf(l * 255.0f * scale), -255, 255);
  outR = constrain((int)lroundf(r * 255.0f * scale), -255, 255);
  return true;
}

// ============================================================================
// HTTP HANDLERS
// ============================================================================
const char* sourceName(ControlSource src) {
  switch (src) {
    case ControlSource::RC_IBUS:  return "RC_IBUS";
    case ControlSource::WIFI_WEB: return "WIFI_WEB";
    default:                      return "IDLE";
  }
}

void handleDrive() {
  if (!server.hasArg("l") || !server.hasArg("r")) {
    server.send(400, "text/plain", "Missing motor values");
    return;
  }
  wifiTargetL = constrain(server.arg("l").toInt(), -255, 255);
  wifiTargetR = constrain(server.arg("r").toInt(), -255, 255);
  lastWifiCmdMs = millis();
  server.send(200, "text/plain", sourceName(activeSource));
}

void handleStop() {
  hardStop();
  lastWifiCmdMs = millis();
  server.send(200, "text/plain", "STOPPED");
}

// ============================================================================
// SETUP & MAIN LOOP
// ============================================================================
void setup() {
  Serial.begin(115200);

  pwmInit(PIN_R_FWD, 0);
  pwmInit(PIN_R_BWD, 1);
  pwmInit(PIN_L_FWD, 2);
  pwmInit(PIN_L_BWD, 3);
  hardStop();

  IBus.begin(Serial2, IBUSBM_NOTIMER, PIN_IBUS_RX, PIN_IBUS_TX);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL, 0, 2);
  WiFi.setSleep(false);

  Serial.print(F("Soccer Bot Ready | AP IP: "));
  Serial.println(WiFi.softAPIP());

  server.on("/", []() { server.send_P(200, "text/html", webpage); });
  server.on("/drive", handleDrive);
  server.on("/stop", handleStop);
  server.begin();

  uint32_t now = millis();
  lastWifiCmdMs = now;
  lastIbusPktMs = now;
}

void loop() {
  server.handleClient();

  uint32_t now = millis();
  int rcL = 0, rcR = 0;

  if (readIbusTargets(now, rcL, rcR)) {
    targetL = rcL;
    targetR = rcR;
    activeSource = ControlSource::RC_IBUS;
  } else if (now - lastWifiCmdMs <= WIFI_FAILSAFE_MS) {
    targetL = wifiTargetL;
    targetR = wifiTargetR;
    activeSource = (targetL != 0 || targetR != 0) ? ControlSource::WIFI_WEB : ControlSource::NONE;
  } else {
    targetL = 0;
    targetR = 0;
    activeSource = ControlSource::NONE;
  }

  if (now - lastRampMs >= RAMP_INTERVAL_MS) {
    lastRampMs = now;
    currentL = rampToward(currentL, targetL);
    currentR = rampToward(currentR, targetR);
    applyMotors();
  }

  if (now - lastDebugMs >= DEBUG_INTERVAL_MS) {
    lastDebugMs = now;
    Serial.printf("[%s] Target(%d,%d) Out(%d,%d) | CH1:%d CH2:%d\n",
                  sourceName(activeSource), targetL, targetR, currentL, currentR,
                  IBus.readChannel(0), IBus.readChannel(1));
  }
}

//
//        .-.        cLOVER firmware
//   |   /   \       one stroke, and the edge where home is
//   |__/     \     /
//             \   /
//              '-'
//
// v0.9.0 (16 MB layout: partitions.csv, two 6.25 MB app slots). 0.9: Duet position tracking (track on|off|p=), music is phone only in the app.
// v0.11.0: Duet targets never go deeper than the Duet depth range (a safety layer under the app's own setting); a target
// stream that stops is eased to rest at STALE_DECEL instead of braking at full acceleration; TCode input (L0, D0/D1/D2,
// DSTOP) over the WebSocket, UDP 8000 and TCP 8000, off until 'tcode on' (remembered).
// v0.11.1: Wi-Fi power save off (the radio no longer naps between beacons, which delays commands by up to 100+ ms on
// many routers); the reason for the last restart is in the feed (rr), so a brownout or crash can be told apart.
// v0.12.0: the app page gains Scene (the video tab, via the Chrome extension or the Android app) and the account menu;
// POST /factory forgets Wi-Fi and every setting and restarts into setup.
// v0.12.1: Scene and Music tell each device only what applies to it (Android app, computer extension, not on iPhone).
// v0.12.2: the board serves the extension itself: /clover-extension.cmd (Windows installer, extension inside) and /clover-extension.zip.
// v0.13.0: owner lock (password set on the page, session keys, STOP always allowed, Origin check, serial "unlock" and
// BOOT held 5 s as the way back in); Ride and Music stop softly when no controller has been seen for 10 s (guard on|off);
// TCode jumps are slowed; the follower can never carry speed past the depth limit or home; a sensor edge check each time the
// carriage comes to rest at home (re-homes if the count drifted); firmware uploads are refused while moving; the setup
// hotspot keeps retrying the saved Wi-Fi; status text no longer shared unsafely between cores; non numeric targets refused.
// v0.13.1: the first TCode move after arming is no longer dropped; carries extension 0.10.0.
// v0.14.0: a new firmware has to run for 20 s with its network up before it is kept; if it crashes or hangs first the board
// starts the previous version again (two firmware slots). POST /rollback goes back to the previous version on request.
// While the owner lock is on, TCode is only taken from a phone or computer that has signed in. New app page, extension 0.11.0.
// v0.15.0: machine limits (lim v=<mm/s> a=<mm/s2>, kept; defaults are the old fixed 1200 and 20000, the tops are LIM_V_TOP and
// LIM_A_TOP) used by the Scene and TCode follower and as Ride's speed cap; feed field lm. The Scene depth range always starts
// at home (one Max depth), so the carriage passes the sensor and slip can be seen. Extension 0.12.0.
// v0.15.1: the app page checks the project's version file on GitHub (Check for updates, and quietly every 12 hours) and
// installs a newer firmware straight from there; a green dot on the account icon says something new is out.
// v0.15.2: same as 0.15.1; the first update installed from GitHub by the page itself (end to end check).
// v0.15.3: script direction checked on the machine: script 0 is home and 100 is deep, so TCode L0 0 is now home and 9999
// is Max depth (was the other way). Carries extension 0.13.0 (depth gauge is the Max depth control, intensity removed).
// v0.15.4: an app update from the account menu now hands the APK to the phone's browser (app 1.6.2 has openExternal; older
// apps get a copy link button instead of a button that did nothing).
// v0.16.3: power on homing from the fully retracted end works the first time (waits for the driver to wake, walks out of
//   the sensor zone up to 15 mm and tries once more after a pause).
// v0.16.2: in the app, Scene keeps the logo like the other tabs (the account button sits beside it and scrolls with the
//   page) and its frame fits above the tabs. Extension 0.13.2 (EroScripts sign in, phone layout while playing).
// v0.16.1: the cLOVER app (1.8) shows the same Scene as the browser extension, bundled in the app; the board page frames it
//   when the app offers it. Extension 0.13.1 (fits narrow screens, no error inside the player).
// v0.16.0: Music rebuilt. Strokes ride a beat grid (the app sends tempo, beat phase, a song section and accents), one stroke
// per 1, 2 or 4 beats so the speed stays inside the Speed range, deepest on the beat. Depth comes from the loudness of the
// last beat against the song so far and changes only at home, a step at a time. Motion goes through the same smooth
// follower Scene uses instead of kicking the acceleration on every detected beat.
// Build with: --build-property "compiler.cpp.extra_flags=-DWEBSOCKETS_SERVER_CLIENT_MAX=12" (12 live pages instead of 5).
// ESP32-S3 DevKitC. STEP 39, DIR 40, EN 41 straight to the DM542TE (no level shifter). HOME 7 (hall sensor, LOW = magnet).
// Motion: 30T GT2 pulley = 60 mm per turn, driver at 1600 pulses/rev -> 26.667 steps/mm.
// Pages:  /        the app (control page, installable PWA)      /dev   developer page
//         /api/state JSON     ws://<board>:81/  live feed (25 Hz) and commands
// Wi-Fi: no saved network -> open "cLOVER setup" network, page at 192.168.4.1.
// Serial (115200): status, forget, stop, dis

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <Update.h>
#include <ESP_I2S.h>
#include <WiFiUdp.h>
#include <esp_ota_ops.h>
#include "icons.h"
#include "logo.h"

#define FW_VERSION "0.16.3"
// Homing (v0.4): zero = the point where the hall sensor stops seeing the magnet when moving FORWARD
// (measured 4.5 to 5 mm in front of the rear hard stop). Behind zero the sensor is on.
// Power up: driver on, find that edge, sit at 0. While running, if the sensor is on when the
// firmware thinks it is at HOME_CHECK_MM or more, a tooth slipped backward: the position is pulled
// back by SLIP_NUDGE_MM (once per move) so the next move lands a little further forward.
const float HOME_CHECK_MM = 1.5f;                   // sensor must be off once we are this far past zero
const float SLIP_NUDGE_MM = 0.5f;                   // correction per move
const float HOME_SEEK_MMS = 20.0f, HOME_CREEP_MMS = 3.0f;
// The driver ignores step pulses for a moment after power and after enable. At power on the board used to start homing
// about 0.3 s in; from the fully retracted end that lost the short walk out of the sensor zone, so the first homing failed.
const uint32_t DRIVER_WAKE_MS = 600, POWERUP_SETTLE_MS = 1500;
const float HOME_LEAVE_MM = 15.0f;                  // the sensor zone is about 5 mm deep; walk out of it at most this far
volatile uint32_t enabledAtMs = 0;
const int HALL_DEBOUNCE_STEPS = 8;                  // a reading counts when it holds this many steps (0.3 mm)
const int MIC_SCK = 4, MIC_WS = 5, MIC_SD = 6;      // INMP441, L/R tied to GND = left slot
const int PIN_STEP = 39, PIN_DIR = 40, PIN_EN = 41, PIN_HOME = 7;
const int EN_ACTIVE = LOW, EN_IDLE = HIGH;          // DM542TE: ENA+ high = disabled
const float STEPS_PER_MM = 1600.0f / 60.0f;
const float TRAVEL_MM = 223.5f;                      // rail stroke 229 minus up to 5 mm behind zero, minus 0.5 margin
const float LIM_V_TOP = 2000.0f, LIM_A_TOP = 60000.0f;   // the most the machine limits can be raised to (sized on the hardest scripts at full depth)
volatile float limV = 1200.0f, limA = 20000.0f;         // machine limits in use (account menu); defaults are what the machine shipped with
const float SPEED_MAX = 1200.0f, ACCEL_MAX = 20000.0f; // mm/s, mm/s^2. The motor's torque curve is the real limit
const float ACCEL_MIN = 50.0f;
const uint32_t IDLE_OFF_MS = 10UL * 60UL * 1000UL;   // no motion for this long with the driver on -> disable it
const char* HOSTNAME = "clover";

Preferences prefs;
WebServer server(80);
WebSocketsServer ws(81);
DNSServer dns;
bool setupMode = false;

// ---------- motion state ----------
volatile bool enabled = false, zeroed = false, invertDir = false;
volatile bool busy = false, stopReq = false, testMode = false;
volatile long posSteps = 0;                 // where the motor is
volatile long reqTarget = 0; volatile bool reqPending = false;
volatile float speedMm = 50, accelMm = 1000;
volatile float strokeMm = 200;              // stroke length (Depth), max TRAVEL_MM
volatile unsigned long testCycles = 0;
double jogTargetMm = 0;                     // keeps 0.01 mm clicks adding up exactly
struct Msg {   // status text written from both cores: a fixed buffer that is always terminated, never a heap String
  char b[112] = "ready";
  Msg& operator=(const char* t) { strlcpy(b, t ? t : "", sizeof b); return *this; }
  Msg& operator=(const String& t) { strlcpy(b, t.c_str(), sizeof b); return *this; }
  bool operator==(const char* t) const { return !strcmp(b, t); }
  const char* c_str() const { return b; }
};
Msg lastMsg;
volatile unsigned long enFixes = 0;         // times the enable pin was found in the wrong state
volatile bool homed = false, homing = false, homeReq = false, homeFailed = false;
volatile bool runAfterHome = false;         // Start pressed while not homed: home, then run
volatile unsigned long slipFixes = 0;       // nudges applied while running
volatile long slipSteps = 0;                // net correction applied since homing
volatile uint32_t lastMotionMs = 0;         // last time a move or homing finished (or the driver was enabled)
volatile uint32_t motionDirty = 0;          // millis of the last speed/accel/stroke change not yet saved (0 = clean)
// Soft stop (app STOP): keep stroking but ease accel and speed down over SOFT_STOP_MS, and end on the next arrival at 0.
volatile bool softStop = false; volatile uint32_t softStopMs = 0;
// Pace hold: Pace slider at 0 -> decelerate to a stop wherever the carriage is and wait there; any Pace above 0 resumes.
volatile bool paceHold = false;
// ---------- tracking (Duet): the app streams a position target, the carriage follows it ----------
volatile uint8_t trackMode = 0;            // 0 off, 1 following, 2 armed but no fresh target (video paused or graph lost)
volatile bool trackReq = false, trackAfterHome = false;
volatile long trackTarget = 0;             // steps (single target form)
volatile uint32_t trackMs = 0;             // last target or trajectory received
const uint32_t TRACK_STALE_MS = 1500;      // nothing new for this long: hold still
const float STALE_DECEL = 3000.0f;          // mm/s^2: how gently a stale target stream is brought to rest (about 0.3 g)
// TCode (v0.11): other players (MultiFunPlayer, XTPlayer and the like) drive the Duet follower with L0 commands.
volatile bool tcOn = false, tcInv = false;  // accepted at all (remembered); L0 0.0 = home end unless inverted
volatile uint32_t tcMs = 0, appTrackMs = 0; // last TCode move, last trajectory from the cLOVER page (the page wins while it is sending)
// Trajectory form: up to TRAJ_N positions at trajDt intervals from the moment of receipt. The follower
// interpolates between them, so a phone sending 10 frames a second still gives a smooth target with a known
// velocity, and the lag of the whole chain can be dialled out by how far ahead the phone reads the graph.
// Controller guard: Ride and Music stop softly when nothing has talked to the board for GUARD_MS (phone died, Wi-Fi dropped).
volatile bool guardOn = true, guardSim = false; volatile uint32_t lastCtlMs = 0; const uint32_t GUARD_MS = 10000;
// Position check at home: how far behind zero the sensor came on last time, and how often the count was found drifted.
volatile float edgeMm = 0; volatile unsigned long driftEvents = 0;
volatile uint32_t updUntil = 0;             // an owner opened a short window for a firmware upload without a key
volatile bool runAfterTrack = false;       // START pressed while Duet was on: finish Duet, then ride
volatile float duetLo = 0, duetHi = TRAVEL_MM;   // Duet's own depth range: the graph's bottom and top, in mm from home
const int TRAJ_N = 8;
volatile float trajMm[TRAJ_N]; volatile int trajCount = 0; volatile uint16_t trajDt = 100;
// ---------- music mode ----------
// The INMP441 listens; bass onsets become beats, overall loudness becomes intensity. Beat drives Pace, loudness drives Depth.
volatile bool musicOn = false;
volatile uint8_t muSource = 1;                              // 0 machine mic (I2S), 1 the phone (app sends mfeed)
volatile uint32_t muFeedMs = 0;                              // last mfeed from the phone
volatile uint8_t muSens = 50, muPaceLo = 20, muPaceHi = 80, muMixD = 100, muMixP = 100, muQuiet = 0, muLight = 1;   // quiet: 0 settle, 1 pause, 2 manual; light: 0 leave, 1 flash, 2 mood
volatile float muDepthLo = 40, muDepthHi = 160;          // mm
volatile float muLevel = 0, muInten = 0, muEnv = 0;        // 0..1: display level, smoothed intensity, beat envelope
volatile uint32_t muBeats = 0, muLastBeat = 0; volatile uint16_t muBpm = 0; volatile bool muIsQuiet = true;
volatile uint32_t muDirty = 0;
// beat grid music (0.16)
volatile float muBpmF = 0, muBpmLast = 0;    // tempo from the app (0 = no steady beat right now), and the last good one
volatile float muPhTarget = -1; volatile uint32_t muPhMs = 0;   // beat phase 0..1 the app reported, and when
volatile uint8_t muTier = 1; volatile bool muAccent = false, muLeaving = false;
float muPh = 0, muS = 0.5f, muDepthCur = 0; int muDiv = 2;     // beat clock, stroke phase (0 deepest, 0.5 home), depth now, beats per stroke
float paceSpeed(float pct) { return 30.0f * powf(1200.0f / 30.0f, constrain(pct, 0.0f, 100.0f) / 100.0f); }   // Speed range % -> mm/s
float argF(const char* s, const char* key); int argI(const char* s, const char* key);
float paceToAccel(float pct) { return 50.0f * powf(400.0f, pct / 100.0f); }   // same log map as the app's slider
// Acceleration and stroke actually used right now (music can bend them). moveTo reads these every step.
bool holdNow() { return musicOn ? (muIsQuiet && muQuiet == 1) : paceHold; }   // each tab owns its own hold
// Music owns its own pace and depth ranges; the Ride tab's settings play no part while it listens.
float liveAccel() {
  if (!musicOn) return accelMm;
  return paceToAccel(muPaceLo + (muPaceHi - muPaceLo) * muEnv);
}
float liveStroke() {
  if (!musicOn) return strokeMm;
  return constrain(muDepthLo + (muDepthHi - muDepthLo) * muInten, 5.0f, TRAVEL_MM);
}
const float SOFT_STOP_RAMP_MS = 1200.0f, SOFT_STOP_FLOOR = 0.3f;
float stopFactor() {
  if (!softStop) return 1.0f;
  float t = (millis() - softStopMs) / SOFT_STOP_RAMP_MS; if (t > 1) t = 1;
  return 1.0f - (1.0f - SOFT_STOP_FLOOR) * t;
}

// ---------- LED engine ----------
// Modes the user picks on the app. STATUS = firmware status colors (the old behaviour).
enum { LM_STATUS = 0, LM_SOLID, LM_BREATHE, LM_PULSE, LM_HEART, LM_RAINBOW, LM_CANDLE, LM_OFF };
volatile uint8_t ledMode = LM_STATUS, ledUR = 255, ledUG = 79, ledUB = 163, ledSpeed = 5, ledBright = 80;
volatile uint32_t ledDirty = 0;
volatile uint8_t ledR = 0, ledG = 0, ledB = 0;   // what is on the LED right now
uint8_t statR = 0, statG = 0, statB = 0;         // last status color
void ledRaw(uint8_t r, uint8_t g, uint8_t b) {
  ledR = r; ledG = g; ledB = b;
#ifdef RGB_BUILTIN
  rgbLedWrite(RGB_BUILTIN, r, g, b);
#endif
}
void led(uint8_t r, uint8_t g, uint8_t b) {      // status colors; shown only in STATUS mode
  statR = r; statG = g; statB = b;
  if (ledMode == LM_STATUS) ledRaw(r, g, b);
}
void hsv2rgb(float h, float s, float v, uint8_t& r, uint8_t& g, uint8_t& b) {
  float c = v * s, x = c * (1 - fabsf(fmodf(h / 60.0f, 2) - 1)), m = v - c, rr = 0, gg = 0, bb = 0;
  if (h < 60) { rr = c; gg = x; } else if (h < 120) { rr = x; gg = c; } else if (h < 180) { gg = c; bb = x; }
  else if (h < 240) { gg = x; bb = c; } else if (h < 300) { rr = x; bb = c; } else { rr = c; bb = x; }
  r = (uint8_t)((rr + m) * 255); g = (uint8_t)((gg + m) * 255); b = (uint8_t)((bb + m) * 255);
}
// Same formulas live in the app's JavaScript so the clover on screen mirrors the LED.
float effectLevel(uint8_t mode, uint32_t ms, uint8_t speed) {
  float period, f;
  switch (mode) {
    case LM_BREATHE: period = 10000.0f / speed; f = fmodf(ms, period) / period; return 0.04f + 0.96f * (0.5f - 0.5f * cosf(6.2832f * f));
    case LM_PULSE:   period = 10000.0f / speed; f = fmodf(ms, period) / period; { float s = sinf(3.1416f * f); return 0.03f + 0.97f * s * s * s * s * s * s; }
    case LM_HEART:   period = 60000.0f / (40.0f + 10.0f * speed); f = fmodf(ms, period) / period;
                     { float a = expf(-(f * f) / 0.0064f), b = 0.6f * expf(-((f - 0.22f) * (f - 0.22f)) / 0.0064f); return 0.03f + 0.97f * fmaxf(a, b); }
    default: return 1.0f;
  }
}
void ledTask(void*) {
  float candle = 0.7f; uint32_t nextFlick = 0; float target = 0.7f;
  for (;;) {
    uint32_t ms = millis(); uint8_t m = ledMode; float br = ledBright / 100.0f;
    uint8_t r = ledUR, g = ledUG, b = ledUB;
    if (musicOn && muLight) {                                 // music takes the light over: flash on the beat, mood colors by loudness
      if (muLight == 2) hsv2rgb(280.0f + 60.0f * muInten, 1, 1, r, g, b);
      float v = br * (0.25f + 0.75f * muEnv);
      ledRaw(r * v, g * v, b * v); vTaskDelay(20); continue;
    }
    switch (m) {
      case LM_STATUS: break;
      case LM_OFF: ledRaw(0, 0, 0); break;
      case LM_SOLID: ledRaw(r * br, g * br, b * br); break;
      case LM_RAINBOW: { float period = 20000.0f / ledSpeed; hsv2rgb(fmodf(ms, period) / period * 360.0f, 1, br, r, g, b); ledRaw(r, g, b); break; }
      case LM_CANDLE: {
        if (ms > nextFlick) { target = 0.45f + 0.55f * (esp_random() % 1000) / 1000.0f; nextFlick = ms + 40 + (esp_random() % (uint32_t)(220 / ledSpeed + 1)) * 4; }
        candle += (target - candle) * 0.25f;
        ledRaw(r * br * candle, g * br * candle, b * br * candle); break;
      }
      default: { float v = effectLevel(m, ms, ledSpeed) * br; ledRaw(r * v, g * v, b * v); }
    }
    vTaskDelay(20);
  }
}
void ledLoadPrefs() {
  ledMode = prefs.getUChar("lm", LM_STATUS); ledUR = prefs.getUChar("lr", 255); ledUG = prefs.getUChar("lg", 79); ledUB = prefs.getUChar("lb", 163);
  ledSpeed = constrain(prefs.getUChar("ls", 5), 1, 10); ledBright = constrain(prefs.getUChar("lv", 80), 0, 100);
}
void muLoadPrefs() {
  muSens = prefs.getUChar("ms", 50); muPaceLo = prefs.getUChar("mpl", 20); muPaceHi = prefs.getUChar("mph", 80);
  muMixD = prefs.getUChar("mmd", 100); muMixP = prefs.getUChar("mmp", 100); muQuiet = prefs.getUChar("mq", 0); muLight = prefs.getUChar("mlf", 1);
  duetLo = 0; duetHi = prefs.getFloat("ddh", TRAVEL_MM);
  muDepthLo = prefs.getFloat("mdl", 40); muDepthHi = prefs.getFloat("mdh", 160); muSource = constrain(prefs.getUChar("msrc", 1), 0, 1);
}
void muSavePrefs() {
  prefs.putUChar("ms", muSens); prefs.putUChar("mpl", muPaceLo); prefs.putUChar("mph", muPaceHi);
  prefs.putUChar("mmd", muMixD); prefs.putUChar("mmp", muMixP); prefs.putUChar("mq", muQuiet); prefs.putUChar("mlf", muLight);
  prefs.putFloat("ddl", duetLo); prefs.putFloat("ddh", duetHi);
  prefs.putFloat("mdl", muDepthLo); prefs.putFloat("mdh", muDepthHi); prefs.putUChar("msrc", muSource);
}
// Phone as the music source: the app sends "mfeed l=<0..100> b=<0|1> t=<bpm>" about 20 times a second.
void muFeed(int level, int beat, int bpm, int bp10, int ph, int tier, int acc) {
  uint32_t nowMs = millis(); muFeedMs = nowMs;
  float inten = constrain(level, 0, 100) / 100.0f;
  bool grid = bp10 >= 0;                                   // a 0.16 app: level is already per beat, tempo and phase come with it
  muInten += (inten - muInten) * (grid ? 0.35f : (inten > muInten ? 0.25f : 0.05f));
  muLevel = inten;
  if (beat > 0 && nowMs - muLastBeat > 200) { muLastBeat = nowMs; muBeats++; muEnv = 1.0f; if (!grid) { muPhTarget = 0; muPhMs = nowMs; } }
  if (grid) {
    muBpmF = bp10 > 0 ? constrain(bp10, 400, 2400) / 10.0f : 0; if (muBpmF > 0) muBpmLast = muBpmF;
    if (ph >= 0) { muPhTarget = constrain(ph, 0, 999) / 1000.0f; muPhMs = nowMs; }
    if (tier >= 0) muTier = constrain(tier, 0, 2);
    if (acc >= 60) muAccent = true;
    muBpm = (uint16_t)(muBpmF + 0.5f);
    muIsQuiet = muBpmF == 0 && muInten < 0.15f;
  } else {
    if (bpm > 0) { muBpm = constrain(bpm, 40, 240); muBpmF = muBpm; muBpmLast = muBpmF; }
    muIsQuiet = (nowMs - muLastBeat > 2500) && muInten < 0.2f;
    if (muIsQuiet) muBpmF = 0;
  }
}
// Music motion: every 40 ms, eight positions 40 ms apart for the follower, from the beat clock.
void musicGen(uint32_t now) {
  static uint32_t last = 0; float dt = last ? (now - last) * 0.001f : 0.04f; last = now; if (dt > 0.2f) dt = 0.2f;
  if (muLeaving) {                                          // LISTEN off: glide home, then let the follower go
    for (int k = 0; k < TRAJ_N; k++) trajMm[k] = 0; trajDt = 40; trajCount = TRAJ_N; trackMs = now;
    if (posMm() < 0.5f || !trackMode) { muLeaving = false; trackMode = 0; }
    return;
  }
  if (!musicOn || trackMode == 0) return;
  float bpm = muBpmF > 0 ? muBpmF : muBpmLast;
  bool quiet = muIsQuiet;
  if (quiet && muQuiet == 1) {                               // Pause: hold where it is until the music returns
    float here = posMm(); for (int k = 0; k < TRAJ_N; k++) trajMm[k] = here; trajDt = 40; trajCount = TRAJ_N; trackMs = now; return;
  }
  float f;                                                   // strokes per second
  if (bpm > 0) {
    muPh += dt * bpm / 60.0f;
    if (muPhTarget >= 0) {                                   // pull the beat clock toward the app's, gently
      float tgt = muPhTarget + (now - muPhMs) * 0.001f * bpm / 60.0f; tgt -= floorf(tgt);
      float e = tgt - (muPh - floorf(muPh)); if (e > 0.5f) e -= 1; if (e < -0.5f) e += 1; muPh += 0.12f * e;
    }
    f = bpm / 60.0f / muDiv;
  } else f = 0.4f;
  float sPrev = muS; muS += dt * f;
  if (bpm > 0) {                                             // keep the deepest point on a beat
    float tgtS = fmodf(muPh, (float)muDiv) / muDiv; float e = tgtS - (muS - floorf(muS)); if (e > 0.5f) e -= 1; if (e < -0.5f) e += 1; muS += 0.06f * e;
  }
  if (floorf(sPrev - 0.5f) != floorf(muS - 0.5f)) {          // passing home: pick the next stroke's depth and division
    float lo = min((float)muDepthLo, (float)muDepthHi), hi = max((float)muDepthLo, (float)muDepthHi);
    float mixD = muMixD / 100.0f, mixP = muMixP / 100.0f;
    float lvl = mixD * muInten + (1 - mixD) * 0.5f;
    float want = (quiet || bpm <= 0) ? 0 : lo + (hi - lo) * lvl;
    if (muAccent && !quiet) { want = min(hi, want + 0.12f * (hi - lo) + 5); }
    muAccent = false;
    float step = 0.15f * (hi - lo) + 4; muDepthCur += constrain(want - muDepthCur, -step, step);
    float tierF = muTier * 0.5f, spdLo = paceSpeed(muPaceLo), spdHi = paceSpeed(muPaceHi);
    float spd = min(spdLo + (spdHi - spdLo) * (mixP * tierF + (1 - mixP) * 0.5f), (float)limV);
    if (bpm > 0) {
      int d = 1; while (d < 4 && 3.1416f * muDepthCur * bpm / 60.0f / d > spd) d *= 2;
      float vpk = 3.1416f * muDepthCur * bpm / 60.0f / d; if (vpk > spd) muDepthCur = spd / (3.1416f * bpm / 60.0f / d);
      muDiv = d;
    }
  }
  for (int k = 0; k < TRAJ_N; k++) { float sk = muS + k * 0.04f * f; trajMm[k] = constrain(muDepthCur * 0.5f * (1 + cosf(6.2832f * sk)), 0.0f, TRAVEL_MM); }
  trajDt = 40; trajCount = TRAJ_N; trackMs = now;
}
// Called from netLoop every 40 ms: decays the beat envelope and notices a phone that stopped sending.
void muPhoneTick(uint32_t nowMs) {
  static uint32_t last = 0; float dt = last ? (nowMs - last) : 40; last = nowMs;
  if (!(musicOn && muSource == 1)) return;
  float beatMs = muBpm ? 60000.0f / muBpm : 600.0f;
  muEnv *= expf(-dt / (0.62f * beatMs));
  if (nowMs - muFeedMs > 1500) { muInten *= 0.9f; muLevel = 0; muIsQuiet = true; }
}
void ledSavePrefs() {
  prefs.putUChar("lm", ledMode); prefs.putUChar("lr", ledUR); prefs.putUChar("lg", ledUG); prefs.putUChar("lb", ledUB);
  prefs.putUChar("ls", ledSpeed); prefs.putUChar("lv", ledBright);
}
void ledSet(int m, int r, int g, int b, int s, int v) {       // -1 = leave as is
  if (m >= 0) ledMode = constrain(m, 0, LM_OFF);
  if (r >= 0) ledUR = constrain(r, 0, 255); if (g >= 0) ledUG = constrain(g, 0, 255); if (b >= 0) ledUB = constrain(b, 0, 255);
  if (s >= 0) ledSpeed = constrain(s, 1, 10); if (v >= 0) ledBright = constrain(v, 0, 100);
  if (ledMode == LM_STATUS) ledRaw(statR, statG, statB);
  ledDirty = millis() | 1;
}

// ---------- hall sensor (KY-003 / A3144: output goes LOW when a magnet is near) ----------
bool hallDetected() { return digitalRead(PIN_HOME) == LOW; }
volatile bool hallLatch = false; volatile unsigned long hallHits = 0; bool hallPrev = false;
void hallSample() { bool h = hallDetected(); if (h) { hallLatch = true; if (!hallPrev) hallHits++; } hallPrev = h; }
void hallTask(void*) { for (;;) { hallSample(); vTaskDelay(1); } }

// ---------- microphone test (INMP441 over I2S) ----------
I2SClass i2s;
volatile bool micOk = false, micFlat = true;
volatile float micDb = -120, micPeakDb = -120;
volatile unsigned long micBlocks = 0;
volatile float micDbHold = -120, micPeakHold = -120;
void micLoop(void*) {
  i2s.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  micOk = i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT);
  if (!micOk) { vTaskDelete(nullptr); return; }
  static int32_t buf[512];
  // beat and loudness tracking state
  float lp1 = 0, lp2 = 0;                       // two pole low pass, about 150 Hz: the bass line
  float bassSlow = 0, bassDev = 0;              // running mean and deviation of bass energy
  float dbFloor = -60, dbCeil = -30;            // auto gain for intensity
  uint32_t ibi[8] = {0}; int ibiN = 0;
  const float ALP = 0.057f;                     // 1 - exp(-2*pi*150/16000)
  for (;;) {
    size_t n = i2s.readBytes((char*)buf, sizeof buf) / 4;
    if (n == 0) { vTaskDelay(10); continue; }
    double sum = 0, mean = 0, bsum = 0; int32_t pk = 0; bool same = true;
    for (size_t i = 0; i < n; i++) mean += (buf[i] >> 8);
    mean /= n;
    for (size_t i = 0; i < n; i++) {
      double s = (buf[i] >> 8) - mean;
      if (buf[i] != buf[0]) same = false;
      sum += s * s;
      lp1 += ALP * ((float)s - lp1); lp2 += ALP * (lp1 - lp2); bsum += lp2 * lp2;
      int32_t a = (int32_t)fabs(s); if (a > pk) pk = a;
    }
    float rms = sqrt(sum / n);
    micDb = rms > 0 ? 20 * log10f(rms / 8388608.0f) : -120;
    if (musicOn && muSource == 0) {
      uint32_t nowMs = millis();
      // loudness -> intensity, auto scaled to the room over the last ~20 s
      float db = micDb;
      if (db < dbFloor) dbFloor = db; else dbFloor += 0.02f;
      if (db > dbCeil) dbCeil = db; else dbCeil -= 0.015f;
      if (dbCeil - dbFloor < 20) dbCeil = dbFloor + 20;   // a quiet room must not read as full scale
      float inten = (db - dbFloor) / (dbCeil - dbFloor); inten = constrain(inten, 0.0f, 1.0f);
      muInten += (inten - muInten) * (inten > muInten ? 0.25f : 0.05f);
      muLevel = inten;
      // bass onset -> beat
      float bass = sqrtf(bsum / n) / 8388608.0f;
      bassSlow += (bass - bassSlow) * 0.04f;
      bassDev += (fabsf(bass - bassSlow) - bassDev) * 0.04f;
      float k = 3.2f - 2.4f * (muSens / 100.0f);                       // sensitivity 0..100 -> 3.2..0.8 deviations
      bool loudEnough = db > dbFloor + 10;
      if (loudEnough && bass > bassSlow + k * bassDev + 1e-5f && nowMs - muLastBeat > 250) {
        if (muLastBeat) { ibi[ibiN % 8] = nowMs - muLastBeat; ibiN++; }
        muLastBeat = nowMs; muBeats++; muEnv = 1.0f; muPhTarget = 0; muPhMs = nowMs;
        if (ibiN >= 3) {                                                 // median of the last intervals -> bpm, folded into 60..180
          uint32_t v[8]; int c = min(ibiN, 8); for (int i = 0; i < c; i++) v[i] = ibi[i];
          for (int i = 1; i < c; i++) for (int j = i; j > 0 && v[j - 1] > v[j]; j--) { uint32_t t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
          float bpm = 60000.0f / v[c / 2]; while (bpm > 180) bpm /= 2; while (bpm < 60) bpm *= 2; muBpm = (uint16_t)(bpm + 0.5f); muBpmF = muBpm; muBpmLast = muBpmF;
        }
      }
      // beat envelope decays so it is about 0.2 by the next expected beat
      float beatMs = muBpm ? 60000.0f / muBpm : 600.0f;
      float dt = n / 16.0f;                                              // ms in this block
      muEnv *= expf(-dt / (0.62f * beatMs));
      muIsQuiet = (nowMs - muLastBeat > 2500) && muInten < 0.2f;
    } else if (!musicOn) { muEnv = 0; muInten = 0; muLevel = 0; muIsQuiet = true; muBpm = 0; }
    micPeakDb = pk > 0 ? 20 * log10f(pk / 8388608.0f) : -120;
    micFlat = same;
    micBlocks++;
    if (micDb > micDbHold) micDbHold = micDb;
    if (micPeakDb > micPeakHold) micPeakHold = micPeakDb;
  }
}
float posMm() { return posSteps / STEPS_PER_MM; }

void setEnable(bool on) {
  if (!on) { stopReq = true; testMode = false; zeroed = false; homed = false; }   // a free motor can be pushed: zero is lost
  if (on && !enabled) enabledAtMs = millis();
  enabled = on;
  digitalWrite(PIN_EN, on ? EN_ACTIVE : EN_IDLE);
  lastMotionMs = millis();
}

// ---------- homing ----------
static inline void rawStep(int sign, uint32_t periodUs) {
  digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW);
  posSteps += sign;
  if (periodUs > 4) delayMicroseconds(periodUs - 4);
}
static inline void setDir(int sign) {
  digitalWrite(PIN_DIR, ((sign > 0) ^ invertDir) ? HIGH : LOW);
  delayMicroseconds(50);
}
// Step in one direction until the sensor reads wantHall steadily. False if it never does within maxMm, or on stop/disable.
bool seekHall(int sign, bool wantHall, float maxMm, float mmPerS) {
  setDir(sign);
  uint32_t period = (uint32_t)(1e6f / (mmPerS * STEPS_PER_MM));
  long n = (long)(maxMm * STEPS_PER_MM);
  int run = 0;
  for (long i = 0; i < n; i++) {
    run = (hallDetected() == wantHall) ? run + 1 : 0;
    if (run >= HALL_DEBOUNCE_STEPS) return true;
    if (stopReq || !enabled) return false;
    rawStep(sign, period);
  }
  return false;
}
bool hallSteady() { int c = 0; for (int i = 0; i < 9; i++) { if (hallDetected()) c++; delay(1); } return c >= 5; }
void plainMove(int sign, float mm, float mmPerS) {
  setDir(sign);
  uint32_t period = (uint32_t)(1e6f / (mmPerS * STEPS_PER_MM));
  long n = (long)(mm * STEPS_PER_MM);
  for (long i = 0; i < n && enabled && !stopReq; i++) rawStep(sign, period);
}
// Find zero. Ends sitting exactly at 0 with the sensor just off.
bool runHoming() {
  homing = true; homeFailed = false; homed = false; zeroed = false; stopReq = false;
  led(0, 0, 60);
  const char* fail = nullptr;
  // give the driver (and at power on, the supply) time to wake before the first step
  while ((millis() < POWERUP_SETTLE_MS || millis() - enabledAtMs < DRIVER_WAKE_MS) && enabled && !stopReq) delay(10);
  if (hallSteady()) {
    // starting in the sensor zone (fully retracted): extend until it clears, then the steps below come back to the edge.
    // One more try after a pause, in case the driver was still waking.
    bool out = seekHall(+1, false, HOME_LEAVE_MM, HOME_SEEK_MMS);
    if (!out && enabled && !stopReq) { delay(800); out = seekHall(+1, false, HOME_LEAVE_MM, HOME_SEEK_MMS); }
    if (!out) fail = "homing failed: sensor stays on (unplugged, or magnet too far forward)";
  } else {
    if (!seekHall(-1, true, TRAVEL_MM + 6.0f, HOME_SEEK_MMS)) fail = "homing failed: no magnet found (check sensor and magnet)";
  }
  if (!fail) {
    bool inZone = false;
    for (int tries = 0; tries < 3 && !inZone; tries++) {
      plainMove(-1, 1.5f, HOME_SEEK_MMS);
      delay(60);
      if (hallSteady()) inZone = true;
      else if (!seekHall(-1, true, TRAVEL_MM + 6.0f, HOME_SEEK_MMS)) break;
    }
    if (!inZone) fail = "homing failed: sensor does not hold on behind the edge (noise, or magnet weak)";
    else if (!seekHall(+1, false, 6.0f, HOME_CREEP_MMS)) fail = "homing failed: edge not found on the creep";
  }
  if (fail || stopReq || !enabled) {
    homing = false; homeFailed = true;
    lastMsg = fail ? fail : "homing interrupted";
    setEnable(false); led(60, 0, 0);
    return false;
  }
  posSteps = 0; jogTargetMm = 0; slipSteps = 0;
  zeroed = true; homed = true; homing = false;
  lastMsg = "homed: zero at the sensor edge";
  led(0, 40, 0);
  return true;
}

// Move to an absolute step target with a trapezoid profile. The direction comes only from
// the sign of (target - position), so a reversal can never be skipped by the firmware.
// STOP decelerates to rest so the position stays true.
void moveTo(long target) {
 for (;;) {   // loops only when a Pace hold paused the move part way
  while (holdNow() && testMode && enabled && !stopReq && !softStop) vTaskDelay(10);   // Pace at 0 (or music paused): wait here
  long delta = target - posSteps;
  if (delta == 0 || !enabled) return;
  int sign = delta > 0 ? 1 : -1;
  bool dirLevel = (sign > 0) ^ invertDir;
  digitalWrite(PIN_DIR, dirLevel ? HIGH : LOW);
  delayMicroseconds(50);
  long n = labs(delta);
  bool stopping = false, pausing = false;
  bool nudged = false;
  int hallRun = 0;
  const long checkSteps = (long)(HOME_CHECK_MM * STEPS_PER_MM);
  const long nudgeSteps = (long)(SLIP_NUDGE_MM * STEPS_PER_MM);
  for (long i = 0; i < n; i++) {
    // Slip watch: past HOME_CHECK_MM the sensor must be off. If it holds on, the carriage is really further
    // back than we think: pull the count back one nudge. This move ends one nudge short, the next makes it up.
    if (homed && !nudged && posSteps >= checkSteps) {
      hallRun = hallDetected() ? hallRun + 1 : 0;
      if (hallRun >= HALL_DEBOUNCE_STEPS) { posSteps -= nudgeSteps; slipSteps += nudgeSteps; slipFixes++; nudged = true; }
    }
    float f = stopFactor();                                 // 1.0 normally; eases toward 0.3 during a soft stop
    float a = liveAccel() * f * STEPS_PER_MM, vmax = speedMm * f * STEPS_PER_MM;
    long fromStart = i + 1, toEnd = n - i;
    float v = sqrtf(2.0f * a * (float)min(fromStart, toEnd));
    if (v > vmax) v = vmax;
    float vmin = min(4.0f * STEPS_PER_MM, vmax);
    if (v < vmin) v = vmin;
    if ((stopReq || (holdNow() && testMode && !softStop)) && !stopping) {   // shorten the move to a clean stop
      stopping = true; pausing = !stopReq;
      long need = (long)ceilf(v * v / (2.0f * a)) + 1;
      if (i + need < n) n = i + need;
    }
    uint32_t period = (uint32_t)(1e6f / v);
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(4);
    digitalWrite(PIN_STEP, LOW);
    posSteps += sign;
    if (period > 4) delayMicroseconds(period - 4);
    if (!enabled) return;
  }
  lastMotionMs = millis();
  if (!pausing || stopReq) return;                           // held: go round again, wait at the top, finish the move
 }
}

// Duet follower. Velocity controlled so a target that keeps moving is chased smoothly: the speed heads
// for +-sqrt(2 a |d|) capped by speedMm, with the acceleration limited every step. Pace (accelMm) sets how
// eagerly it follows. A stale target (no frame for TRACK_STALE_MS) is replaced by the current position.
void trackLoop() {
  float v = 0;                                            // steps per second, signed
  uint32_t lastUs = micros();
  int dirSign = 0;
  const long checkSteps = (long)(HOME_CHECK_MM * STEPS_PER_MM), nudgeSteps = (long)(SLIP_NUDGE_MM * STEPS_PER_MM);
  int hallRun = 0;
  while (trackMode && enabled && zeroed && !stopReq) {
    uint32_t age = millis() - trackMs;
    bool fresh = age < TRACK_STALE_MS;
    trackMode = fresh ? 1 : 2;
    long tgt; float vff = 0;                                 // target and its velocity (steps/s) from the trajectory
    if (!fresh) tgt = posSteps;
    else if (trajCount >= 2) {
      float u = (float)age / trajDt; int i = (int)u; if (i >= trajCount - 1) { i = trajCount - 2; u = trajCount - 1; }
      float f = u - i; if (f < 0) f = 0; if (f > 1) f = 1;
      float mm = trajMm[i] + (trajMm[i + 1] - trajMm[i]) * f;
      long raw = (long)(mm * STEPS_PER_MM); tgt = clampTrack(raw);
      if (u < trajCount - 1 && tgt == raw) vff = (trajMm[i + 1] - trajMm[i]) / (trajDt * 0.001f) * STEPS_PER_MM;   // no push past the limit
    } else tgt = clampTrack(trackTarget);
    long d = tgt - posSteps;
    float a = limA * STEPS_PER_MM, vmax = limV * STEPS_PER_MM;   // the video sets the motion; Pace does not soften it
    float aLim = fresh ? a : STALE_DECEL * STEPS_PER_MM;    // targets stopped coming: ease to rest, don't brake hard
    // feed forward plus a proportional pull, capped by the stopping law so a far target is approached cleanly
    float pull = d == 0 ? 0 : (d > 0 ? 1 : -1) * min(min(vmax, 12.0f * fabsf((float)d)), sqrtf(2.0f * a * (float)labs(d)));
    float vd = vff + pull; if (vd > vmax) vd = vmax; if (vd < -vmax) vd = -vmax;
    { // whatever the targets say, no more speed than can be stopped before the depth limit (going out) or home (coming back)
      long hiL = (long)(min(trackHiMm(), TRAVEL_MM) * STEPS_PER_MM);
      float room = vd > 0 ? (float)(hiL - posSteps) : (float)posSteps; if (room < 0) room = 0;
      float vstop = sqrtf(2.0f * a * room); if (vd > vstop) vd = vstop; else if (vd < -vstop) vd = -vstop;
    }
    uint32_t nowUs = micros(); float dt = (nowUs - lastUs) * 1e-6f; if (dt > 0.02f) dt = 0.02f; lastUs = nowUs;
    float dv = vd - v, lim = aLim * dt; if (dv > lim) dv = lim; else if (dv < -lim) dv = -lim; v += dv;
    const float vmin = 4.0f * STEPS_PER_MM;
    if (fabsf(v) < vmin) {
      if (d == 0) { v = 0; lastMotionMs = millis(); vTaskDelay(1); lastUs = micros(); continue; }
      v = (d > 0 ? 1 : -1) * vmin;
    }
    int sgn = v > 0 ? 1 : -1;
    if (sgn != dirSign) { dirSign = sgn; digitalWrite(PIN_DIR, ((sgn > 0) ^ invertDir) ? HIGH : LOW); delayMicroseconds(50); }
    if (homed && posSteps >= checkSteps) {                 // same slip watch as moveTo
      hallRun = hallDetected() ? hallRun + 1 : 0;
      if (hallRun >= HALL_DEBOUNCE_STEPS) { posSteps -= nudgeSteps; slipSteps += nudgeSteps; slipFixes++; hallRun = 0; }
    }
    if ((sgn < 0 && posSteps <= 0) || (sgn > 0 && posSteps >= (long)(TRAVEL_MM * STEPS_PER_MM))) { v = 0; vTaskDelay(1); lastUs = micros(); continue; }
    uint32_t period = (uint32_t)(1e6f / fabsf(v));
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW);
    posSteps += sgn;
    if (period > 4) delayMicroseconds(period - 4);
  }
  lastMotionMs = millis();
}

// Duet and TCode targets: never deeper than the Duet depth range's deep end. Shallower than its shallow end is allowed
// (home is there). This sits under the page's own mapping, so a bug or a bad script elsewhere cannot reach past it.
float trackHiMm() { return musicOn || muLeaving ? max((float)muDepthLo, (float)muDepthHi) : (float)duetHi; }
long clampTrack(long t) {
  long hi = (long)(trackHiMm() * STEPS_PER_MM); if (hi > (long)(TRAVEL_MM * STEPS_PER_MM)) hi = (long)(TRAVEL_MM * STEPS_PER_MM);
  return t < 0 ? 0 : (t > hi ? hi : t);
}
long clampTarget(long t) {
  if (!zeroed) return t;
  long hi = (long)(TRAVEL_MM * STEPS_PER_MM);
  return t < 0 ? 0 : (t > hi ? hi : t);
}

// At rest at home the sensor edge must sit just behind zero. Step back up to 2 mm looking for it: found means the count is
// true (come back to 0); not found means the carriage is further out than the count says (steps were lost coming home), so
// home again and say so. The rear stop is 4.5 mm behind zero, so this never touches it.
void edgeCheck() {
  if (!homed || !enabled || stopReq || labs(posSteps) > 2) return;
  if (hallSteady()) return;                                  // already on: the slip watch owns that side
  long start = posSteps;
  bool found = seekHall(-1, true, 2.0f, HOME_SEEK_MMS);
  if (stopReq || !enabled) return;
  if (found) { edgeMm = (start - posSteps) / STEPS_PER_MM; plainMove(+1, (start - posSteps) / STEPS_PER_MM, HOME_SEEK_MMS); return; }
  driftEvents++; lastMsg = "position had drifted: homing again";
  if (runHoming()) lastMsg = "position had drifted: homed again";
}

// Runs alone on core 1. Web, Wi-Fi and OTA live on core 0, so step timing is not interrupted.
void motionLoop(void*) {
  for (;;) {
    if (homeReq) {
      homeReq = false; testMode = false; busy = true;
      if (!enabled) setEnable(true);
      bool okHome = runHoming();
      lastMotionMs = millis();
      busy = false;
      if (runAfterHome) { runAfterHome = false; if (okHome) { testCycles = 0; testMode = true; lastMsg = "running"; } }
      if (trackAfterHome) { trackAfterHome = false; if (okHome) trackReq = true; }
    } else if (testMode && enabled && zeroed) {
      busy = true; stopReq = false;
      moveTo(0);
      while (testMode && !stopReq && enabled) {
        long hi = (long)(liveStroke() * STEPS_PER_MM);   // read each cycle, so Depth (and music) work live
        moveTo(hi); if (stopReq || !enabled) break;
        if (softStop) { moveTo(0); break; }              // soft stop: finish this stroke, come home easy, done
        delay(30);
        moveTo(0);  if (stopReq || !enabled) break;
        if (softStop) break;                             // already at 0
        delay(30);
        testCycles++;
      }
      testMode = false; softStop = false;
      if (lastMsg == "stopping") lastMsg = "stopped";
      edgeCheck(); busy = false;
      jogTargetMm = posMm();
    } else if (trackReq && enabled && zeroed) {
      trackReq = false; busy = true; stopReq = false; trackMode = 2; if (millis() - tcMs > 300) trackMs = 0;   // a TCode move that just armed the follower keeps its own start time
      lastMsg = "duet";
      trackLoop();
      trackMode = 0;
      if (enabled) { stopReq = false; moveTo(0); edgeCheck(); }   // duet off or STOP: come home easy (a second STOP cuts it short)
      busy = false;
      if (runAfterTrack) { runAfterTrack = false; if (homed && enabled && !stopReq) { testCycles = 0; testMode = true; lastMsg = "running"; } }
      jogTargetMm = posMm();
      if (lastMsg == "duet") lastMsg = "duet off";
    } else if (reqPending) {
      busy = true; stopReq = false;
      long t = reqTarget; reqPending = false;
      moveTo(t);
      busy = false;
      if (stopReq) jogTargetMm = posMm();
    } else {
      if (enabled && !busy && (uint32_t)(millis() - lastMotionMs) > IDLE_OFF_MS) {
        setEnable(false);
        lastMsg = "idle 10 min: driver disabled (Start homes again)";
        led(10, 10, 0);
      }
      vTaskDelay(2);
    }
  }
}

// ---------- shared command handlers (HTTP and WebSocket) ----------
const char* doRun() {
  musicOn = false;                                           // Ride takes over from Music
  if (testMode) return "ok";
  if (trackMode || trackReq) { trackMode = 0; trackReq = false; trackAfterHome = false; runAfterTrack = true; lastMsg = "leaving duet, then running"; return "ok"; }
  if (busy && !homing) return "busy: wait or press STOP";
  speedMm = limV; motionDirty = millis() | 1;
  softStop = false;
  if (homed && enabled) { testCycles = 0; testMode = true; lastMsg = "running"; }
  else { runAfterHome = true; homeReq = true; lastMsg = "homing, then running"; }
  return "ok";
}
void doStop() { musicOn = false; muLeaving = false; stopReq = true; testMode = false; softStop = false; runAfterHome = false; trackAfterHome = false; trackMode = 0; runAfterTrack = false; lastMsg = "stopped"; }
const char* doTrack(const char* q) {
  float p = argF(q, "p=");
  if (!isnan(p) && isfinite(p)) {                           // a target: mm from home
    if (!trackMode && !trackReq) return "duet is off";
    trackTarget = (long)(constrain(p, 0.0f, TRAVEL_MM) * STEPS_PER_MM); trajCount = 0; trackMs = millis(); return "ok";
  }
  const char* tj = strstr(q, "t=");                          // trajectory: t=<mm>,<mm>,... [dt=<ms>]
  if (tj) {
    if (!trackMode && !trackReq) return "duet is off";
    if (musicOn || muLeaving) return "music is playing";
    int v = argI(q, "dt="); if (v >= 20 && v <= 1000) trajDt = v;
    int n = 0; const char* c = tj + 2;
    while (n < TRAJ_N && *c) { char* e; float mm = strtof(c, &e); if (e == c) break; if (!isfinite(mm)) return "bad trajectory"; trajMm[n++] = constrain(mm, 0.0f, TRAVEL_MM); c = e; if (*c == ',') c++; else break; }
    if (n == 0) return "bad trajectory";
    if (n == 1) { trackTarget = (long)(trajMm[0] * STEPS_PER_MM); trajCount = 0; } else trajCount = n;
    trackMs = millis(); appTrackMs = trackMs; return "ok";
  }
  if (strstr(q, "off")) { if (trackMode) { trackMode = 0; lastMsg = "duet off"; } trackReq = false; trackAfterHome = false; return "ok"; }
  if (strstr(q, "on")) {
    if (trackMode || trackReq) return "ok";
    musicOn = false;                                          // Duet takes over from Music
    bool wasRiding = testMode;
    if (testMode) { doStop(); }                               // a ride in progress: stop it first, the loop picks duet up next
    if (!wasRiding && busy && !homing) return "busy: wait or press STOP";
    speedMm = limV; motionDirty = millis() | 1;
    if (homed && enabled) trackReq = true; else { trackAfterHome = true; homeReq = true; lastMsg = "homing, then duet"; }
    return "ok";
  }
  return "track on | track off | track p=<mm> | track t=<mm>,<mm>,... dt=<ms>";
}   // hard: decelerate now

// ---------- TCode input (v0.11) ----------
// L0 is the stroke axis: L0<digits> is a fraction (L05 = 0.5, L0999 = 0.999), I<ms> how long the move should take.
// It drives the same Duet follower the page uses, between home and Max depth: 0.0 is home, 1.0 is Max depth
// (the same direction as the extension's scripts, checked on the machine). Off until "tcode on". It never homes the machine: if cLOVER is not homed
// it says so and waits. While the cLOVER page is sending its own trajectory (last 2 s), TCode is ignored.
float trackNowMm() {   // where the follower's target is right now, in mm (same reading as trackLoop)
  if (!trackMode) return posMm();
  uint32_t age = millis() - trackMs;
  if (age >= TRACK_STALE_MS) return posMm();
  if (trajCount >= 2) {
    float u = (float)age / trajDt; int i = (int)u; if (i >= trajCount - 1) { i = trajCount - 2; u = trajCount - 1; }
    float f = u - i; if (f < 0) f = 0; if (f > 1) f = 1;
    return trajMm[i] + (trajMm[i + 1] - trajMm[i]) * f;
  }
  return trackTarget / STEPS_PER_MM;
}
String tcAnswer;   // replies to D0/D1/D2 for whoever asked
void tcMove(float frac, int ms) {
  if (!tcOn) { lastMsg = "TCode is off (tcode on)"; return; }
  if (millis() - appTrackMs < 2000) return;                 // the cLOVER page is driving
  if (!trackMode && !trackReq) {
    if (!homed || !enabled) { lastMsg = "TCode: home cLOVER first"; return; }
    if (testMode || musicOn || (busy && !homing)) { lastMsg = "TCode: stop the ride first"; return; }
    speedMm = limV; trackReq = true; lastMsg = "TCode";
  }
  frac = constrain(frac, 0.0f, 1.0f); if (tcInv) frac = 1.0f - frac;
  float lo = duetLo, hi = duetHi, mm = lo + frac * (hi - lo);   // 0.15.3: L0 0 is home, 9999 is Max depth (script 0 home, 100 deep)
  float from = trackNowMm();
  if (ms < 20) ms = 20;
  { // no slam: a move never asks for more than 1000 mm/s, and the first move after a silence (start, seek, resume) eases at 150 mm/s
    bool freshStart = !trackMode || millis() - tcMs > 500;
    float cap = freshStart ? 150.0f : 1000.0f; int need = (int)(fabsf(mm - from) / cap * 1000.0f);
    if (ms < need) ms = min(need, 60000);
  }
  int segs = ms > 1000 ? min((ms + 999) / 1000, TRAJ_N - 1) : 1;   // long moves split into up to 7 straight pieces
  int dt = min(ms / segs, 1000);
  for (int k = 0; k <= segs; k++) trajMm[k] = constrain(from + (mm - from) * k / segs, 0.0f, TRAVEL_MM);
  trajDt = dt; trackMs = millis(); tcMs = trackMs; trajCount = segs + 1;
}
// one line of TCode, any number of space separated commands. Returns true if it was TCode at all.
bool tcLine(const char* line) {
  bool any = false; tcAnswer = "";
  const char* c = line;
  while (*c) {
    while (*c == ' ' || *c == '\n' || *c == '\r' || *c == '\t') c++;
    if (!*c) break;
    const char* e = c; while (*e && *e != ' ' && *e != '\n' && *e != '\r' && *e != '\t') e++;
    int n = e - c;
    if (n >= 3 && c[0] == 'L' && c[1] == '0' && isdigit((unsigned char)c[2])) {
      float frac = 0, place = 0.1f; const char* d = c + 2;
      while (d < e && isdigit((unsigned char)*d)) { frac += (*d - '0') * place; place *= 0.1f; d++; }
      int ms = 0;
      while (d < e) { char k = *d++; long v = 0; while (d < e && isdigit((unsigned char)*d)) v = v * 10 + (*d++ - '0'); if (k == 'I' || k == 'i') ms = (int)min(v, 60000L); }
      tcMove(frac, ms); any = true;
    } else if (n >= 2 && (c[0] == 'L' || c[0] == 'R' || c[0] == 'V' || c[0] == 'A') && isdigit((unsigned char)c[1])) {
      any = true;                                            // other axes: cLOVER has only the one, ignore quietly
    } else if (n == 5 && !strncmp(c, "DSTOP", 5)) {
      if (trackMode || trackReq) { trackMode = 0; trackReq = false; lastMsg = "TCode stop"; }   // leave the follower, ease home
      any = true;
    } else if (n == 2 && c[0] == 'D' && c[1] == '0') { tcAnswer += "cLOVER\n"; any = true; }
    else if (n == 2 && c[0] == 'D' && c[1] == '1') { tcAnswer += "TCode v0.3\n"; any = true; }
    else if (n == 2 && c[0] == 'D' && c[1] == '2') { tcAnswer += "L0 0 9999 Stroke\n"; any = true; }
    c = e;
  }
  return any;
}
// ---- firmware self check: the core asks this at boot; true means "do not accept the new firmware yet, I will decide"
extern "C" bool verifyRollbackLater() { return true; }
volatile bool fwPending = false;
void fwBootState() { esp_ota_img_states_t st; if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK) fwPending = (st == ESP_OTA_IMG_PENDING_VERIFY); }
void fwKeep() { if (fwPending && esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) { fwPending = false; Serial.println("new firmware kept"); } }
// ---- addresses that have signed in while the lock is on (TCode carries no password, so it is tied to these)
IPAddress okIp[8]; int okIpN = 0;
bool ipTrusted(IPAddress ip) { for (int i = 0; i < 8; i++) if (okIp[i] == ip && (uint32_t)ip != 0) return true; return false; }
void trustIp(IPAddress ip) { if ((uint32_t)ip == 0 || ipTrusted(ip)) return; okIp[okIpN] = ip; okIpN = (okIpN + 1) % 8; }
bool locked();
WiFiUDP tcUdp; WiFiServer tcTcp(8000); WiFiClient tcClient;
void tcPoll() {
  int len = tcUdp.parsePacket();
  if (len > 0) {
    char b[256]; int n = tcUdp.read(b, sizeof(b) - 1); if (n < 0) n = 0; b[n] = 0;
    if (locked() && !ipTrusted(tcUdp.remoteIP())) { /* locked: not from a signed in device */ }
    else if (tcLine(b) && tcAnswer.length()) { tcUdp.beginPacket(tcUdp.remoteIP(), tcUdp.remotePort()); tcUdp.print(tcAnswer); tcUdp.endPacket(); }
  }
  if (!tcClient || !tcClient.connected()) { WiFiClient c = tcTcp.available(); if (c) { if (locked() && !ipTrusted(c.remoteIP())) c.stop(); else { tcClient = c; tcClient.setNoDelay(true); } } }
  static char line[256]; static int ln = 0;
  while (tcClient && tcClient.connected() && tcClient.available()) {
    char ch = tcClient.read();
    if (ch == '\n' || ch == '\r') { line[ln] = 0; if (ln) { if (tcLine(line) && tcAnswer.length()) tcClient.print(tcAnswer); } ln = 0; }
    else if (ln < (int)sizeof(line) - 1) line[ln++] = ch;
  }
}
// App STOP: ease out and finish at 0. A second press while easing becomes a hard stop.
void doSoftStop() {
  if (musicOn && (trackMode || trackReq)) { musicOn = false; muLeaving = true; lastMsg = "music off"; return; }
  if (testMode && !softStop) { softStop = true; softStopMs = millis(); lastMsg = "stopping"; }
  else doStop();
}
void setMotion(float speed, float accel, float stroke) {      // NAN = leave as is
  if (!isnan(speed)) speedMm = constrain(speed, 1, (float)limV);
  if (!isnan(accel)) { if (accel <= 0) paceHold = true; else { paceHold = false; accelMm = constrain(accel, ACCEL_MIN, ACCEL_MAX); } }
  if (!isnan(stroke)) strokeMm = constrain(stroke, 5, TRAVEL_MM);
  motionDirty = millis() | 1;
}
void saveMotionPrefs() { prefs.putFloat("speed", speedMm); prefs.putFloat("accel", accelMm); prefs.putFloat("stroke", strokeMm); }

// ---------- web pages ----------
#include "ext_dl.h"
#include "pages.h"   // the served pages live in a header, see the note there


// ---------- owner lock ----------
// Off until the owner sets a password on the page. Then every command needs a session key, except stop and halt, which
// anyone may always send. The password is kept as a salted SHA-256; keys are random and remembered across restarts.
String pwHash, pwSalt; const int NKEYS = 6; String keys[NKEYS]; int keyNext = 0;
const int WS_SLOTS = 16; bool wsAuthed[WS_SLOTS];
uint8_t loginFails = 0; uint32_t loginLockMs = 0;
bool locked() { return pwHash.length() > 0; }
String hexOf(const uint8_t* d, int n) { String o; char t[3]; for (int i = 0; i < n; i++) { snprintf(t, 3, "%02x", d[i]); o += t; } return o; }
// SHA-256, small and self contained (the core's crypto headers are not on the sketch's include path)
void sha256(const uint8_t* d, size_t len, uint8_t out[32]) {
  static const uint32_t K[64] = { 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
  uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
  size_t total = len + 1 + 8, blocks = (total + 63) / 64;
  for (size_t bI = 0; bI < blocks; bI++) {
    uint8_t m[64];
    for (int i = 0; i < 64; i++) { size_t k = bI * 64 + i; m[i] = k < len ? d[k] : (k == len ? 0x80 : 0); }
    if (bI == blocks - 1) { uint64_t bits = (uint64_t)len * 8; for (int i = 0; i < 8; i++) m[63 - i] = (uint8_t)(bits >> (8 * i)); }
    uint32_t w[64];
    for (int i = 0; i < 16; i++) w[i] = ((uint32_t)m[i * 4] << 24) | ((uint32_t)m[i * 4 + 1] << 16) | ((uint32_t)m[i * 4 + 2] << 8) | m[i * 4 + 3];
    #define RR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
    for (int i = 16; i < 64; i++) { uint32_t s0 = RR(w[i - 15], 7) ^ RR(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = RR(w[i - 2], 17) ^ RR(w[i - 2], 19) ^ (w[i - 2] >> 10); w[i] = w[i - 16] + s0 + w[i - 7] + s1; }
    uint32_t a = h[0], b = h[1], c = h[2], dd = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; i++) {
      uint32_t S1 = RR(e, 6) ^ RR(e, 11) ^ RR(e, 25), ch = (e & f) ^ (~e & g), t1 = hh + S1 + ch + K[i] + w[i];
      uint32_t S0 = RR(a, 2) ^ RR(a, 13) ^ RR(a, 22), mj = (a & b) ^ (a & c) ^ (b & c), t2 = S0 + mj;
      hh = g; g = f; f = e; e = dd + t1; dd = c; c = b; b = a; a = t1 + t2;
    }
    #undef RR
    h[0] += a; h[1] += b; h[2] += c; h[3] += dd; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
  }
  for (int i = 0; i < 8; i++) { out[i * 4] = h[i] >> 24; out[i * 4 + 1] = h[i] >> 16; out[i * 4 + 2] = h[i] >> 8; out[i * 4 + 3] = h[i]; }
}
String hashPw(const String& salt, const String& pw) { String in = salt + ":" + pw; uint8_t out[32]; sha256((const uint8_t*)in.c_str(), in.length(), out); return hexOf(out, 32); }
String randHex(int bytes) { uint8_t b[32]; if (bytes > 32) bytes = 32; esp_fill_random(b, bytes); return hexOf(b, bytes); }
bool keyOk(const String& k) { if (k.length() < 16) return false; for (int i = 0; i < NKEYS; i++) if (keys[i].length() && keys[i] == k) return true; return false; }
String newKey() { String k = randHex(16); keys[keyNext] = k; char n[6]; snprintf(n, sizeof n, "k%d", keyNext); prefs.putString(n, k); keyNext = (keyNext + 1) % NKEYS; prefs.putUChar("kn", keyNext); return k; }
void clearKeys() { for (int i = 0; i < NKEYS; i++) { keys[i] = ""; char n[6]; snprintf(n, sizeof n, "k%d", i); prefs.remove(n); } for (int i = 0; i < WS_SLOTS; i++) wsAuthed[i] = false; for (int i = 0; i < 8; i++) okIp[i] = IPAddress(); }
void lockLoad() { pwHash = prefs.getString("pwh", ""); pwSalt = prefs.getString("pws", ""); keyNext = prefs.getUChar("kn", 0) % NKEYS; for (int i = 0; i < NKEYS; i++) { char n[6]; snprintf(n, sizeof n, "k%d", i); keys[i] = prefs.getString(n, ""); } }
void lockOff() { pwHash = ""; pwSalt = ""; prefs.remove("pwh"); prefs.remove("pws"); clearKeys(); }
bool isStopCmd(const char* q) { return !strncmp(q, "stop", 4) || !strncmp(q, "halt", 4) || !strncmp(q, "DSTOP", 5); }
// the key a request carries: header, or k= argument
String reqKey() { if (server.hasHeader("X-Clover-Key")) return server.header("X-Clover-Key"); return server.arg("k"); }
bool httpAuthed() { return !locked() || keyOk(reqKey()); }
// a browser page from somewhere else must not drive the machine: when a request names its Origin it has to be this board,
// the cLOVER extension, or a page on the same computer (development)
bool originOk() {
  if (!server.hasHeader("Origin")) return true;
  String o = server.header("Origin"); if (o == "null" || o.length() == 0) return true;
  if (o.startsWith("chrome-extension://") || o.startsWith("http://localhost") || o.startsWith("http://127.0.0.1")) return true;
  int i = o.indexOf("://"); String host = i >= 0 ? o.substring(i + 3) : o;
  return host == server.hostHeader() || host == WiFi.localIP().toString() || host == String(HOSTNAME) + ".local";
}
bool gate() {   // for routes that change something
  lastCtlMs = millis();
  if (!originOk()) { server.send(403, "text/plain", "blocked: that page is not cLOVER"); return false; }
  if (!httpAuthed()) { server.send(401, "text/plain", "locked: sign in on the cLOVER page"); return false; }
  if (locked()) trustIp(server.client().remoteIP());
  return true;
}
bool moving() { return testMode || trackMode || trackReq || homing || (busy && !homing); }

// ---------- JSON ----------
String stateJson() {
  char b[1000];
  snprintf(b, sizeof b,
    "{\"version\":\"%s\",\"enabled\":%s,\"busy\":%s,\"test\":%s,\"cycles\":%lu,\"zeroed\":%s,\"invert\":%s,"
    "\"pos\":%.3f,\"travel\":%.1f,\"speed\":%.0f,\"accel\":%.0f,\"rssi\":%d,\"msg\":\"%s\","
    "\"hall\":%s,\"mic_ok\":%s,\"mic_flat\":%s,\"mic_db\":%.1f,\"mic_peak_db\":%.1f,"
    "\"led_manual\":%s,\"led_mode\":%u,\"led\":[%u,%u,%u],\"en_pin\":%d,\"en_fixes\":%lu,\"uptime\":%lu,\"reset\":%d,"
    "\"homed\":%s,\"homing\":%s,\"home_failed\":%s,\"slip_fixes\":%lu,\"slip_mm\":%.2f,\"idle_s\":%lu,\"ws\":%u,\"edge_mm\":%.2f,\"drift_events\":%lu,\"locked\":%s,\"guard\":%s,\"fw_pending\":%s,\"can_rollback\":%s}",
    FW_VERSION, enabled ? "true" : "false", busy ? "true" : "false", testMode ? "true" : "false", testCycles,
    zeroed ? "true" : "false", invertDir ? "true" : "false", posMm(), (float)strokeMm, (float)speedMm, (float)accelMm,
    (int)WiFi.RSSI(), lastMsg.c_str(),
    hallDetected() ? "true" : "false", micOk ? "true" : "false", micFlat ? "true" : "false", (float)micDb, (float)micPeakDb,
    ledMode != LM_STATUS ? "true" : "false", ledMode, ledR, ledG, ledB,
    digitalRead(PIN_EN), enFixes, millis() / 1000, (int)esp_reset_reason(),
    homed ? "true" : "false", homing ? "true" : "false", homeFailed ? "true" : "false", slipFixes, slipSteps / STEPS_PER_MM,
    (unsigned long)((millis() - lastMotionMs) / 1000), ws.connectedClients(), (float)edgeMm, driftEvents, locked() ? "true" : "false", guardOn ? "true" : "false",
    fwPending ? "true" : "false", esp_ota_check_rollback_is_possible() ? "true" : "false");
  return String(b);
}
// Compact live feed for the app (WebSocket broadcast and /api/ws fallback).
// led: [mode,r,g,b,speed,bright, statusR,statusG,statusB]
// why the board last started: power on, a brownout (the supply dipped), a crash, a watchdog, or a normal restart (update, command)
const char* resetWhy() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on"; case ESP_RST_BROWNOUT: return "brownout"; case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "watchdog"; case ESP_RST_SW: return "restart";
    case ESP_RST_DEEPSLEEP: return "wake"; case ESP_RST_EXT: return "reset pin"; default: return "other";
  }
}
int wsJson(char* b, size_t n) {
  return snprintf(b, n,
    "{\"p\":%.2f,\"d\":%.1f,\"a\":%.0f,\"run\":%d,\"ss\":%d,\"hold\":%d,\"en\":%d,\"hm\":%d,\"hg\":%d,\"hf\":%d,\"c\":%lu,\"sf\":%lu,\"m\":\"%s\",\"led\":[%u,%u,%u,%u,%u,%u,%u,%u,%u],"
    "\"mu\":[%d,%d,%lu,%u,%d,%d],\"mp\":[%u,%.1f,%.1f,%u,%u,%u,%u,%u,%u,%u],\"tk\":[%u,%.1f],\"dk\":[%.1f,%.1f],\"tc\":[%d,%d],\"rr\":\"%s\",\"lk\":%d,\"gd\":%d,\"de\":%lu,\"lm\":[%.0f,%.0f,%.0f,%.0f]}",
    posMm(), (float)strokeMm, paceHold ? 0.0f : (float)accelMm, testMode ? 1 : 0, softStop ? 1 : 0, paceHold ? 1 : 0, enabled ? 1 : 0, homed ? 1 : 0, homing ? 1 : 0, homeFailed ? 1 : 0,
    testCycles, slipFixes, lastMsg.c_str(), ledMode, ledUR, ledUG, ledUB, ledSpeed, ledBright, statR, statG, statB,
    musicOn ? 1 : 0, (int)(muLevel * 100), muBeats, muBpm, (int)(muEnv * 100), muIsQuiet ? 1 : 0,
    muSens, muDepthLo, muDepthHi, muPaceLo, muPaceHi, muMixD, muMixP, muQuiet, muLight, muSource,
    trackMode, trackTarget / STEPS_PER_MM, (float)duetLo, (float)duetHi, tcOn ? 1 : 0, tcInv ? 1 : 0, resetWhy(), locked() ? 1 : 0, guardOn ? 1 : 0, driftEvents, (float)limV, (float)limA, LIM_V_TOP, LIM_A_TOP);
}
// Commands, same words over WebSocket and /cmd?q=:  run | stop | off | home | set a=<accel> d=<mm> | led m= r= g= b= s= v=
float argF(const char* s, const char* key) { const char* p = strstr(s, key); return p ? atof(p + strlen(key)) : NAN; }
int argI(const char* s, const char* key) { const char* p = strstr(s, key); return p ? atoi(p + strlen(key)) : -1; }
const char* handleCmd(const char* q) {
  if (!strncmp(q, "run", 3)) return doRun();
  if (!strncmp(q, "stop", 4)) { doSoftStop(); return "ok"; }
  if (!strncmp(q, "halt", 4)) { doStop(); return "ok"; }
  if (!strncmp(q, "off", 3)) { setEnable(false); lastMsg = "motor off"; return "ok"; }
  if (!strncmp(q, "home", 4)) { if (busy && !homing) return "busy"; homeReq = true; lastMsg = "homing"; return "ok"; }
  if (!strncmp(q, "set", 3)) { setMotion(NAN, argF(q, "a="), argF(q, "d=")); return "ok"; }
  if (!strncmp(q, "music", 5)) {                             // Music has its own start: LISTEN runs the machine, music off eases it to a stop
    bool on = strstr(q, "on") != nullptr;
    if (on) {
      musicOn = true; muLeaving = false; muFeedMs = millis(); muEnv = 0; muDepthCur = 0; muS = 0.5f; muDiv = 2; lastMsg = "listening on the phone";
      if (trackMode || trackReq) { /* the follower is already running: Music takes it over */ }
      else {
        bool wasRiding = testMode; if (testMode) doStop();
        if (!wasRiding && busy && !homing) { musicOn = false; return "busy: wait or press STOP"; }
        speedMm = limV; if (homed && enabled) trackReq = true; else { trackAfterHome = true; homeReq = true; lastMsg = "homing, then music"; }
      }
    } else { if (musicOn) { musicOn = false; lastMsg = "music off"; if (trackMode || trackReq) muLeaving = true; } }
    return "ok";
  }
  if (!strncmp(q, "dset", 4)) {                              // Duet depth range
    float f;
    duetLo = 0;                                              // the range always starts at home (0.15): one Max depth
    if (!isnan(f = argF(q, "dh="))) duetHi = constrain(f, 5.0f, TRAVEL_MM);
    muDirty = millis() | 1; return "ok";
  }
  if (!strncmp(q, "lim", 3) && (q[3] == 0 || q[3] == ' ')) {   // machine limits: lim v=<mm/s> a=<mm/s2>
    float f;
    if (!isnan(f = argF(q, "v="))) { limV = constrain(f, 300.0f, LIM_V_TOP); prefs.putFloat("lv", limV); }
    if (!isnan(f = argF(q, "a="))) { limA = constrain(f, 3000.0f, LIM_A_TOP); prefs.putFloat("la", limA); }
    return "ok";
  }
  if (!strncmp(q, "mfeed", 5)) { muFeed(argI(q, " l="), argI(q, " b="), argI(q, " t="), argI(q, " bpm="), argI(q, " ph="), argI(q, " tr="), argI(q, " ac=")); return "ok"; }   // keys with a leading space so one can never match inside another
  if (!strncmp(q, "track", 5)) return doTrack(q);
  if (!strncmp(q, "guard", 5)) {                             // guard on|off: stop Ride and Music when no controller is around
    if (strstr(q, " on")) guardOn = true; else if (strstr(q, "off")) guardOn = false;
    int v = argI(q, "sim="); if (v >= 0) guardSim = v != 0;    // test aid: pretend nothing is connected
    prefs.putBool("gd", guardOn); lastCtlMs = millis(); lastMsg = guardOn ? "controller guard on" : "controller guard off"; return "ok";
  }
  if (!strncmp(q, "updwin", 6)) { updUntil = millis() + 300000UL; lastMsg = "firmware update allowed for 5 minutes"; return "ok"; }
  if (!strncmp(q, "tcode", 5)) {                             // tcode on|off [inv=0|1]
    if (strstr(q, " on")) tcOn = true; else if (strstr(q, "off")) tcOn = false;
    int v = argI(q, "inv="); if (v >= 0) tcInv = v != 0;
    prefs.putBool("tc", tcOn); prefs.putBool("tci", tcInv);
    lastMsg = tcOn ? "TCode on (UDP and TCP 8000, or this socket)" : "TCode off"; return "ok";
  }
  if ((q[0] == 'L' || q[0] == 'R' || q[0] == 'V' || q[0] == 'A' || q[0] == 'D') && q[1] && (isdigit((unsigned char)q[1]) || !strncmp(q, "DSTOP", 5))) { tcLine(q); return tcAnswer.length() ? tcAnswer.c_str() : "ok"; }
  if (!strncmp(q, "mset", 4)) {
    int v;
    if ((v = argI(q, "s=")) >= 0) muSens = constrain(v, 0, 100);
    if ((v = argI(q, "pl=")) >= 0) muPaceLo = constrain(v, 0, 100);
    if ((v = argI(q, "ph=")) >= 0) muPaceHi = constrain(v, 0, 100);
    if ((v = argI(q, "md=")) >= 0) muMixD = constrain(v, 0, 100);
    if ((v = argI(q, "mp=")) >= 0) muMixP = constrain(v, 0, 100);
    if ((v = argI(q, "q=")) >= 0) muQuiet = constrain(v, 0, 2);
    if ((v = argI(q, "lf=")) >= 0) muLight = constrain(v, 0, 2);
    if ((v = argI(q, "src=")) >= 0) { muSource = constrain(v, 0, 1); muEnv = 0; muInten = 0; muLevel = 0; }
    float f;
    if (!isnan(f = argF(q, "dl="))) muDepthLo = constrain(f, 5.0f, TRAVEL_MM);
    if (!isnan(f = argF(q, "dh="))) muDepthHi = constrain(f, 5.0f, TRAVEL_MM);
    muDirty = millis() | 1; return "ok";
  }
  if (!strncmp(q, "led", 3)) { ledSet(argI(q, "m="), argI(q, "r="), argI(q, "g="), argI(q, "b="), argI(q, "s="), argI(q, "v=")); return "ok"; }
  return "unknown command";
}
void wsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t len) {
  if (type == WStype_TEXT) {
    char q[160]; size_t n = min(len, sizeof(q) - 1); memcpy(q, payload, n); q[n] = 0;
    lastCtlMs = millis();
    if (!strncmp(q, "auth ", 5)) { bool okk = keyOk(String(q + 5)); if (num < WS_SLOTS) wsAuthed[num] = okk; if (okk) trustIp(ws.remoteIP(num)); ws.sendTXT(num, okk ? "auth ok" : "auth no"); return; }
    if (locked() && !(num < WS_SLOTS && wsAuthed[num]) && !isStopCmd(q)) { ws.sendTXT(num, "locked"); return; }
    const char* r = handleCmd(q);
    bool isTc = (q[0] == 'L' || q[0] == 'R' || q[0] == 'V' || q[0] == 'A' || q[0] == 'D') && q[1] && (isdigit((unsigned char)q[1]) || !strncmp(q, "DSTOP", 5));
    if (isTc) { if (strcmp(r, "ok")) ws.sendTXT(num, r); return; }
    if (strncmp(q, "mfeed", 5) && strncmp(q, "track p", 7) && strncmp(q, "track t", 7)) { char b[760]; wsJson(b, sizeof b); ws.broadcastTXT(b); }   // echo the new state (not for the 20 Hz music feed)
  } else if (type == WStype_CONNECTED) {
    if (num < WS_SLOTS) wsAuthed[num] = false;
    char b[760]; wsJson(b, sizeof b); ws.sendTXT(num, b);
  }
}

void ok() { server.send(200, "text/plain", "ok"); }
void no(const char* why) { lastMsg = why; server.send(200, "text/plain", why); }
void sendLogo() {
  server.setContentLength(strlen_P(LOGO_SVG_HEAD) + strlen_P(LOGO_CLOVER_D) + strlen_P(LOGO_SVG_MID) + strlen_P(LOGO_TEXT_D) + strlen_P(LOGO_SVG_TAIL));
  server.sendHeader("Cache-Control", "max-age=86400");
  server.send(200, "image/svg+xml", "");
  server.sendContent_P(LOGO_SVG_HEAD); server.sendContent_P(LOGO_CLOVER_D); server.sendContent_P(LOGO_SVG_MID);
  server.sendContent_P(LOGO_TEXT_D); server.sendContent_P(LOGO_SVG_TAIL);
}

const char* updWhy = ""; bool updDone = false;
void routesMain() {
  static const char* hk[] = { "Origin", "X-Clover-Key" }; server.collectHeaders(hk, 2);
  server.on("/", [] { server.send_P(200, "text/html", PAGE_APP); });
  server.on("/dev", [] { server.send_P(200, "text/html", PAGE_DEV); });
  server.on("/control", [] { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
  server.on("/logo.svg", sendLogo);
  server.on("/manifest.json", [] { server.send_P(200, "application/manifest+json", MANIFEST_JSON); });
  server.on("/sw.js", [] { server.sendHeader("Cache-Control", "no-cache"); server.send_P(200, "application/javascript", SW_JS); });
  server.on("/icon-192.png", [] { server.sendHeader("Cache-Control", "max-age=604800"); server.send_P(200, "image/png", (const char*)ICON192_PNG, ICON192_PNG_len); });
  server.on("/icon-512.png", [] { server.sendHeader("Cache-Control", "max-age=604800"); server.send_P(200, "image/png", (const char*)ICON512_PNG, ICON512_PNG_len); });
  server.on("/cmd", [] { String q = server.arg("q"); if (!isStopCmd(q.c_str()) && !gate()) return; lastCtlMs = millis(); server.send(200, "text/plain", handleCmd(q.c_str())); });
  server.on("/run", [] { if (!gate()) return; server.send(200, "text/plain", doRun()); });
  // the owner lock
  server.on("/auth/state", [] { String j = String("{\"locked\":") + (locked() ? "true" : "false") + ",\"ok\":" + (httpAuthed() ? "true" : "false") + "}"; server.send(200, "application/json", j); });
  server.on("/auth/login", HTTP_POST, [] {
    if (!originOk()) return server.send(403, "text/plain", "blocked");
    if (loginFails >= 5 && millis() - loginLockMs < 30000) return server.send(429, "text/plain", "too many tries: wait 30 seconds");
    if (locked() && hashPw(pwSalt, server.arg("p")) == pwHash) { loginFails = 0; trustIp(server.client().remoteIP()); server.send(200, "text/plain", newKey()); }
    else { loginFails++; loginLockMs = millis(); delay(400); server.send(401, "text/plain", "wrong password"); }
  });
  server.on("/auth/set", HTTP_POST, [] {      // first password, or a new one (needs a key or the old password)
    if (!originOk()) return server.send(403, "text/plain", "blocked");
    if (locked() && !httpAuthed() && hashPw(pwSalt, server.arg("o")) != pwHash) return server.send(401, "text/plain", "sign in first");
    String p = server.arg("p"); if (p.length() < 4) return server.send(400, "text/plain", "at least 4 characters");
    clearKeys(); pwSalt = randHex(8); pwHash = hashPw(pwSalt, p); prefs.putString("pws", pwSalt); prefs.putString("pwh", pwHash);
    lastMsg = "lock on"; server.send(200, "text/plain", newKey());
  });
  server.on("/auth/off", HTTP_POST, [] { if (!gate()) return; lockOff(); lastMsg = "lock off"; ok(); });
  server.on("/api/state", [] { server.send(200, "application/json", stateJson()); });
  server.on("/api/ws", [] { lastCtlMs = millis(); char b[760]; wsJson(b, sizeof b); server.send(200, "application/json", b); });
  server.on("/api/live", [] {
    char b[200];
    bool h = hallLatch || hallDetected(); hallLatch = false;
    float db = micDbHold, pk = micPeakHold; micDbHold = -120; micPeakHold = -120;
    snprintf(b, sizeof b, "{\"hall\":%s,\"hits\":%lu,\"mic_ok\":%s,\"mic_flat\":%s,\"mic_db\":%.1f,\"mic_peak_db\":%.1f}",
      h ? "true" : "false", hallHits, micOk ? "true" : "false", micFlat ? "true" : "false", db, pk);
    server.send(200, "application/json", b);
  });
  server.on("/stop", [] { doStop(); ok(); });
  server.on("/en", [] { if (!gate()) return; setEnable(true); homeReq = true; lastMsg = "enabled, homing"; ok(); });
  server.on("/home", [] { if (!gate()) return; if (busy && !homing) return no("busy: wait or press STOP"); homeReq = true; lastMsg = "homing"; ok(); });
  server.on("/dis", [] { if (!gate()) return; setEnable(false); lastMsg = "disabled, zero cleared"; ok(); });
  server.on("/set", [] { if (!gate()) return;
    setMotion(server.hasArg("speed") ? server.arg("speed").toFloat() : NAN,
              server.hasArg("accel") ? server.arg("accel").toFloat() : NAN,
              server.hasArg("stroke") ? server.arg("stroke").toFloat() : NAN);
    ok();
  });
  server.on("/jog", [] { if (!gate()) return;
    if (!enabled) return no("enable the driver first");
    if (busy) return no("busy: wait or press STOP");
    double mm = server.arg("mm").toDouble();
    if (fabs(mm) > 100.0001) return no("jog too large");
    double t = jogTargetMm + mm;
    jogTargetMm = t;
    reqTarget = lround(t * STEPS_PER_MM); reqPending = true;
    lastMsg = String("jog to ") + String(t, 2) + " mm"; ok();
  });
  server.on("/zero", [] { if (!gate()) return; if (busy) return no("busy"); posSteps = 0; jogTargetMm = 0; zeroed = true; lastMsg = "zero set"; ok(); });
  server.on("/invert", [] { if (!gate()) return; if (busy) return no("busy"); invertDir = !invertDir; prefs.putBool("invert", invertDir); lastMsg = "direction flipped"; ok(); });
  server.on("/test", [] { if (!gate()) return;
    if (!enabled) return no("enable the driver first");
    if (!zeroed) return no("set zero first");
    if (busy) return no("busy");
    testCycles = 0; testMode = true; lastMsg = "travel test"; ok();
  });
  server.on("/led", [] { if (!gate()) return;      // developer raw color: solid at full glow
    ledSet(LM_SOLID, constrain(server.arg("r").toInt(), 0, 255), constrain(server.arg("g").toInt(), 0, 255), constrain(server.arg("b").toInt(), 0, 255), -1, 100);
    ok();
  });
  server.on("/led/auto", [] { if (!gate()) return; ledSet(LM_STATUS, -1, -1, -1, -1, -1); ok(); });
  server.on("/led/set", [] { if (!gate()) return; ledSet(server.hasArg("m") ? server.arg("m").toInt() : -1, server.hasArg("r") ? server.arg("r").toInt() : -1,
    server.hasArg("g") ? server.arg("g").toInt() : -1, server.hasArg("b") ? server.arg("b").toInt() : -1,
    server.hasArg("s") ? server.arg("s").toInt() : -1, server.hasArg("v") ? server.arg("v").toInt() : -1); ok(); });
  server.on("/clover-extension.cmd", [] {   // Scene on a Windows computer: one download, open it, done
    server.sendHeader("Content-Disposition", "attachment; filename=\"install-cLOVER-extension.cmd\"");
    server.send_P(200, "application/octet-stream", (const char*)EXT_CMD, EXT_CMD_LEN); });
  server.on("/clover-extension.zip", [] {   // Scene on a Mac or Linux computer
    server.sendHeader("Content-Disposition", "attachment; filename=\"cLOVER-extension.zip\"");
    server.send_P(200, "application/zip", (const char*)EXT_ZIP, EXT_ZIP_LEN); });
  server.on("/rollback", HTTP_POST, [] {   // account menu: go back to the firmware that ran before the last update
    if (!gate()) return;
    if (moving()) return server.send(409, "text/plain", "stop cLOVER first");
    if (!esp_ota_check_rollback_is_possible()) return server.send(409, "text/plain", "there is no earlier version on this cLOVER");
    server.send(200, "text/plain", "going back, restarting"); delay(500); setEnable(false);
    esp_ota_mark_app_invalid_rollback_and_reboot();
  });
  server.on("/factory", HTTP_POST, [] { if (!gate()) return; setEnable(false); prefs.clear(); ok(); delay(500); ESP.restart(); });   // account menu: factory reset
  server.on("/forget", [] { if (!gate()) return; prefs.remove("ssid"); prefs.remove("pass"); ok(); delay(500); ESP.restart(); });
  server.on("/update", HTTP_POST,
    [] {
      bool good = updDone && !Update.hasError();
      if (!updDone) { server.send(409, "text/plain", updWhy); return; }
      server.send(200, "text/plain", good ? "update ok, restarting" : "update failed");
      delay(500); if (good) ESP.restart();
    },
    [] {
      HTTPUpload& up = server.upload();
      static bool refuse = false;
      if (up.status == UPLOAD_FILE_START) {
        updDone = false;
        bool allowed = originOk() && (httpAuthed() || (updUntil && (int32_t)(updUntil - millis()) > 0));
        refuse = !allowed || moving(); updWhy = !allowed ? "locked: sign in, or allow an update from the account menu" : "stop the machine first";
        if (!refuse) { setEnable(false); led(40, 0, 40); Update.begin(UPDATE_SIZE_UNKNOWN); }
      }
      else if (refuse) return;
      else if (up.status == UPLOAD_FILE_WRITE) Update.write(up.buf, up.currentSize);
      else if (up.status == UPLOAD_FILE_END) { Update.end(true); updDone = true; }
    });
}

void startSetupMode() {
  setupMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP("cLOVER setup");
  dns.start(53, "*", WiFi.softAPIP());
  server.on("/save", HTTP_POST, [] {
    prefs.putString("ssid", server.arg("s"));
    prefs.putString("pass", server.arg("p"));
    server.send(200, "text/html", "<body style='font-family:sans-serif'>Saved. Restarting and joining your Wi-Fi...</body>");
    delay(800); ESP.restart();
  });
  server.onNotFound([] { server.send_P(200, "text/html", PAGE_SETUP); });
  server.begin();
  led(0, 0, 40);
  Serial.println("Setup mode: join Wi-Fi 'cLOVER setup', then open 192.168.4.1");
}

bool joinWifi() {
  String ssid = prefs.getString("ssid", "");
  if (ssid == "") return false;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(ssid.c_str(), prefs.getString("pass", "").c_str());
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { led(30, 20, 0); delay(250); led(0, 0, 0); delay(250); }
  if (WiFi.status() == WL_CONNECTED) WiFi.setSleep(false);   // no modem sleep: steady command timing
  return WiFi.status() == WL_CONNECTED;
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n'); cmd.trim();
  if (cmd == "status") Serial.println(stateJson());
  else if (cmd == "forget") { prefs.remove("ssid"); prefs.remove("pass"); Serial.println("Wi-Fi forgotten"); delay(300); ESP.restart(); }
  else if (cmd == "stop") { doStop(); Serial.println("stop"); }
  else if (cmd == "unlock") { lockOff(); Serial.println("lock removed"); }
  else if (cmd == "dis") { setEnable(false); Serial.println("disabled"); }
}

// Web, WebSocket, OTA and serial: core 0
void netLoop(void*) {
  uint32_t lastEnCheck = 0, lastWs = 0;
  for (;;) {
    uint32_t now = millis();
    if (fwPending && now > 20000 && (setupMode || WiFi.status() == WL_CONNECTED)) fwKeep();   // it booted, homed or tried to, and the network side runs: keep it
    if (now - lastEnCheck > 100) {
      lastEnCheck = now;
      int want = enabled ? EN_ACTIVE : EN_IDLE;
      if (digitalRead(PIN_EN) != want) { enFixes++; pinMode(PIN_EN, OUTPUT); digitalWrite(PIN_EN, want); }
    }
    { // BOOT button held 5 s: remove the owner lock (the way back in when the password is lost; Wi-Fi and settings stay)
      static uint32_t bootDown = 0; if (digitalRead(0) == LOW) { if (!bootDown) bootDown = now | 1; else if (now - bootDown > 5000 && locked()) { lockOff(); lastMsg = "lock removed with the BOOT button"; led(40, 40, 40); } } else bootDown = 0;
    }
    if (setupMode) {   // a saved network that was only away (router restarting): keep trying it while nobody is using the hotspot
      static uint32_t lastTry = 0;
      if (prefs.getString("ssid", "") != "" && now - lastTry > 60000 && WiFi.softAPgetStationNum() == 0 && !moving()) {
        lastTry = now; WiFi.mode(WIFI_AP_STA); WiFi.begin(prefs.getString("ssid", "").c_str(), prefs.getString("pass", "").c_str());
        for (int i = 0; i < 24 && WiFi.status() != WL_CONNECTED; i++) { dns.processNextRequest(); server.handleClient(); delay(250); }
        if (WiFi.status() == WL_CONNECTED) { delay(200); ESP.restart(); }
        WiFi.disconnect(false); WiFi.mode(WIFI_AP);
      }
    }
    if (setupMode) dns.processNextRequest();
    else { if (!locked()) ArduinoOTA.handle(); ws.loop(); tcPoll(); }
    server.handleClient();
    handleSerial();
    if (!setupMode && now - lastWs >= 40) {   // 25 Hz: phone music bookkeeping and the live feed
      lastWs = now; muPhoneTick(now); musicGen(now);
      if (ws.connectedClients()) { if (!guardSim) lastCtlMs = now; char b[760]; wsJson(b, sizeof b); ws.broadcastTXT(b); }
      if (guardOn && (testMode || musicOn) && !softStop && now - lastCtlMs > GUARD_MS) { doSoftStop(); lastMsg = "no controller for 10 s: stopped"; }
    }
    if (motionDirty && now - motionDirty > 1500) { motionDirty = 0; saveMotionPrefs(); }   // settle before writing flash
    if (ledDirty && now - ledDirty > 1500) { ledDirty = 0; ledSavePrefs(); }
    if (muDirty && now - muDirty > 1500) { muDirty = 0; muSavePrefs(); }
    vTaskDelay(2);
  }
}

void setup() {
  pinMode(PIN_EN, OUTPUT); digitalWrite(PIN_EN, EN_IDLE);   // driver off first thing
  pinMode(PIN_STEP, OUTPUT); digitalWrite(PIN_STEP, LOW);
  pinMode(PIN_DIR, OUTPUT); digitalWrite(PIN_DIR, LOW);
  pinMode(PIN_HOME, INPUT); pinMode(0, INPUT_PULLUP);
  Serial.begin(115200);
  delay(300);
  Serial.println("\ncLOVER v" FW_VERSION);
  fwBootState(); if (fwPending) Serial.println("new firmware on trial");
  led(30, 20, 0);
  prefs.begin("clover", false);
  speedMm = prefs.getFloat("speed", 50);
  accelMm = prefs.getFloat("accel", 1000);
  strokeMm = constrain(prefs.getFloat("stroke", 200), 5, TRAVEL_MM);
  invertDir = prefs.getBool("invert", false);
  tcOn = prefs.getBool("tc", false); tcInv = prefs.getBool("tci", false);
  guardOn = prefs.getBool("gd", true); lockLoad();
  limV = constrain(prefs.getFloat("lv", 1200), 300.0f, LIM_V_TOP); limA = constrain(prefs.getFloat("la", 20000), 3000.0f, LIM_A_TOP);
  ledLoadPrefs(); muLoadPrefs();

  // Home straight away, before Wi-Fi (which can take seconds). Motion is on core 1 and needs nothing from the network.
  xTaskCreatePinnedToCore(hallTask, "hall", 2048, nullptr, 3, nullptr, 0);
  homeReq = true;
  xTaskCreatePinnedToCore(motionLoop, "motion", 4096, nullptr, 2, nullptr, 1);
  xTaskCreatePinnedToCore(ledTask, "led", 3072, nullptr, 1, nullptr, 0);

  if (joinWifi()) {
    Serial.print("Connected: http://"); Serial.print(HOSTNAME); Serial.print(".local  ("); Serial.print(WiFi.localIP()); Serial.println(")");
    MDNS.begin(HOSTNAME);
    MDNS.addService("http", "tcp", 80);
    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.onStart([] { setEnable(false); led(40, 0, 40); });
    if (!locked()) ArduinoOTA.begin();   // network flashing from the Arduino tools only while there is no lock; /update is the locked way
    routesMain();
    server.begin();
    ws.begin(); ws.onEvent(wsEvent);
    tcUdp.begin(8000); tcTcp.begin(); tcTcp.setNoDelay(true);
    led(0, 40, 0);
  } else {
    startSetupMode();
  }
  xTaskCreatePinnedToCore(netLoop, "net", 8192, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(micLoop, "mic", 6144, nullptr, 1, nullptr, 0);
}

void loop() {   // a new firmware that has not proven itself in 3 minutes (network task stuck) is given up: back to the previous one
  if (fwPending && millis() > 180000 && !moving()) { setEnable(false); esp_ota_mark_app_invalid_rollback_and_reboot(); }
  vTaskDelay(1000);
}

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

#include "secrets.h"
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

WebServer server(80);

const int MOISTURE_PIN = 34;
const int TRIG_PIN     = 5;
const int ECHO_PIN     = 18;
const int SERVO_PIN    = 19;
const int RELAY_PIN    = 23;

const int WATER_LEVEL_PIN = 35;

const int MOTOR_IN1 = 26;
const int MOTOR_IN2 = 27;
const int MOTOR_IN3 = 16;
const int MOTOR_IN4 = 17;

const int DRY_VALUE = 3175;
const int WET_VALUE = 1290;
const int MOISTURE_THRESHOLD = 25;

const int WATER_LEVEL_THRESHOLD = 1000;
const unsigned long WATER_LEVEL_INTERVAL = 1000;

const unsigned long DRIVE_TIME = 4000;
const unsigned long SERVO_PHASE_TIME = 8500;
const unsigned long SERVO_MOVE_TIME = 5000;
const unsigned long SERVO_RETRACT_AT = 7500;
const unsigned long CYCLE_DELAY = 1000;
const unsigned long DISTANCE_INTERVAL = 1000;
const unsigned long PUMP_ON_TIME = 1000;
const unsigned long PUMP_OFF_TIME = 6000;

const float STOP_DISTANCE_CM = 10.0;

const int SERVO_REST_ANGLE = 0;
const int SERVO_INSERT_ANGLE = 90;

const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;

Servo probeServo;

bool systemEnabled = true;
bool obstacleNear = false;
bool pumpOn = false;
bool probeInserted = false;
bool moistureValid = false;
bool distanceValid = false;
bool wateringRequested = false;

int moistureRaw = 0;
int moisturePercent = 0;
float distanceCm = -1;

int waterLevelRaw = 0;
bool waterLevelValid = false;
bool waterAvailable = false;
unsigned long lastWaterLevelRead = 0;

String statusMessage = "Starting system";

enum ProbeState {
  PROBE_RESTING,
  PROBE_INSERTING,
  PROBE_RETRACTING
};

ProbeState probeState = PROBE_RESTING;

unsigned long lastProbeCycle = 0;
unsigned long servoMoveStart = 0;
unsigned long lastDistanceRead = 0;
unsigned long pumpStart = 0;
unsigned long lastWatering = 0;

enum ChassisPhase {
  CHASSIS_DRIVING,
  CHASSIS_SERVO_PHASE,
  CHASSIS_DELAY
};

ChassisPhase chassisPhase = CHASSIS_DRIVING;
unsigned long chassisPhaseStart = 0;
bool chassisMoving = false;
bool moistureReadThisCycle = false;
bool servoRetractedThisCycle = false;
bool obstacleWasPausing = false;

bool stopOnEmptyTank = false;
bool tankWasEmpty = false;

void readMoisture();

void stopChassis() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(MOTOR_IN3, LOW);
  digitalWrite(MOTOR_IN4, LOW);
  chassisMoving = false;
}

void moveChassisForward() {

  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);

  digitalWrite(MOTOR_IN3, HIGH);
  digitalWrite(MOTOR_IN4, LOW);

  chassisMoving = true;
}

void beginChassisCycle() {
  chassisPhase = CHASSIS_DRIVING;
  chassisPhaseStart = millis();
  moistureReadThisCycle = false;
  servoRetractedThisCycle = false;
  probeInserted = false;
  probeState = PROBE_RESTING;
  probeServo.write(SERVO_REST_ANGLE);
  moveChassisForward();
}

void updateChassis() {
  unsigned long now = millis();
  unsigned long elapsed = now - chassisPhaseStart;

  if (chassisPhase == CHASSIS_DRIVING) {
    if (elapsed >= DRIVE_TIME) {
      stopChassis();
      probeServo.write(SERVO_INSERT_ANGLE);
      probeInserted = true;
      probeState = PROBE_INSERTING;
      chassisPhase = CHASSIS_SERVO_PHASE;
      chassisPhaseStart = now;
      moistureReadThisCycle = false;
      servoRetractedThisCycle = false;
      statusMessage = "Chassis stopped: soil probe working";
    }
    return;
  }

  if (chassisPhase == CHASSIS_SERVO_PHASE) {
    if (!moistureReadThisCycle && elapsed >= SERVO_MOVE_TIME) {
      readMoisture();
      moistureReadThisCycle = true;
    }

    if (!servoRetractedThisCycle && elapsed >= SERVO_RETRACT_AT) {
      probeServo.write(SERVO_REST_ANGLE);
      probeInserted = false;
      probeState = PROBE_RETRACTING;
      servoRetractedThisCycle = true;
    }

    if (elapsed >= SERVO_PHASE_TIME) {
      probeInserted = false;
      probeState = PROBE_RESTING;
      chassisPhase = CHASSIS_DELAY;
      chassisPhaseStart = now;
      statusMessage = "Probe cycle complete: 1-second pause";
    }
    return;
  }

  if (chassisPhase == CHASSIS_DELAY && elapsed >= CYCLE_DELAY) {
    chassisPhase = CHASSIS_DRIVING;
    chassisPhaseStart = now;
    moveChassisForward();
    statusMessage = "Rover moving forward";
  }
}

void pumpOff() {
  digitalWrite(RELAY_PIN, RELAY_OFF);
  pumpOn = false;
}

void startPump() {
  digitalWrite(RELAY_PIN, RELAY_ON);
  pumpOn = true;
  pumpStart = millis();
  lastWatering = millis();
  wateringRequested = false;
  statusMessage = "Watering dry soil";
}

void retractProbe() {
  probeServo.write(SERVO_REST_ANGLE);
  probeInserted = false;
  probeState = PROBE_RESTING;
}

void updateObstacle() {
  unsigned long now = millis();

  if (now - lastDistanceRead < DISTANCE_INTERVAL) {
    return;
  }

  lastDistanceRead = now;

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {

    distanceValid = false;
    distanceCm = -1;
    obstacleNear = false;
    return;
  }

  distanceCm = duration * 0.0343 / 2.0;
  distanceValid = true;
  obstacleNear = (distanceCm <= STOP_DISTANCE_CM);
}

void readMoisture() {
  long total = 0;

  for (int i = 0; i < 10; i++) {
    total += analogRead(MOISTURE_PIN);
  }

  moistureRaw = total / 10;

  moisturePercent = map(
    moistureRaw,
    DRY_VALUE,
    WET_VALUE,
    0,
    100
  );

  moisturePercent = constrain(moisturePercent, 0, 100);
  moistureValid = true;

  if (moisturePercent < MOISTURE_THRESHOLD) {
    wateringRequested = true;
    statusMessage = "Soil dry";
  } else {
    wateringRequested = false;
    statusMessage = "Soil moist enough";
  }
}

void readWaterLevel() {
  long total = 0;

  for (int i = 0; i < 10; i++) {
    total += analogRead(WATER_LEVEL_PIN);
    delay(2);
  }

  waterLevelRaw = total / 10;
  waterLevelValid = true;

  waterAvailable = (waterLevelRaw > WATER_LEVEL_THRESHOLD);
}

void updateWaterLevel() {
  unsigned long now = millis();

  if (now - lastWaterLevelRead >= WATER_LEVEL_INTERVAL) {
    lastWaterLevelRead = now;
    readWaterLevel();
  }
}

void setSystemPower(bool enabled) {
  systemEnabled = enabled;

  if (!systemEnabled) {
    pumpOff();
    stopChassis();
    wateringRequested = false;
    retractProbe();
    statusMessage = "System powered off";
  } else {
    beginChassisCycle();
    statusMessage = "System enabled: rover starting";
  }
}

void handleRoot() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#1d7a4c">
<title>Soil Rover | Smart Control</title>
<style>
:root{
  --bg:#f3f5f2; --card:#fff; --line:#e1e6df; --text:#17211b; --muted:#66736a;
  --green:#1d7a4c; --green-bg:#e3f3ea; --amber:#8a5a00; --amber-bg:#fff0cc;
  --red:#b3261e; --red-bg:#fde7e5; --blue:#2473b5; --track:#e8ece6;
}
@media(prefers-color-scheme:dark){
  :root{
    --bg:#0f1411; --card:#18201b; --line:#29342d; --text:#edf3ee; --muted:#98a79d;
    --green:#5fd39a; --green-bg:#173426; --amber:#f3c15c; --amber-bg:#382c10;
    --red:#ff8f87; --red-bg:#3d1c1a; --blue:#6cb8f2; --track:#29342d;
  }
}
*{box-sizing:border-box}
body{margin:0;padding:16px;background:var(--bg);color:var(--text);
  font-family:system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;
  -webkit-tap-highlight-color:transparent}
main{max-width:680px;margin:auto;display:grid;gap:12px;transition:opacity .3s}
main.stale .card:not(.hero){opacity:.5}
header{display:flex;justify-content:space-between;align-items:center;padding:4px 2px}
h1{font-size:21px;margin:0}
h2{font-size:12px;font-weight:600;color:var(--muted);margin:0 0 10px;
  text-transform:uppercase;letter-spacing:.06em}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:16px;min-width:0;
  transition:opacity .3s}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:12px}
.value{font-size:30px;font-weight:700;line-height:1.15;margin-bottom:8px}
.pill{display:inline-block;padding:5px 10px;border-radius:99px;font-size:12px;font-weight:600;
  background:var(--track);color:var(--muted);white-space:nowrap}
.pill.good{background:var(--green-bg);color:var(--green)}
.pill.warn{background:var(--amber-bg);color:var(--amber)}
.pill.bad{background:var(--red-bg);color:var(--red)}
.small{font-size:12px;color:var(--muted);margin:10px 0 0}

#alert{display:none;border-radius:14px;padding:12px 14px;font-weight:600;font-size:14px;
  background:var(--red-bg);color:var(--red);border:1px solid var(--red)}
#alert.warn{background:var(--amber-bg);color:var(--amber);border-color:var(--amber)}

.hero{display:flex;gap:14px;align-items:center;justify-content:space-between;flex-wrap:wrap}
.hero .state{display:flex;gap:12px;align-items:center;min-width:0}
.dot{width:14px;height:14px;border-radius:50%;background:var(--muted);flex:none}
.dot.good{background:var(--green);box-shadow:0 0 0 0 var(--green);animation:pulse 2s infinite}
.dot.bad{background:var(--red)}
.dot.warn{background:var(--amber)}
@keyframes pulse{70%{box-shadow:0 0 0 9px transparent}100%{box-shadow:0 0 0 0 transparent}}
.hero .value{margin:0;font-size:26px}
.hero p{margin:2px 0 0;color:var(--muted);font-size:14px}
button{min-height:48px;padding:0 22px;border-radius:12px;border:2px solid var(--green);
  background:var(--green);color:var(--card);font-family:inherit;font-size:15px;font-weight:700;cursor:pointer}
button.off{background:transparent;border-color:var(--red);color:var(--red)}
button:disabled{opacity:.5;cursor:wait}
@media(max-width:420px){button{width:100%}}

.bar{position:relative;height:10px;border-radius:8px;background:var(--track);margin-top:14px}
.fill{height:100%;width:0;border-radius:8px;background:var(--blue);transition:width .4s,background .3s}
.fill.warn{background:var(--amber)} .fill.good{background:var(--green)} .fill.bad{background:var(--red)}
.mark{position:absolute;top:-4px;width:2px;height:18px;background:var(--text);display:none}

.toggle{display:flex;justify-content:space-between;align-items:center;gap:14px}
.toggle b{font-size:16px}
.toggle .small{margin:4px 0 0}
button.sw{position:relative;flex:none;width:56px;min-height:0;height:32px;padding:0;border-radius:99px;
  border:0;background:var(--track)}
button.sw::after{content:"";position:absolute;top:4px;left:4px;width:24px;height:24px;border-radius:50%;
  background:var(--card);box-shadow:0 1px 3px rgba(0,0,0,.35);transition:transform .2s}
button.sw.on{background:var(--red)}
button.sw.on::after{transform:translateX(24px)}

.steps{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin:12px 0 0;padding:0;list-style:none}
.steps li{border-top:4px solid var(--track);padding-top:6px;font-size:12px;color:var(--muted);text-align:center}
.steps li.active{border-color:var(--green);color:var(--text);font-weight:700}
.steps.halt li.active{border-color:var(--red)}

.hw{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.hw div{background:var(--bg);border-radius:12px;padding:10px;text-align:center}
.hw span{display:block;font-size:11px;color:var(--muted);margin-bottom:4px}
.hw b{font-size:15px}

#log{list-style:none;margin:0;padding:0;font-size:14px}
#log li{display:flex;gap:10px;padding:8px 0;border-top:1px solid var(--line)}
#log li:first-child{border-top:0;padding-top:0;font-weight:600}
#log time{color:var(--muted);font-size:12px;flex:none;min-width:58px;padding-top:1px}
footer{text-align:center;color:var(--muted);font-size:12px;padding:4px}
</style>
</head>
<body>
<main id="app">
<header>
  <h1>&#127793; Soil Rover</h1>
  <span class="pill" id="link">Connecting</span>
</header>

<div id="alert" role="alert"></div>

<section class="card hero">
  <div class="state">
    <span class="dot" id="dot"></span>
    <div>
      <div class="value" id="system">Connecting</div>
      <p id="message" aria-live="polite">Connecting to ESP32...</p>
    </div>
  </div>
  <button id="powerBtn" onclick="togglePower()">Loading...</button>
</section>

<div class="grid">
  <section class="card">
    <h2>Soil moisture</h2>
    <div class="value" id="moisture">--</div>
    <span class="pill" id="soilState">Waiting</span>
    <div class="bar"><div class="fill" id="moistureBar"></div><div class="mark" id="mark"></div></div>
    <p class="small">Dry below <span id="threshold">--</span>% &middot; Raw <span id="raw">--</span></p>
  </section>

  <section class="card">
    <h2>Obstacle distance</h2>
    <div class="value" id="distance">--</div>
    <span class="pill" id="obstacleState">Checking</span>
    <div class="bar"><div class="fill" id="distBar"></div><div class="mark" id="distMark" style="display:block;left:10%"></div></div>
    <p class="small">Stops at 10 cm or closer &middot; bar scale 0&ndash;100 cm</p>
  </section>

  <section class="card">
    <h2>Water tank</h2>
    <div class="value" id="waterLevel">--</div>
    <span class="pill" id="waterState">Waiting</span>
    <p class="small">Raw reading: <span id="waterRaw">--</span></p>
  </section>
</div>

<section class="card">
  <h2>When the tank is empty</h2>
  <div class="toggle">
    <div>
      <b id="tankModeTitle">--</b>
      <p class="small" id="tankModeDetail">Loading...</p>
    </div>
    <button class="sw" id="tankSwitch" role="switch" aria-checked="false" aria-label="Stop rover when tank is empty" onclick="toggleTankMode()"></button>
  </div>
</section>

<section class="card">
  <h2>Rover cycle</h2>
  <span class="pill" id="chassisState">Standby</span>
  <p class="small" id="chassisDetail">Waiting for movement cycle</p>
  <ol class="steps" id="steps">
    <li id="step1">Drive</li>
    <li id="step2">Probe soil</li>
    <li id="step3">Pause</li>
  </ol>
</section>

<section class="card">
  <h2>Hardware</h2>
  <div class="hw">
    <div><span>Wheels</span><b id="chassis">--</b></div>
    <div><span>Soil probe</span><b id="probe">--</b></div>
    <div><span>Water pump</span><b id="pump">--</b></div>
  </div>
</section>

<section class="card">
  <h2>Recent events</h2>
  <ul id="log"><li><time>--:--:--</time><span>Waiting for readings</span></li></ul>
</section>

<footer>Local Wi-Fi control &middot; updated <span id="updated">never</span></footer>
</main>

<script>
const $ = id => document.getElementById(id);
function show(id, text, cls) {
  const e = $(id);
  text = String(text);
  if (e.textContent !== text) e.textContent = text;
  if (cls !== undefined) e.className = cls;
}

const PHASE = {
  'DRIVING':        ['Driving',        'Moving forward to the next sample point'],
  'SERVO WORK':     ['Probing soil',   'Stopped while the probe goes in, reads and retracts'],
  '1-SECOND DELAY': ['Short pause',    'Preparing for the next movement'],
  'POWER OFF':      ['Powered off',    'Chassis and pump disabled'],
  'OBSTACLE STOP':  ['Obstacle stop',  'Stopped: obstacle within 10 cm'],
  'TANK EMPTY':     ['Tank empty',     'Stopped until the tank is refilled']
};
const STEP_IDS = ['DRIVING', 'SERVO WORK', '1-SECOND DELAY'];

let lastMsg = '';
function logEvent(msg) {
  if (!msg || msg === lastMsg) return;
  lastMsg = msg;
  const log = $('log');
  const li = document.createElement('li');
  const t = document.createElement('time');
  t.textContent = new Date().toLocaleTimeString([], {hour12:false});
  const s = document.createElement('span');
  s.textContent = msg;
  li.append(t, s);
  log.insertBefore(li, log.firstChild);
  while (log.children.length > 6) log.removeChild(log.lastChild);
}

function setAlert(text, warn) {
  const a = $('alert');
  if (!text) { a.style.display = 'none'; return; }
  a.textContent = text;
  a.className = warn ? 'warn' : '';
  a.style.display = 'block';
}

async function refresh() {
  if (document.hidden) return;
  const ctl = new AbortController();
  const to = setTimeout(() => ctl.abort(), 2500);
  try {
    const r = await fetch('/data', {signal: ctl.signal, cache: 'no-store'});
    const d = await r.json();
    clearTimeout(to);
    $('app').classList.remove('stale');

    show('link', 'Connected', 'pill good');
    show('updated', new Date().toLocaleTimeString([], {hour12:false}));

    const tone = !d.enabled ? '' : d.obstacle ? 'bad' : 'good';
    show('system', !d.enabled ? 'Powered off' : d.obstacle ? 'Paused' : 'Running');
    $('dot').className = 'dot ' + tone;
    show('message',
      !d.enabled ? 'Automatic control disabled' :
      d.obstacle ? 'Obstacle detected within 10 cm' :
      'Automatic control active');
    show('powerBtn', d.enabled ? 'Turn system off' : 'Turn system on', d.enabled ? 'off' : '');

    if (d.enabled && d.obstacle) setAlert('Obstacle within 10 cm: rover and pump are paused.', false);
    else if (d.enabled && d.waterLevelValid && !d.waterAvailable && d.stopOnEmpty) setAlert('Water tank is empty: rover and pump are stopped until refilled.', false);
    else if (d.waterLevelValid && !d.waterAvailable) setAlert('Water tank is empty: pump is disabled until refilled.', true);
    else setAlert('');

    const sw = $('tankSwitch');
    sw.className = 'sw' + (d.stopOnEmpty ? ' on' : '');
    sw.setAttribute('aria-checked', d.stopOnEmpty ? 'true' : 'false');
    show('tankModeTitle', d.stopOnEmpty ? 'Stop rover' : 'Keep running');
    show('tankModeDetail', d.stopOnEmpty
      ? 'Whole rover stops until the tank is refilled.'
      : 'Rover keeps driving and probing; only the pump is blocked.');

    const dry = d.moisture < d.threshold;
    show('moisture', d.moistureValid ? d.moisture + '%' : '--');
    show('raw', d.moistureValid ? d.raw : '--');
    show('threshold', d.threshold);
    const mb = $('moistureBar');
    mb.style.width = d.moistureValid ? d.moisture + '%' : '0%';
    mb.className = 'fill ' + (!d.moistureValid ? '' : dry ? 'warn' : 'good');
    $('mark').style.left = d.threshold + '%';
    $('mark').style.display = 'block';
    show('soilState',
      !d.moistureValid ? 'Waiting for probe' : dry ? 'Dry soil' : 'Moist enough',
      'pill ' + (!d.moistureValid ? '' : dry ? 'warn' : 'good'));

    show('distance', d.distanceValid ? d.distance.toFixed(1) + ' cm' : '--');
    const db = $('distBar');
    db.style.width = d.distanceValid ? Math.min(100, Math.max(0, d.distance)) + '%' : '0%';
    db.className = 'fill ' + (d.obstacle ? 'bad' : d.distanceValid ? 'good' : '');
    show('obstacleState',
      d.obstacle ? 'Obstacle near' : d.distanceValid ? 'Path clear' : 'No echo',
      'pill ' + (d.obstacle ? 'bad' : d.distanceValid ? 'good' : 'warn'));

    show('waterLevel', d.waterLevelValid ? (d.waterAvailable ? 'Water OK' : 'Tank empty') : '--');
    show('waterRaw', d.waterLevelValid ? d.waterLevelRaw : '--');
    show('waterState',
      !d.waterLevelValid ? 'Waiting' : d.waterAvailable ? 'Water detected' : 'Low water',
      'pill ' + (!d.waterLevelValid ? '' : d.waterAvailable ? 'good' : 'bad'));

    const ph = PHASE[d.chassisPhase] || [d.chassisPhase, d.chassisDetail];
    show('chassisState', ph[0], 'pill ' + (!d.enabled ? '' : d.obstacle ? 'bad' : 'good'));
    show('chassisDetail', ph[1]);
    $('steps').className = 'steps' + (d.obstacle ? ' halt' : '');
    STEP_IDS.forEach((p, i) => {
      $('step' + (i + 1)).className = d.chassisPhase === p ? 'active' : '';
    });

    show('chassis', d.chassisMoving ? 'Moving' : 'Stopped');
    show('probe', d.probe ? 'Inserted' : 'Retracted');
    show('pump', d.pump ? 'Watering' : 'Off');

    logEvent(d.message);
  } catch (e) {
    clearTimeout(to);
    $('app').classList.add('stale');
    show('link', 'Reconnecting', 'pill warn');
    show('system', 'Reconnecting');
    $('dot').className = 'dot warn';
    show('message', 'Readings below may be out of date');
  }
}

async function togglePower() {
  const btn = $('powerBtn');
  btn.disabled = true;
  try {
    await fetch('/power', {method: 'POST'});
    await refresh();
  } catch (e) {}
  btn.disabled = false;
}

async function toggleTankMode() {
  const btn = $('tankSwitch');
  btn.disabled = true;
  try {
    await fetch('/tankmode', {method: 'POST'});
    await refresh();
  } catch (e) {}
  btn.disabled = false;
}

refresh();
setInterval(refresh, 1000);
document.addEventListener('visibilitychange', () => { if (!document.hidden) refresh(); });
</script>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", page);
}

void handleData() {
  String json = "{";

  json += "\"enabled\":" + String(systemEnabled ? "true" : "false") + ",";
  json += "\"obstacle\":" + String(obstacleNear ? "true" : "false") + ",";
  json += "\"pump\":" + String(pumpOn ? "true" : "false") + ",";
  json += "\"probe\":" + String(probeInserted ? "true" : "false") + ",";
  json += "\"moistureValid\":" + String(moistureValid ? "true" : "false") + ",";
  json += "\"distanceValid\":" + String(distanceValid ? "true" : "false") + ",";
  json += "\"moisture\":" + String(moisturePercent) + ",";
  json += "\"raw\":" + String(moistureRaw) + ",";
  json += "\"waterLevelRaw\":" + String(waterLevelRaw) + ",";
  json += "\"waterLevelValid\":" + String(waterLevelValid ? "true" : "false") + ",";
  json += "\"waterAvailable\":" + String(waterAvailable ? "true" : "false") + ",";
  json += "\"stopOnEmpty\":" + String(stopOnEmptyTank ? "true" : "false") + ",";
  json += "\"threshold\":" + String(MOISTURE_THRESHOLD) + ",";
  json += "\"distance\":" + String(distanceCm, 1) + ",";
  json += "\"chassisMoving\":" + String(chassisMoving ? "true" : "false") + ",";
  String phaseName = "DRIVING";
  String phaseDetail = "Moving forward for 4 seconds";
  if (chassisPhase == CHASSIS_SERVO_PHASE) {
    phaseName = "SERVO WORK";
    phaseDetail = "Stopped while probe operates for 5 seconds";
  } else if (chassisPhase == CHASSIS_DELAY) {
    phaseName = "1-SECOND DELAY";
    phaseDetail = "Preparing for next movement";
  }
  if (!systemEnabled) {
    phaseName = "POWER OFF";
    phaseDetail = "Chassis disabled";
  } else if (obstacleNear) {
    phaseName = "OBSTACLE STOP";
    phaseDetail = "Stopped: obstacle within 10 cm";
  } else if (stopOnEmptyTank && waterLevelValid && !waterAvailable) {
    phaseName = "TANK EMPTY";
    phaseDetail = "Stopped: water tank empty";
  }
  json += "\"chassisPhase\":\"" + phaseName + "\",";
  json += "\"chassisDetail\":\"" + phaseDetail + "\",";
  json += "\"message\":\"" + statusMessage + "\"";

  json += "}";

  server.send(200, "application/json", json);
}

void handlePower() {
  setSystemPower(!systemEnabled);

  server.send(200, "text/plain",
              systemEnabled ? "ON" : "OFF");
}

void handleTankMode() {
  stopOnEmptyTank = !stopOnEmptyTank;

  server.send(200, "text/plain",
              stopOnEmptyTank ? "STOP" : "RUN");
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(MOTOR_IN3, OUTPUT);
  pinMode(MOTOR_IN4, OUTPUT);
  stopChassis();

  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);

  probeServo.setPeriodHertz(50);
  probeServo.attach(SERVO_PIN, 500, 2400);
  probeServo.write(SERVO_REST_ANGLE);

  analogReadResolution(12);
  pinMode(WATER_LEVEL_PIN, INPUT);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/data", HTTP_GET, handleData);
  server.on("/power", HTTP_POST, handlePower);
  server.on("/tankmode", HTTP_POST, handleTankMode);
  server.begin();

  lastDistanceRead = millis() - DISTANCE_INTERVAL;
  lastWatering = millis() - PUMP_OFF_TIME;
  beginChassisCycle();

  Serial.println();
  Serial.println("Soil Rover ready");
  Serial.print("Connect to Wi-Fi: ");
  Serial.println(ssid);
  Serial.print("Dashboard: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();

  updateObstacle();
  updateWaterLevel();

  if (!systemEnabled) {
    pumpOff();
    stopChassis();
    if (probeState != PROBE_RESTING) {
      retractProbe();
    }
    server.handleClient();
    return;
  }

  if (obstacleNear) {
    stopChassis();
    obstacleWasPausing = true;
    pumpOff();
    wateringRequested = false;

    if (probeState != PROBE_RESTING) {
      retractProbe();
    }

    statusMessage = "Paused: obstacle within 10 cm";
    server.handleClient();
    return;
  }

  if (stopOnEmptyTank && waterLevelValid && !waterAvailable) {
    stopChassis();
    pumpOff();
    wateringRequested = false;
    tankWasEmpty = true;

    if (probeState != PROBE_RESTING) {
      retractProbe();
    }

    statusMessage = "Paused: water tank empty";
    server.handleClient();
    return;
  }

  if (tankWasEmpty) {
    tankWasEmpty = false;
    beginChassisCycle();
  }

  if (obstacleWasPausing) {
    obstacleWasPausing = false;
    beginChassisCycle();
  }

  unsigned long now = millis();

  updateChassis();

  if (pumpOn && now - pumpStart >= PUMP_ON_TIME) {
    pumpOff();
    statusMessage = "Watering pulse complete";
  }

  if (pumpOn && waterLevelValid && !waterAvailable) {
    pumpOff();
    statusMessage = "Tank empty: pump stopped";
  }

  if (wateringRequested &&
      waterLevelValid &&
      waterAvailable &&
      !pumpOn &&
      !chassisMoving &&
      chassisPhase == CHASSIS_DELAY &&
      now - lastWatering >= PUMP_OFF_TIME) {

    if (!obstacleNear) {
      startPump();
    }
  }

  server.handleClient();
}

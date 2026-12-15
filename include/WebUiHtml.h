#pragma once

#include <pgmspace.h>

static const char kWebUiHtml[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Dottie Gauge</title>
<style>
:root{--bg:#0b0e14;--card:#141a24;--border:#232c3d;--text:#e6edf7;--muted:#8896ab;--accent:#00e5ff;--warn:#ffd166;--danger:#ff4d6d;--ok:#2ce69b}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--text);padding:12px;max-width:540px;margin:0 auto;padding-bottom:36px}
header{display:flex;align-items:center;justify-content:space-between;margin-bottom:12px;padding:10px 14px;background:var(--card);border:1px solid var(--border);border-radius:14px}
.brand{display:flex;align-items:center;gap:10px}
.dot{width:12px;height:12px;border-radius:50%;background:var(--accent);box-shadow:0 0 10px var(--accent)}
h1{font-size:1.1rem;font-weight:700;letter-spacing:.3px}
.sub{font-size:.75rem;color:var(--muted)}
.pill{font-size:.72rem;font-weight:600;padding:4px 9px;border-radius:999px;background:#1d2636;border:1px solid var(--border);color:var(--accent)}
.tabs{display:grid;grid-template-columns:repeat(5,1fr);gap:6px;margin-bottom:12px}
.tab{background:var(--card);border:1px solid var(--border);color:var(--muted);padding:9px 4px;border-radius:10px;font-size:.8rem;font-weight:600;cursor:pointer;text-align:center}
.tab.active{background:rgba(0,229,255,.12);border-color:var(--accent);color:var(--accent)}
.panel{display:none;flex-direction:column;gap:10px}
.panel.active{display:flex}
.card{background:var(--card);border:1px solid var(--border);border-radius:14px;padding:13px}
.card h2{font-size:.85rem;text-transform:uppercase;letter-spacing:.8px;color:var(--muted);margin-bottom:10px}
.row{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:8px}
.row:last-child{margin-bottom:0}
.btn-grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
button{background:#1c2536;border:1px solid var(--border);color:var(--text);padding:11px 12px;border-radius:10px;font-size:.85rem;font-weight:600;cursor:pointer;transition:.15s}
button:active{transform:scale(.98)}
button.primary{background:var(--accent);color:#061018;border-color:var(--accent)}
button.danger{background:rgba(255,77,109,.15);border-color:var(--danger);color:#ff8fa3}
button.warn{background:rgba(255,209,102,.15);border-color:var(--warn);color:var(--warn)}
button.active-btn{background:rgba(0,229,255,.18);border-color:var(--accent);color:var(--accent)}
.badges{display:flex;flex-wrap:wrap;gap:6px}
.badge{font-size:.72rem;padding:4px 8px;border-radius:8px;background:#1a2230;border:1px solid var(--border);color:var(--muted)}
.badge.on{border-color:var(--ok);color:var(--ok);background:rgba(44,230,155,.1)}
.bar-wrap{margin-bottom:9px}
.bar-wrap:last-child{margin-bottom:0}
.bar-lbl{display:flex;justify-content:space-between;font-size:.78rem;margin-bottom:4px;color:var(--muted)}
.bar-lbl span:last-child{color:var(--text);font-variant-numeric:tabular-nums}
.bar-bg{height:8px;background:#0e131c;border-radius:6px;overflow:hidden;border:1px solid var(--border)}
.bar-fill{height:100%;width:0%;background:var(--accent);transition:width .12s linear}
label{font-size:.82rem;color:var(--text)}
.hint{font-size:.74rem;color:var(--muted);margin-top:4px;line-height:1.35}
input[type=range]{width:100%;accent-color:var(--accent)}
input[type=text],input[type=password],input[type=number],select{width:100%;background:#0e131c;border:1px solid var(--border);color:var(--text);padding:8px 10px;border-radius:8px;font-size:.85rem}
.field{margin-bottom:10px}
.field:last-child{margin-bottom:0}
.field-head{display:flex;justify-content:space-between;font-size:.8rem;margin-bottom:4px;color:var(--muted)}
.field-head b{color:var(--text)}
.chk{display:flex;align-items:center;justify-content:space-between;padding:6px 0}
input[type=checkbox]{width:18px;height:18px;accent-color:var(--accent)}
.prog-bg{height:10px;background:#0e131c;border-radius:8px;overflow:hidden;border:1px solid var(--border);margin:8px 0}
.prog-fill{height:100%;width:0%;background:var(--ok);transition:width .15s}
#toast{position:fixed;bottom:14px;left:50%;transform:translateX(-50%);background:#1c2536;border:1px solid var(--accent);color:var(--text);padding:9px 16px;border-radius:999px;font-size:.82rem;display:none;z-index:99;box-shadow:0 4px 18px rgba(0,0,0,.5)}
.pk-item{padding:8px 0;border-top:1px solid var(--border)}
.pk-top{display:flex;align-items:center;gap:10px}
.pk-thumb{width:52px;height:52px;border-radius:50%;object-fit:cover;background:#05080f;border:2px solid var(--border);flex-shrink:0;cursor:pointer}
.pk-acts{display:flex;gap:6px;flex-shrink:0}
.pk-acts button{padding:6px 10px;font-size:.75rem}
.pk-prev{display:none;margin-top:8px;padding:8px;background:#0e131c;border:1px solid var(--border);border-radius:10px}
.pk-prev.open{display:block}
.pk-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.pk-cell{display:flex;flex-direction:column;align-items:center;gap:3px}
.pk-cell img{width:64px;height:64px;border-radius:50%;object-fit:cover;background:#05080f;border:1px solid var(--border)}
.pk-cell span{font-size:.66rem;color:var(--muted);text-transform:capitalize}
</style>
</head>
<body>
<header>
  <div class="brand">
    <div class="dot"></div>
    <div>
      <h1>Dottie</h1>
      <div class="sub" id="hdrMood">Idle • Happy</div>
    </div>
  </div>
  <div class="pill" id="hdrState">DAY • 60 FPS</div>
</header>

<div class="tabs">
  <div class="tab active" onclick="showTab('dash',this)">Live</div>
  <div class="tab" onclick="showTab('sim',this)">Simulate</div>
  <div class="tab" onclick="showTab('cfg',this)">Settings</div>
  <div class="tab" onclick="showTab('gifs',this);loadGifs()">GIFs</div>
  <div class="tab" onclick="showTab('ota',this)">OTA</div>
</div>

<div id="dash" class="panel active">
  <div class="card">
    <h2>Quick Controls</h2>
    <div class="btn-grid">
      <button id="btnMode" onclick="toggleMode()">Mode: Companion</button>
      <button id="btnNight" onclick="toggleNight()">Theme: Day</button>
      <button id="btnFace" style="grid-column:1 / -1" onclick="toggleFace()">Face: Buddy</button>
    </div>
  </div>

  <div class="card">
    <h2>Live Telemetry</h2>
    <div class="bar-wrap">
      <div class="bar-lbl"><span>Longitudinal G</span><span id="valLon">0.00 G</span></div>
      <div class="bar-bg"><div class="bar-fill" id="barLon"></div></div>
    </div>
    <div class="bar-wrap">
      <div class="bar-lbl"><span>Lateral G</span><span id="valLat">0.00 G</span></div>
      <div class="bar-bg"><div class="bar-fill" id="barLat"></div></div>
    </div>
    <div class="bar-wrap">
      <div class="bar-lbl"><span>Speed</span><span id="valSpd">0 MPH</span></div>
      <div class="bar-bg"><div class="bar-fill" id="barSpd"></div></div>
    </div>
    <div class="bar-wrap">
      <div class="bar-lbl"><span>Mic Level</span><span id="valMic">0%</span></div>
      <div class="bar-bg"><div class="bar-fill" id="barMic"></div></div>
    </div>
  </div>

  <div class="card">
    <h2>Hardware &amp; System</h2>
    <div class="badges" style="margin-bottom:10px">
      <span class="badge" id="bImu">IMU</span>
      <span class="badge" id="bMic">MIC</span>
      <span class="badge" id="bGps">GPS</span>
      <span class="badge" id="bSd">SD</span>
      <span class="badge" id="bSim">SIM</span>
    </div>
    <div class="row"><span class="sub">FPS / Free Heap</span><span id="sysInfo" style="font-size:.82rem">--</span></div>
    <div class="row"><span class="sub">Internet Wi-Fi</span><span id="staInfo" style="font-size:.82rem">Not connected (AP only)</span></div>
  </div>
</div>

<div id="sim" class="panel">
  <div class="card">
    <h2>Desk Simulator</h2>
    <div class="btn-grid">
      <button class="danger" onclick="sim('brake')">Hard Brake</button>
      <button class="warn" onclick="sim('accel')">Hard Accel</button>
      <button onclick="sim('left')">Left Turn</button>
      <button onclick="sim('right')">Right Turn</button>
      <button class="primary" onclick="sim('dance')">Music Dance</button>
      <button class="primary" onclick="sim('chime')">Car Chime</button>
      <button class="danger" onclick="sim('scared')">Scared</button>
      <button class="warn" onclick="sim('surprised')">Surprised</button>
      <button style="grid-column:1 / -1" onclick="sim('clear')">Clear</button>
    </div>
    <div class="field" style="margin-top:10px">
      <div class="field-head"><span>Dance Style</span><b id="lblDanceSel">Dance 1</b></div>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:6px">
        <button id="btnD0" class="active-btn" style="padding:8px 4px;font-size:.76rem" onclick="pickDance(0)">Dance 1</button>
        <button id="btnD1" style="padding:8px 4px;font-size:.76rem" onclick="pickDance(1)">Dance 2</button>
        <button id="btnD2" style="padding:8px 4px;font-size:.76rem" onclick="pickDance(2)">Dance 3</button>
        <button id="btnD3" style="padding:8px 4px;font-size:.76rem" onclick="pickDance(3)">Random</button>
      </div>
    </div>
  </div>
  <div class="card">
    <h2>Simulated Speed</h2>
    <div class="field">
      <div class="field-head"><span>Target Speed</span><b id="simSpdLbl">0 MPH</b></div>
      <input type="range" id="simSpd" min="0" max="120" value="0" oninput="onSimSpeed(this.value)">
    </div>
    <div class="hint">Simulates GPS speed for Speedometer mode, High-Speed eyes, and Driving Chime (&ge;5 MPH).</div>
  </div>
</div>

<div id="cfg" class="panel">
  <div class="card">
    <h2>Display &amp; Theme</h2>
    <div class="field">
      <div class="field-head"><span>Face Style</span></div>
      <select id="cFace" onchange="patchConfig({faceStyle:Number(this.value)}, this.options[this.selectedIndex].text)">
        <option value="0">Classic (Dottie)</option>
        <option value="1">Anime (Sparkle)</option>
        <option value="3">Buddy (Minimal)</option>
        <option value="2">Custom GIF (Upload)</option>
      </select>
    </div>
    <div class="field">
      <div class="field-head"><span>Color Theme</span></div>
      <select id="cTheme" onchange="patchConfig({theme:Number(this.value)}, this.options[this.selectedIndex].text)">
        <option value="0">Cyber Cyan</option>
        <option value="1">JDM Red</option>
        <option value="2">Sakura Pink</option>
        <option value="3">Matrix Green</option>
        <option value="4">Amber</option>
        <option value="5">Custom Colors</option>
      </select>
    </div>
    <div class="field" id="customColorRow">
      <div class="field-head"><span>Custom Colors (Accent / Eyes)</span></div>
      <div class="btn-grid">
        <label class="row" style="background:#0e131c;border:1px solid var(--border);border-radius:8px;padding:6px 10px;margin:0">
          <span class="sub">Accent</span>
          <input type="color" id="cCustomAcc" value="#00e5ff" style="width:36px;height:26px;border:0;background:none;padding:0" oninput="cTheme.value='5';queuePatch({theme:5,customAccent:this.value},'Custom Accent')">
        </label>
        <label class="row" style="background:#0e131c;border:1px solid var(--border);border-radius:8px;padding:6px 10px;margin:0">
          <span class="sub">Eyes</span>
          <input type="color" id="cCustomEye" value="#ffffff" style="width:36px;height:26px;border:0;background:none;padding:0" oninput="cTheme.value='5';queuePatch({theme:5,customEye:this.value},'Custom Eyes')">
        </label>
      </div>
    </div>
    <div class="field">
      <div class="field-head"><span>Night Dimming</span></div>
      <select id="cDimMode" onchange="patchConfig({dimMode:Number(this.value)}, this.options[this.selectedIndex].text)">
        <option value="0">Manual</option>
        <option value="1">Auto-GPS Sunset</option>
      </select>
    </div>
    <div class="field">
      <div class="field-head"><span>Day Brightness</span><b id="lblDayBri">220</b></div>
      <input type="range" id="cDayBri" min="15" max="255" value="220" oninput="lblDayBri.textContent=this.value;queuePatch({dayBrightness:Number(this.value)})">
    </div>
    <div class="field">
      <div class="field-head"><span>Night Brightness</span><b id="lblNightBri">60</b></div>
      <input type="range" id="cNightBri" min="5" max="255" value="60" oninput="lblNightBri.textContent=this.value;queuePatch({nightBrightness:Number(this.value)})">
    </div>
    <div class="field">
      <div class="field-head"><span>Screen Rotation</span></div>
      <select id="cRot" onchange="patchConfig({rotation:Number(this.value)}, 'Rotation '+this.options[this.selectedIndex].text)">
        <option value="0">0° (Default)</option>
        <option value="1">90°</option>
        <option value="2">180°</option>
        <option value="3">270°</option>
      </select>
    </div>
    <div class="field">
      <div class="field-head"><span>Auto Screen-Off</span></div>
      <select id="cAutoOff" onchange="patchConfig({autoOffMinutes:Number(this.value)}, 'Auto Screen-Off: '+this.options[this.selectedIndex].text)">
        <option value="0">Off (Stay On)</option>
        <option value="2">2 min</option>
        <option value="5">5 min (Default)</option>
        <option value="10">10 min</option>
        <option value="15">15 min</option>
        <option value="30">30 min</option>
      </select>
    </div>
  </div>

  <div class="card">
    <h2>IMU &amp; Calibration</h2>
    <div class="field">
      <div class="field-head"><span>Brake Threshold (G)</span><b id="lblBrk">0.45</b></div>
      <input type="range" id="cBrk" min="0.15" max="2.50" step="0.05" value="0.45" oninput="lblBrk.textContent=Number(this.value).toFixed(2);queuePatch({brakeThresholdG:Number(this.value)})">
    </div>
    <div class="field">
      <div class="field-head"><span>Accel Threshold (G)</span><b id="lblAcc">0.40</b></div>
      <input type="range" id="cAcc" min="0.15" max="2.50" step="0.05" value="0.40" oninput="lblAcc.textContent=Number(this.value).toFixed(2);queuePatch({accelThresholdG:Number(this.value)})">
    </div>
    <div class="field">
      <div class="field-head"><span>Corner Threshold (G)</span><b id="lblCrn">0.45</b></div>
      <input type="range" id="cCrn" min="0.15" max="2.50" step="0.05" value="0.45" oninput="lblCrn.textContent=Number(this.value).toFixed(2);queuePatch({cornerThresholdG:Number(this.value)})">
    </div>
    <div class="chk"><label for="cFlipLon">Flip Longitudinal Axis</label><input type="checkbox" id="cFlipLon" onchange="patchConfig({flipLon:this.checked}, 'Flip Lon '+(this.checked?'On':'Off'))"></div>
    <div class="chk"><label for="cFlipLat">Flip Lateral Axis</label><input type="checkbox" id="cFlipLat" onchange="patchConfig({flipLat:this.checked}, 'Flip Lat '+(this.checked?'On':'Off'))"></div>
    <button style="width:100%;margin-top:8px" onclick="calibrateImu()">Zero / Calibrate IMU Now</button>
  </div>

  <div class="card">
    <h2>Audio, Mic &amp; GPS</h2>
    <div class="chk"><label for="cDance">Music Dance Mode</label><input type="checkbox" id="cDance" onchange="patchConfig({danceEnabled:this.checked}, 'Music Dance '+(this.checked?'On':'Off'))"></div>
    <div class="field">
      <div class="field-head"><span>Dance Style</span></div>
      <select id="cDanceStyle" onchange="patchConfig({danceStyle:Number(this.value)}, this.options[this.selectedIndex].text)">
        <option value="0">Dance 1 (5-Bar Equalizer)</option>
        <option value="1">Dance 2 (Head-Bob Groove)</option>
        <option value="2">Dance 3 (Beat-Pop Rave)</option>
        <option value="3">Random (Auto-Pick)</option>
      </select>
    </div>
    <div class="chk"><label for="cChime">Car Chime Reactions</label><input type="checkbox" id="cChime" onchange="patchConfig({chimeEnabled:this.checked}, 'Car Chime '+(this.checked?'On':'Off'))"></div>
    <div class="field">
      <div class="field-head"><span>Car Chime Pitch</span><b id="lblChimeHz">Auto (Any Car)</b></div>
      <div class="btn-grid">
        <button id="btnLearnChime" onclick="learnChime()">Learn Chime (4s)</button>
        <button onclick="resetChimeAuto()">Reset Auto</button>
      </div>
      <div class="hint">Auto detects any 750–3500 Hz repeating car chime. Tap Learn while your door/dash chime is ringing to lock onto your car's pitch.</div>
    </div>
    <div class="field">
      <div class="field-head"><span>Mic Sensitivity</span><b id="lblMic">1.0</b></div>
      <input type="range" id="cMicSens" min="0.2" max="3.0" step="0.1" value="1.0" oninput="lblMic.textContent=Number(this.value).toFixed(1);queuePatch({micSensitivity:Number(this.value)})">
    </div>
    <div class="field">
      <div class="field-head"><span>Speed Unit</span></div>
      <select id="cUnit" onchange="patchConfig({speedUnit:Number(this.value)}, this.options[this.selectedIndex].text)">
        <option value="0">MPH</option>
        <option value="1">KM/H</option>
      </select>
    </div>
    <div class="field">
      <div class="field-head"><span>Highway Threshold (KM/H)</span><b id="lblHwy">96.5</b></div>
      <input type="range" id="cHwy" min="30" max="250" step="1" value="96.5" oninput="lblHwy.textContent=this.value;queuePatch({highwayThresholdKmh:Number(this.value)})">
    </div>
    <div class="chk"><label for="cBuz">Buzzer Sound Effects</label><input type="checkbox" id="cBuz" onchange="patchConfig({buzzerEnabled:this.checked}, 'Buzzer '+(this.checked?'On':'Off'))"></div>
  </div>

  <div class="card">
    <h2>Dottie's Own Wi-Fi (AP)</h2>
    <div class="hint" style="margin-top:0;margin-bottom:10px">The <b>"Dottie"</b> Wi-Fi network your phone connects to directly at <code>192.168.4.1</code>. Works offline in your car with no internet.</div>
    <div class="chk"><label for="cApOpen">Keep Dottie Wi-Fi Open (No Password)</label><input type="checkbox" id="cApOpen"></div>
    <div class="field">
      <div class="field-head"><span>Dottie Wi-Fi Password (8–63 ASCII chars)</span></div>
      <input type="password" id="cApPass" maxlength="63" placeholder="Leave blank to keep current" oninput="if(this.value.length>0)cApOpen.checked=false">
    </div>
    <div class="hint">Set an 8+ character password before leaving Dottie permanently in your car. Changing this reboots Dottie.</div>
  </div>

  <div class="card">
    <h2>Internet Wi-Fi (Optional — Downloads &amp; OTA)</h2>
    <div class="hint" style="margin-top:0;margin-bottom:10px">Optional. Enter your <b>home 2.4 GHz Wi-Fi</b> or <b>phone Personal Hotspot</b> so Dottie can download GitHub Face Packs and OTA firmware updates. Leave blank to use Dottie offline.</div>
    <div class="field">
      <div class="field-head"><span>Home Wi-Fi / Phone Hotspot Name (SSID)</span></div>
      <input type="text" id="cStaSsid" maxlength="32" placeholder="e.g. MyHomeWiFi or Phone Hotspot (2.4 GHz)">
    </div>
    <div class="field">
      <div class="field-head"><span>Home Wi-Fi / Phone Hotspot Password</span></div>
      <input type="password" id="cStaPass" maxlength="64" placeholder="Password for the Wi-Fi above (blank = unchanged)">
    </div>
    <div class="hint">Must be <b>2.4 GHz</b> (ESP32 cannot join 5 GHz-only networks; on iPhone enable "Maximize Compatibility" in Personal Hotspot). Dottie's own "Dottie" Wi-Fi stays active at the same time — check the Live tab for its IP after saving.</div>
    <div class="field" style="margin-top:10px">
      <div class="field-head"><span>OTA Manifest URL</span></div>
      <input type="text" id="cOtaUrl" maxlength="128" placeholder="https://github.com/ETPN/Dottie/...">
    </div>
    <div class="hint">Leave default to check official ETPN/Dottie GitHub Releases.</div>
  </div>

  <button class="primary" style="width:100%;padding:13px" onclick="saveConfig()">Save Wi-Fi &amp; Security</button>
</div>

<div id="gifs" class="panel">
  <div class="card">
    <h2 id="gifHdr">Custom Anime GIFs</h2>
    <div class="bar-wrap">
      <div class="bar-lbl"><span>Storage Used</span><span id="gifSpace">-- / --</span></div>
      <div class="bar-bg"><div class="bar-fill" id="barGifSpace"></div></div>
    </div>
    <div class="field" style="margin-top:10px">
      <div class="field-head"><span>Active Face Pack</span><b id="lblActivePack">Local (/gifs)</b></div>
      <select id="selPack" onchange="selectPack(this.value)">
        <option value="">Local (/gifs)</option>
      </select>
    </div>
    <div class="row" style="margin-top:8px">
      <button style="flex:1" onclick="selectPack(selPack.value)">Activate Pack</button>
      <button class="danger" onclick="deleteActivePack()">Delete Pack</button>
    </div>
    <div class="hint">Square 120×120 or 240×240 GIFs under ~150 KB work best. Switch Face Style to <b>Custom GIF</b> on the Live tab to show them.</div>
  </div>
  <div class="card">
    <h2>GitHub Face Packs (ETPN/Dottie)</h2>
    <button class="primary" style="width:100%" onclick="browsePacks()">Browse GitHub Packs</button>
    <div id="ghPackList" class="sub" style="margin-top:8px">Optional: enter your home 2.4 GHz Wi-Fi or phone hotspot under Settings &rarr; Internet Wi-Fi to browse &amp; download face packs.</div>
  </div>
  <div class="card">
    <h2>Upload GIF to Reaction Slot</h2>
    <div class="field">
      <div class="field-head"><span>Reaction Slot</span></div>
      <select id="gifSlot">
        <option value="idle">idle (Default / Fallback)</option>
        <option value="happy">happy (Happy Mood)</option>
        <option value="brake">brake (Hard Brake)</option>
        <option value="accel">accel (Hard Accel / Highway)</option>
        <option value="corner">corner (Hard Cornering)</option>
        <option value="dance">dance (Music Beat)</option>
        <option value="scared">scared (Panic Stop)</option>
        <option value="surprised">surprised (Loud Noise)</option>
        <option value="chime">chime (Car Chime)</option>
      </select>
    </div>
    <div class="field">
      <input type="file" id="gifFile" accept=".gif,image/gif" style="width:100%;color:var(--muted)">
    </div>
    <div class="prog-bg"><div class="prog-fill" id="gifProg"></div></div>
    <div class="row">
      <span class="sub" id="gifStatus">Select a .gif file to upload</span>
      <button class="primary" onclick="uploadGif()">Upload GIF</button>
    </div>
  </div>
  <div class="card">
    <h2>Installed Slots</h2>
    <div id="gifSlotList" class="sub">Loading...</div>
  </div>
</div>

<div id="ota" class="panel">
  <div class="card">
    <h2>GitHub Releases OTA (ETPN/Dottie)</h2>
    <div class="row"><span class="sub">Installed</span><b id="otaCurVer" style="font-size:.82rem">--</b></div>
    <button class="primary" style="width:100%;margin-top:8px" onclick="checkOta()">Check GitHub Updates</button>
    <div class="hint" id="otaCheckMsg" style="margin-top:8px">Requires Internet Wi-Fi (home 2.4 GHz router or phone hotspot) in Settings.</div>
    <button id="btnInstallOta" class="warn" style="width:100%;margin-top:8px;display:none" onclick="installRemoteOta()">Download &amp; Install Update</button>
  </div>
  <div class="card">
    <h2>Local Firmware Update (.bin)</h2>
    <div class="field">
      <input type="file" id="otaFile" accept=".bin,application/octet-stream" style="width:100%;color:var(--muted)">
    </div>
    <div class="prog-bg"><div class="prog-fill" id="otaProg"></div></div>
    <div class="row">
      <span class="sub" id="otaStatus">Select firmware.bin from PlatformIO build</span>
      <button class="primary" onclick="uploadOta()">Upload</button>
    </div>
  </div>
</div>

<div id="toast"></div>

<script>
let curCfg = {};
let lastStatus = {};
let spdTimer = null;

function toast(msg) {
  const t = document.getElementById('toast');
  t.textContent = msg;
  t.style.display = 'block';
  clearTimeout(t._tm);
  t._tm = setTimeout(() => { t.style.display = 'none'; }, 2400);
}

function showTab(id, el) {
  document.querySelectorAll('.panel').forEach(p => p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
  document.getElementById(id).classList.add('active');
  el.classList.add('active');
}

function setBadge(id, on) {
  const el = document.getElementById(id);
  el.classList.toggle('on', !!on);
}

let polling = false;
let patchTm = null;

async function pollStatus() {
  if (polling) return;
  polling = true;
  try {
    const r = await fetch('/api/status');
    if (!r.ok) return;
    const s = await r.json();
    lastStatus = s;
    curCfg.mode = s.mode;
    curCfg.faceStyle = s.faceStyle;
    curCfg.danceStyle = s.danceStyle ?? curCfg.danceStyle ?? 0;
    curCfg.manualNight = !!s.manualNight;
    curCfg.dimMode = s.dimMode;
    syncDanceButtons(curCfg.danceStyle);
    document.getElementById('hdrMood').textContent = s.stateName + ' • ' + s.moodName;
    document.getElementById('hdrState').textContent = (s.screenOff ? 'SLEEP' : (s.isNight ? 'NIGHT' : 'DAY')) + ' • ' + s.fps + ' FPS';

    const btnMode = document.getElementById('btnMode');
    btnMode.textContent = 'Mode: ' + (s.mode === 1 ? 'Speedometer' : 'Companion');
    btnMode.classList.toggle('active-btn', s.mode === 1);

    const btnNight = document.getElementById('btnNight');
    btnNight.textContent = 'Theme: ' + (s.isNight ? 'Night' : 'Day');
    btnNight.classList.toggle('active-btn', !!s.isNight);

    const btnFace = document.getElementById('btnFace');
    const faceNames = ['Classic', 'Anime', 'Custom GIF', 'Buddy'];
    const fs = Number(s.faceStyle ?? 3);
    btnFace.textContent = 'Face: ' + (faceNames[fs] || 'Buddy');
    btnFace.classList.toggle('active-btn', fs > 0);

    document.getElementById('valLon').textContent = s.lonG.toFixed(2) + ' G';
    document.getElementById('barLon').style.width = Math.min(100, Math.abs(s.lonG) / 1.5 * 100) + '%';

    document.getElementById('valLat').textContent = s.latG.toFixed(2) + ' G';
    document.getElementById('barLat').style.width = Math.min(100, Math.abs(s.latG) / 1.5 * 100) + '%';

    const isKmh = (curCfg.speedUnit === 1);
    const spdVal = isKmh ? s.speedKmh : (s.speedKmh * 0.621371);
    document.getElementById('valSpd').textContent = Math.round(spdVal) + (isKmh ? ' KM/H' : ' MPH');
    document.getElementById('barSpd').style.width = Math.min(100, s.speedKmh / 200 * 100) + '%';

    document.getElementById('valMic').textContent = Math.round(s.micLevel * 100) + '%';
    document.getElementById('barMic').style.width = Math.min(100, s.micLevel * 100) + '%';

    setBadge('bImu', s.imuPresent);
    setBadge('bMic', s.micPresent);
    setBadge('bGps', s.gpsPresent);
    setBadge('bSd', s.sdPresent);
    setBadge('bSim', s.simActive);

    document.getElementById('sysInfo').textContent = (s.board ? (s.board + ' • ') : '') + s.fps + ' FPS • ' + Math.round(s.freeHeap / 1024) + ' KB';
    document.getElementById('staInfo').textContent = s.staConnected ? ('Connected (' + s.staIp + ')') : 'Not connected (AP only)';
    const otaCur = document.getElementById('otaCurVer');
    if (otaCur && s.fwVersion) {
      otaCur.textContent = 'v' + s.fwVersion + ' (' + (s.boardTarget || s.board || '') + ')';
    }
    const btnLearn = document.getElementById('btnLearnChime');
    if (btnLearn) {
      btnLearn.textContent = s.chimeLearning ? 'Listening...' : 'Learn Chime (4s)';
      btnLearn.classList.toggle('active-btn', !!s.chimeLearning);
    }
  } catch (e) {} finally {
    polling = false;
  }
}

async function loadConfig() {
  try {
    const r = await fetch('/api/config');
    if (!r.ok) return;
    curCfg = await r.json();
    document.getElementById('cFace').value = curCfg.faceStyle ?? 3;
    cTheme.value = curCfg.theme;
    cCustomAcc.value = curCfg.customAccent || '#00e5ff';
    cCustomEye.value = curCfg.customEye || '#ffffff';
    cDimMode.value = curCfg.dimMode;
    cDayBri.value = curCfg.dayBrightness; lblDayBri.textContent = curCfg.dayBrightness;
    cNightBri.value = curCfg.nightBrightness; lblNightBri.textContent = curCfg.nightBrightness;
    cRot.value = curCfg.rotation;
    document.getElementById('cAutoOff').value = curCfg.autoOffMinutes ?? 5;
    cBrk.value = curCfg.brakeThresholdG; lblBrk.textContent = Number(curCfg.brakeThresholdG).toFixed(2);
    cAcc.value = curCfg.accelThresholdG; lblAcc.textContent = Number(curCfg.accelThresholdG).toFixed(2);
    cCrn.value = curCfg.cornerThresholdG; lblCrn.textContent = Number(curCfg.cornerThresholdG).toFixed(2);
    cFlipLon.checked = !!curCfg.flipLon;
    cFlipLat.checked = !!curCfg.flipLat;
    cDance.checked = !!curCfg.danceEnabled;
    cDanceStyle.value = curCfg.danceStyle ?? 0;
    syncDanceButtons(cDanceStyle.value);
    cChime.checked = (curCfg.chimeEnabled !== false);
    const chz = Number(curCfg.chimeFreqHz || 0);
    lblChimeHz.textContent = chz > 0 ? (chz + ' Hz') : 'Auto (Any Car)';
    cMicSens.value = curCfg.micSensitivity; lblMic.textContent = Number(curCfg.micSensitivity).toFixed(1);
    cUnit.value = curCfg.speedUnit;
    cHwy.value = curCfg.highwayThresholdKmh; lblHwy.textContent = curCfg.highwayThresholdKmh;
    cBuz.checked = !!curCfg.buzzerEnabled;
    cApOpen.checked = !curCfg.apHasPass;
    cApPass.value = '';
    cStaSsid.value = curCfg.staSsid || '';
    cOtaUrl.value = curCfg.otaCheckUrl || '';
    syncSimSpeedUnit();
  } catch (e) {}
}

function syncSimSpeedUnit() {
  const isKmh = (curCfg.speedUnit === 1);
  simSpd.max = isKmh ? 200 : 120;
  if (Number(simSpd.value) > Number(simSpd.max)) {
    simSpd.value = simSpd.max;
  }
  simSpdLbl.textContent = simSpd.value + (isKmh ? ' KM/H' : ' MPH');
}

async function patchConfig(obj, msg) {
  try {
    const r = await fetch('/api/config', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify(obj)
    });
    const j = await r.json();
    if (j.ok) {
      if (j.rebooting) {
        toast('AP security updated — rebooting Dottie...');
        return;
      }
      await loadConfig();
      if (msg) toast(msg);
    } else {
      toast(j.error || 'Save failed');
    }
  } catch (e) {
    toast('Connection lost — retrying...');
  }
}

function queuePatch(obj, msg) {
  clearTimeout(patchTm);
  patchTm = setTimeout(() => patchConfig(obj, msg), 180);
}

function toggleMode() {
  const cur = (lastStatus.mode !== undefined) ? lastStatus.mode : (curCfg.mode || 0);
  const next = (cur === 1) ? 0 : 1;
  patchConfig({mode: next}, next === 1 ? 'Speedometer Mode' : 'Companion Mode');
}

function toggleNight() {
  const curNight = (lastStatus.isNight !== undefined) ? !!lastStatus.isNight : !!curCfg.manualNight;
  const next = !curNight;
  patchConfig({manualNight: next, dimMode: 0}, next ? 'Night Theme' : 'Day Theme');
}

function toggleFace() {
  const order = [3, 0, 1, 2];
  const cur = Number(lastStatus.faceStyle ?? curCfg.faceStyle ?? 3);
  const idx = order.indexOf(cur);
  const next = order[(idx >= 0 ? idx + 1 : 0) % order.length];
  const names = ['Classic Face', 'Anime Face', 'Custom GIF Face', 'Buddy Face'];
  patchConfig({faceStyle: next}, names[next]);
}

function saveConfig() {
  const payload = {
    faceStyle: Number(document.getElementById('cFace').value),
    theme: Number(cTheme.value),
    customAccent: cCustomAcc.value,
    customEye: cCustomEye.value,
    dimMode: Number(cDimMode.value),
    dayBrightness: Number(cDayBri.value),
    nightBrightness: Number(cNightBri.value),
    rotation: Number(cRot.value),
    autoOffMinutes: Number(document.getElementById('cAutoOff').value),
    brakeThresholdG: Number(cBrk.value),
    accelThresholdG: Number(cAcc.value),
    cornerThresholdG: Number(cCrn.value),
    flipLon: cFlipLon.checked,
    flipLat: cFlipLat.checked,
    danceEnabled: cDance.checked,
    danceStyle: Number(cDanceStyle.value),
    chimeEnabled: cChime.checked,
    micSensitivity: Number(cMicSens.value),
    speedUnit: Number(cUnit.value),
    highwayThresholdKmh: Number(cHwy.value),
    buzzerEnabled: cBuz.checked,
    staSsid: cStaSsid.value.trim(),
    otaCheckUrl: cOtaUrl.value.trim()
  };
  if (cApOpen.checked) {
    payload.apPass = '';
  } else if (cApPass.value.length > 0) {
    const ap = cApPass.value;
    if (ap.length < 8 || ap.length > 63 || !/^[\x20-\x7E]+$/.test(ap)) {
      toast('AP password must be 8–63 printable ASCII chars');
      return;
    }
    payload.apPass = ap;
  }
  if (cStaPass.value.length > 0) payload.staPass = cStaPass.value;
  patchConfig(payload, payload.staSsid ? 'Wi-Fi saved — connecting...' : 'Wi-Fi & security saved');
}

async function calibrateImu() {
  const r = await fetch('/api/calibrate', {method: 'POST'});
  const j = await r.json();
  toast(j.ok ? 'IMU calibrated!' : (j.error || 'Calibration failed'));
}

async function learnChime() {
  const r = await fetch('/api/chime/learn', {method: 'POST'});
  const j = await r.json();
  toast(j.ok ? 'Ring your car chime now (4s)...' : 'Failed to start learn');
  setTimeout(loadConfig, 4300);
}

function syncDanceButtons(val) {
  const ds = Number(val ?? 0);
  const names = ['Dance 1 (EQ)', 'Dance 2 (Groove)', 'Dance 3 (Rave)', 'Random'];
  for (let i = 0; i < 4; i++) {
    const b = document.getElementById('btnD' + i);
    if (b) b.classList.toggle('active-btn', ds === i);
  }
  const lbl = document.getElementById('lblDanceSel');
  if (lbl) lbl.textContent = names[ds] || 'Dance 1 (EQ)';
}

function pickDance(ds) {
  curCfg.danceStyle = ds;
  cDanceStyle.value = ds;
  syncDanceButtons(ds);
  sim('dance', {danceStyle: ds});
}

function resetChimeAuto() {
  patchConfig({chimeFreqHz: 0}, 'Chime pitch set to Auto');
}

async function sim(action, extra) {
  const body = Object.assign({action}, extra || {});
  await fetch('/api/simulate', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify(body)
  });
  if (action === 'clear') {
    simSpd.value = 0;
    syncSimSpeedUnit();
  }
  toast('Sim: ' + action);
}

function onSimSpeed(val) {
  const isKmh = (curCfg.speedUnit === 1);
  simSpdLbl.textContent = val + (isKmh ? ' KM/H' : ' MPH');
  clearTimeout(spdTimer);
  spdTimer = setTimeout(() => sim('speed', isKmh ? {speedKmh: Number(val)} : {speedMph: Number(val)}), 120);
}

function uploadOta() {
  const f = document.getElementById('otaFile').files[0];
  if (!f) { toast('Choose a .bin file first'); return; }
  const fd = new FormData();
  fd.append('firmware', f, f.name);
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota', true);
  xhr.upload.onprogress = e => {
    if (e.lengthComputable) {
      const pct = Math.round(e.loaded / e.total * 100);
      document.getElementById('otaProg').style.width = pct + '%';
      document.getElementById('otaStatus').textContent = 'Uploading ' + pct + '%';
    }
  };
  xhr.onload = () => {
    try {
      const j = JSON.parse(xhr.responseText);
      if (xhr.status === 200 && j.ok) {
        document.getElementById('otaStatus').textContent = 'Success! Rebooting Dottie...';
        toast('OTA complete, rebooting...');
        setTimeout(() => location.reload(), 6000);
      } else {
        document.getElementById('otaStatus').textContent = 'Error: ' + (j.error || 'Upload rejected');
      }
    } catch (e) {
      document.getElementById('otaStatus').textContent = 'Upload failed';
    }
  };
  xhr.onerror = () => { document.getElementById('otaStatus').textContent = 'Network error during upload'; };
  xhr.send(fd);
}

let pendingOtaUrl = '';

async function checkOta() {
  const msg = document.getElementById('otaCheckMsg');
  const btn = document.getElementById('btnInstallOta');
  btn.style.display = 'none';
  pendingOtaUrl = '';
  msg.textContent = 'Checking GitHub Releases...';
  try {
    const r = await fetch('/api/ota/check', {method: 'POST'});
    const j = await r.json();
    msg.textContent = j.message || JSON.stringify(j);
    if (j.updateAvailable && j.downloadUrl) {
      pendingOtaUrl = j.downloadUrl;
      btn.textContent = 'Download & Install v' + j.latestVersion;
      btn.style.display = 'block';
    }
  } catch (e) {
    msg.textContent = 'Check failed';
  }
}

async function installRemoteOta() {
  if (!pendingOtaUrl) return;
  const msg = document.getElementById('otaCheckMsg');
  const btn = document.getElementById('btnInstallOta');
  btn.disabled = true;
  msg.textContent = 'Streaming firmware from GitHub... Do not unplug!';
  try {
    const r = await fetch('/api/ota/install', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({url: pendingOtaUrl})
    });
    const j = await r.json();
    if (j.ok) {
      msg.textContent = j.message || 'Success! Rebooting...';
      toast('OTA complete, rebooting...');
      setTimeout(() => location.reload(), 6500);
    } else {
      msg.textContent = 'Error: ' + (j.error || 'Install failed');
      btn.disabled = false;
    }
  } catch (e) {
    msg.textContent = 'Network error during OTA';
    btn.disabled = false;
  }
}

function fmtBytes(b) {
  if (b >= 1073741824) return (b / 1073741824).toFixed(1) + ' GB';
  if (b >= 1048576) return (b / 1048576).toFixed(1) + ' MB';
  return Math.round(b / 1024) + ' KB';
}

async function loadGifs() {
  try {
    const r = await fetch('/api/gifs');
    if (!r.ok) return;
    const g = await r.json();
    document.getElementById('gifHdr').textContent = 'Custom Anime GIFs (' + (g.storage || 'LittleFS') + ')';
    const used = Number(g.usedBytes || 0);
    const tot = Math.max(1, Number(g.totalBytes || 1));
    document.getElementById('gifSpace').textContent = fmtBytes(used) + ' / ' + fmtBytes(tot);
    document.getElementById('barGifSpace').style.width = Math.min(100, Math.round(used / tot * 100)) + '%';

    const ap = g.activePack || '';
    document.getElementById('lblActivePack').textContent = ap || 'Local (/gifs)';
    const sel = document.getElementById('selPack');
    const packs = g.installedPacks || [];
    sel.innerHTML = '<option value="">Local (/gifs)</option>' +
      packs.map(p => `<option value="${p}">${p}</option>`).join('');
    sel.value = ap;

    const list = document.getElementById('gifSlotList');
    list.innerHTML = (g.slots || []).map(s => {
      const info = s.exists ? (Math.round(s.size / 1024) + ' KB') : 'Empty (fallback)';
      const delBtn = (s.exists && !ap) ? `<button class="danger" style="padding:5px 10px;font-size:.75rem" onclick="deleteGif('${s.name}')">Delete</button>` : '';
      return `<div class="row"><span><b>${s.name}</b> <span class="sub">(${info})</span></span>${delBtn}</div>`;
    }).join('');
  } catch (e) {}
}

async function selectPack(id) {
  const r = await fetch('/api/packs/select', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({id: id || ''})
  });
  const j = await r.json();
  if (j.ok) {
    toast(id ? ('Active pack: ' + id) : 'Active: Local (/gifs)');
    loadGifs();
  }
}

async function deleteActivePack() {
  const id = document.getElementById('selPack').value;
  if (!id) { toast('Select a downloaded pack first'); return; }
  const r = await fetch('/api/packs/delete', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({id})
  });
  const j = await r.json();
  if (j.ok) {
    toast('Deleted pack: ' + id);
    loadGifs();
  }
}

let packBaseUrl = '';
let packMap = {};
let usePackProxy = false;
let proxyQ = [];
let proxyBusy = false;

function packGifUrl(id, slot) {
  if (usePackProxy) {
    return '/api/packs/preview?id=' + encodeURIComponent(id) + '&slot=' + encodeURIComponent(slot);
  }
  return packBaseUrl + id + '/' + slot + '.gif';
}

function drainProxyQ() {
  if (proxyBusy || !proxyQ.length) return;
  proxyBusy = true;
  const item = proxyQ.shift();
  const done = () => { proxyBusy = false; drainProxyQ(); };
  item.img.onload = done;
  item.img.onerror = done;
  item.img.src = '/api/packs/preview?id=' + encodeURIComponent(item.id) + '&slot=' + encodeURIComponent(item.slot);
}

function packImgErr(img) {
  if (img.dataset.proxied) return;
  img.dataset.proxied = '1';
  usePackProxy = true;
  proxyQ.push({img, id: img.dataset.id, slot: img.dataset.slot});
  drainProxyQ();
}

function togglePackPreview(id) {
  const box = document.getElementById('pkPrev_' + id);
  const p = packMap[id];
  if (!box || !p) return;
  const open = box.classList.toggle('open');
  if (open && !box.dataset.loaded) {
    box.dataset.loaded = '1';
    const slots = (p.slots && p.slots.length) ? p.slots : ['idle','happy','brake','accel','corner','dance','scared','surprised','chime'];
    box.innerHTML = '<div class="pk-grid">' + slots.map(s =>
      `<div class="pk-cell"><img src="${packGifUrl(id, s)}" data-id="${id}" data-slot="${s}" loading="lazy" alt="${s}" onerror="packImgErr(this)"><span>${s}</span></div>`
    ).join('') + `</div><button class="primary" style="width:100%;margin-top:8px;padding:8px" onclick="installPack('${id}',packMap['${id}'].slots)">Download &amp; Install ${p.name}</button>`;
  }
}

async function browsePacks() {
  const el = document.getElementById('ghPackList');
  el.textContent = 'Fetching ETPN/Dottie packs...';
  try {
    const r = await fetch('/api/packs/list', {method: 'POST'});
    const j = await r.json();
    if (!j.ok) {
      el.textContent = j.error || 'Failed to load packs.';
      return;
    }
    const packs = j.packs || [];
    if (!packs.length) {
      el.textContent = 'No packs found in repository.';
      return;
    }
    packBaseUrl = j.baseUrl || 'https://raw.githubusercontent.com/ETPN/Dottie/main/packs/';
    packMap = {};
    proxyQ = [];
    el.innerHTML = packs.map(p => {
      packMap[p.id] = p;
      const tag = p.installed ? ' (Installed)' : '';
      return `<div class="pk-item">
        <div class="pk-top">
          <img class="pk-thumb" src="${packGifUrl(p.id, 'idle')}" data-id="${p.id}" data-slot="idle" loading="lazy" alt="${p.name}" onclick="togglePackPreview('${p.id}')" onerror="packImgErr(this)">
          <div style="flex:1;min-width:0"><b>${p.name}</b><span class="sub">${tag}</span><div class="hint" style="margin:2px 0 0">${p.desc || ''}</div></div>
          <div class="pk-acts">
            <button onclick="togglePackPreview('${p.id}')">Preview</button>
            <button class="primary" onclick="installPack('${p.id}',packMap['${p.id}'].slots)">Get</button>
          </div>
        </div>
        <div id="pkPrev_${p.id}" class="pk-prev"></div>
      </div>`;
    }).join('');
  } catch (e) {
    el.textContent = 'Network error loading packs.';
  }
}

async function installPack(id, slots) {
  toast('Downloading ' + id + '...');
  const el = document.getElementById('ghPackList');
  try {
    const r = await fetch('/api/packs/install', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({id, slots})
    });
    const j = await r.json();
    if (j.ok) {
      toast('Installed ' + id + ' (' + j.downloaded + ' GIFs)');
      loadConfig();
      loadGifs();
      browsePacks();
    } else {
      el.textContent = j.error || 'Pack install failed';
    }
  } catch (e) {
    toast('Pack download failed');
  }
}

function uploadGif() {
  const f = document.getElementById('gifFile').files[0];
  if (!f) { toast('Choose a .gif file first'); return; }
  const slot = document.getElementById('gifSlot').value;
  const fd = new FormData();
  fd.append('gif', f, f.name);
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/gifs/upload?slot=' + encodeURIComponent(slot), true);
  xhr.upload.onprogress = e => {
    if (e.lengthComputable) {
      const pct = Math.round(e.loaded / e.total * 100);
      document.getElementById('gifProg').style.width = pct + '%';
      document.getElementById('gifStatus').textContent = 'Uploading ' + pct + '%';
    }
  };
  xhr.onload = () => {
    try {
      const j = JSON.parse(xhr.responseText);
      if (xhr.status === 200 && j.ok) {
        document.getElementById('gifStatus').textContent = 'Saved to slot: ' + j.slot;
        toast('Uploaded ' + j.slot + '.gif');
        loadConfig();
        loadGifs();
      } else {
        document.getElementById('gifStatus').textContent = 'Error: ' + (j.error || 'Upload failed');
      }
    } catch (e) {
      document.getElementById('gifStatus').textContent = 'Upload failed';
    }
  };
  xhr.onerror = () => { document.getElementById('gifStatus').textContent = 'Network error'; };
  xhr.send(fd);
}

async function deleteGif(slot) {
  const r = await fetch('/api/gifs/delete', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({slot})
  });
  const j = await r.json();
  if (j.ok) {
    toast('Deleted ' + slot + '.gif');
    loadGifs();
  }
}

loadConfig().then(pollStatus);
setInterval(pollStatus, 400);
</script>
</body>
</html>
)rawliteral";

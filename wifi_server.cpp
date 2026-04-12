#include <WiFi.h>
#include <WebServer.h>
#include "wifi_server.h"
#include "input.h"
#include "globals.h"

const char ssid[] = "DZ-Wifi"; 
const char psk[] = "5d807b671b08c3d7a4771b2d66d21425d861f299a879d2a7161ab738d70103f2";

WebServer server(80);
String wifiIP = "";


void handleRoot() {
  static const char startHtml[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
  <title>Covox Arcade Start</title>
  <meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=0, viewport-fit=cover'>
  <link href="https://fonts.googleapis.com/css2?family=Press+Start+2P&display=swap" rel="stylesheet">
  <style>
    body {
      background-color: #111;
      color: #fff;
      font-family: 'Press Start 2P', cursive;
      text-align: center;
      margin: 0;
      padding: 0;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      min-height: 100vh;
      overflow-x: hidden;
    }
    h1 {
      margin-bottom: 50px;
      font-size: 36px;
      line-height: 1.5;
    }
    .covox { color: #b026ff; text-shadow: 4px 4px 0 #550080; } /* Paars */
    .arcade { color: #00ffff; text-shadow: 4px 4px 0 #008080; } /* Cyanish */
    .btn {
      display: block;
      margin: 15px auto;
      padding: 20px 10px;
      width: 85%;
      max-width: 320px;
      background: #222;
      border: 4px solid #fff;
      color: #fff;
      font-family: 'Press Start 2P', cursive;
      font-size: 14px;
      text-decoration: none;
      text-transform: uppercase;
      box-shadow: 4px 4px 0 #000;
      transition: transform 0.1s;
    }
    .btn:active {
      transform: translate(4px, 4px);
      box-shadow: 0 0 0 #000;
    }
    .btn-p1 { border-color: #ff3333; color: #ff3333; }
    .btn-p2 { border-color: #3333ff; color: #3333ff; }
    .btn-p3 { border-color: #33ff33; color: #33ff33; }
    .btn-p4 { border-color: #ffff33; color: #ffff33; }
    .btn-set { border-color: #aaaaaa; color: #aaaaaa; margin-top: 40px; }
  </style>
</head>
<body>
  <h1><span class="covox">COVOX</span><br><span class="arcade">ARCADE</span></h1>
  <a href="/controller?p=1" class="btn btn-p1">Join Player 1</a>
  <a href="/controller?p=2" class="btn btn-p2">Join Player 2</a>
  <a href="/controller?p=3" class="btn btn-p3">Join Player 3</a>
  <a href="/controller?p=4" class="btn btn-p4">Join Player 4</a>
  <a href="/settings" class="btn btn-set">Settings</a>
</body>
</html>
  )=====";
  server.send(200, "text/html", startHtml);
}

void handleSettings() {
  static const char settingsHtml[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
  <title>Covox Arcade Settings</title>
  <meta name='viewport' content='width=device-width, initial-scale=1.0'>
  <link href="https://fonts.googleapis.com/css2?family=Press+Start+2P&display=swap" rel="stylesheet">
  <style>
    body { background-color: #111; color: #fff; font-family: 'Press Start 2P', cursive; text-align: center; }
    h1 { color: #aaaaaa; margin-top: 40px; }
    p { line-height: 1.8; font-size: 12px; }
    .btn { display: inline-block; margin-top: 30px; padding: 15px 20px; border: 4px solid #fff; color: #fff; text-decoration: none; text-transform: uppercase; background: #222; }
  </style>
</head>
<body>
  <h1>Settings</h1>
  <p>Settings form coming soon...</p>
  <a href="/" class="btn">Back</a>
</body>
</html>
  )=====";
  server.send(200, "text/html", settingsHtml);
}

void handleController() {
  static const char html[] PROGMEM = R"=====(
  <!DOCTYPE html>
  <html><head><title>Arcade Controller</title>
  <meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=0, viewport-fit=cover'>
  <meta name='apple-mobile-web-app-capable' content='yes'>
  <meta name='apple-mobile-web-app-status-bar-style' content='black-translucent'>
  <style>
    body {
      margin: 0; padding: 0; background: #222;
      display: flex; justify-content: space-between; align-items: center;
      height: 100vh; width: 100vw; font-family: sans-serif;
      user-select: none; -webkit-user-select: none; touch-action: none; overflow: hidden;
      position: fixed;
    }
    .kbd-pad {
      display: grid;
      grid-template-areas: ". up ." "left down right";
      gap: 15px; margin-left: 60px;
    }
    .btn {
      width: 70px; height: 70px;
      background: #444; border: 2px solid #222; border-radius: 12px;
      color: white; font-size: 32px; display: flex; justify-content: center; align-items: center;
      box-shadow: inset 0 0 10px #666;
    }
    .btn:active, .btn.active { background: #777; }
    .up { grid-area: up; }
    .down { grid-area: down; }
    .left { grid-area: left; }
    .right { grid-area: right; }
    
    .slider-pad {
      display: none; align-items: center; justify-content: center;
      margin-left: 60px; height: 260px;
    }
    
    .actions { display: flex; flex-direction: column; align-items: center; margin-right: 60px; }
    .ab-row { display: flex; gap: 20px; margin-bottom: 20px; }
    .sys-row { display: flex; gap: 20px; }
    .action-btn {
      width: 75px; height: 75px; border-radius: 50%;
      border: 3px solid; color: white; font-weight: bold; font-size: 26px;
      display: flex; justify-content: center; align-items: center;
    }
    .action-btn:active, .action-btn.active { transform: translateY(6px); box-shadow: none !important; }
    .btn-a { background: #0A0; border-color: #0F0; box-shadow: 0 6px 0 #050; }
    .btn-a:active, .btn-a.active { background: #0C0; }
    .btn-b { background: #A00; border-color: #F00; box-shadow: 0 6px 0 #500; }
    .btn-b:active, .btn-b.active { background: #C00; }

    .sys-btn {
      width: 55px; height: 35px; border-radius: 10px;
      background: #555; border: 2px solid #777; color: white; font-size: 13px; font-weight: bold;
      display: flex; justify-content: center; align-items: center;
      box-shadow: 0 4px 0 #333;
    }
    .sys-btn:active, .sys-btn.active { transform: translateY(4px); box-shadow: none; background: #888; }
    .fs-btn { background: #00A; border-color: #00F; box-shadow: 0 4px 0 #005; }
    .fs-btn:active, .fs-btn.active { background: #33F; box-shadow: none; }
  </style></head>
  <body>
    <div class='kbd-pad' id='kpad'>
      <div class='btn up' onpointerdown="st('u',1,this)" onpointerup="st('u',0,this)" onpointerleave="st('u',0,this)">&#9650;&#xFE0E;</div>
      <div class='btn left' onpointerdown="st('l',1,this)" onpointerup="st('l',0,this)" onpointerleave="st('l',0,this)">&#9664;&#xFE0E;</div>
      <div class='btn down' onpointerdown="st('d',1,this)" onpointerup="st('d',0,this)" onpointerleave="st('d',0,this)">&#9660;&#xFE0E;</div>
      <div class='btn right' onpointerdown="st('r',1,this)" onpointerup="st('r',0,this)" onpointerleave="st('r',0,this)">&#9654;&#xFE0E;</div>
    </div>
    
    <div class='slider-pad' id='spad'>
      <div style='display:flex; flex-direction:column; gap:20px; margin-right:30px;'>
        <div class='btn' onpointerdown="st('u',1,this)" onpointerup="st('u',0,this)" onpointerleave="st('u',0,this)">&#9650;&#xFE0E;</div>
        <div class='btn' onpointerdown="st('d',1,this)" onpointerup="st('d',0,this)" onpointerleave="st('d',0,this)">&#9660;&#xFE0E;</div>
      </div>
      <div id='touch-slider' style='width:80px; height:260px; background:#444; border:2px solid #222; border-radius:40px; position:relative; touch-action:none; box-shadow:inset 0 0 15px #111;'>
        <div id='ts-thumb' style='width:80px; height:80px; background:#0A0; border-radius:50%; position:absolute; top:90px; left:-2px; pointer-events:none; box-shadow:0 4px 8px rgba(0,0,0,0.5); border:2px solid #0F0;'></div>
      </div>
    </div>
    
    <div class='actions'>
      <div class='ab-row'>
        <div style='display:flex;flex-direction:column;align-items:center;margin-top:25px;'>
          <div class='action-btn btn-a' onpointerdown="st('en',1,this)" onpointerup="st('en',0,this)" onpointerleave="st('en',0,this)">A</div>
          <span style='color:#ccc;margin-top:10px;'>ENTER</span>
        </div>
        <div style='display:flex;flex-direction:column;align-items:center;'>
          <div class='action-btn btn-b' onpointerdown="st('sp',1,this)" onpointerup="st('sp',0,this)" onpointerleave="st('sp',0,this)">B</div>
          <span style='color:#ccc;margin-top:10px;'>SPACE</span>
        </div>
      </div>
      <div class='sys-row'>
        <div class='sys-btn fs-btn' onclick="fs(this)">FULL</div>
        <div class='sys-btn' onpointerdown="st('es',1,this)" onpointerup="st('es',0,this)" onpointerleave="st('es',0,this)">ESC</div>
        <div class='sys-btn' onpointerdown="st('ct',1,this)" onpointerup="st('ct',0,this)" onpointerleave="st('ct',0,this)">CTRL</div>
      </div>
    </div>
    <script>
      const urlParams = new URLSearchParams(window.location.search);
      const pId = urlParams.get('p') || '1';
      
      function st(k, s, el){ 
          fetch('/input?p='+pId+'&k='+k+'&s='+s, {cache:'no-store'}); 
          if(el) { if(s) el.classList.add('active'); else el.classList.remove('active'); }
      }
      
      let thT = 0;
      function sl(v) {
          if(Date.now() - thT < 50) return;
          thT = Date.now();
          fetch('/slider?p='+pId+'&v='+v, {cache:'no-store'});
      }
      
      let ts = document.getElementById('touch-slider');
      let tsth = document.getElementById('ts-thumb');
      let isDragging = false;
      
      function updateThumb(y) {
          let rect = ts.getBoundingClientRect();
          let usable = rect.height - 80;
          let pos = y - rect.top - 40;
          if(pos < 0) pos = 0;
          if(pos > usable) pos = usable;
          tsth.style.top = pos + 'px';
          let val = 100 - Math.round((pos / usable) * 100);
          sl(val);
      }
      
      ts.addEventListener('pointerdown', (e) => {
          isDragging = true;
          ts.setPointerCapture(e.pointerId);
          updateThumb(e.clientY);
      });
      ts.addEventListener('pointermove', (e) => {
          if(isDragging) updateThumb(e.clientY);
      });
      ts.addEventListener('pointerup', (e) => {
          isDragging = false;
          ts.releasePointerCapture(e.pointerId);
      });
      ts.addEventListener('pointercancel', (e) => {
          isDragging = false;
          ts.releasePointerCapture(e.pointerId);
      });
      function setThumb(val) {
          let usable = 260 - 80;
          let pos = (100 - val) / 100 * usable;
          tsth.style.top = pos + 'px';
          sl(val);
      }

      let curState = -1;
      setInterval(()=>{
          fetch('/state', {cache:'no-store'}).then(r=>r.text()).then(t=>{
              let stId = parseInt(t);
              if(stId !== curState) {
                  curState = stId;
                  if(stId === 7) { 
                      document.getElementById('kpad').style.display='none';
                      document.getElementById('spad').style.display='flex';
                      setThumb(50);
                  } else {
                      document.getElementById('kpad').style.display='grid';
                      document.getElementById('spad').style.display='none';
                  }
              }
          }).catch(e=>{});
      }, 1000);

      function fs(el) {
          let doc = document.documentElement;
          if(doc.requestFullscreen) doc.requestFullscreen();
          else if(doc.webkitRequestFullscreen) doc.webkitRequestFullscreen();
          else if(doc.webkitEnterFullscreen) doc.webkitEnterFullscreen();
          if(screen.orientation && screen.orientation.lock) { screen.orientation.lock("landscape").catch(e=>{}); }
      }
      
      document.addEventListener('keydown', (e) => {
          if(e.repeat) return;
          let k = '';
          if(e.code==='ArrowUp') k='u';
          else if(e.code==='ArrowDown') k='d';
          else if(e.code==='ArrowLeft') k='l';
          else if(e.code==='ArrowRight') k='r';
          else if(e.code==='Enter' || e.key==='a' || e.key==='A') k='en';
          else if(e.code==='Space' || e.key==='b' || e.key==='B') k='sp';
          else if(e.code==='Escape') k='es';
          else if(e.code==='ControlLeft'||e.code==='ControlRight') k='ct';
          if(k) { e.preventDefault(); st(k, 1); }
      });
      
      document.addEventListener('keyup', (e) => {
          let k = '';
          if(e.code==='ArrowUp') k='u';
          else if(e.code==='ArrowDown') k='d';
          else if(e.code==='ArrowLeft') k='l';
          else if(e.code==='ArrowRight') k='r';
          else if(e.code==='Enter' || e.key==='a' || e.key==='A') k='en';
          else if(e.code==='Space' || e.key==='b' || e.key==='B') k='sp';
          else if(e.code==='Escape') k='es';
          else if(e.code==='ControlLeft'||e.code==='ControlRight') k='ct';
          if(k) { e.preventDefault(); st(k, 0); }
      });

      document.addEventListener("contextmenu", (e) => e.preventDefault());
      document.addEventListener("gesturestart", (e) => e.preventDefault());
      document.addEventListener("dblclick", (e) => e.preventDefault());
      document.addEventListener("touchmove", (e) => {
          if (e.target.tagName === 'INPUT') return;
          if (e.scale !== 1) e.preventDefault();
          e.preventDefault();
      }, { passive: false });
    </script>
  </body></html>
  )=====";
  server.send(200, "text/html", html);
}

void handleInput() {
  if (server.hasArg("k") && server.hasArg("s")) {
    int p = 0;
    if (server.hasArg("p")) p = server.arg("p").toInt() - 1;
    if (p < 0 || p > 3) p = 0;
    String k = server.arg("k");
    bool s = (server.arg("s") == "1");
    
    if (k == "u") inputStates[p].up = s;
    if (k == "d") inputStates[p].down = s;
    if (k == "l") inputStates[p].left = s;
    if (k == "r") inputStates[p].right = s;
    if (k == "sp") inputStates[p].space = s;
    if (k == "en") inputStates[p].enter = s;
    if (k == "ct") inputStates[p].ctrl = s;
    if (k == "es") inputStates[p].esc = s;
  }
  server.send(200, "text/plain", "ok");
}

void handleState() {
  server.send(200, "text/plain", String(currentState));
}

void handleSlider() {
  if (server.hasArg("v")) {
     int p = 0;
     if (server.hasArg("p")) p = server.arg("p").toInt() - 1;
     if (p < 0 || p > 3) p = 0;
     inputStates[p].sliderVal = server.arg("v").toInt(); 
  }
  server.send(200, "text/plain", "ok");
}

void setupWifiAndServer() {
  WiFi.setSleep(false);
  WiFi.begin(ssid, psk);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  wifiIP = WiFi.localIP().toString();
  Serial.println("");
  Serial.print("WiFi Connected! IP Address: ");
  Serial.println(wifiIP);
  server.on("/", handleRoot);
  server.on("/controller", handleController);
  server.on("/settings", handleSettings);
  server.on("/input", handleInput);
  server.on("/state", handleState);
  server.on("/slider", handleSlider);
  server.begin();
}

void handleClient() {
  server.handleClient();
}

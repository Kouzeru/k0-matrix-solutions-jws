#include <functional>
#include "matrix_device_defaults.h"
//#define ELEGANTOTA_USE_ASYNC_WEBSERVER 1

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <WiFiClient.h>
  #include <ESP8266mDNS.h>
  #include <WiFiUdp.h>
#elif defined(ESP32)
  #include <WiFi.h>
  #include <WiFiClient.h>
  //#include <WebServer.h>
#endif

//#include "InqPortal.h"
//InqPortal svr;

char webInstanceName[256] = "";
bool webInstanceUpdate = false;

//////////////////////////////////////////////////////
//
//


bool webUseRTC=false;
bool realtime_update=false;

#include <ESPAsyncWebServer.h>
#include <ESPAsyncTCP.h>
#include <ElegantOTA.h>
#include <ArduinoOTA.h>

/////////////////////////////////////////////////////////////////////{

const char* PARAM_INPUT_1 = "output";
const char* PARAM_INPUT_2 = "state";

String outputState(int output){
  if(digitalRead(output)){
    return "checked";
  }
  else {
    return "";
  }
}

const char time_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Time Management Interface</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            display: flex;
            flex-direction: column;
            align-items: center;
            margin: 20px;
        }
        .container {
            text-align: center;
        }
        .buttons, .textbox, .update {
            margin: 10px 0;
        }
        .buttons button {
            background-color: orange;
            border: none;
            color: black;
            padding: 15px 32px;
            text-align: center;
            text-decoration: none;
            display: inline-block;
            font-size: 16px;
            margin: 4px 2px;
            cursor: pointer;
        }
        .textbox input {
            background-color: lightgreen;
            border: 2px solid black;
            color: black;
            padding: 10px;
            font-size: 16px;
            text-align: center;
            width: 150px;
            margin: 4px 2px;
        }
        .update button {
            background-color: lightblue;
            border: none;
            color: black;
            padding: 15px 32px;
            text-align: center;
            text-decoration: none;
            display: inline-block;
            font-size: 16px;
            cursor: pointer;
        }
        .legend {
            margin-top: 20px;
            text-align: left;
        }
        .legend div {
            margin: 5px 0;
        }
        .legend .box {
            display: inline-block;
            width: 20px;
            height: 20px;
            margin-right: 10px;
        }
        .legend .orange { background-color: orange; }
        .legend .lightgreen { background-color: lightgreen; }
        .legend .lightblue { background-color: lightblue; }
    </style>
</head>
<body>
    <nav>
      <a href="/">Home</a> | 
      <a href="./remote">Remote Control</a> | 
      <a href="./time">Time Settings</a>
    </nav>
    <div class="container">
        <div class="buttons">
            <button onclick="getTimeFromHost()">Get time from host</button>
            <button onclick="getTimeFromDevice()">Get time from device</button>
            <button onclick="getTimeFromNTP()">Get time from NTP</button>
        </div>
        <div class="textbox">
            <label for="date">Date:</label>
            <input type="text" id="date" value="5 / 21 / 2024">
        </div>
        <div class="textbox">
            <label for="time">Time:</label>
            <input type="text" id="time" value="9:26:30">
        </div>
        <div id="status">
            status is here received from esp8266 server
        </div>
        <div class="update">
            <button onclick="updateDateTimeToHost()">Update date time to host</button>
        </div>
    </div>

    <div class="legend">
        <div><div class="box orange"></div>Orange boxes are buttons to download time information</div>
        <div><div class="box lightgreen"></div>Green boxes are textboxes to allow edit time information</div>
        <div><div class="box lightblue"></div>Blue box is button to upload time information in text box</div>
    </div>

    <script>
        window.onload = function() {
            fetch(`/action?isitusingRTC`, { method: 'GET' })
                .then(response => response.text())
                .then(result => {
                  document.getElementById('status').innerHTML = result;
                })
                .catch(error => console.log('Failed to get rtc info: ' + error));
        }

        function getTimeFromHost() {
            // Implement the function to get time from host
            var xhr = new XMLHttpRequest();
            xhr.open("GET", "/action?gettime", true);
            xhr.onreadystatechange = function() {
              if (xhr.readyState === 4 && xhr.status === 200) {
                const date = new Date();
                const timestamp = parseInt(xhr.responseText)*1000;
                const timeoffset = date.getTimezoneOffset()/60*1000;
                const adjustedTime = new Date(timestamp+timeoffset*3600);
                updateDateTimeFields(adjustedTime);
              }
            };
            xhr.send();
        }

        function getTimeFromDevice() {
            const now = new Date();
            updateDateTimeFields(now);
        }

        async function getTimeFromNTP() {
            const ntpTime = await fetchNTPTime();
            if (ntpTime) {
                const adjustedTime = new Date(ntpTime.getTime());// + timezoneOffset * 3600000);
                updateDateTimeFields(adjustedTime);
            } else {
                alert('Failed to get time from NTP.');
            }
        }

        function updateDateTimeFields(dateTime) {
            const date = `${dateTime.getMonth() + 1} / ${dateTime.getDate()} / ${dateTime.getFullYear()}`;
            const time = `${dateTime.getHours()}:${dateTime.getMinutes()}:${dateTime.getSeconds()}`;
            document.getElementById('date').value = date;
            document.getElementById('time').value = time;
        }

        function updateDateTimeToHost() {
            const dateInput = document.getElementById('date').value;
            const timeInput = document.getElementById('time').value;
            const dateTimeString = `${dateInput} ${timeInput}`;
            const now = new Date(dateTimeString);
            const epochTime = Math.floor(now.getTime() / 1000 - now.getTimezoneOffset()/60*3600 );

            fetch(`/action?settime=${epochTime}`, { method: 'GET' })
              .then(response => response.text())
              .then(result => {
                console.log('Time updated successfully: ' + result);
              })
              .catch(error => console.log('Failed to update time: ' + error));
        }

        async function fetchNTPTime() {
            // Simulating NTP fetch; in a real scenario, this would require a server-side component
            try {
                const response = await fetch('https://worldtimeapi.org/api/timezone/etc/utc');
                const data = await response.json();
                return new Date(data.utc_datetime);
            } catch (error) {
                console.error('Error fetching NTP time:', error);
                return null;
            }
        }
    </script>
</body>
</html>

)rawliteral";

const char test_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <title>ESP Web Server</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <link rel="icon" href="data:,">
  <style>
    html {font-family: Arial; display: inline-block; text-align: center;}
    h2 {font-size: 3.0rem;}
    p {font-size: 3.0rem;}
    body {max-width: 600px; margin:0px auto; padding-bottom: 25px;}
    .switch {position: relative; display: inline-block; width: 120px; height: 68px} 
    .switch input {display: none}
    .slider {position: absolute; top: 0; left: 0; right: 0; bottom: 0; background-color: #ccc; border-radius: 6px}
    .slider:before {position: absolute; content: ""; height: 52px; width: 52px; left: 8px; bottom: 8px; background-color: #fff; -webkit-transition: .4s; transition: .4s; border-radius: 3px}
    input:checked+.slider {background-color: #b30000}
    input:checked+.slider:before {-webkit-transform: translateX(52px); -ms-transform: translateX(52px); transform: translateX(52px)}
  </style>
</head>
<body>
  <h2>ESP Web Server</h2>
  %BUTTONPLACEHOLDER%
  <script>function toggleCheckbox(element) {
    var xhr = new XMLHttpRequest();
    if(element.checked){ xhr.open("GET", "/refresh?output="+element.id+"&state=1", true); }
    else { xhr.open("GET", "/refresh?output="+element.id+"&state=0", true); }
    xhr.send();
  }
  </script>
</body>
</html>
)rawliteral";

const char remote_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP8266 Button Control</title>
  <style>
    body {
      display: flex;
      justify-content: center;
      align-items: center;
      height: 100vh;
      flex-direction: column;
      font-family: Arial, sans-serif;
    }
    .button-container {
      margin: 10px;
    }
    .button {
      display: flex;
      justify-content: center;
      align-items: center;
      width: 100px;
      height: 100px;
      border: 2px solid black;
      font-size: 2em;
      cursor: pointer;
      text-align: center;
      user-select: none;
    }
  </style>
</head>
<body>
  <nav>
    <a href="/">Home</a> | 
    <a href="./remote">Remote Control</a> | 
    <a href="./time">Time Settings</a>
  </nav>
  <h1>Remote Control</h1>
  <br>
  <div class="button-container">
    <div class="button" 
    onmousedown="sendRequest_m(this,'3','1')" 
    ontouchstart="sendRequest_t(this,'3','1')" 
    onmouseup="sendRequest_m(this,'3','2')"
    ontouchend="sendRequest_t(this,'3','2')"
    >^</div>
  </div>
  <div class="button-container">
    <div class="button" 
    onmousedown="sendRequest_m(this,'2','1')" 
    ontouchstart="sendRequest_t(this,'2','1')" 
    onmouseup="sendRequest_m(this,'2','2')"
    ontouchend="sendRequest_t(this,'2','2')"
    >v</div>
  </div>
  <div class="button-container">
    <div class="button" 
    onmousedown="sendRequest_m(this,'1','1')" 
    ontouchstart="sendRequest_t(this,'1','1')" 
    onmouseup="sendRequest_m(this,'1','2')"
    ontouchend="sendRequest_t(this,'1','2')"
    >OK</div>
  </div>
  <div id="feedback"></div>
  <br>
  <a href="./remote">Go to Remote Control with Display</a>

  <script>
    window.onload = function() {
        const now = new Date();
        const epochTime = Math.floor(now.getTime() / 1000 - now.getTimezoneOffset()/60*3600); 

        fetch(`/action?settime=${epochTime}`, { method: 'GET' })
            .then(response => response.text())
            .then(result => {
              console.log('Time updated successfully: ' + result);
            })
            .catch(error => console.log('Failed to update time: ' + error));
    }

    var buttonPressEvent;
    var lastAction;
    function sendRequest(div, action, state) {
      if(lastAction != action+state){
        clearInterval(buttonPressEvent);
        var fun =_=>fetch("/action?button=" + action + "&state=" + state)
          .then(response => response.text())
          .then(text => { div.style.borderColor = (text == "press") ? "#888":"#000"; })
          .catch(error => { div.style.borderColor = "red"; });
        if ( state == "1"){
          div.style.backgroundColor = "#888";
          lastMillis = Date.now();
          buttonPressEvent = setInterval((_=>(Date.now()-lastMillis<500?0:fun())), 100);
        }else{
          div.style.backgroundColor = "#fff";
        }
        fun();
        lastAction = action+state;
      }
    }

    var touchHandled = false;
    function sendRequest_m(div, action, state){
      if (!touchHandled) sendRequest(div, action, state);
    }
    
    function sendRequest_t(div, action, state){
      touchHandled = true;
      sendRequest(div, action, state);
    }
  </script>
</body>
</html>
)rawliteral";

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Display Matrix Remote Control</title>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <style>
    body {
      font-family: Arial, sans-serif;
      background-color: #000;
      color: #fff;
      text-align: center;
      margin: 0;
      padding: 0;
    }
    h1 {
      margin: 20px 0;
    }
    #canvasContainer {
      border: 4px outset #888;
      display: inline-block;
    }
    #displayCanvas {
      background-color: #000;
      width: 100%; /* Use full width on mobile */
      max-width: 1280px; /* Scale up by 10 for visibility */
      height: 160px;
      /*width: auto;*/
      image-rendering: pixelated;
      display: block;
      margin: 0 auto;
    }
    .button-container {
      margin: 20px 0;
      justify-content: center;
      align-items: center;
      text-align: center;
      display: inline-block;
    }
    .control-button {
      margin: 10px;
      /*cursor: pointer;*/
      background-color: #888;
      border: 2px solid #fff;
      color: #fff;
      user-select: none;
      width: 60px;
      height: 60px;
      font-size: 2em;
      display : block;
    }
    #status {
      margin-top: 20px;
    }
    /* Responsive Design */
    @media (max-width: 600px) {
      .control-button {
        margin: 5px;
        display: inline-block;
        border: 2px solid white;
        
        width: 80px;
        height: 80px;
        font-size: 2em;
      }
      h1 {
        font-size: 20px;
      }
      #canvasContainer {
        height: auto; /* Maintain aspect ratio */
        width: 90%;
        max-width: 320px;
        margin-bottom: 20px;
        /* comment this back */
        /*display : inline-block;*/
      }
    }
  </style>
</head>
<body>
  <nav>
    <a href="/">Home</a> | 
    <a href="./remote">Remote Control</a> | 
    <a href="./time">Time Settings</a>
  </nav>
  <h1>Display Matrix Remote Control</h1>
  <div id="canvasContainer">
    <canvas id="displayCanvas" width="128" height="16"></canvas>
  </div>
  <div class="button-container">
    <!--
    <button class="control-button" id="leftButton">&lt;</button>
    <button class="control-button" id="rightButton">&gt;</button>
    <button class="control-button" id="middleButton">M</button>
    -->
    <button class="control-button" id="leftButton">+</button>
    <button class="control-button" id="rightButton">-</button>
    <button class="control-button" id="middleButton">&times;</button>
  </div>
  <div style="margin-top:12px;">
    <button id="btnTransport" style="background:#222;color:#0f0;border:1px solid #0f0;padding:6px 12px;font-weight:bold;cursor:pointer;">
      STREAM: WS (BINARY)
    </button>
  </div>
  <div id="status">status is here received from esp8266 server</div>
  <br>
  <a href="/">Toggle diag</a>
  <br>
  <div id="diag" style="display:none">
    <span id="lbl-size">size: 0 B</span><div class="bar-bg"><div id="bar-size" class="bar-fill"></div></div><span id="pct-size">0%</span>
    <span id="lbl-raw">raw: 0 px</span><div class="bar-bg"><div id="bar-raw" class="bar-fill"></div></div><span id="pct-raw">0%</span>
    <span id="lbl-run">run: 0 px</span><div class="bar-bg"><div id="bar-run" class="bar-fill"></div></div><span id="pct-run">0%</span>
    <span id="lbl-5bp">5bp: 0 px</span><div class="bar-bg"><div id="bar-5bp" class="bar-fill"></div></div><span id="pct-5bp">0%</span>
    <span id="lbl-3bp">3bp: 0 px</span><div class="bar-bg"><div id="bar-3bp" class="bar-fill"></div></div><span id="pct-3bp">0%</span>
    <span id="lbl-2bp">2bp: 0 px</span><div class="bar-bg"><div id="bar-2bp" class="bar-fill"></div></div><span id="pct-2bp">0%</span>
    <span id="lbl-1bp">1bp: 0 px</span><div class="bar-bg"><div id="bar-1bp" class="bar-fill"></div></div><span id="pct-1bp">0%</span>
  </div>
  
  <script>
    const leftButton = document.getElementById('leftButton');
    const rightButton = document.getElementById('rightButton');
    const middleButton = document.getElementById('middleButton');
    const statusDiv = document.getElementById('status');
    const displayCanvas = document.getElementById('displayCanvas');
    const ctx = displayCanvas.getContext('2d');

    /*
    function sendAction(action, state) {
      fetch(`/action`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify({ action: action, state: state }),
      });
    }
    */

    function attachButtonEvents(btn, action) {
      let touchHandled = false;

      // Touch Start
      btn.addEventListener('touchstart', (e) => {
        e.preventDefault(); // Prevents synthesized mouse events from firing
        touchHandled = true;
        sendAction(btn, action, '1');
      }, { passive: false });

      // Touch End
      btn.addEventListener('touchend', (e) => {
        e.preventDefault();
        sendAction(btn, action, '2');
      }, { passive: false });

      // Mouse Down (desktop)
      btn.addEventListener('mousedown', (e) => {
        if (touchHandled) return; // Skip if triggered via touch
        sendAction(btn, action, '1');
      });

      // Mouse Up (desktop)
      btn.addEventListener('mouseup', (e) => {
        if (touchHandled) {
          touchHandled = false; // Reset flag for next interaction
          return;
        }
        sendAction(btn, action, '2');
      });
    }

    // Attach to control buttons
    attachButtonEvents(leftButton, '3');
    attachButtonEvents(rightButton, '2');
    attachButtonEvents(middleButton, '1');

    var buttonPressEvent;
    var lastAction;
    var lastMillis = Date.now();
    function sendAction(div, action, state) {
      if(lastAction != action+state){
        clearInterval(buttonPressEvent);
        var fun =_=>fetch("/action?button=" + action + "&state=" + state)
          .then(response => response.text())
          .then(text => {
            if (text == "press") { 
              div.style.borderColor = "#888";
            }
            if (text == "release") { 
              div.style.borderColor = "#fff";
            }
          })
          .catch(error => {
              div.style.borderColor = "red";
          });
        if ( state == "1"){
          div.style.backgroundColor = "#444";
          lastMillis = Date.now();
          buttonPressEvent = setInterval((_=>(Date.now()-lastMillis<500?0:fun())), 100);
        }else{
          div.style.backgroundColor = "#888";
        }
        fun();
        lastAction = action+state;
      }
    }

    // Open persistent connection
    const imageData = ctx.createImageData(displayCanvas.width, displayCanvas.height);

    function decodeV2Frame(rxBytes) {
      const data = imageData.data;
      const totalPixels = displayCanvas.width * displayCanvas.height;

      const absCache = new Uint16Array(16);
      const deltaCache = new Uint16Array(16);
      let deltaMask = 0;
      let channelMask = 0x03;
      let additiveMode = false;
      let lastPixel = 0;
      let lastDelta = 0;
      let p = 0, i = 0;

      const readVLQ = () => {
        let val = 0;
        while (i < rxBytes.length) {
          const b = rxBytes[i++];
          val = (val << 7) | (b & 0x7F);
          if ((b & 0x80) === 0) break;
        }
        return val;
      };

      const packDelta = (px, prev) =>
        ((((px >> 8) - (prev >> 8)) & 0xFF) << 8) | (((px & 0xFF) - (prev & 0xFF)) & 0xFF);

      const applyDelta = (prev, del) =>
        ((((prev >> 8) + (del >> 8)) & 0xFF) << 8) | (((prev & 0xFF) + (del & 0xFF)) & 0xFF);

      const pushPixel = (streamPx) => {
        if (p < totalPixels) {
          const idx = p << 2;
          if (channelMask & 1) {
            const r = (streamPx >> 8) & 0xFF;
            data[idx + 0] = additiveMode ? ((data[idx + 0] + r) & 0xFF) : r;
          }
          if (channelMask & 2) {
            const g = streamPx & 0xFF;
            data[idx + 1] = additiveMode ? ((data[idx + 1] + g) & 0xFF) : g;
          }
          data[idx + 2] = 0;
          data[idx + 3] = 255;
        }
        lastPixel = streamPx;
        p++;
      };

      const insertBoth = (streamPx) => {
        const del = packDelta(streamPx, lastPixel);
        for (let j = 15; j > 0; j--) {
          absCache[j] = absCache[j - 1];
          deltaCache[j] = deltaCache[j - 1];
        }
        absCache[0] = streamPx;
        deltaCache[0] = del;
        lastDelta = del;
        pushPixel(streamPx);
      };

      const touch = (arr, off) => {
        const val = arr[off];
        for (let j = off; j > 0; j--) arr[j] = arr[j - 1];
        arr[0] = val;
        return val;
      };

      const decodeTier = (tier, off) => {
        if ((deltaMask >> tier) & 1) {
          const d = touch(deltaCache, off);
          const px = applyDelta(lastPixel, d);
          lastDelta = d;
          pushPixel(px);
        } else {
          const px = touch(absCache, off);
          lastDelta = packDelta(px, lastPixel);
          pushPixel(px);
        }
      };

      const runPixels = (count) => {
        for (let j = 0; j < count && p < totalPixels; j++) {
          if (deltaMask & 1) pushPixel(applyDelta(lastPixel, lastDelta));
          else { lastDelta = 0; pushPixel(lastPixel); }
        }
      };

      while (i < rxBytes.length) {
        const ctrl = rxBytes[i++];
        if (ctrl === 0x00) {
          const cmd = rxBytes[i++];
          if (cmd === 0x04) additiveMode = false;
          else if (cmd === 0x05) additiveMode = true;
          else if (cmd >= 0x08 && cmd <= 0x0B) channelMask = cmd & 0x03;
          else if (cmd >= 0x20 && cmd <= 0x23) deltaMask &= ~(1 << (cmd - 0x20));
          else if (cmd >= 0x30 && cmd <= 0x33) deltaMask |= (1 << (cmd - 0x30));
          else if (cmd === 0x80) p = Math.min(totalPixels, p + readVLQ());
          else if (cmd === 0x81) p = Math.max(0, p - readVLQ());
          else if (cmd === 0x82) p = Math.min(totalPixels, readVLQ());
          else if (cmd >= 0x89 && cmd <= 0x8B) {
            const ch = cmd & 0x03;
            const count = readVLQ();
            for (let k = 0; k < count && p < totalPixels; k++) {
              if (ch === 1) insertBoth((rxBytes[i++] << 8) | (lastPixel & 0xFF));
              else if (ch === 2) insertBoth((lastPixel & 0xFF00) | rxBytes[i++]);
              else insertBoth((rxBytes[i++] << 8) | rxBytes[i++]);
            }
          }
        } else if (ctrl === 0x01) {
          insertBoth((rxBytes[i++] << 8) | (lastPixel & 0xFF));
        } else if (ctrl === 0x02) {
          insertBoth((lastPixel & 0xFF00) | rxBytes[i++]);
        } else if (ctrl === 0x03) {
          insertBoth((rxBytes[i++] << 8) | rxBytes[i++]);
        } else if (ctrl < 0x10) {
          runPixels(ctrl);
        } else if (ctrl < 0x20) {
          let acc = ctrl & 0x0F;
          while (i < rxBytes.length) {
            const b = rxBytes[i++];
            acc = (acc << 7) | (b & 0x7F);
            if ((b & 0x80) === 0) break;
          }
          runPixels(16 + acc);
        } else if (ctrl < 0x30) {
          const pack12 = ((ctrl & 0x0F) << 8) | rxBytes[i++];
          const dR = (((pack12 >> 6) & 0x3F) ^ 32) - 32;
          const dG = ((pack12 & 0x3F) ^ 32) - 32;
          insertBoth(applyDelta(lastPixel, ((dR & 0xFF) << 8) | (dG & 0xFF)));
        } else if (ctrl < 0x40) {
          decodeTier(1, ctrl & 0x0F);
        } else if (ctrl < 0x80) {
          const dR = (((ctrl >> 3) & 0x07) ^ 4) - 4;
          const dG = ((ctrl & 0x07) ^ 4) - 4;
          insertBoth(applyDelta(lastPixel, ((dR & 0xFF) << 8) | (dG & 0xFF)));
        } else if (ctrl < 0xC0) {
          decodeTier(2, (ctrl >> 3) & 0x07);
          decodeTier(2, ctrl & 0x07);
        } else {
          decodeTier(3, (ctrl >> 4) & 0x03);
          decodeTier(3, (ctrl >> 2) & 0x03);
          decodeTier(3, ctrl & 0x03);
        }
      }
      ctx.putImageData(imageData, 0, 0);
    }

    let streamMode = "ws"; // "ws" or "sse"
    let activeSock = null;
    let activeSSE  = null;
    let reconnectTimer = null;
    let clientDrawnFrames = 0;
    let lastStatusCheck = performance.now();

    const btnTransport = document.getElementById("btnTransport");
    btnTransport.onclick = () => {
      streamMode = (streamMode === "ws") ? "sse" : "ws";
      btnTransport.textContent = streamMode === "ws" ? "STREAM: WS (BINARY)" : "STREAM: SSE (BASE64)";
      btnTransport.style.color = streamMode === "ws" ? "#0f0" : "#fa0";
      btnTransport.style.borderColor = streamMode === "ws" ? "#0f0" : "#fa0";
      startRemoteStream();
    };

    function stopRemoteStream() {
      clearTimeout(reconnectTimer);
      if (activeSock) { activeSock.onclose = null; activeSock.close(); activeSock = null; }
      if (activeSSE)  { activeSSE.close(); activeSSE = null; }
    }

    function startRemoteStream() {
      stopRemoteStream();
      if (streamMode === "ws") {
        const proto = location.protocol === "https:" ? "wss:" : "ws:";
        activeSock = new WebSocket(`${proto}//${location.host}/ws`);
        activeSock.binaryType = "arraybuffer";
        activeSock.onmessage = (e) => {
          const bytes = new Uint8Array(e.data);
          if (bytes.length > 1) {
            decodeV2Frame(bytes);
            clientDrawnFrames++;
          }
        };
        activeSock.onclose = () => {
          reconnectTimer = setTimeout(startRemoteStream, 1000);
        };
      } else {
        activeSSE = new EventSource("/events");
        activeSSE.onmessage = (e) => {
          if (!e.data) return;
          const bin = atob(e.data);
          const bytes = new Uint8Array(bin.length);
          for (let k = 0; k < bin.length; k++) bytes[k] = bin.charCodeAt(k);
          decodeV2Frame(bytes);
          clientDrawnFrames++;
        };
      }
    }

    function updateStatus() {
      fetch('/status')
        .then(r => r.text())
        .then(text => {
          const now = performance.now();
          const drawnFps = Math.round((clientDrawnFrames * 1000) / Math.max(1, now - lastStatusCheck));
          clientDrawnFrames = 0;
          lastStatusCheck = now;
          statusDiv.innerHTML = `Drawn: ${drawnFps} fps | ${text}`;
        })
        .catch(() => {});
    }
    setInterval(updateStatus, 1000);
    startRemoteStream();
  </script>
</body>
</html>
)rawliteral";


AsyncWebServer server(80);

int webButton = 0;
int webButtonMillis = 0;
int checkWebButton (){
  int button = webButton;
  webButton = 0;
  return button;
}

int webDisplayMillis = 0;
int webDisplayRefreshPerSec = 0;
uint32_t webDisplayDroppedPerSec = 0;
uint32_t webDisplayDroppedTotal  = 0;
uint32_t wsTxDroppedTotal        = 0;

uint64_t lastWebStreamMillis = 0;
bool isWebStreaming() {
  return (lastWebStreamMillis != 0) && (millis() - lastWebStreamMillis < 5000); // 5s timeout
}

//////////////////////////////////////////////////////////////////////
// Currently implemented data compression (QOI-inspired)
// ---------------------------- COMMANDS -----------------------------
// 00000000 xxxxxxxx          - command
// 00000000 00000000          - nop (advance only for 1 byte)
// 00000000 00000001          - nop (full opcode for aligment)
// 00000000 00000010          - frame start (optional marker)
// 00000000 00000011          - frame finish (optional marker)
// 00000000 00000100          - disable additive mode (default)
// 00000000 00000101          - enable additive mode
// 00000000 0001abgr          - channel alter
// 00000000 00010001          - channel alter R only
// 00000000 00010010          - channel alter G only
// 00000000 00010011          - channel alter RG
// 00000000 10000000 Qnnnnnnn - (VLQ) seek to pixel relative forth
// 00000000 10000001 Qnnnnnnn - (VLQ) seek to pixel relative back
// 00000000 10000010 Qnnnnnnn - (VLQ) seek to pixel absolute
// 00000000 0001abgr          - (VLQ) stream RAW pixels
// 00000000 10010001 Qnnnnnnn - (VLQ) stream RAW R for size of VLQ
// 00000000 10010010 Qnnnnnnn - (VLQ) stream RAW G for size of VLQ
// 00000000 10010011 Qnnnnnnn - (VLQ) stream RAW RG for size of VLQ
// -------------------------------------------------------------------
// What is additive mode?
// During the stream, instead of replacing each pixel absolutely,
// each pixel value of stream is added relative to the current canvas.
// This is useful for live video streaming compressing temporal changes.
// ---------------------------- SETTINGS DELTA ENCODING --------------
// 00000000 00100000          - delta disable for 000qnnnn (RLE)
// 00000000 00100001          - delta disable for 0011nnnn (4bp)
// 00000000 00100010          - delta disable for 10aaabbb (3bp)
// 00000000 00100011          - delta disable for 11aabbcc (2bp)
// 00000000 00110000          - delta  enable for 000qnnnn (RLE)
// 00000000 00110001          - delta  enable for 0011nnnn (4bp)
// 00000000 00110010          - delta  enable for 10aaabbb (3bp)
// 00000000 00110011          - delta  enable for 11aabbcc (2bp)
// -------------------------------------------------------------------
// What is delta encoding?
// Stream's pixel is compared relative to previous stream's pixel
// ---------------------------- RAW PIXELS ---------------------------
// 00000001 rrrrrrrr          - 1 pixel raw R only 2-bytes
// 00000010 gggggggg          - 1 pixel raw G only 2-bytes
// 00000011 rrrrrrrr gggggggg - 1 pixel raw R & G  3-bytes
// -------------------------------------------------------------------
// ---------------------------- DELTA PIXELS -------------------------
// 01rrrggg                   - 1 pixel  delta 1-byte 
// 0010rrrr rrgggggg          - 1 pixel  delta 2-bytes
// -------------------------------------------------------------------
// These RAW and DELTA pixels right now are platform dependent,
// which assuming only 2 channels (R and G) being streamed right now.
// ---------------------------- RLE PIXELS ---------------------------
// 0000nnnn                   - n pixels RLE last color (4-16) short
// 0001nnnn Qnnnnnnn          - n pixels RLE last color (0-VLQ) long
// -------------------------------------------------------------------
// ---------------------------- BIT-PACKED PIXELS --------------------
// 0011aaaa                   - 1 pixel  of last 16 color indexes
// 10aaabbb                   - 2 pixels of last  8 color indexes
// 11aabbcc                   - 3 pixels of last  4 color indexes
// -------------------------------------------------------------------
//////////////////////////////////////////////////////////////////////

struct StreamDecoderV2 {
  uint16_t absCache[16];
  uint16_t deltaCache[16];
  uint8_t  deltaMask;
  uint8_t  channelMask;
  bool     additiveMode;
  uint16_t lastPixel;
  uint16_t lastDelta;
  size_t   p;

  // Parser state machine for multi-byte & VLQ commands across TCP chunks
  enum State : uint8_t {
    ST_OP,
    ST_CMD,
    ST_ARG1,
    ST_ARG2,
    ST_VLQ_SEEK,
    ST_VLQ_RLE,
    ST_VLQ_BURST_LEN,
    ST_BURST_DATA
  } state;

  uint8_t  opByte;
  uint8_t  arg0;
  uint32_t vlqAcc;
  uint8_t  burstCh;       // 1 = R, 2 = G, 3 = RG
  size_t   burstRem;      // remaining pixels in burst
  bool     burstHasHi;    // for 2-byte RG burst split across TCP chunks
  uint8_t  burstHi;

  void reset() {
    memset(absCache, 0, sizeof(absCache));
    memset(deltaCache, 0, sizeof(deltaCache));
    deltaMask    = 0;
    channelMask  = 0x03; // Default RG
    additiveMode = false;
    lastPixel    = 0;
    lastDelta    = 0;
    p            = 0;
    state        = ST_OP;
  }

  static uint16_t packDelta(uint16_t px, uint16_t prev) {
    return (uint16_t(uint8_t((px >> 8) - (prev >> 8))) << 8) | uint8_t((px & 0xFF) - (prev & 0xFF));
  }

  static uint16_t applyDelta(uint16_t prev, uint16_t del) {
    return (uint16_t(uint8_t((prev >> 8) + (del >> 8))) << 8) | uint8_t((prev & 0xFF) + (del & 0xFF));
  }

  static uint16_t touch(uint16_t* arr, uint8_t off) {
    uint16_t val = arr[off];
    for (int j = off; j > 0; --j) arr[j] = arr[j - 1];
    arr[0] = val;
    return val;
  }

  void pushPx(uint16_t streamPx, uint8_t* dst, size_t maxPixels) {
    if (p < maxPixels) {
      uint8_t r = dst[p * 2];
      uint8_t g = dst[p * 2 + 1];
      if (channelMask & 1) r = additiveMode ? uint8_t(r + (streamPx >> 8))   : uint8_t(streamPx >> 8);
      if (channelMask & 2) g = additiveMode ? uint8_t(g + (streamPx & 0xFF)) : uint8_t(streamPx & 0xFF);
      dst[p * 2]     = r;
      dst[p * 2 + 1] = g;
    }
    lastPixel = streamPx;
    p++;
  }

  void insertBoth(uint16_t streamPx, uint8_t* dst, size_t maxPixels) {
    uint16_t del = packDelta(streamPx, lastPixel);
    for (int j = 15; j > 0; --j) {
      absCache[j]   = absCache[j - 1];
      deltaCache[j] = deltaCache[j - 1];
    }
    absCache[0]   = streamPx;
    deltaCache[0] = del;
    lastDelta     = del;
    pushPx(streamPx, dst, maxPixels);
  }

  void decodeTier(uint8_t tier, uint8_t off, uint8_t* dst, size_t maxPixels) {
    if ((deltaMask >> tier) & 1) {
      uint16_t d  = touch(deltaCache, off);
      uint16_t px = applyDelta(lastPixel, d);
      lastDelta   = d;
      pushPx(px, dst, maxPixels);
    } else {
      uint16_t px = touch(absCache, off);
      lastDelta   = packDelta(px, lastPixel);
      pushPx(px, dst, maxPixels);
    }
  }

  void runPixels(size_t count, uint8_t* dst, size_t maxPixels) {
    for (size_t j = 0; j < count && p < maxPixels; ++j) {
      if (deltaMask & 1) pushPx(applyDelta(lastPixel, lastDelta), dst, maxPixels);
      else { lastDelta = 0; pushPx(lastPixel, dst, maxPixels); }
    }
  }

  void feed(const uint8_t* chunk, size_t len, uint8_t* dst, size_t maxPixels) {
    size_t i = 0;
    while (i < len) {
      uint8_t b = chunk[i++];

      if (state == ST_CMD) {
        state = ST_OP;
        if (b == 0x04)      additiveMode = false;
        else if (b == 0x05) additiveMode = true;
        else if (b >= 0x08 && b <= 0x0B) channelMask = b & 0x03;
        else if (b >= 0x20 && b <= 0x23) deltaMask &= ~(1 << (b - 0x20));
        else if (b >= 0x30 && b <= 0x33) deltaMask |=  (1 << (b - 0x30));
        else if (b >= 0x80 && b <= 0x82) { opByte = b; vlqAcc = 0; state = ST_VLQ_SEEK; }
        else if (b >= 0x89 && b <= 0x8B) { burstCh = b & 0x03; vlqAcc = 0; state = ST_VLQ_BURST_LEN; }
        continue;
      }

      if (state == ST_VLQ_SEEK) {
        vlqAcc = (vlqAcc << 7) | (b & 0x7F);
        if ((b & 0x80) == 0) {
          if (opByte == 0x80)      p = min(maxPixels, p + size_t(vlqAcc));
          else if (opByte == 0x81) p = (vlqAcc > p) ? 0 : (p - size_t(vlqAcc));
          else if (opByte == 0x82) p = min(maxPixels, size_t(vlqAcc));
          state = ST_OP;
        }
        continue;
      }

      if (state == ST_VLQ_RLE) {
        vlqAcc = (vlqAcc << 7) | (b & 0x7F);
        if ((b & 0x80) == 0) {
          runPixels(16 + size_t(vlqAcc), dst, maxPixels);
          state = ST_OP;
        }
        continue;
      }

      if (state == ST_VLQ_BURST_LEN) {
        vlqAcc = (vlqAcc << 7) | (b & 0x7F);
        if ((b & 0x80) == 0) {
          burstRem   = size_t(vlqAcc);
          burstHasHi = false;
          state      = (burstRem > 0) ? ST_BURST_DATA : ST_OP;
        }
        continue;
      }

      if (state == ST_BURST_DATA) {
        if (burstCh == 1) {
          insertBoth((uint16_t(b) << 8) | (lastPixel & 0xFF), dst, maxPixels);
          if (--burstRem == 0) state = ST_OP;
        } else if (burstCh == 2) {
          insertBoth((lastPixel & 0xFF00) | b, dst, maxPixels);
          if (--burstRem == 0) state = ST_OP;
        } else {
          if (!burstHasHi) { burstHi = b; burstHasHi = true; }
          else {
            insertBoth((uint16_t(burstHi) << 8) | b, dst, maxPixels);
            burstHasHi = false;
            if (--burstRem == 0) state = ST_OP;
          }
        }
        continue;
      }

      if (state == ST_ARG1) {
        if (opByte == 0x01) {
          insertBoth((uint16_t(b) << 8) | (lastPixel & 0xFF), dst, maxPixels);
          state = ST_OP;
        } else if (opByte == 0x02) {
          insertBoth((lastPixel & 0xFF00) | b, dst, maxPixels);
          state = ST_OP;
        } else if ((opByte & 0xF0) == 0x20) {
          uint16_t pack12 = (uint16_t(opByte & 0x0F) << 8) | b;
          uint8_t uR = (pack12 >> 6) & 0x3F, uG = pack12 & 0x3F;
          uint8_t dR = uint8_t((uR ^ 32) - 32), dG = uint8_t((uG ^ 32) - 32);
          insertBoth(applyDelta(lastPixel, (uint16_t(dR) << 8) | dG), dst, maxPixels);
          state = ST_OP;
        } else {
          arg0 = b;
          state = ST_ARG2; // 0x03 needs 2nd byte
        }
        continue;
      }

      if (state == ST_ARG2) {
        insertBoth((uint16_t(arg0) << 8) | b, dst, maxPixels);
        state = ST_OP;
        continue;
      }

      // ST_OP: dispatch primary opcode
      if (b == 0x00) {
        state = ST_CMD;
      } else if (b == 0x01 || b == 0x02 || b == 0x03) {
        opByte = b; state = ST_ARG1;
      } else if (b < 0x10) {
        runPixels(b, dst, maxPixels);
      } else if (b < 0x20) {
        vlqAcc = b & 0x0F; state = ST_VLQ_RLE;
      } else if (b < 0x30) {
        opByte = b; state = ST_ARG1; // 2-byte signed delta
      } else if (b < 0x40) {
        decodeTier(1, b & 0x0F, dst, maxPixels);
      } else if (b < 0x80) {
        uint8_t uR = (b >> 3) & 0x07, uG = b & 0x07;
        uint8_t dR = uint8_t((uR ^ 4) - 4), dG = uint8_t((uG ^ 4) - 4);
        insertBoth(applyDelta(lastPixel, (uint16_t(dR) << 8) | dG), dst, maxPixels);
      } else if (b < 0xC0) {
        decodeTier(2, (b >> 3) & 0x07, dst, maxPixels);
        decodeTier(2, b & 0x07, dst, maxPixels);
      } else {
        decodeTier(3, (b >> 4) & 0x03, dst, maxPixels);
        decodeTier(3, (b >> 2) & 0x03, dst, maxPixels);
        decodeTier(3, b & 0x03, dst, maxPixels);
      }
    }
  }
};

static StreamDecoderV2 rxDecoder;
// HUB15 uses GFXcanvas8; the RG88 wire format always has two bytes per pixel.
// Allocate its independent state lazily; retain it across temporal-delta frames.
static uint8_t* webRGStaging = nullptr;
static inline size_t webCanvasPixels() { return size_t(CANVAS_WIDTH)*CANVAS_HEIGHT; }
static inline bool webMonoCanvas() { return sizeof(*display.getBuffer()) == 1; }
static uint8_t* webDecodeTarget() {
  if (!webMonoCanvas()) return (uint8_t*)display.getBuffer();
  if (!webRGStaging) {
    if (ESP.getFreeHeap() < webCanvasPixels()*2+4096 || ESP.getMaxFreeBlockSize()<webCanvasPixels()*2) return nullptr;
    webRGStaging = (uint8_t*)malloc(webCanvasPixels()*2);
    if (webRGStaging) for(size_t i=0;i<webCanvasPixels();i++)
      webRGStaging[2*i]=webRGStaging[2*i+1]=((uint8_t*)display.getBuffer())[i];
  }
  return webRGStaging;
}
static void webPublishMono() {
  if (!webMonoCanvas() || !webRGStaging) return;
  uint8_t* dst=(uint8_t*)display.getBuffer();
  for(size_t i=0;i<webCanvasPixels();i++) dst[i]=max(webRGStaging[2*i],webRGStaging[2*i+1]);
}
static void webReleaseDecodeTarget() {
  if (webRGStaging && !isWebStreaming()) { free(webRGStaging); webRGStaging=nullptr; }
}


static uint32_t wsTxClientId = 0; // Active laptop TX sender (excluded from RX broadcast)
AsyncWebSocket ws("/ws");
void setupWS() {
  ws.onEvent([](AsyncWebSocket *server, AsyncWebSocketClient *client,
                AwsEventType type, void *arg, uint8_t *data, size_t len) {
    if (type == WS_EVT_CONNECT) {
      if (client && client->client()) client->client()->setNoDelay(true);
      return;
    }
    if (type == WS_EVT_DISCONNECT) {
      if (client->id() == wsTxClientId) wsTxClientId = 0;
      ws.cleanupClients();
      return;
    }
    if (type != WS_EVT_DATA) return;

    AwsFrameInfo *info = (AwsFrameInfo*)arg;
    if (info->opcode != WS_BINARY) return;

    static bool wsDropFrame = false;
    static const uint8_t ACK_OK   = 0x06;
    static const uint8_t ACK_DROP = 0x15;

    if (info->index == 0) {
      wsTxClientId = client->id(); // Mark this client as active sender
      if (ESP.getMaxFreeBlockSize() < 4096 || !webDecodeTarget()) {
        wsDropFrame = true;
        wsTxDroppedTotal++;
        if (info->final) client->binary(&ACK_DROP, 1);
        return;
      }
      wsDropFrame = false;
      lastWebStreamMillis = millis();
      rxDecoder.reset();
    }

    if (wsDropFrame) {
      if (info->index + len == info->len && info->final) client->binary(&ACK_DROP, 1);
      return;
    }

    if (uint8_t* target=webDecodeTarget()) rxDecoder.feed(data, len, target, webCanvasPixels());

    if (info->index + len == info->len && info->final) {
      webPublishMono();
      lastWebStreamMillis = millis();
      client->binary(&ACK_OK, 1);
    }
  });

  server.addHandler(&ws);
}

AsyncEventSource events("/events");
void setupSSE() {
  events.onConnect([](AsyncEventSourceClient *client) {
    if (client->lastId()) {
      Serial.printf("SSE reconnected, last ID: %u\n", client->lastId());
    }
  });
  server.addHandler(&events);
}

static uint8_t rxFrameBuf[5600]; // Holds up to 4,120B raw v2 OR 5,496B in-place Base64 + NUL

// Converts raw bytes at buf[0..rawLen-1] into Base64 in-place (back-to-front, zero extra RAM)
const char* encodeBase64InPlace(uint8_t* buf, size_t rawLen, size_t bufMax) {
  static constexpr char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t triplets = (rawLen + 2) / 3;
  size_t b64Len = triplets * 4;
  if (b64Len + 1 > bufMax) { buf[0] = '\0'; return (const char*)buf; }

  buf[b64Len] = '\0';

  for (size_t k = triplets; k > 0; --k) {
    size_t t = k - 1;
    size_t inIdx = t * 3;
    size_t outIdx = t * 4;
    uint32_t b = (uint32_t(buf[inIdx]) << 16) |
                 ((inIdx + 1 < rawLen ? uint32_t(buf[inIdx + 1]) : 0) << 8) |
                 (inIdx + 2 < rawLen ? uint32_t(buf[inIdx + 2]) : 0);

    buf[outIdx + 0] = b64[(b >> 18) & 63];
    buf[outIdx + 1] = b64[(b >> 12) & 63];
    buf[outIdx + 2] = (inIdx + 1 < rawLen) ? b64[(b >> 6) & 63] : '=';
    buf[outIdx + 3] = (inIdx + 2 < rawLen) ? b64[b & 63] : '=';
  }
  return (const char*)buf;
}

// Encodes raw v2 binary stream into outBuf; returns byte length
size_t encodeRLE_Raw(const uint8_t* buffer, size_t length, uint8_t* outBuf, size_t outMax) {
  const size_t bpp = webMonoCanvas()?1:2;
  if (!buffer || length < bpp || outMax < 8 || length%bpp) return 0;

  const size_t numPixels = length / bpp;
  size_t outIdx = 0;
  bool overflow = false;

  auto emit = [&](uint8_t byte) {
    if (outIdx < outMax) outBuf[outIdx++] = byte;
    else overflow = true;
  };

  auto emitVLQ = [&](size_t val) {
    uint8_t vlq[5];
    int vLen = 0;
    vlq[vLen++] = uint8_t(val & 0x7F);
    val >>= 7;
    while (val > 0) { vlq[vLen++] = uint8_t((val & 0x7F) | 0x80); val >>= 7; }
    for (int k = vLen - 1; k >= 0; --k) emit(vlq[k]);
  };

  auto emitLongRLE = [&](size_t count) {
    size_t rem = count - 16;
    uint8_t vlq[5];
    int vLen = 0;
    vlq[vLen++] = uint8_t(rem & 0x7F);
    rem >>= 7;
    while (rem > 15) { vlq[vLen++] = uint8_t((rem & 0x7F) | 0x80); rem >>= 7; }
    emit(uint8_t(0x10 | (rem & 0x0F)));
    for (int k = vLen - 1; k >= 0; --k) emit(vlq[k]);
  };

  auto pixelAt = [&](size_t pos) -> uint16_t {
    if (bpp==1) return uint16_t(buffer[pos])*257u;
    return (uint16_t(buffer[pos * 2]) << 8) | uint16_t(buffer[pos * 2 + 1]);
  };

  auto packDelta = [](uint16_t px, uint16_t prev) -> uint16_t {
    return (uint16_t(uint8_t((px >> 8) - (prev >> 8))) << 8) | uint8_t((px & 0xFF) - (prev & 0xFF));
  };

  auto applyDelta = [](uint16_t prev, uint16_t del) -> uint16_t {
    return (uint16_t(uint8_t((prev >> 8) + (del >> 8))) << 8) | uint8_t((prev & 0xFF) + (del & 0xFF));
  };

  uint16_t cache[16] = {0};
  uint16_t lastPixel = 0;
  uint16_t lastDelta = 0;
  bool deltaRLE = false;

  auto pushCache = [&](uint16_t px) {
    for (int j = 15; j > 0; --j) cache[j] = cache[j - 1];
    cache[0] = px;
  };

  size_t i = 0;
  while (i < numPixels) {
    const size_t maxRun = numPixels - i;

    // 1. Flat RLE (>= 4)
    size_t flatRun = 0;
    while (flatRun < maxRun && pixelAt(i + flatRun) == lastPixel) ++flatRun;
    if (flatRun >= 4) {
      if (deltaRLE) { emit(0x00); emit(0x20); deltaRLE = false; }
      if (flatRun <= 15) emit(uint8_t(flatRun));
      else emitLongRLE(flatRun);
      lastDelta = 0;
      i += flatRun;
      continue;
    }

    // 2. Gradient Delta RLE (>= 5)
    uint16_t stepDelta = packDelta(pixelAt(i), lastPixel);
    if (stepDelta != 0 && stepDelta == lastDelta) {
      size_t gradRun = 0;
      uint16_t simPx = lastPixel;
      while (gradRun < maxRun) {
        uint16_t nextSim = applyDelta(simPx, stepDelta);
        if (pixelAt(i + gradRun) == nextSim) { simPx = nextSim; ++gradRun; }
        else break;
      }
      if (gradRun >= 5) {
        if (!deltaRLE) { emit(0x00); emit(0x30); deltaRLE = true; }
        if (gradRun <= 15) emit(uint8_t(gradRun));
        else emitLongRLE(gradRun);
        lastPixel = simPx;
        i += gradRun;
        continue;
      }
    }

    // 3. 16-entry LRU lookup (2bp / 3bp / 4bp)
    int n = (numPixels - i < 3) ? int(numPixels - i) : 3;
    uint16_t px[3];
    int off[3];
    uint16_t snapCache[3][16];
    uint16_t tempCache[16];
    memcpy(tempCache, cache, sizeof(cache));

    for (int k = 0; k < n; ++k) {
      px[k] = pixelAt(i + k);
      off[k] = -1;
      for (int j = 0; j < 16; ++j) {
        if (tempCache[j] == px[k]) { off[k] = j; break; }
      }
      if (off[k] >= 0) {
        uint16_t color = tempCache[off[k]];
        for (int j = off[k]; j > 0; --j) tempCache[j] = tempCache[j - 1];
        tempCache[0] = color;
      } else {
        for (int j = 15; j > 0; --j) tempCache[j] = tempCache[j - 1];
        tempCache[0] = px[k];
      }
      memcpy(snapCache[k], tempCache, sizeof(tempCache));
    }

    auto fits = [&](int count, int limit) -> bool {
      if (n < count) return false;
      for (int k = 0; k < count; ++k) if (off[k] < 0 || off[k] >= limit) return false;
      return true;
    };

    int consumed = 0;
    if (fits(3, 4)) {
      emit(0xC0 | (off[0] << 4) | (off[1] << 2) | off[2]);
      consumed = 3;
    } else if (fits(2, 8)) {
      emit(0x80 | (off[0] << 3) | off[1]);
      consumed = 2;
    } else if (off[0] >= 0) {
      emit(0x30 | off[0]);
      consumed = 1;
    } else {
      uint16_t del = packDelta(px[0], lastPixel);
      int8_t sR = int8_t(del >> 8);
      int8_t sG = int8_t(del & 0xFF);

      // 4a. 1-byte inline delta (-4..3) always wins (1 B/px)
      if (sR >= -4 && sR <= 3 && sG >= -4 && sG <= 3) {
        emit(0x40 | ((uint8_t(sR) & 0x07) << 3) | (uint8_t(sG) & 0x07));
        consumed = 1;
      }
      // 4b. 1-channel change (sG == 0 -> R-only, sR == 0 -> G-only):
      //     2B delta (0x20) does NOT break a 1-channel burst streak!
      else if (sG == 0 || sR == 0) {
        const bool isR = (sG == 0);
        size_t streak = 1;
        uint16_t simCache[16];
        memcpy(simCache, cache, sizeof(cache));
        uint16_t simLast = lastPixel;

        while (i + streak < numPixels) {
          uint16_t stepPx = pixelAt(i + streak - 1);
          for (int j = 15; j > 0; --j) simCache[j] = simCache[j - 1];
          simCache[0] = stepPx;
          simLast = stepPx;

          uint16_t cand = pixelAt(i + streak);
          if (cand == simLast) break; // Flat RLE wins
          uint16_t cDel = packDelta(cand, simLast);
          int8_t cR = int8_t(cDel >> 8), cG = int8_t(cDel & 0xFF);

          // Must stay on the same single channel
          if (isR ? (cG != 0) : (cR != 0)) break;
          // 1B delta (-4..3) is 1 B/px with no header overhead, so let it break
          if (cR >= -4 && cR <= 3 && cG >= -4 && cG <= 3) break;
          // LRU hit is <= 1 B/px, so let it break
          bool inLru = false;
          for (int j = 0; j < 16; ++j) if (simCache[j] == cand) { inLru = true; break; }
          if (inLru) break;

          streak++;
        }

        if (streak > 3) {
          emit(0x00);
          emit(isR ? 0x89 : 0x8A);
          emitVLQ(streak);
          for (size_t k = 0; k < streak; ++k) {
            uint16_t curPx = pixelAt(i + k);
            emit(isR ? uint8_t(curPx >> 8) : uint8_t(curPx));
            pushCache(curPx);
            lastPixel = curPx;
          }
          lastDelta = packDelta(lastPixel, pixelAt(i + streak - 2));
          i += streak;
          continue;
        }

        // <= 3 pixels: 1-channel raw (2 B/px)
        if (isR) { emit(0x01); emit(uint8_t(px[0] >> 8)); }
        else     { emit(0x02); emit(uint8_t(px[0])); }
        consumed = 1;
      }
      // 4c. 2-byte inline delta (-32..31) beats 3-byte 0x03 raw
      else if (sR >= -32 && sR <= 31 && sG >= -32 && sG <= 31) {
        uint16_t pack12 = ((uint16_t(sR) & 0x3F) << 6) | (uint16_t(sG) & 0x3F);
        emit(0x20 | uint8_t((pack12 >> 8) & 0x0F));
        emit(uint8_t(pack12 & 0xFF));
        consumed = 1;
      }
      // 4d. 2-channel raw (> 3 in a row -> 0x00 0x8B burst, else 0x03)
      else {
        size_t streak = 1;
        uint16_t simCache[16];
        memcpy(simCache, cache, sizeof(cache));
        uint16_t simLast = lastPixel;

        while (i + streak < numPixels) {
          uint16_t stepPx = pixelAt(i + streak - 1);
          for (int j = 15; j > 0; --j) simCache[j] = simCache[j - 1];
          simCache[0] = stepPx;
          simLast = stepPx;

          uint16_t cand = pixelAt(i + streak);
          if (cand == simLast) break;
          bool inLru = false;
          for (int j = 0; j < 16; ++j) if (simCache[j] == cand) { inLru = true; break; }
          if (inLru) break;

          uint16_t cDel = packDelta(cand, simLast);
          int8_t cR = int8_t(cDel >> 8), cG = int8_t(cDel & 0xFF);
          if (cR == 0 || cG == 0) break; // 1-channel run is cheaper
          if (cR >= -32 && cR <= 31 && cG >= -32 && cG <= 31) break; // 1B/2B delta is <= 2 B/px

          streak++;
        }

        if (streak > 3) {
          emit(0x00);
          emit(0x8B);
          emitVLQ(streak);
          for (size_t k = 0; k < streak; ++k) {
            uint16_t curPx = pixelAt(i + k);
            emit(uint8_t(curPx >> 8));
            emit(uint8_t(curPx));
            pushCache(curPx);
            lastPixel = curPx;
          }
          lastDelta = packDelta(lastPixel, pixelAt(i + streak - 2));
          i += streak;
          continue;
        }

        emit(0x03);
        emit(uint8_t(px[0] >> 8));
        emit(uint8_t(px[0]));
        consumed = 1;
      }
    }

    uint16_t prevPx = (consumed > 1) ? px[consumed - 2] : lastPixel;
    lastDelta = packDelta(px[consumed - 1], prevPx);
    memcpy(cache, snapCache[consumed - 1], sizeof(cache));
    lastPixel = px[consumed - 1];
    i += consumed;
  }

  // Hard ceiling fallback for pathological alternating noise
  const size_t wireLength = numPixels*2;
  if (overflow || outIdx > wireLength + 4) {
    if (outMax < wireLength + 4) return 0;
    outIdx = 0; overflow = false;
    emit(0x00);
    emit(0x8B);
    emitVLQ(numPixels);
    for (size_t k = 0; k < numPixels; ++k) { uint16_t px=pixelAt(k);emit(px>>8);emit(px&255); }
  }

  return overflow ? 0 : outIdx;
}

uint32_t lastWebPush = 0;
#ifndef WEB_STREAM_MAX_BYTES
  #define WEB_STREAM_MAX_BYTES 8192 // Max combined in-flight WebSocket heap budget (bytes)
#endif

void pushWebDisplayUpdate(const uint8_t* buffer, size_t length) {
  size_t sseClients = events.count();
  size_t wsTotal    = ws.count();
  if (sseClients == 0 && wsTotal == 0) return;

  size_t wsRxClients   = 0;
  size_t wsQueuedMsgs  = 0;
  for (auto& c : ws.getClients()) {
    if (c.status() == WS_CONNECTED) {
      if (isWebStreaming() && c.id() == wsTxClientId) continue;
      wsRxClients++;
      wsQueuedMsgs += c.queueLen();
    }
  }
  if (sseClients == 0 && wsRxClients == 0) return;

  uint32_t maxBlock = ESP.getMaxFreeBlockSize();
  if (maxBlock < 4096) {
    webDisplayDroppedPerSec++;
    webDisplayDroppedTotal++;
    return;
  }

  // 1. Compress once into raw v2 binary bytes
  size_t rawLen = encodeRLE_Raw(buffer, length, rxFrameBuf, 4120);
  if (rawLen == 0) return;

  size_t b64Len = (sseClients > 0) ? (((rawLen + 2) / 3) * 4) : 0;

  // 2. Enforce 8,192-byte combined in-flight budget across WS + SSE
  static size_t lastRawLen = 0;
  static size_t lastB64Len = 0;
  size_t sseQueuedMsgs = (sseClients > 0) ? events.avgPacketsWaiting() : 0;

  size_t inFlightBytes = (wsQueuedMsgs  * (lastRawLen > 0 ? lastRawLen : rawLen))
                       + (sseQueuedMsgs * (lastB64Len > 0 ? lastB64Len : b64Len) * sseClients);
  size_t newBytes      = (rawLen * wsRxClients) + (b64Len * sseClients);

  if (inFlightBytes + newBytes > WEB_STREAM_MAX_BYTES || maxBlock < newBytes + 4096) {
    webDisplayDroppedPerSec++;
    webDisplayDroppedTotal++;
    return;
  }

  bool sentAny = false;

  // 3. Push raw binary first to /ws viewers (before in-place Base64 mutates rxFrameBuf)
  if (wsRxClients > 0) {
    for (auto& c : ws.getClients()) {
      if (c.status() == WS_CONNECTED && c.canSend() && c.queueLen() < 6) {
        if (isWebStreaming() && c.id() == wsTxClientId) continue;
        c.binary(rxFrameBuf, rawLen);
        sentAny = true;
      }
    }
  }

  // 4. Encode Base64 in-place and broadcast to /events only if SSE viewers exist
  if (sseClients > 0) {
    encodeBase64InPlace(rxFrameBuf, rawLen, sizeof(rxFrameBuf));
    events.send((const char*)rxFrameBuf, nullptr, millis());
    sentAny = true;
  }

  if (sentAny) {
    lastRawLen = rawLen;
    if (b64Len > 0) lastB64Len = b64Len;
    lastWebPush = millis();
    webDisplayRefreshPerSec++;
  } else {
    webDisplayDroppedPerSec++;
    webDisplayDroppedTotal++;
  }
}

void HTML_config(){
  //Alternate HTTP way to stream
  server.on("/frame", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
    request->send(200);
  });

  server.on("/frame", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      request->send(200, "text/plain", "OK");
    },
    NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      if (index == 0) {
        rxDecoder.reset();
      }
      if (uint8_t* target=webDecodeTarget()) {
        rxDecoder.feed(data, len, target, webCanvasPixels());
        webPublishMono();
        lastWebStreamMillis = millis();
      }
    }
  );

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", remote_html);
  });
   // Route for root / web page
  //server.on("/test", HTTP_GET, [](AsyncWebServerRequest *request){
  //  request->send_P(200, "text/html", test_html, processor);
  //});
   // Route for root / web page
  server.on("/time", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", time_html);
  });
  // Route for root / web page
  server.on("/remote", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });
  server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request) {
    size_t connectedWs = 0;
    for (auto& c : ws.getClients()) {
      if (c.status() == WS_CONNECTED) connectedWs++;
    }

    char buff[256];
    snprintf(buff, sizeof(buff),
      "Sent: %d fps | Drop: %u/s (Tot: %u, TX: %u)<br>"
      "WS: %u | SSE: %u | Max Heap: %u B<br>"
      "%s | %s",
      webDisplayRefreshPerSec,
      webDisplayDroppedPerSec,
      webDisplayDroppedTotal,
      wsTxDroppedTotal,
      (unsigned)connectedWs,
      (unsigned)events.count(),
      ESP.getMaxFreeBlockSize(),
      webUseRTC ? "Using RTC" : "No RTC",
      WiFi.localIP().toString().c_str()
    );
    request->send(200, "text/plain", buff);

    webDisplayRefreshPerSec = 0;
    webDisplayDroppedPerSec = 0;
  });
  
  // Send a GET request to <ESP_IP>/refresh?output=<inputMessage1>&state=<inputMessage2>
  server.on("/action", HTTP_GET, [] (AsyncWebServerRequest *request) {
    // GET input1 value on <ESP_IP>/refresh?output=<inputMessage1>&state=<inputMessage2>
    if (request->hasParam("button") && request->hasParam("state") ) {
      const char* buttons[] = { "None", "Okay", "Down", "Up" };
      const char* states[] = { "none", "press", "release" };
      String inputMessage1 = request->getParam("button")->value();
      String inputMessage2 = request->getParam("state")->value();
      webButton = inputMessage2.toInt()>1 ? 0: inputMessage1.toInt();
      webButtonMillis = millis();
      request->send(200, "text/plain", states[inputMessage2.toInt()]);
      Serial.printf("Button: %s\n", buttons[webButton]);
    }
    if (request->hasParam("gettime")) {
      char buff[20];
      sprintf(buff,"%d",webEpoch);
      request->send(200, "text/plain", buff);
      Serial.printf("Time: %d\n", webEpoch);
    }
    if (request->hasParam("settime")) {
      String inputMessage1 = request->getParam("settime")->value();
      webEpoch = inputMessage1.toInt();
      webUpdateEpoch = true;
      char buff[20];
      sprintf(buff,"%d",webEpoch);
      request->send(200, "text/plain", buff);
      Serial.printf("Time: %d\n", webEpoch);
    }
    if (request->hasParam("getinstance")) {
      request->send(200, "text/plain", webInstanceName);
      Serial.printf("Instance Getted: %s\n", webInstanceName);
    }
    if (request->hasParam("setinstance")) {
      String inputMessage1 = request->getParam("name")->value();
      strncpy( webInstanceName, inputMessage1.c_str(),240);
      webInstanceUpdate = true;
      request->send(200, "text/plain",  webInstanceName);
      Serial.printf("Instance Updated: %s\n", webInstanceName);
    }
    if (request->hasParam("getwifissid")) {
      request->send(200, "text/plain", ""); // Never return saved network credentials.
    }
    if (request->hasParam("getwifipass")) {
      request->send(200, "text/plain", ""); // Never return saved network credentials.
    }
    if (request->hasParam("isitusingRTC")) {
      char buff[32];
      sprintf(buff,"%s<br>%s", webUseRTC ? "Using RTC": "No RTC", WiFi.localIP().toString().c_str());
      request->send(200, "text/plain", buff);
    }
    
  });

  // Send a GET request to <ESP_IP>/refresh?output=<inputMessage1>&state=<inputMessage2>
  server.on("/refresh", HTTP_GET, [] (AsyncWebServerRequest *request) {
    String inputMessage1;
    String inputMessage2;
    // GET input1 value on <ESP_IP>/refresh?output=<inputMessage1>&state=<inputMessage2>
    if (request->hasParam(PARAM_INPUT_1) && request->hasParam(PARAM_INPUT_2)) {
      inputMessage1 = request->getParam(PARAM_INPUT_1)->value();
      inputMessage2 = request->getParam(PARAM_INPUT_2)->value();
      digitalWrite(inputMessage1.toInt(), inputMessage2.toInt());
    }
    else {
      inputMessage1 = "No message sent";
      inputMessage2 = "No message sent";
    }
    Serial.print("GPIO: ");
    Serial.print(inputMessage1);
    Serial.print(" - Set to: ");
    Serial.println(inputMessage2);
    request->send(200, "text/plain", "OK");
  });

  server.onNotFound([] (AsyncWebServerRequest *request) {
    request->redirect("/");
    //request->send(404, "text/plain", "404 - Not Found");
  });
}

void ArduinoOTA_config(){
  if(!matrixDeviceHasOTA())return;
  ArduinoOTA.setPort(80);
  ArduinoOTA.setHostname("kouzeru");
  ArduinoOTA.setPassword(MATRIX_DEVICE_OTA_PASSWORD);

  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else {  // U_FS
      type = "filesystem";
    }
    // NOTE: if updating FS this would be the place to unmount FS using FS.end()
    Serial.println("Start updating " + type);
    display_debugmode(1,0);
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nEnd");
    display_debugmode(3,100);
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    display_debugmode(2,(progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    display_debugmode(3,0);
    if (error == OTA_AUTH_ERROR) { Serial.println("Auth Failed");
    } else if (error == OTA_BEGIN_ERROR) {  Serial.println("Begin Failed");
    } else if (error == OTA_CONNECT_ERROR) { Serial.println("Connect Failed");
    } else if (error == OTA_RECEIVE_ERROR) { Serial.println("Receive Failed");
    } else if (error == OTA_END_ERROR) { Serial.println("End Failed"); }
  });
  ArduinoOTA.begin(true);
}

void ElegantOTA_onStart(void (*func)()){
  Serial.println("OTA update process started.");
}

void ElegantOTA_onProgress(void (*func)(size_t,size_t)){
  Serial.println("OTA update process started.");
}

void ElegantOTA_onEnd(void (*func)(bool)){
  Serial.println("OTA update process started.");
}

void ElegantOTA_config(
    std::function<void()> onStart = nullptr,
    std::function<void(size_t, size_t)> onProgress = nullptr,
    std::function<void(bool)> onEnd = nullptr
) {
  ElegantOTA.onStart(onStart);
  ElegantOTA.onProgress(onProgress);
  ElegantOTA.onEnd(onEnd);

///*
  ElegantOTA.onStart([]() {
    Serial.println("OTA update process started.");
    // Add your initialization tasks here.
    display_debugmode(1,0);
  });

  ElegantOTA.onProgress([](size_t current, size_t final) {
    Serial.printf("Progress: %u%%\n", (current * 100) / final);
    display_debugmode(2,(current * 100) / final);
  });

  ElegantOTA.onEnd([](bool success) {
    if (success) {
      Serial.println("OTA update completed successfully.");
      display_debugmode(3,100);
      // Add success handling here.
    } else {
      Serial.println("OTA update failed.");
      display_debugmode(3,100);
      // Add failure handling here.
    }
  });
  //*/
}

void beginServer() {
  HTML_config();
  ArduinoOTA_config();
  setupWS();
  setupSSE();
  if(matrixDeviceHasOTA()){
    ElegantOTA_config();
    ElegantOTA.begin(&server, "matrix", MATRIX_DEVICE_OTA_PASSWORD);
  }

  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");
  server.begin();
}

bool OTA_connect(void (*func)()) {
  //svr.begin();
  beginServer();
  int32_t lastMillis = millis();
  int32_t lastMillis1 = lastMillis;
  WiFi.mode(WIFI_STA);
  matrixDeviceConnectSta();
  Serial.println("Connecting to configured STA ...");
  while (WiFi.status() != WL_CONNECTED) {
    if (millis()-lastMillis1>0){
      lastMillis1++;
      func();
    }
    if (millis()-lastMillis>8000){
      break;
    }
    esp_yield();
  }
  if (WiFi.status() != WL_CONNECTED){
    return false;
    Serial.println("Connection Failed! Rebooting...");
    ESP.restart();
  }

  Serial.print("IP: ");
  Serial.print(WiFi.localIP());
  Serial.println("HTTP server started");

  return true;
}

void OTA_handle(void (*func)()){
  ws.cleanupClients();
  if(matrixDeviceHasOTA()){ElegantOTA.loop();ArduinoOTA.handle();}
}

// http://192.168.4.1
//HADE GHIR LWEB PAGE LI HIA FIHA CODE HTML,CSS LI FIH HADEK JOYSTICK O LES BUTTONS LOKHRIN LI KAT COMMUNIQUER M3A ESP32

#pragma once
#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>CRRT Snake</title>
<style>
*{box-sizing:border-box;-webkit-user-select:none;user-select:none;-webkit-tap-highlight-color:transparent}
body{margin:0;font-family:system-ui,sans-serif;background:#0f1115;color:#e8eaf0;touch-action:none}
header{display:flex;justify-content:space-between;align-items:center;padding:10px 16px;background:#181b22}
#dot{display:inline-block;width:10px;height:10px;border-radius:50%;background:#e5484d;margin-right:8px}
main{display:flex;flex-wrap:wrap;gap:16px;padding:16px;justify-content:center;align-items:center}
.col{display:flex;flex-direction:column;gap:12px;min-width:220px}
button{border:0;border-radius:14px;padding:16px;font-size:18px;font-weight:600;color:#fff;background:#2a2f3a}
#run.on{background:#22a06b}#estop{background:#e5484d}
#pad{width:240px;height:240px;border-radius:50%;background:#1f2430;position:relative;border:2px solid #2f3646}
#knob{width:84px;height:84px;border-radius:50%;background:#3b82f6;position:absolute;left:78px;top:78px}
label{font-size:13px;color:#9aa3b2;display:flex;justify-content:space-between}
input[type=range]{width:100%}
#info{font-size:13px;color:#9aa3b2}
</style></head><body>
<header><div><span id="dot"></span><b>CRRT Snake</b></div><div id="info">connecting...</div></header>
<main>
 <div class="col">
  <button id="run">START</button>
  <button id="estop">EMERGENCY STOP</button>
  <label>Amplitude <span id="vamp"></span></label><input id="amp" type="range" min="10" max="60" step="1">
  <label>Waves <span id="vwaves"></span></label><input id="waves" type="range" min="0.5" max="2" step="0.1">
  <label>Max speed (Hz) <span id="vfmax"></span></label><input id="fmax" type="range" min="0.2" max="2.5" step="0.1">
  <label>Max turn <span id="vturnmax"></span></label><input id="turnmax" type="range" min="0" max="35" step="1">
 </div>
 <div id="pad"><div id="knob"></div></div>
</main>
<script>
var ws,joy={x:0,y:0},running=false,R=120,K=42;
function $(i){return document.getElementById(i)}
function send(o){if(ws&&ws.readyState==1)ws.send(JSON.stringify(o))}
function connect(){
 ws=new WebSocket('ws://'+(location.hostname||'192.168.4.1')+':81/');
 ws.onopen=function(){$('dot').style.background='#22a06b';$('info').textContent='connected'};
 ws.onclose=function(){$('dot').style.background='#e5484d';$('info').textContent='reconnecting...';setTimeout(connect,1000)};
 ws.onmessage=function(e){var m=JSON.parse(e.data);
  if(m.t=='hello'){['amp','waves','fmax','turnmax'].forEach(function(k){$(k).value=m[k];$('v'+k).textContent=m[k]})}
  if(m.t=='state'){running=m.run;$('run').textContent=m.run?'STOP':'START';$('run').className=m.run?'on':'';
   $('info').textContent=(m.dir>0?'forward':m.dir<0?'backward':'still')+' | '+m.f.toFixed(2)+' Hz | turn '+m.g.toFixed(0)+(m.failsafe?' | FAILSAFE':'')
   +(m.vb!==undefined?' | '+m.vb.toFixed(2)+' V':'')+(m.batt==1?' LOW BATTERY':m.batt==2?' BATTERY EMPTY, servos stopped':'');
   $('dot').style.background=m.batt==2?'#e5484d':m.batt==1?'#f5a524':'#22a06b'}
  if(m.t=='ack'&&m.msg=='battery')alert('Battery empty: charge it and restart the snake.')}
}
setInterval(function(){send({t:'joy',x:+joy.x.toFixed(2),y:+joy.y.toFixed(2)})},50);
$('run').onclick=function(){send({t:'run',on:!running})};
$('estop').onclick=function(){send({t:'estop'})};
['amp','waves','fmax','turnmax'].forEach(function(k){
 $(k).oninput=function(){$('v'+k).textContent=this.value};
 $(k).onchange=function(){var o={t:'set'};o[k]=+this.value;send(o)}});
var pad=$('pad'),knob=$('knob');
function move(e){var r=pad.getBoundingClientRect(),t=e.touches?e.touches[0]:e;
 var dx=t.clientX-r.left-R,dy=t.clientY-r.top-R,d=Math.sqrt(dx*dx+dy*dy),m=R-K;
 if(d>m){dx*=m/d;dy*=m/d}
 knob.style.left=(R-K+dx)+'px';knob.style.top=(R-K+dy)+'px';joy.x=dx/m;joy.y=-dy/m;e.preventDefault()}
function end(){knob.style.left=(R-K)+'px';knob.style.top=(R-K)+'px';joy.x=0;joy.y=0}
pad.addEventListener('touchstart',move);pad.addEventListener('touchmove',move);pad.addEventListener('touchend',end);
pad.addEventListener('mousedown',function(e){move(e);document.onmousemove=move;document.onmouseup=function(){document.onmousemove=null;end()}});
connect();
</script></body></html>)rawliteral";

// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

/// The page shown on the phone. Control ids match ControlKeys.
constexpr char PhonePage[] = R"html(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>Azahar</title>
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<style>
*{box-sizing:border-box;touch-action:none;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
html,body{margin:0;height:100%;overflow:hidden;background:#1E2A36;color:#fff;font:700 16px ui-rounded,system-ui}
body{position:fixed;inset:0;display:grid;gap:10px;justify-items:center;align-items:center;
padding:max(8px,env(safe-area-inset-top)) max(8px,env(safe-area-inset-right)) max(8px,env(safe-area-inset-bottom)) max(8px,env(safe-area-inset-left));
grid-template:"l r" auto "s s" auto "p f" 1fr "m m" auto / 1fr 1fr}
#screen{grid-area:s;position:relative;width:min(100%,calc((100dvh - 330px)*4/3));aspect-ratio:4/3;border-radius:10px;overflow:hidden;background:#000}
canvas{width:100%;height:100%;display:block}
#msg{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;text-align:center;padding:20px;pointer-events:none}
#l{grid-area:l;justify-self:start}#r{grid-area:r;justify-self:end}#p{grid-area:p}#f{grid-area:f}#m{grid-area:m}
.row{display:flex;gap:8px}
.pad{position:relative;width:156px;height:156px}
.pad button{position:absolute;width:52px;height:52px}
.pad button:nth-child(1){left:52px;top:0}.pad button:nth-child(2){left:52px;bottom:0}
.pad button:nth-child(3){left:0;top:52px}.pad button:nth-child(4){right:0;top:52px}
button{min-width:56px;height:44px;border:0;border-radius:14px;background:#3A4856;color:#fff;font:inherit}
#f button{border-radius:50%}button.on{background:#FFD166;color:#1E2A36}
@media(orientation:landscape){body{grid-template:"l m r" auto "p s f" 1fr / 160px 1fr 160px}
#screen{width:min(100%,calc((100dvh - 76px)*4/3))}}
</style></head><body>
<div id="l" class="row"><button data-k="8">L</button><button data-k="14">ZL</button></div>
<div id="r" class="row"><button data-k="15">ZR</button><button data-k="9">R</button></div>
<div id="screen"><canvas width="640" height="480"></canvas><div id="msg">Connecting...</div></div>
<div id="p" class="pad"><button data-k="100" aria-label="Up">&#9650;</button><button data-k="101" aria-label="Down">&#9660;</button><button data-k="102" aria-label="Left">&#9664;</button><button data-k="103" aria-label="Right">&#9654;</button></div>
<div id="f" class="pad"><button data-k="2">X</button><button data-k="1">B</button><button data-k="3">Y</button><button data-k="0">A</button></div>
<div id="m" class="row"><button data-k="11">Select</button><button data-k="16">Home</button><button data-k="10">Start</button></div>
<script>
const c=document.querySelector('canvas'),x=c.getContext('2d'),msg=document.getElementById('msg');
let ws,busy=false,finger=null;
const send=s=>{if(ws&&ws.readyState===1)ws.send(s)};
function open_(){ws=new WebSocket('ws://'+location.host+location.pathname+'/ws');ws.binaryType='blob';
ws.onopen=()=>msg.textContent='Connected. Start a game on your Mac.';
ws.onmessage=async e=>{if(busy)return;busy=true;try{const b=await createImageBitmap(e.data);x.drawImage(b,0,0,640,480);b.close();msg.textContent=''}catch(_){}busy=false};
ws.onclose=()=>{msg.textContent='Disconnected. Trying again...';setTimeout(open_,1500)}}
open_();
function pos(e){const r=c.getBoundingClientRect();send('t '+((e.clientX-r.left)/r.width).toFixed(4)+' '+((e.clientY-r.top)/r.height).toFixed(4))}
c.onpointerdown=e=>{if(finger!==null)return;finger=e.pointerId;c.setPointerCapture(finger);pos(e)};
c.onpointermove=e=>{if(e.pointerId===finger)pos(e)};
c.onpointerup=c.onpointercancel=e=>{if(e.pointerId===finger){finger=null;send('r')}};
for(const b of document.querySelectorAll('[data-k]')){const up=()=>{if(b.classList.contains('on')){b.classList.remove('on');send('k '+b.dataset.k+' 0')}};
b.onpointerdown=e=>{e.preventDefault();b.setPointerCapture(e.pointerId);b.classList.add('on');send('k '+b.dataset.k+' 1')};
b.onpointerup=b.onpointercancel=up}
document.addEventListener('contextmenu',e=>e.preventDefault());
document.addEventListener('touchmove',e=>e.preventDefault(),{passive:false});
</script></body></html>)html";

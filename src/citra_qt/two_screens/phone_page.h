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
*{box-sizing:border-box;touch-action:none;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none;-webkit-tap-highlight-color:transparent}
:root{--st:max(8px,env(safe-area-inset-top));--sr:max(8px,env(safe-area-inset-right));--sb:max(8px,env(safe-area-inset-bottom));--sl:max(8px,env(safe-area-inset-left));--stick:140px;--pad:126px;--face:156px}
html,body{margin:0;height:100%;overflow:hidden;background:#000;color:#fff;font:700 15px ui-rounded,system-ui}
body{position:fixed;inset:0;display:grid;gap:8px 10px;align-content:space-between;align-items:center;justify-items:center;padding:var(--st) var(--sr) var(--sb) var(--sl);grid-template:"l r" auto "s s" auto "k f" auto "d x" auto / 1fr 1fr}
#screen{grid-area:s;position:relative;width:min(100%,calc((100dvh - 420px)*4/3));min-width:240px;aspect-ratio:4/3;overflow:hidden;background:#000}
canvas{width:100%;height:100%;display:block}
#msg{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;text-align:center;padding:20px 25%;pointer-events:none;text-shadow:0 1px 4px #000}
.row{display:flex;gap:6px}
#l{grid-area:l;justify-self:start}#r{grid-area:r;justify-self:end}#stick{grid-area:k}#d{grid-area:d}#f{grid-area:f}#x{grid-area:x;display:flex;flex-direction:column;gap:8px;align-items:flex-end}
button,#stick{border:1.5px solid rgba(255,255,255,.4);background:rgba(120,135,150,.32);color:#fff;text-shadow:0 1px 3px #000}
button{padding:0;min-width:56px;height:44px;border-radius:13px;font:inherit}
button.on{background:rgba(255,209,102,.75);color:#1E2A36;text-shadow:none}
.pad{position:relative;pointer-events:none}
.pad button{position:absolute;min-width:0;width:33.4%;height:33.4%;pointer-events:auto}
.pad button:nth-child(1){left:33.3%;top:0}.pad button:nth-child(2){left:33.3%;bottom:0}
.pad button:nth-child(3){left:0;top:33.3%}.pad button:nth-child(4){right:0;top:33.3%}
#d{width:var(--pad);height:var(--pad)}#d button{font-size:13px;border-radius:9px}
#f{width:var(--face);height:var(--face)}#f button{border-radius:50%;font-size:19px}
#stick{position:relative;width:var(--stick);height:var(--stick);border-radius:50%}
#knob{position:absolute;left:27%;top:27%;width:46%;height:46%;border-radius:50%;background:rgba(255,255,255,.5);border:1.5px solid rgba(255,255,255,.7);pointer-events:none}
#stick.on #knob{background:rgba(255,209,102,.85)}
#x button{font-size:12px;min-width:52px;height:38px}
button{line-height:1.05}
[data-key]::after{content:attr(data-key);display:block;margin:2px auto 0;font-size:11px;color:#FFD166}
.on[data-key]::after{color:inherit}
#stick i{position:absolute;font:700 12px ui-rounded,system-ui;color:#FFD166;pointer-events:none;transform:translate(-50%,-50%)}
#view button{background:rgba(0,0,0,.35)}
.bare #l,.bare #r,.bare #stick,.bare #d,.bare #f,.bare #main{display:none}
@media(orientation:landscape){
:root{--stick:min(140px,36dvh);--pad:min(120px,33dvh);--face:min(156px,42dvh)}
body{display:block;padding:0}
#screen{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);min-width:0;width:min(100vw,calc(100dvh*4/3));height:auto}
.fill #screen{width:100vw;height:100dvh;aspect-ratio:auto}
#l,#r,#stick,#d,#f,#x{position:absolute}
#l{left:var(--sl);top:var(--st)}#r{right:var(--sr);top:var(--st)}
#stick{left:var(--sl);bottom:var(--sb)}
#d{left:calc(var(--sl) + (var(--stick) - var(--pad))/2);bottom:calc(var(--sb) + var(--stick) + 6px)}
#f{right:var(--sr);bottom:var(--sb)}
#x{right:var(--sr);top:calc(var(--st) + 46px);gap:5px}
#l button,#r button{height:40px}
#x button{height:34px;min-width:48px;font-size:11px}}
@media(orientation:portrait){#fillb{display:none}}
</style></head><body>
<div id="screen"><canvas width="640" height="480"></canvas><div id="msg">Connecting...</div></div>
<div id="l" class="row"><button data-k="8">L</button><button data-k="14">ZL</button></div>
<div id="r" class="row"><button data-k="15">ZR</button><button data-k="9">R</button></div>
<div id="d" class="pad"><button data-k="4" aria-label="D-Pad up">&#9650;&#xFE0E;</button><button data-k="5" aria-label="D-Pad down">&#9660;&#xFE0E;</button><button data-k="6" aria-label="D-Pad left">&#9664;&#xFE0E;</button><button data-k="7" aria-label="D-Pad right">&#9654;&#xFE0E;</button></div>
<div id="stick" role="img" aria-label="Circle Pad"><div id="knob"></div></div>
<div id="f" class="pad"><button data-k="2">X</button><button data-k="1">B</button><button data-k="3">Y</button><button data-k="0">A</button></div>
<div id="x"><div id="main" class="row"><button data-k="11">Select</button><button data-k="16">Home</button><button data-k="10">Start</button></div>
<div id="view" class="row"><button id="fillb">Stretch</button><button id="hideb">Hide</button></div></div>
<script>
const $=i=>document.getElementById(i),c=document.querySelector('canvas'),x=c.getContext('2d'),msg=$('msg'),stick=$('stick'),knob=$('knob'),root=document.documentElement;
let ws,busy=false,next=null,finger=null,thumb=null,last='';
const send=s=>{if(ws&&ws.readyState===1)ws.send(s)};
function connect(){ws=new WebSocket('ws://'+location.host+location.pathname+'/ws');ws.binaryType='blob';
ws.onopen=()=>msg.textContent='Connected. Start a game on your Mac.';
ws.onmessage=async e=>{next=e.data;if(busy)return;busy=true;while(next){const d=next;next=null;try{const b=await createImageBitmap(d);x.drawImage(b,0,0,640,480);b.close();msg.textContent=''}catch(_){}}busy=false};
ws.onclose=()=>{msg.textContent='Disconnected. Trying again...';setTimeout(connect,1500)}}
connect();
function touch(e){const r=c.getBoundingClientRect();send('t '+((e.clientX-r.left)/r.width).toFixed(4)+' '+((e.clientY-r.top)/r.height).toFixed(4))}
function liftTouch(){if(finger!==null){finger=null;send('r')}}
c.onpointerdown=e=>{if(finger!==null)return;finger=e.pointerId;c.setPointerCapture(finger);touch(e)};
c.onpointermove=e=>{if(e.pointerId===finger)touch(e)};
c.onpointerup=c.onpointercancel=e=>{if(e.pointerId===finger)liftTouch()};
function tilt(dx,dy){const m='a '+dx.toFixed(2)+' '+(-dy).toFixed(2);if(m!==last){last=m;send(m)}}
function moveStick(e){const r=stick.getBoundingClientRect(),R=r.width*.36;let dx=(e.clientX-r.left-r.width/2)/R,dy=(e.clientY-r.top-r.height/2)/R;
const n=Math.hypot(dx,dy);if(n>1){dx/=n;dy/=n}
knob.style.transform='translate('+dx*R+'px,'+dy*R+'px)';n<.12?tilt(0,0):tilt(dx,dy)}
function liftStick(){if(thumb!==null){thumb=null;stick.classList.remove('on');knob.style.transform='';tilt(0,0)}}
stick.onpointerdown=e=>{if(thumb!==null)return;e.preventDefault();thumb=e.pointerId;stick.setPointerCapture(thumb);stick.classList.add('on');moveStick(e)};
stick.onpointermove=e=>{if(e.pointerId===thumb)moveStick(e)};
stick.onpointerup=stick.onpointercancel=e=>{if(e.pointerId===thumb)liftStick()};
const keys=[...document.querySelectorAll('[data-k]')];
function liftKey(b){if(b.classList.contains('on')){b.classList.remove('on');send('k '+b.dataset.k+' 0')}}
for(const b of keys){b.onpointerdown=e=>{e.preventDefault();b.setPointerCapture(e.pointerId);b.classList.add('on');send('k '+b.dataset.k+' 1')};
b.onpointerup=b.onpointercancel=()=>liftKey(b)}
const KEYS=/*KEYS*/{};
for(const b of keys)if(KEYS[b.dataset.k])b.dataset.key=KEYS[b.dataset.k];
[[50,9],[50,91],[9,50],[91,50]].forEach(([l,t],n)=>{const k=KEYS[100+n];if(!k)return;const i=document.createElement('i');i.textContent=k;i.style.left=l+'%';i.style.top=t+'%';stick.append(i)});
function liftAll(){liftTouch();liftStick();keys.forEach(liftKey)}
document.addEventListener('visibilitychange',()=>{if(document.hidden)liftAll()});
function toggle(b,name,off,on,start){const show=()=>b.textContent=root.classList.contains(name)?on:off;
try{start=localStorage[name]||start}catch(_){}
if(start==='1')root.classList.add(name);
show();b.onclick=()=>{liftAll();const v=root.classList.toggle(name);try{localStorage[name]=v?'1':'0'}catch(_){}show()}}
toggle($('fillb'),'fill','Stretch','Fit','1');toggle($('hideb'),'bare','Hide','Show','0');
document.addEventListener('contextmenu',e=>e.preventDefault());
document.addEventListener('touchmove',e=>e.preventDefault(),{passive:false});
</script></body></html>)html";

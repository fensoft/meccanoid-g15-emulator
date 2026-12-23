#pragma once
static const char dashboard[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>G15 Lab · BLE Monitor</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0c141c;color:#ecf3fa;font:15px system-ui,sans-serif}
main{max-width:1100px;margin:auto;padding:22px}header,.row,.foot{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
h1,h2,p{margin:0}h1{font-size:26px;letter-spacing:-1px}h1 b,.accent{color:#64e7c4}h2{font-size:17px}
small,p,.foot{color:#a7b9cc;font-size:13px;line-height:1.55}.mono,output,pre,#status{font:13px ui-monospace,Consolas,monospace}
#status{background:#1e303e;padding:9px 13px;border-radius:20px}#status.online{background:#16413a;color:#89ffda}
.grid{display:grid;grid-template-columns:1fr 1.15fr;gap:16px;margin:20px 0 16px}
section{background:#14212e;border:1px solid #293a4a;border-radius:16px;padding:20px;min-width:0}
.scene{background:radial-gradient(#253744 1px,transparent 1px) 0 0/16px 16px,#101b26}
svg{display:block;width:100%;height:265px;margin:5px auto}svg g{transition:transform .19s ease}svg circle{stroke:#94abc1;stroke-width:3}
.row output{font-size:15px;color:#64e7c4}label{display:grid;grid-template-columns:114px 1fr 32px;gap:10px;align-items:center;font-size:14px;margin:13px 0}
input{width:100%;accent-color:#64e7c4;min-width:0}output{text-align:right}
.buttons{display:flex;gap:8px;margin:12px 0}button{cursor:pointer;background:#203347;color:#e8f0f7;border:1px solid #405469;border-radius:9px;padding:9px 14px;font-weight:600}
.buttons button{flex:1;padding:12px 2px;border-bottom:3px solid var(--c)}button:active,.pressed{background:#456076}
hr{border:0;border-top:1px solid #304150;margin:18px 0}
pre{height:184px;overflow:auto;line-height:1.8;background:#0b141d;border-radius:10px;padding:12px;color:#b6cadd;margin:14px 0}
.tx{color:#70e7c5}.err,#error{color:#ffab80}.foot{margin-top:8px}#error:empty{display:none}
@media(max-width:720px){main{padding:14px}.grid{grid-template-columns:1fr}section{padding:15px}svg{height:220px}label{grid-template-columns:105px 1fr 28px}pre{font-size:12px}}
details{margin-top:16px;border:1px solid #304150;border-radius:12px;padding:12px 16px}
summary{cursor:pointer;font-weight:600}summary span{font-size:13px;font-weight:400;color:#64e7c4;margin-left:10px}
#netForm:not([hidden]){display:flex;align-items:end;gap:12px;flex-wrap:wrap;margin:12px 0}
#netForm label{display:grid;grid-template-columns:1fr;gap:5px;margin:0;flex:1 1 190px}
#netForm input{background:#14212e;color:#fff;border:1px solid #405469;border-radius:8px;padding:10px;font-size:16px}
#netForm button{background:#64e7c4;color:#101b26;padding:13px 15px}button:disabled{opacity:.55}
details p{margin-top:9px}a{color:#64e7c4}#netError{color:#ffab80}
#welcome{display:none}
.portal main{max-width:510px;margin:5vh auto}
.portal #status,.portal .grid,.portal main>section{display:none}
.portal #welcome:not([hidden]){display:block;margin:28px 0 16px}
.portal #welcome h2{font-size:23px;margin-bottom:8px}
.portal #network{background:#14212e;padding:20px}
.portal #netForm:not([hidden]){display:grid;grid-template-columns:1fr;gap:16px;margin:20px 0}
.portal #netForm input{background:#0c141c}
.portal #netState{display:block;margin:6px 0 0}
.portal #lan{font-size:16px;overflow-wrap:anywhere}
.portal #openLab{display:block;text-align:center;margin:20px auto}
#openLab{display:none}
</style>
<main>
<header><div><h1>G15 <b>Lab</b></h1><p class="mono">MECCANOID A1B2C3 · ESP32-C6</p></div><div id="status" role="status">Syncing…</div></header>
<div id="welcome"><h2>Set up Wi-Fi</h2><p>You’re connected to G15-Lab. Enter the name and password of your 2.4 GHz network. The board saves them once it connects.</p></div>
<details id="network">
<summary>Home Wi-Fi <span id="netState"></span></summary>
<form id="netForm" hidden method="post" action="/wifi">
<label>Network name (SSID)<input id="ssid" required maxlength="32" autocomplete="off" autocapitalize="none" spellcheck="false"></label>
<label>Password<input id="key" type="password" maxlength="64" autocomplete="new-password" placeholder="Leave blank for an open network"></label>
<button id="join">Join network</button>
</form>
<p id="netHint"></p>
<p id="lan" hidden>On your home network: <a id="address"></a> or <a href="http://g15-lab.local/">g15-lab.local</a></p>
<p id="netError" role="alert"></p>
</details>
<a href="/" id="openLab">Skip Wi-Fi setup and open dashboard →</a>
<div class="grid">
<section class="scene">
<div class="row"><h2>Virtual robot</h2><small id="eyes"></small></div>
<svg viewBox="0 0 340 265" role="img" aria-label="Front view of the G15 with moving arms and indicator lights">
<defs>
<linearGradient id="metal" x2="0" y2="1"><stop stop-color="#f6f9fc"/><stop offset="1" stop-color="#92a9ba"/></linearGradient>
<g id="link"><rect x="-11" y="0" width="22" height="62" rx="8" fill="url(#metal)"/><path d="M0 13V46" stroke="#385064" stroke-width="6" stroke-dasharray="5 6"/></g>
<g id="hand"><path d="M-11 60v12l7 6M11 60v12l-7 6" fill="none" stroke="#b6c8d7" stroke-width="7" stroke-linecap="round"/></g>
</defs>
<ellipse cx="170" cy="248" rx="95" ry="7" fill="#080f17"/>
<path d="M170 58V175M145 174V220M195 174V220" stroke="#839fb5" stroke-width="19"/>
<rect x="121" y="12" width="98" height="53" rx="20" fill="url(#metal)"/>
<rect x="128" y="21" width="84" height="34" rx="15" fill="#101c29"/>
<g id="pupils" fill="#354758"><rect x="142" y="29" width="20" height="17" rx="7"/><rect x="178" y="29" width="20" height="17" rx="7"/></g>
<path d="M102 91H238" stroke="#718ba4" stroke-width="18"/>
<path d="M118 79H222L211 156L195 177H145L129 156Z" fill="url(#metal)"/>
<rect x="132" y="93" width="76" height="53" rx="9" fill="#233545"/>
<text x="170" y="114" text-anchor="middle" fill="#f3f8fa" font-size="16" font-weight="800">G15</text>
<g id="leds" fill="#36485a"><circle cx="146" cy="130" r="6"/><circle cx="162" cy="130" r="6"/><circle cx="178" cy="130" r="6"/><circle cx="194" cy="130" r="6"/></g>
<g transform="translate(103 91)"><g id="arm1"><use href="#link"/><circle id="l1" r="14"/><g transform="translate(0 61)"><g id="arm0"><use href="#link"/><use href="#hand"/><circle id="l0" r="12"/></g></g></g></g>
<g transform="translate(237 91)"><g id="arm2"><use href="#link"/><circle id="l2" r="14"/><g transform="translate(0 61)"><g id="arm3"><use href="#link"/><use href="#hand"/><circle id="l3" r="12"/></g></g></g></g>
<g fill="#283a4b" stroke="#819bb1" stroke-width="4"><rect x="109" y="213" width="55" height="30" rx="10"/><rect x="176" y="213" width="55" height="30" rx="10"/></g>
<path id="w0" d="M185 228h37" stroke="#64e7c4" stroke-width="11"/><path id="w1" d="M118 228h37" stroke="#64e7c4" stroke-width="11"/>
</svg>
<div class="row"><span>Right wheel <output id="right">—</output></span><span>Left wheel <output id="left">—</output></span></div>
</section>
<section>
<div class="row"><h2>Arm joints</h2><small class="accent" id="mode"></small></div>
<div id="joints"></div>
<p id="hint">Positions are shown in raw units (0–255).</p>
<hr><h2>Chest buttons</h2><div class="buttons" id="keys"></div>
<p>Tap a button to simulate a one-second press.</p><p id="error" role="alert"></p>
</section></div>
<section><div class="row"><h2>Bluetooth frames</h2><button id="pause">Pause log</button></div>
<pre id="log">Waiting for a command on FFF2…</pre>
<div class="foot"><span id="stats"></span><span id="routine"></span></div>
</section>
</main>
<script>
const $=id=>document.getElementById(id), colors=['#5aaaff','#ff727c','#57d694','#ffcf59'];
let paused=false;
const portal=location.pathname.endsWith('/setup');
if(portal){
 document.documentElement.classList.add('portal');
 document.title='G15 Lab · Wi-Fi Setup';
 $('network').open=true;
}
let firstWifi=true, posting=false;
$('netForm').onsubmit=async e=>{
 e.preventDefault();
 if(posting)return;
 const ssid=$('ssid').value,key=$('key').value,bytes=new TextEncoder();
 if(bytes.encode(ssid).length>32 || (key && !/^[0-9a-f]{64}$/i.test(key) &&
    (bytes.encode(key).length<8 || bytes.encode(key).length>63))){
   $('netError').textContent='SSID: 1–32 bytes. Password: 8–63 bytes or 64 hexadecimal digits.';
   return;
 }
 posting=true;$('join').disabled=true;$('netError').textContent='';
 try{
   const r=await fetch('/wifi',{method:'POST',headers:{'X-G15-Setup':'1'},body:new URLSearchParams({ssid,key})});
   if(!r.ok)throw Error(r.status===403?'Reconnect to G15-Lab.':'Settings rejected. Check your network details and try again.');
   $('key').value='';
   $('netState').textContent='Connecting…';
 }catch(err){$('netError').textContent=err.message}
 finally{posting=false}
};
function wifi(s){
 if(firstWifi){$('network').open=portal||!!s.setup&&!s.ip;firstWifi=false}
 if(portal){
   $('openLab').textContent=s.ip?'Open dashboard →':'Skip Wi-Fi setup and open dashboard →';
   $('welcome').hidden=!s.setup||!!s.ip;
 }
 $('netForm').hidden=!s.setup;
 $('join').disabled=posting||!!s.joining;
 $('netState').textContent=s.joining?'Connecting…':s.ip?'Connected · '+s.ip:'G15-Lab access point';
 $('lan').hidden=!s.ip;
 if(s.ip){
   $('address').href='http://'+s.ip+'/';
   $('address').textContent=$('address').href;
 }
 $('netHint').textContent=s.joining?'Trying for up to 20 seconds. If Wi-Fi drops, reconnect to G15-Lab.':
   !s.setup?'To change networks, restart the board and join G15-Lab within 90 seconds.':
   s.ip?'Switch back to your home Wi-Fi. G15-Lab turns off 90 seconds after connecting.':
   '2.4 GHz only. The board saves your settings after it connects.';
 if(!posting && !s.joining && s.failed)$('netError').textContent='Connection failed. Check the network name, password and signal strength. The previous profile is unchanged.';
 else if(s.ip && s.saveError)$('netError').textContent='Connected, but the board could not save the network settings.';
}
$('pause').onclick=()=>{paused=!paused;$('pause').textContent=paused?'Resume log':'Pause log'};
async function input(values){
 try{
   const r=await fetch('/input',{method:'POST',body:new URLSearchParams(values)});
   if(!r.ok)throw Error();
   $('error').textContent='';
 }catch{$('error').textContent='Input rejected. Check the mode and connection.'}
}
['Right elbow','Right shoulder','Left shoulder','Left elbow'].forEach((name,i)=>{
 const label=document.createElement('label');
 label.innerHTML=name+'<input type="range" min="0" max="255" disabled><output>—</output>';
 const slider=label.querySelector('input');
 slider.oninput=()=>label.lastChild.value=slider.value;
 slider.onchange=()=>input({joint:i,value:slider.value});
 $('joints').append(label);
 const key=document.createElement('button');
 key.textContent=['Blue','Red','Green','Yellow'][i];
 key.style.setProperty('--c',colors[i]);key.onclick=()=>input({button:i});
 $('keys').append(key);
});
function draw(s){
 wifi(s);
 $('status').textContent=!s.link?'Waiting for BLE':!s.notify?'BLE · notifications off':!s.ready?'BLE · waiting for PIN':'Active session';
 $('status').classList.toggle('online',!!(s.ready&&s.notify));
 $('mode').textContent=s.direct?'BLE control':'Manual input';
 $('hint').textContent=s.direct?'The BLE client controls the arms.':'Move a slider to simulate moving an arm by hand.';
 $('eyes').textContent='RGB · '+s.rgb.join(' / ');
 $('pupils').setAttribute('fill','rgb('+s.rgb.map(v=>Math.round(v*255/7)).join(',')+')');
 s.pose.forEach((v,i)=>{
   const label=$('joints').children[i], slider=label.querySelector('input');
   slider.disabled=!!s.direct;
   if(!slider.matches(':active')){slider.value=v;label.lastChild.value=v}
   const angle=[1,-1,-1,-1][i]*(v-128)*0.63;
   $('arm'+i).setAttribute('transform','rotate('+angle+')');
   $('l'+i).setAttribute('fill',['#243343','#ff6464','#5bcc8c','#fade63','#58a4ff','#f681fa','#69ebff','#ffffff'][s.lights[i]]);
   $('leds').children[i].setAttribute('fill',s.chest&(1<<i)?colors[i]:'#34475a');
   $('keys').children[i].classList.toggle('pressed',!!(s.buttons&(1<<i)));
 });
 s.wheels.forEach((v,i)=>{
   $(i?'right':'left').value=v>0?'+'+v:v;
   $('w'+i).setAttribute('stroke-dasharray',(Math.abs(v)*37/255)+' 40');
   $('w'+i).setAttribute('stroke',v<0?'#ffab80':'#64e7c4');
 });
 $('routine').textContent='Last preset: '+(s.routine||'—');
 if(paused)return;
 $('stats').textContent=s.count+' frames · '+s.rejected+' rejected or unknown · '+s.missed+' unsent replies';
 if(s.log.length){
   const lines=s.log.map(([time,kind,data,len])=>{
     const span=document.createElement('span');
     span.className=kind==='TX'?'tx':kind==='RX'?'':'err';
     span.textContent=(time/1000).toFixed(3).padStart(9)+' s   '+kind.padEnd(5)+data+(len===20?'':' ['+len+' bytes]')+'\n';
     return span;
   });
   $('log').replaceChildren(...lines);
 }
}
async function poll(){
 try{
   const opts=typeof AbortSignal!=='undefined' && AbortSignal.timeout?{signal:AbortSignal.timeout(3000)}:{};
   const r=await fetch('/state',opts);
   if(!r.ok)throw Error();
   const state=await r.json();
   if(portal)wifi(state);else draw(state);
 }catch{
   $('status').textContent='Wi-Fi unavailable';$('status').classList.remove('online');
   if(portal)$('netState').textContent='Connection lost. Check your Wi-Fi network.';
 }
 setTimeout(poll,portal?1000:300);
}
poll();
</script></html>)HTML";

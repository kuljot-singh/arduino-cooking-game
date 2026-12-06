"use strict";

/* ======================= Control panel (SVG, mm, panel centre = 0,0, +y toward the player) ======================= */
const NS="http://www.w3.org/2000/svg";
const panel=document.getElementById("panel");
panel.setAttribute("tabindex","-1");
function el(tag,attrs,parent){ const n=document.createElementNS(NS,tag); for(const k in attrs) n.setAttribute(k,attrs[k]); (parent||panel).appendChild(n); return n; }
const PAINT="#c8243a", PANEL="#f1e4c6", PANEL_EDGE="#cdb78d";
const defs=el("defs",{});
defs.innerHTML = `
 <linearGradient id="pg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#f7ecd3"/><stop offset="1" stop-color="#e6d5b1"/></linearGradient>
 <radialGradient id="knob" cx=".38" cy=".32" r=".75"><stop offset="0" stop-color="#6b6b6b"/><stop offset=".6" stop-color="#262626"/><stop offset="1" stop-color="#0d0d0d"/></radialGradient>
 <radialGradient id="yel" cx=".38" cy=".32" r=".8"><stop offset="0" stop-color="#fff3a6"/><stop offset=".55" stop-color="#f6c419"/><stop offset="1" stop-color="#b58400"/></radialGradient>
 <linearGradient id="lcdg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#b9d84a"/><stop offset="1" stop-color="#9cc13a"/></linearGradient>
 <filter id="glow" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation=".55" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>`;
el("rect",{x:-125,y:-93,width:250,height:186,rx:6,fill:"url(#pg)",stroke:PANEL_EDGE,"stroke-width":.8});

function label(text,x,y,size,extra){ const t=el("text",Object.assign({x,y,"text-anchor":"middle","dominant-baseline":"middle",fill:PAINT,
  "font-family":"'Arial Black','Trebuchet MS',sans-serif","font-weight":900,"font-size":size||5.2,"letter-spacing":.5},extra||{})); t.textContent=text; return t; }

// COOKED sign (frame -40..40 x 74..89.8)
el("rect",{x:-40,y:-89.8,width:80,height:15.8,rx:1.5,fill:"none",stroke:PAINT,"stroke-width":.7,"stroke-dasharray":"2 1.2"});
label("COOKED",0,-81.7,11.5,{"letter-spacing":2.2});
// rail and ticket
el("rect",{x:-104,y:-71.2,width:84,height:1.2,rx:.4,fill:PAINT});
const tk=[]; tk.push("M-102,-63 L-22,-63 L-22,-31");
for(let x=-22,i=0;x>-102;x-=4,i++) tk.push(`L${Math.max(-102,x-2)},${i%2?-31:-29}`);
tk.push("L-102,-31 Z");
el("path",{d:tk.join(" "),fill:"#fffaf0",stroke:PAINT,"stroke-width":.5,"stroke-dasharray":"1.6 1"});
for(const cx of [-86,-38]){ el("rect",{x:cx-2,y:-71,width:4,height:9,rx:.8,fill:"#9aa0a6",stroke:"#5f6368","stroke-width":.3}); }
label("ORDER UP!",-62,-20,6);

// LCD builder (ring 78 x 34.8, window 71.8 x 24.8)
function makeLcd(cx,cy){
  const y=-cy;
  el("rect",{x:cx-39,y:y-17.4,width:78,height:34.8,rx:2,fill:"#1f6b3a",stroke:"#11421f","stroke-width":.5});
  el("rect",{x:cx-35.9,y:y-12.4,width:71.8,height:24.8,rx:1,fill:"#111"});
  el("rect",{x:cx-32.6,y:y-8.4,width:65.2,height:16.8,rx:.6,fill:"url(#lcdg)"});
  const rows=[];
  for(let r=0;r<2;r++){
    const g=el("g",{});
    const cells=[];
    for(let c=0;c<16;c++){
      const x=cx-32+c*4.0, yy=y-7.6+r*8.0;
      el("rect",{x:x+.2,y:yy,width:3.5,height:7.2,fill:"#a8ca40",opacity:.55},g);
      const t=el("text",{x:x+1.95,y:yy+5.6,"text-anchor":"middle","font-family":"ui-monospace,Consolas,'Courier New',monospace","font-weight":700,"font-size":6.3,fill:"#1b2a0c"},g);
      cells.push(t);
    }
    rows.push(cells);
  }
  return rows;
}
const lcdOrder = makeLcd(-62,47);
const lcdKitchen = makeLcd(35,8);
label("KITCHEN",35,18,6);

// 7-segment digits
const SEG = {0:"abcdef",1:"bc",2:"abdeg",3:"abcdg",4:"bcfg",5:"acdfg",6:"acdefg",7:"abc",8:"abcdefg",9:"abcdfg"};
function makeDigit(cx,cy,parent){
  const w=7.6,h=13.6,t=1.35,sk=-0.1;
  const g=el("g",{transform:`translate(${cx},${cy}) skewX(-6)`},parent);
  const hx=w/2, hy=h/2;
  const segs={
    a:[-hx+t*.6,-hy,w-t*1.2,t,true], d:[-hx+t*.6,hy-t,w-t*1.2,t,true], g:[-hx+t*.6,-t/2,w-t*1.2,t,true],
    f:[-hx,-hy+t*.6,t,hy-t*.9,false], b:[hx-t,-hy+t*.6,t,hy-t*.9,false],
    e:[-hx,t*.3,t,hy-t*.9,false], c:[hx-t,t*.3,t,hy-t*.9,false]
  };
  const out={};
  for(const k in segs){ const [x,y,ww,hh]=segs[k]; out[k]=el("rect",{x,y,width:ww,height:hh,rx:.55,fill:"#220707"},g); }
  out.dp=el("circle",{cx:hx+1.3,cy:hy-.6,r:.8,fill:"#220707"},g);
  return out;
}
function setDigit(d,val,dp){
  const on = val===null ? "" : SEG[val];
  for(const k of "abcdefg"){ const lit=on.includes(k); d[k].setAttribute("fill",lit?"#ff3b2f":"#220707"); d[k].setAttribute("filter",lit?"url(#glow)":""); }
  d.dp.setAttribute("fill",dp?"#ff3b2f":"#220707"); d.dp.setAttribute("filter",dp?"url(#glow)":"");
}
// clock: centre (40,58), shown digits at 33.65 / 46.35 / 59.05 (far-left digit hidden)
el("rect",{x:27.86,y:-69.6,width:37.12,height:41.6,rx:1.4,fill:"#160c0a",stroke:"#7a6448","stroke-width":.5});
el("rect",{x:28.6,y:-68.2,width:35.6,height:20.4,rx:1,fill:"#0b0b0b"});
const clockDigits=[33.65,46.35,59.05].map(x=>makeDigit(x,-58));
label("SHIFT",59,-76,6);
// score: centres 74.29 / 86.99 / 99.69
el("rect",{x:67.865,y:-69.6,width:38.25,height:41.6,rx:1.4,fill:"#160c0a",stroke:"#7a6448","stroke-width":.5});
const scoreDigits=[74.29,86.99,99.69].map(x=>{ el("rect",{x:x-6.1,y:-67.6,width:12.2,height:19.2,rx:.8,fill:"#0b0b0b"}); return makeDigit(x,-58); });
label("TIPS",94,-76,6);

// burger art (5,-45)
(function(){
  const g=el("g",{transform:"translate(5,45)",fill:"none",stroke:PAINT,"stroke-width":.9,"stroke-linejoin":"round","stroke-linecap":"round"});
  el("path",{d:"M-13,-3 Q-13,-12 0,-12 Q13,-12 13,-3 Z"},g);
  el("path",{d:"M-14,0 q3.5,-2.5 7,0 t7,0 t7,0 t7,0"},g);
  el("rect",{x:-13.5,y:2,width:27,height:3.6,rx:1.6},g);
  el("path",{d:"M-13,8 L13,8 Q13,12 9,12 L-9,12 Q-13,12 -13,8 Z"},g);
  for(const [x,y] of [[-6,-8],[0,-9.5],[6,-8],[-2,-6],[3.5,-6]]) el("ellipse",{cx:x,cy:y,rx:.8,ry:.45,fill:PAINT,stroke:"none"},g);
})();
// bell art (68,-45)
(function(){
  const g=el("g",{transform:"translate(68,45)",fill:"none",stroke:PAINT,"stroke-width":.9,"stroke-linejoin":"round"});
  el("path",{d:"M-9,4 Q-9,-7 0,-7 Q9,-7 9,4 Z"},g);
  el("rect",{x:-11,y:4,width:22,height:2.4,rx:1},g);
  el("rect",{x:-1.2,y:-9.6,width:2.4,height:2.6,rx:.8},g);
})();

// ACT button (90,-45)
const serveButton=el("g",{style:"cursor:pointer"});
el("rect",{x:80.97,y:36,width:18.06,height:18,rx:3,fill:"#3a3a3a",stroke:"#1d1d1d","stroke-width":.6},serveButton);
const actBtn=el("circle",{cx:90,cy:45,r:6.5,fill:"url(#yel)",stroke:"#8a6500","stroke-width":.5},serveButton);
label("SERVE",90,64,6);
function pressActVisual(down){ actBtn.setAttribute("r",down?6.1:6.5); }
// Both SVG panels and the 3D yellow button operate the same ACT switch.
const clockOrigin=performance.now();
const gameMillis=()=>Math.floor(performance.now()-clockOrigin);
const actSources=new Set();
function pressAct(source,down) {
  if (down) actSources.add(source);
  else actSources.delete(source);
  setAct(actSources.size>0,gameMillis());
  pressActVisual(actSources.size>0);
}
function bindAct(element,hit=()=>true) {
  element.addEventListener("pointerdown",e=>{
    if (e.button!==0 || !hit(e)) return;
    e.preventDefault();
    panel.focus({preventScroll:true});
    element.setPointerCapture(e.pointerId);
    pressAct(e.pointerId,true);
  });
  for (const name of ["pointerup","pointercancel","lostpointercapture"]) {
    element.addEventListener(name,e=>{ if (actSources.has(e.pointerId)) pressAct(e.pointerId,false); });
  }
}
bindAct(serveButton);

// Joystick (-80,-45)
el("circle",{cx:-80,cy:45,r:12.5,fill:"#1a1a1a",stroke:"#3d3d3d","stroke-width":.6});
el("circle",{cx:-80,cy:45,r:9.5,fill:"#f2f2f2",stroke:"#c4c4c4","stroke-width":.4});
for(const [dx,dy] of [[0,-6.8],[0,6.8],[-6.8,0],[6.8,0]]) el("circle",{cx:-80+dx,cy:45+dy,r:.6,fill:"#bbb"});
const knobG=el("g",{style:"cursor:grab"});
el("circle",{cx:0,cy:0,r:6.8,fill:"url(#knob)",stroke:"#000","stroke-width":.4},knobG);
el("circle",{cx:0,cy:0,r:4.2,fill:"none",stroke:"#4a4a4a","stroke-width":.35},knobG);
label("MOVE",-80,70,6);
let knobPos=[0,0], dragging=null;
function setKnob(x,y){ knobPos=[x,y]; knobG.setAttribute("transform",`translate(${-80+x},${45+y})`); }
setKnob(0,0);
function svgPoint(evt){ const p=panel.createSVGPoint(); p.x=evt.clientX; p.y=evt.clientY; return p.matrixTransform(panel.getScreenCTM().inverse()); }
const JOY_R=7;
function stickFromKnob(){
  const [x,y]=knobPos, ax=Math.abs(x), ay=Math.abs(y), th=JOY_R*90/511;
  if(ax<th && ay<th) stickDir=[0,0];
  else stickDir = ay>=ax ? [y<0?-1:1,0] : [0,x>0?1:-1];
  syncDirection();
}
function dragTo(evt){
  const p=svgPoint(evt); let x=p.x+80, y=p.y-45; const d=Math.hypot(x,y);
  if(d>JOY_R){ x*=JOY_R/d; y*=JOY_R/d; } setKnob(x,y); stickFromKnob();
}
knobG.addEventListener("pointerdown",e=>{
  if (dragging!==null || e.button!==0) return;
  e.preventDefault();
  panel.focus({preventScroll:true});
  dragging=e.pointerId;
  knobG.setPointerCapture(e.pointerId);
  dragTo(e);
});
knobG.addEventListener("pointermove",e=>{ if(dragging===e.pointerId) dragTo(e); });
function release(e){ if(dragging===e.pointerId){ dragging=null; setKnob(0,0); stickFromKnob(); } }
knobG.addEventListener("pointerup",release); knobG.addEventListener("pointercancel",release); knobG.addEventListener("lostpointercapture",release);



const keyDirs=[];
let stickDir=[0,0];
function currentDir() {
  if (stickDir[0] || stickDir[1]) return stickDir;
  return keyDirs.length ? KEYMAP[keyDirs[keyDirs.length-1]] : [0,0];
}
function syncDirection() { setDirection(...currentDir(),gameMillis()); }
const KEYMAP = {ArrowUp:[-1,0],KeyW:[-1,0],ArrowDown:[1,0],KeyS:[1,0],ArrowLeft:[0,-1],KeyA:[0,-1],ArrowRight:[0,1],KeyD:[0,1]};
function typingInField(e){ const t=e.target; return t && (t.tagName==="INPUT" || t.tagName==="TEXTAREA"); }

const actKeys=["Space","Enter","NumpadEnter"];
window.addEventListener("keydown",e=>{
  if (typingInField(e) || e.ctrlKey || e.metaKey || e.altKey) return;
  if (KEYMAP[e.code]) {
    e.preventDefault();
    if (!keyDirs.includes(e.code)) { keyDirs.push(e.code); syncDirection(); }
  } else if (actKeys.includes(e.code)) {
    // Keep normal keyboard activation for focused toolbar buttons and links.
    if (e.target.closest?.("button,a[href]")) return;
    e.preventDefault();
    if (!e.repeat) pressAct(e.code,true);
  }
});
window.addEventListener("keyup",e=>{
  const i=keyDirs.indexOf(e.code);
  if (i>=0) { keyDirs.splice(i,1); syncDirection(); }
  if (actSources.has(e.code)) pressAct(e.code,false);
});
function releaseControls() {
  keyDirs.length=0; dragging=null; setKnob(0,0); stickFromKnob();
  actSources.clear(); setAct(false,gameMillis()); pressActVisual(false);
}
window.addEventListener("blur",releaseControls);
document.addEventListener("visibilitychange",()=>{ if (document.hidden) releaseControls(); });
window.addEventListener("storage",e=>{ if (e.key===BEST_KEY || e.key===null) highScore=readBest(); });
document.getElementById("resetBest").addEventListener("click",()=>{ highScore=0; saveBest(); });

/* ======================= Serial-style status line ======================= */
const serialEl=document.getElementById("serial");
const TILE_NAMES=["counter","bun","meat","tomato","lettuce","cheese","chop","stove","plate","bell","trash","floor"];
let lastSerial="";
function serialLine(seconds){
  const facing = S.faceDr<0?'^':S.faceDr>0?'v':S.faceDc<0?'<':'>';
  const ar=S.playerRow+S.faceDr, ac=S.playerCol+S.faceDc;
  let target=0; if(onMap(ar,ac)) target = tileAt(ar,ac)==='.' ? 11 : stationAt(ar,ac);
  const st=["DEMO","READY","COUNT","PLAY","OVER"][S.state];
  const line=`${st} R${S.playerRow} C${S.playerCol} ${facing} | ahead ${TILE_NAMES[target]} | ${Math.floor(seconds/60)}:${String(seconds%60).padStart(2,"0")} | ${S.score} pt`
    + `   (square ${ROW_NAMES[S.playerRow]}${S.playerCol+1}, address ${ledAt(S.playerRow,S.playerCol)} · bulb ${ledAt(S.playerRow,S.playerCol)+1})`;
  if(line!==lastSerial){ serialEl.textContent=line; lastSerial=line; }
}

/* ======================= "First burger" guide (help text only; never changes the game) ======================= */
const GUIDE_STEPS = [
  {t:"Grab a <b>bun</b> (B3) and put it on the <b>plate</b> (E11).",          done:()=>S.plate[IT_BUN][READY]>0},
  {t:"Grab <b>meat</b> (C5) and put it on the <b>stove</b> (C11).",          done:()=>prepOf(ST_COOK).phase!==P_EMPTY},
  {t:"When the kitchen screen says <b>Ready</b>, pick the meat up before it burns.", done:()=>S.held===IT_MEAT && S.heldState===READY},
  {t:"Put the cooked meat on the <b>plate</b>.",                              done:()=>S.plate[IT_MEAT][READY]>0},
  {t:"Face the <b>bell</b> (E7) and press <b>Space / the yellow SERVE button</b> to serve.", done:()=>S.ordersDone>=1}
];
let guideEl=null, guideTicks=[], guideRound=null, guideHTML="";
function initGuide(parent,before){
  const st=document.createElement("style");
  st.textContent=`#guide{margin:0 0 8px;padding:8px 10px;border:1px solid rgba(242,182,50,.35);border-radius:10px;background:rgba(242,182,50,.07);font-size:13px;line-height:1.35}
#guide .gh{display:flex;justify-content:space-between;align-items:center;font-weight:800;color:#f2b632;letter-spacing:.04em}
#guide .gh button{background:none;border:0;color:#c9b89c;cursor:pointer;font:inherit;font-weight:600;padding:0 2px}
#guide ol{margin:6px 0 0;padding-left:20px}#guide li{margin:2px 0;color:#c9b89c}
#guide li.now{color:#f6ecd9}#guide li.ok{color:#7fd38a;text-decoration:line-through;text-decoration-color:rgba(127,211,138,.5)}
#guide .gm{margin-top:5px;color:#f6ecd9}#guide.closed ol,#guide.closed .gm{display:none}`;
  document.head.appendChild(st);
  guideEl=document.createElement("div"); guideEl.id="guide";
  guideEl.innerHTML=`<div class="gh"><span>🍔 First burger · 20 base points</span><button type="button">hide</button></div><ol></ol><div class="gm"></div>`;
  parent.insertBefore(guideEl,before||null);
  const btn=guideEl.querySelector("button");
  let closed=window.innerWidth<760; try{ const v=localStorage.getItem("cooked-guide"); if(v) closed=v==="closed"; }catch(e){}
  const apply=()=>{ guideEl.classList.toggle("closed",closed); btn.textContent=closed?"show":"hide"; };
  btn.addEventListener("click",()=>{ closed=!closed; try{ localStorage.setItem("cooked-guide",closed?"closed":"open"); }catch(e){} apply(); if(typeof dockHeight==="function") dockHeight(); });
  apply();
}
function updateGuide(){
  if(!guideEl) return;
  if(S.state===PLAYING && guideRound!==S.gameEndTime){ guideRound=S.gameEndTime; guideTicks=GUIDE_STEPS.map(()=>false); }
  if(S.state===PLAYING && S.ordersDone>0) guideTicks.fill(true);
  else if(S.state===PLAYING) GUIDE_STEPS.forEach((s,i)=>{ if(!guideTicks[i] && s.done()) guideTicks[i]=true; });
  const now = S.state===PLAYING ? guideTicks.indexOf(false) : -1;
  let msg = S.state===DEMO ? "Move or press <b>Space / SERVE</b> to wake the board."
          : S.state===COUNTDOWN ? "Watch the board. Your shift starts after COOK!"
          : S.state===READY_SCREEN ? "Press <b>Space / the yellow SERVE button</b> to start the round."
          : S.state===OVER ? (S.now-S.gameOverAt<RESULT_HOLD_MS ? "Round complete." : "Press Space / SERVE to play again.")
          : now<0 ? "Served! Next orders add cheese, then lettuce, then tomato. Chop produce three times." : "";
  const html = GUIDE_STEPS.map((s,i)=>`<li class="${S.state===PLAYING&&guideTicks[i]?"ok":i===now?"now":""}">${s.t}</li>`).join("")+"|"+msg;
  if(html===guideHTML) return; guideHTML=html;
  const [li,m]=html.split("|");
  guideEl.querySelector("ol").innerHTML=li; guideEl.querySelector(".gm").innerHTML=m;
}

const lcdShown=[["",""],["",""]];
let panelChanged=true;
function renderLcd(cells,screen){
  for(let r=0;r<2;r++){ const txt=S.rows[screen][r]; if(lcdShown[screen][r]===txt) continue; lcdShown[screen][r]=txt; panelChanged=true;
    for(let c=0;c<16;c++) cells[r][c].textContent = txt[c]===" " ? "" : txt[c]; }
}
const shownDigits=[];
function updatePanel() {
  advanceGame(gameMillis());
  updateDisplay();
  const sec=roundSeconds(), sc=Math.min(S.state===PLAYING ? S.score : highScore,999);
  const dig=[[Math.floor(sec/60),true],[Math.floor(sec%60/10),false],[sec%10,false],
             [sc>=100?Math.floor(sc/100):null,false],[sc>=10?Math.floor(sc/10)%10:null,false],[sc%10,false]];
  dig.forEach((d,i)=>{ const key=d[0]+"|"+d[1]; if(shownDigits[i]===key) return; shownDigits[i]=key; panelChanged=true;
    setDigit(i<3?clockDigits[i]:scoreDigits[i-3],d[0],d[1]); });
  updateGuide();
  renderLcd(lcdOrder,ORDER_LCD); renderLcd(lcdKitchen,KITCHEN_LCD);
  serialLine(sec);
  const changed=panelChanged;
  panelChanged=false;
  return changed;
}

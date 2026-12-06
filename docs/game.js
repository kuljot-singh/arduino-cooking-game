"use strict";

// Classic V18 expo build, 6047fd1. Coordinates are viewed from the player edge.
const GRID = [
  "..##..#......",
  "..B...#...#..",
  "..##M.....K..",
  "......###.#..",
  "##H#..S...P..",
  "......###.#..",
  "..##T.....C..",
  "..L...#...#..",
  "..###.X......"
];
const LEDS = [
  [19, 20, -1, -1, 29, 30, -1, 36, 37, 60, 61, 62, 63],
  [18, 21, -1, 27, 28, 31, -1, 35, 38, 59, -1, 87, 64],
  [17, 22, -1, -1, -1, 32, 33, 34, 39, 58, -1, 86, 65],
  [16, 23, 24, 25, 46, 45, -1, -1, -1, 57, -1, 85, 66],
  [-1, -1, -1, -1, 47, 44, -1, 42, 41, 56, -1, 84, 67],
  [14,  7,  6,  5, 48, 49, -1, -1, -1, 55, -1, 83, 68],
  [13,  8, -1, -1, -1, 50, 51, 52, 53, 54, -1, 82, 69],
  [12,  9, -1,  3,  2,  1, -1, 77, 78, 79, -1, 81, 70],
  [11, 10, -1, -1, -1,  0, -1, 76, 75, 74, 73, 72, 71]
];
const ROWS = 9, COLS = 13, START_ROW = 4, START_COL = 5, NUM_LEDS = 100;
const ROW_NAMES = "ABCDEFGHI";
// Six installed bulbs sit under blocks. The team trimmed addresses 88–99 from the strand.
const DARK_LEDS = {4:[6,3], 15:[4,0], 26:[2,3], 40:[3,8], 43:[4,6], 80:[7,10]};

const GAME_DURATION = 180000, COOK_SECONDS = 4, BURN_SECONDS = 6, CHOPS_REQUIRED = 3;
const FLOOR_BRIGHTNESS = 90, FLOOR_GLOW = 40, FACING_GLOW = 80;
const IT_BUN=1, IT_MEAT=2, IT_TOMATO=3, IT_LETTUCE=4, IT_CHEESE=5, NUM_ITEMS=5;
const ST_CHOP=6, ST_COOK=7, ST_PLATE=8, ST_BELL=9, ST_TRASH=10;
const STATION_TILES = "BMTLHCKPSX";
const ITEM_NAMES = ["", "BUN", "MEAT", "TOM", "LET", "CHZ"];
const ITEM_POINTS = [0, 5, 15, 10, 10, 5];
const ITEM_RGB = [[0,0,0],[180,90,0],[110,20,0],[255,0,0],[0,200,0],[255,200,0]];
const RAW=0, READY=1, BURNT=2;
const P_EMPTY=0, P_PREP=1, P_READY=2, P_BURNT=3;

const DEMO=0, READY_SCREEN=1, COUNTDOWN=2, PLAYING=3, OVER=4;
const MOVE_DELAY=115, JOY_SETTLE_MS=40, ACT_DEBOUNCE_MS=25;
const DEMO_TIMEOUT_MS=30000, COOK_CUE_STEP_MS=60;
const COUNTDOWN_TOTAL_MS=3000 + (COLS + 19) * COOK_CUE_STEP_MS;
const LAST_CALL_MS=15000, CLUTCH_WINDOW_MS=5000, CLUTCH_BONUS=10;
const CLUTCH_RING_MS=140, CHOP_SPARK_STEP_MS=75, RESULT_HOLD_MS=2500;
const BEST_KEY="cooked-best";

function readBest() {
  try {
    const n=Number(localStorage.getItem(BEST_KEY));
    return Number.isInteger(n) && n>=0 && n<=9999 ? n : 0;
  } catch { return 0; }
}
let highScore=readBest();
function saveBest() {
  try { localStorage.setItem(BEST_KEY,String(highScore)); } catch { /* Session-only score. */ }
}

function freshState() {
  return {
    now:0, state:DEMO, preRoundAt:0, gameEndTime:0, gameOverAt:0,
    playerRow:START_ROW, playerCol:START_COL, faceDr:-1, faceDc:0,
    joyDr:0, joyDc:0, moveAt:Infinity, readyStickHeld:false,
    actRaw:false, actStable:false, actAt:Infinity,
    score:0, ordersDone:0, orderStartedAt:0, orderMask:0, newHighScore:false,
    held:0, heldState:RAW, plate:Array.from({length:NUM_ITEMS+1},()=>[0,0,0]),
    prep:[{phase:P_EMPTY,item:0},{phase:P_EMPTY,item:0}], chopPresses:0,
    sparkAt:-Infinity, clutchAt:-Infinity, clutchAtBuzzer:false,
    flashStart:0, flashUntil:0, flashColor:[0,0,0], localFlashStart:-Infinity, localFlashPixel:-1,
    rows:[[pad(""),pad("")],[pad(""),pad("")]], messageUntil:0
  };
}
const S=freshState();
function pad(t){ t = String(t); return (t + " ".repeat(16)).slice(0,16); }
const tileAt = (r,c) => GRID[r][c];
const onMap = (r,c) => r>=0 && r<ROWS && c>=0 && c<COLS;
const ledAt = (r,c) => onMap(r,c) ? LEDS[r][c] : -1;
function stationAt(r,c){ const i = STATION_TILES.indexOf(tileAt(r,c)); return i<0 ? 0 : i+1; }
const bitOf = i => 1<<i;
function orderPoints(){ let p=0; for(let i=1;i<=NUM_ITEMS;i++) if(S.orderMask & bitOf(i)) p+=ITEM_POINTS[i]; return p; }
function clearPlate(){ S.plate.forEach(a=>{a[0]=a[1]=a[2]=0;}); }
function plateHasFood(){ for(let i=1;i<=NUM_ITEMS;i++) if(S.plate[i][0]||S.plate[i][1]||S.plate[i][2]) return true; return false; }
function missingItems(){ let m=S.orderMask; for(let i=1;i<=NUM_ITEMS;i++) if(S.plate[i][READY]) m&=~bitOf(i); return m; }
function plateHasMistake(){
  for(let i=1;i<=NUM_ITEMS;i++){
    const expected = (S.orderMask & bitOf(i)) ? 1 : 0;
    if(S.plate[i][RAW] || S.plate[i][BURNT] || S.plate[i][READY] > expected) return true;
  }
  return false;
}
const plateMatchesOrder = () => !missingItems() && !plateHasMistake();
function prepStationFor(item){ if(item===IT_MEAT) return ST_COOK; if(item===IT_TOMATO||item===IT_LETTUCE) return ST_CHOP; return 0; }
const prepOf = s => S.prep[s===ST_CHOP ? 0 : 1];
function secsUntil(t, now){ const ms = t - now; return ms <= 0 ? 0 : Math.floor((ms + 999) / 1000); }

const ORDER_LCD = 0, KITCHEN_LCD = 1;
function printRow(screen,row,text){ S.rows[screen][row] = pad(text); }
function holdMessage(ms){ S.messageUntil = S.now + ms; }
function showMessage(l1,l2,ms){ printRow(KITCHEN_LCD,0,l1); printRow(ORDER_LCD,1,l2); holdMessage(ms); }
function nope(l1,l2){
  const r=S.playerRow+S.faceDr, c=S.playerCol+S.faceDc;
  S.localFlashPixel = onMap(r,c) ? ledAt(r,c) : -1;
  if(S.localFlashPixel < 0) S.localFlashPixel = ledAt(S.playerRow,S.playerCol);
  S.localFlashStart = S.now;
  showMessage(l1,l2,900);
}
function heldText(){
  const h=S.held;
  if(h===0) return "empty";
  if(S.heldState===BURNT) return "brn "+ITEM_NAMES[h];
  if(prepStationFor(h)===0) return ITEM_NAMES[h];
  if(S.heldState===RAW) return "raw "+ITEM_NAMES[h];
  return (h===IT_MEAT ? "ckd " : "chp ") + ITEM_NAMES[h];
}
function stoveSecondsLeft(now){
  const st = prepOf(ST_COOK);
  if(st.phase!==P_PREP && st.phase!==P_READY) return 0;
  let deadline = st.started + 1000*COOK_SECONDS;
  if(st.phase===P_READY) deadline += 1000*BURN_SECONDS;
  return secsUntil(deadline, now);
}

function speedBonusAt(now) {
  const lost=Math.floor(Math.max(0,now-S.orderStartedAt-15000)/3000);
  return Math.max(0,10-lost);
}

function showOrder() {
  const speed=speedBonusAt(S.now), need=missingItems(), mistake=plateHasMistake();
  const message=S.now<S.messageUntil;
  if (!message && !mistake && need) {
    let top="Need:", bottom="";
    for (let item=1;item<=NUM_ITEMS;item++) {
      if (!(need & bitOf(item))) continue;
      const name=ITEM_NAMES[item];
      if (bottom || top.length+1+name.length>16) bottom+=(bottom?" ":"")+name;
      else top+=" "+name;
    }
    printRow(ORDER_LCD,0,top);
    printRow(ORDER_LCD,1,bottom ? bottom+" +"+orderPoints()+" S+"+speed : "Pts +"+orderPoints()+" Speed+"+speed);
  } else {
    printRow(ORDER_LCD,0,"Order "+(S.ordersDone+1));
    if (!message) printRow(ORDER_LCD,1,mistake ? "Fix plate" : "Serve! Speed+"+speed);
  }
}
function showKitchen(stoveSeconds){
  if(S.now>=S.messageUntil) printRow(KITCHEN_LCD,0,"Hand: "+heldText());
  let stove;
  switch(prepOf(ST_COOK).phase){
    case P_PREP: stove="Cook "+stoveSeconds+"s"; break;
    case P_READY: stove="Ready "+stoveSeconds+"s"; break;
    case P_BURNT: stove="Burnt!"; break;
    default: stove="Stove -";
  }
  stove = stove.padEnd(9);
  const chop = prepOf(ST_CHOP);
  if(chop.phase===P_EMPTY) printRow(KITCHEN_LCD,1,stove+"Chop -");
  else printRow(KITCHEN_LCD,1,stove+ITEM_NAMES[chop.item]+" "+S.chopPresses+"/"+CHOPS_REQUIRED);
}

function countdownCue() { return Math.min(3,Math.floor((S.now-S.preRoundAt)/1000)); }

function updateDisplay() {
  if (S.state===PLAYING) {
    showOrder();
    showKitchen(stoveSecondsLeft(S.now));
    return;
  }
  let top, bottom="", kitchen="", record=false;
  if (S.state===DEMO) { top="COOKED"; bottom="Move or Serve"; }
  if (S.state===READY_SCREEN) { top="Ready?"; bottom="Press Serve!"; }
  if (S.state===COUNTDOWN) top=["3","2","1","COOK!"][countdownCue()];
  if (S.state===OVER) {
    const age=S.now-S.gameOverAt, holding=age<RESULT_HOLD_MS;
    top=S.clutchAtBuzzer && holding ? "CLUTCH +10" : "TIME'S UP!";
    bottom="Final: "+S.score;
    kitchen=holding ? "Round complete" : "Serve to restart";
    record=S.newHighScore && age<3000 && Math.floor(age/400)%2===0;
  }
  printRow(ORDER_LCD,0,top);
  printRow(ORDER_LCD,1,bottom);
  printRow(KITCHEN_LCD,0,record ? "NEW HIGH SCORE!" : "Best: "+highScore);
  printRow(KITCHEN_LCD,1,kitchen);
}

function startFlash(rgb,duration) {
  S.flashColor=rgb;
  S.flashStart=S.now;
  S.flashUntil=S.now+duration;
}

function generateOrder() {
  S.orderStartedAt=S.now;
  S.orderMask=bitOf(IT_BUN)|bitOf(IT_MEAT);
  if (S.ordersDone===1) S.orderMask|=bitOf(IT_CHEESE);
  if (S.ordersDone===2) S.orderMask|=bitOf(IT_LETTUCE);
  if (S.ordersDone===3) S.orderMask|=bitOf(IT_TOMATO);
  if (S.ordersDone>=4) {
    const omit=IT_TOMATO+Math.floor(Math.random()*3);
    S.orderMask|=(bitOf(IT_TOMATO)|bitOf(IT_LETTUCE)|bitOf(IT_CHEESE)) & ~bitOf(omit);
  }
}
function updatePrep(now){
  const st=prepOf(ST_COOK);
  if(st.phase===P_EMPTY || st.phase===P_BURNT) return;
  const el = now - st.started;
  let ph=P_PREP;
  if(el >= 1000*(COOK_SECONDS+BURN_SECONDS)) ph=P_BURNT;
  else if(el >= 1000*COOK_SECONDS) ph=P_READY;
  st.phase=ph;
}


function resetPosition() {
  S.playerRow=START_ROW; S.playerCol=START_COL; S.faceDr=-1; S.faceDc=0;
}

function showReadyScreen() {
  S.state=READY_SCREEN;
  S.preRoundAt=S.now;
  resetPosition();
  // A joystick wake consumes a simultaneous press.
  if (S.actRaw) { S.actStable=true; S.actAt=Infinity; }
}

function startCountdown() {
  S.state=COUNTDOWN;
  S.preRoundAt=S.now;
  S.readyStickHeld=false;
  S.moveAt=Infinity;
}

function startGame() {
  S.state=PLAYING;
  S.gameEndTime=S.now+GAME_DURATION;
  resetPosition();
  S.score=0; S.ordersDone=0; S.newHighScore=false;
  S.held=0; S.heldState=RAW; clearPlate();
  S.prep=[{phase:P_EMPTY,item:0},{phase:P_EMPTY,item:0}];
  S.chopPresses=0; S.sparkAt=-Infinity; S.clutchAt=-Infinity; S.clutchAtBuzzer=false;
  S.localFlashPixel=-1; S.flashUntil=0; S.messageUntil=0;
  scheduleFirstStep();
  generateOrder();
}

function endGame() {
  S.state=OVER;
  S.gameOverAt=S.now;
  S.moveAt=Infinity;
  S.clutchAtBuzzer=S.now-S.clutchAt<3*CLUTCH_RING_MS;
  S.localFlashPixel=-1; S.sparkAt=-Infinity; S.flashUntil=0;
  highScore=Math.max(highScore,readBest());
  S.newHighScore=S.score>highScore;
  if (S.newHighScore) { highScore=S.score; saveBest(); }
  holdMessage(RESULT_HOLD_MS);
}
/* ======================= Station actions ======================= */
function grabItem(item){
  if(S.held!==0){ nope("HANDS FULL!","Use or trash it"); return; }
  S.held=item; S.heldState = prepStationFor(item) ? RAW : READY;
}
function usePrep(s,row,col){
  const p=prepOf(s), stove=(s===ST_COOK);
  if(p.phase===P_EMPTY){
    if(S.held===0){ if(stove) nope("STOVE","Bring raw MEAT"); else nope("CUTTING BOARD","Bring TOM or LET"); return; }
    if(S.heldState===BURNT){ nope("BURNT FOOD!","Take it to trash"); return; }
    if(prepStationFor(S.held)!==s){ if(stove) nope("CAN'T COOK THAT","Only MEAT"); else nope("CAN'T CHOP THAT","Only TOM or LET"); return; }
    if(S.heldState===READY){ nope(stove?"ALREADY COOKED":"ALREADY CHOPPED","Take it to plate"); return; }
    p.item=S.held; p.phase=P_PREP; p.row=row; p.col=col;
    if(stove) p.started=S.now; else S.chopPresses=0;
    S.held=0;
  } else {
    if(S.held!==0){ nope("HANDS FULL!","Use or trash it"); return; }
    if(!stove && p.phase===P_PREP){
      if(++S.chopPresses===CHOPS_REQUIRED) p.phase=P_READY;
      S.sparkRow=row; S.sparkCol=col; S.sparkAt=S.now;
    } else if(stove && p.phase===P_PREP){
      showMessage("STILL COOKING","Wait for Ready",800);
    } else {
      S.held=p.item;
      S.heldState = p.phase===P_READY ? READY : p.phase===P_BURNT ? BURNT : RAW;
      p.item=0; p.phase=P_EMPTY; p.started=0;
    }
  }
}
function usePlate(){
  if(!S.held){ nope("HANDS EMPTY","Bring ingredient"); return; }
  if(S.plate[S.held][S.heldState] < 255) S.plate[S.held][S.heldState]++;
  S.held=0;
}
function ringBell(row,col){
  if(plateMatchesOrder()){
    const speed=speedBonusAt(S.now);
    const left=S.gameEndTime-S.now;
    const clutch=left>0 && left<=CLUTCH_WINDOW_MS;
    const pts=orderPoints()+speed+(clutch ? CLUTCH_BONUS : 0);
    S.score+=pts; S.ordersDone++; clearPlate(); generateOrder();
    printRow(KITCHEN_LCD,0,clutch ? "CLUTCH +10" : "CORRECT! +"+pts);
    printRow(ORDER_LCD,1,"Score "+S.score+" S+"+speed);
    holdMessage(1200);
    if(clutch){
      S.clutchRow=row; S.clutchCol=col; S.clutchAt=S.now; S.flashUntil=0;
    } else startFlash([0,255,0],700);
  } else {
    showMessage("WRONG ORDER!", plateHasMistake() ? "Trash the plate" : "Add needed food", 1200);
    startFlash([255,0,0],400);
  }
}
function useTrash(){
  if(S.held){ S.held=0; S.heldState=RAW; showMessage("ITEM TRASHED","Plate kept",900); }
  else if(plateHasFood()){ clearPlate(); showMessage("PLATE CLEARED","Same order",900); }
}
function interact(){
  const r=S.playerRow+S.faceDr, c=S.playerCol+S.faceDc;
  const s = onMap(r,c) ? stationAt(r,c) : 0;
  if(s===0){ nope("NO STATION","Face a station"); return; }
  if(s<=NUM_ITEMS) grabItem(s);
  else if(s===ST_CHOP||s===ST_COOK) usePrep(s,r,c);
  else if(s===ST_PLATE) usePlate();
  else if(s===ST_BELL) ringBell(r,c);
  else if(s===ST_TRASH) useTrash();
}

// Model the settled stick and debounced ACT at their deadlines, independently
// of animation frames. A slow WebGL frame cannot reorder a chop and a turn.
function scheduleFirstStep() {
  S.moveAt=(S.joyDr || S.joyDc) && S.state!==COUNTDOWN && S.state!==OVER
    ? S.now+JOY_SETTLE_MS : Infinity;
}

function setDirection(dr,dc,now) {
  advanceGame(now);
  if (dr===S.joyDr && dc===S.joyDc) return;
  if (S.readyStickHeld) S.preRoundAt=S.now;
  S.readyStickHeld=false;
  S.joyDr=dr; S.joyDc=dc;
  scheduleFirstStep();
}

function setAct(down,now) {
  advanceGame(now);
  if (S.actRaw===down) return;
  S.actRaw=down;
  S.actAt=down===S.actStable ? Infinity : S.now+ACT_DEBOUNCE_MS;
}

function handleMovement() {
  if (S.state===DEMO) showReadyScreen();
  if (S.state===READY_SCREEN) {
    S.readyStickHeld=true;
    S.preRoundAt=S.now;
    S.moveAt=Infinity;
    return;
  }
  S.moveAt=S.now+MOVE_DELAY;
  S.faceDr=S.joyDr; S.faceDc=S.joyDc;
  const r=S.playerRow+S.faceDr, c=S.playerCol+S.faceDc;
  if (onMap(r,c) && tileAt(r,c)===".") { S.playerRow=r; S.playerCol=c; }
}

function handleAct() {
  S.actStable=S.actRaw;
  S.actAt=Infinity;
  if (!S.actStable) return;
  if (S.state===PLAYING) { updatePrep(S.now); interact(); }
  else if (S.state===DEMO) showReadyScreen();
  else if (S.state===READY_SCREEN || (S.state===OVER && S.now-S.gameOverAt>=RESULT_HOLD_MS)) startCountdown();
}

function stateDeadline() {
  switch (S.state) {
    case READY_SCREEN: return S.readyStickHeld ? Infinity : S.preRoundAt+DEMO_TIMEOUT_MS;
    case COUNTDOWN: return S.preRoundAt+COUNTDOWN_TOTAL_MS;
    case PLAYING: return S.gameEndTime;
    case OVER: return S.gameOverAt+DEMO_TIMEOUT_MS;
    default: return Infinity;
  }
}

function advanceGame(now) {
  now=Math.max(S.now,Math.floor(now));
  let due;
  while ((due=Math.min(stateDeadline(),S.moveAt,S.actAt))<=now) {
    S.now=due;
    // V18 checks the buzzer before movement, then handles ACT, then pregame transitions.
    if (S.state===PLAYING && due===S.gameEndTime) endGame();
    if (due===S.moveAt) handleMovement();
    if (due===S.actAt) handleAct();
    if (due===stateDeadline()) {
      if (S.state===COUNTDOWN) startGame();
      else {
        S.state=DEMO; S.preRoundAt=due;
        scheduleFirstStep();
      }
    }
  }
  S.now=now;
  if (S.state===PLAYING) updatePrep(now);
}

function roundSeconds() {
  if (S.state===PLAYING) return secsUntil(S.gameEndTime,S.now);
  return S.state===OVER ? 0 : GAME_DURATION/1000;
}

// V18 drawBoard(). Colors here are the bytes sent to the RGB strand.
// Each renderer applies its own screen brightness curve only after this step.
function dimTo(rgb,level=FLOOR_BRIGHTNESS) {
  return rgb.map(v=>(v*(level+1))>>8);
}
function playerColor() {
  if (S.state!==PLAYING || !S.held) return [255,255,255];
  if (S.heldState===BURNT) return [255,0,0];
  return ITEM_RGB[S.held].map(v=>S.heldState===RAW ? v>>1 : v);
}

const DEMO_PALETTE=[[255,35,70],[255,150,12],[42,224,92],[5,210,210],[44,88,255],[188,42,255]];
const GOLD=dimTo([255,150,12]), OFF=[0,0,0];
const COOKED_GLYPHS=[
  [7,4,4,4,7], [7,5,5,5,7], [7,5,5,5,7], [5,5,6,5,5], [7,4,6,4,7], [6,5,5,5,6]
];
const EXCLAMATION=[2,2,2,0,2];
const DIGIT_GLYPHS=[[7,1,7,1,7],[7,1,7,4,7],[3,1,1,1,7]];
function glyphLit(glyph,row,col) {
  return row>=0 && row<5 && col>=0 && col<3 && (glyph[row] & (4>>col))!==0;
}
function wordLit(r,c,offset,cue) {
  const x=c-offset;
  if (x<0 || x>=(cue ? 19 : 23)) return false;
  const letter=Math.floor(x/4);
  const glyph=cue && letter===4 ? EXCLAMATION : COOKED_GLYPHS[letter];
  return glyphLit(glyph,r-2,x%4);
}
function countdownLit(r,c,elapsed) {
  const cue=countdownCue();
  if (cue===3) return wordLit(r,c,COLS-1-Math.floor((elapsed-3000)/COOK_CUE_STEP_MS),true);
  return elapsed%1000<800 && glyphLit(DIGIT_GLYPHS[cue],r-4,c-7);
}
function demoColor(r,c,elapsed) {
  const step=Math.floor(elapsed/125), frame=step%16;
  const distance=Math.abs(r-START_ROW)+Math.abs(c-START_COL);
  const ring=Math.max(0,11-frame);
  if (distance===0 && ring===0) return GOLD;
  const rgb=DEMO_PALETTE[(r+c+frame+Math.floor(step/16))%6];
  return dimTo(rgb,distance===ring ? FLOOR_BRIGHTNESS : FLOOR_BRIGHTNESS/3);
}
function effectRing(start,stepMs,count) {
  const ring=1+Math.floor((S.now-start)/stepMs);
  return ring<=count ? ring : 0;
}
function pixelColors() {
  const px=Array(NUM_LEDS).fill(OFF);
  const elapsed=S.now-S.preRoundAt, left=S.gameEndTime-S.now;
  const frame=Math.floor((S.now-S.gameOverAt)/120)%43;
  const clutch=effectRing(S.clutchAt,CLUTCH_RING_MS,3);
  const spark=effectRing(S.sparkAt,CHOP_SPARK_STEP_MS,2);
  const sparkColor=dimTo(spark===1 ? [255,100,0] : [255,215,70]);
  const flashing=S.now<S.flashUntil && Math.floor((S.now-S.flashStart)/200)%2===0;
  const lastCall=S.state===PLAYING && left>0 && left<=LAST_CALL_MS;
  const red=96+39*Math.abs(4-Math.floor((LAST_CALL_MS-left)/100)%8);
  const stove=prepOf(ST_COOK), hot=S.state===PLAYING && stove.phase===P_PREP;
  for (let r=0;r<ROWS;r++) for (let c=0;c<COLS;c++) {
    const idx=LEDS[r][c];
    if (idx<0) continue;
    const facing=S.state===PLAYING && r===S.playerRow+S.faceDr && c===S.playerCol+S.faceDc;
    const edge=r===0 || r===ROWS-1 || c===0 || c===COLS-1;
    let color;
    if (S.state===DEMO) color=demoColor(r,c,elapsed);
    else if (S.state===COUNTDOWN) color=countdownLit(r,c,elapsed) ? GOLD : OFF;
    else if (S.state===OVER && !clutch) color=frame<35 && wordLit(r,c,COLS-1-frame,false) ? GOLD : OFF;
    else if (r===S.playerRow && c===S.playerCol) color=dimTo(playerColor());
    else if (clutch && Math.abs(r-S.clutchRow)+Math.abs(c-S.clutchCol)===clutch) color=GOLD;
    else if (spark && Math.abs(r-S.sparkRow)+Math.abs(c-S.sparkCol)===spark) color=sparkColor;
    else if (flashing) color=dimTo(S.flashColor);
    else if (lastCall && edge) color=dimTo([facing ? 255 : red,0,0]);
    else if (hot && Math.abs(r-stove.row)<=1 && Math.abs(c-stove.col)<=1) color=dimTo([105,0,0]);
    else {
      const g=facing ? FACING_GLOW : FLOOR_GLOW;
      color=dimTo([g,g,g]);
    }
    px[idx]=color;
  }
  const localAge=S.now-S.localFlashStart;
  if (S.localFlashPixel>=0 && localAge<300 && localAge%160<80) px[S.localFlashPixel]=[FLOOR_BRIGHTNESS,0,0];
  return px;
}

// Exercise real LVGL pointer events in the isolated WASM build.
const assert=require('node:assert/strict');
const rgb=new Uint8Array(800*480*3);let paints=0;
global.document={getElementById(){return {getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4),width:w,height:h};},putImageData(d,x,y){paints++;for(let j=0;j<d.height;j++)for(let i=0;i<d.width;i++){let s=(j*d.width+i)*4,t=((j+y)*800+x+i)*3;rgb[t]=d.data[s];rgb[t+1]=d.data[s+1];rgb[t+2]=d.data[s+2];}}};}};}};
const m=require('../web/demo/deck.js'),wait=ms=>new Promise(r=>setTimeout(r,ms));
const pixel=(x,y)=>[...rgb.slice((y*800+x)*3,(y*800+x)*3+3)];
async function click(x,y){m._demo_pointer(x,y,1);await wait(70);m._demo_pointer(x,y,0);await wait(150);}
async function drag(to){m._demo_pointer(245,408,1);await wait(70);for(let x=255;x<=to;x+=10){m._demo_pointer(x,408,1);await wait(20);}m._demo_pointer(to,408,0);await wait(500);}
(async()=>{
 await wait(1200);assert(paints>0,'UI renders');const locked=pixel(80,450);
 await drag(315);assert.deepEqual(pixel(80,450),locked,'Short drag stays locked');
 await drag(558);assert.notDeepEqual(pixel(80,450),locked,'Full drag unlocks');
 await click(175,455);await click(480,185);let yes=pixel(240,285);assert(yes[0]>150&&yes[1]<90,'Home All opens a confirmation, not an immediate action');
 await click(500,285);assert(pixel(240,285)[0]<150,'No dismisses confirmation');
 await click(333,455);const temperature=Buffer.from(rgb);await click(250,72);
 assert.notDeepEqual(Buffer.from(rgb),temperature,'Calibration tab opens inside Printer');
 await click(735,455);await click(738,265); // Ask for approval off, simulator only.
 await click(200,455);await click(480,185);
 assert(pixel(240,285)[0]<150,'Disabled approval skips the confirmation dialog');
 await click(735,455);await click(738,265); // Restore the default.
 await click(200,455);await click(480,185);
 assert(pixel(240,285)[0]>150,'Re-enabled approval restores confirmation');
 await click(500,285);
 m._demo_page(1);await wait(150);const move=Buffer.from(rgb);await click(560,269);
 assert.notDeepEqual(Buffer.from(rgb),move,'Labelled Babystep button opens adjustment overlay');
 await click(650,160);
 assert.equal(m.ccall('demo_last_command','string',[],[]),'SET_GCODE_OFFSET Z_ADJUST=-0.010 MOVE=1 MOVE_SPEED=5','Moving bed up is closer and live Z is accepted during print');
 await click(140,160);
 assert.equal(m.ccall('demo_last_command','string',[],[]),'SET_GCODE_OFFSET Z_ADJUST=0.010 MOVE=1 MOVE_SPEED=5','Moving bed down is farther');
 await click(715,42);
 m._demo_page(6);await wait(150);await click(90,255);await click(738,86);
 m._demo_page(1);await wait(150);await click(560,269);await click(650,160);
 assert.equal(m.ccall('demo_last_command','string',[],[]),'SET_GCODE_OFFSET Z_ADJUST=0.010 MOVE=1 MOVE_SPEED=5','Nozzle up is farther when inversion is off');
 await click(715,42);m._demo_page(6);await wait(150);await click(90,255);await click(738,86);await click(430,175);
 assert(pixel(240,285)[0]>150,'Direct Klipper section retains restart confirmation');
 await click(500,285);await click(90,80);
 m._demo_page(2);await wait(150);await click(700,318);
 const beforeEdit=Buffer.from(rgb);await click(390,116);
 assert.notDeepEqual(Buffer.from(rgb),beforeEdit,'Preset increment changes the draft');
 await click(650,418);await wait(200);await click(700,318);
 assert.notDeepEqual(Buffer.from(rgb),beforeEdit,'Saved preset appears when editor reopens');
 await click(120,418);
 m._demo_page(6);await wait(150);await click(90,130);
 const dashboard=Buffer.from(rgb);await click(738,87);
 assert.notDeepEqual(Buffer.from(rgb),dashboard,'Dashboard sensor switch updates');
 await click(738,87); // Restore the sensor.
 await click(90,80); // Back to Display.
 await click(515,455);const first=Buffer.from(rgb);await click(475,80);assert.notDeepEqual(Buffer.from(rgb),first,'Files pagination changes rendered content');
 m._demo_update_preview(1);await wait(100);await click(290,23);
 const supported=pixel(600,340);assert(supported[0]>100,'Supported update offers an action');
 await click(180,340);m._demo_update_preview(0);await wait(100);await click(290,23);
 assert.notDeepEqual(pixel(600,340),supported,'USB-only popup hides the OTA install action');
 await click(180,340);
 m._demo_reset();await wait(500);assert.deepEqual(pixel(80,450),locked,'Restart returns to lock screen');
 console.log('20 real-LVGL interaction assertions passed; no printer transport linked.');process.exit(0);
})().catch(e=>{console.error(e);process.exit(1);});

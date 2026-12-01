// Headless pixel sink for the same WASM UI. No browser/printer automation.
const fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'..'),out=path.join(root,'web/assets/screens');fs.mkdirSync(out,{recursive:true});
const rgb=Buffer.alloc(800*480*3);let paints=0;
global.document={getElementById(){return {getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4),width:w,height:h};},putImageData(d,x,y){paints++;for(let j=0;j<d.height;j++)for(let i=0;i<d.width;i++){const src=(j*d.width+i)*4,dst=((j+y)*800+x+i)*3;rgb[dst]=d.data[src];rgb[dst+1]=d.data[src+1];rgb[dst+2]=d.data[src+2];}}};}};}};
const m=require('../web/demo/deck.js');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
async function save(name){await sleep(450);fs.writeFileSync(path.join(out,name+'.ppm'),Buffer.concat([Buffer.from('P6\n800 480\n255\n'),rgb]));}
(async()=>{await sleep(900);if(!paints)throw Error('UI did not render');await save('lock');for(const [id,name] of [[0,'home'],[1,'move'],[2,'temperature'],[3,'macros'],[4,'files'],[5,'console'],[6,'settings'],[7,'exclude'],[8,'wifi'],[9,'diagnostics'],[11,'queue'],[12,'health']]){m._demo_page(id);await save(name);}console.log('Captured 13 actual LVGL screens; '+paints+' paint rectangles.');process.exit(0);})().catch(e=>{console.error(e);process.exit(1);});

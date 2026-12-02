'use strict';
const canvas=document.querySelector('#screen');
var Module={locateFile(path,prefix){return prefix+path+'?v=dev20';},onRuntimeInitialized(){document.querySelector('#loading').hidden=true;document.querySelectorAll('button,select').forEach(e=>e.disabled=false);},onAbort(){document.querySelector('#loading').textContent='The preview could not start. Reload this page to try again.';}};
function point(e,down){if(!Module._demo_pointer)return;const r=canvas.getBoundingClientRect();Module._demo_pointer(Math.max(0,Math.min(799,Math.round((e.clientX-r.left)*800/r.width))),Math.max(0,Math.min(479,Math.round((e.clientY-r.top)*480/r.height))),down);}
let pointer=null;canvas.addEventListener('pointerdown',e=>{if(pointer!==null)return;pointer=e.pointerId;canvas.setPointerCapture(pointer);point(e,1);e.preventDefault();});canvas.addEventListener('pointermove',e=>{if(e.pointerId===pointer)point(e,1);});for(const ev of ['pointerup','pointercancel','lostpointercapture'])canvas.addEventListener(ev,e=>{if(e.pointerId===pointer){point(e,0);pointer=null;}});
document.querySelector('#reset').onclick=()=>{Module._demo_reset();};

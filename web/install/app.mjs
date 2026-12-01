import {saveToSerial} from './serial-setup.mjs?v=setup-3';
import {parseConfigs} from './config-parser.mjs';
const $=id=>document.getElementById(id);
function status(id,kind,message){
 const el=$(id);el.classList.add('feedback');el.dataset.state=kind;
 el.setAttribute('role',kind==='error'?'alert':'status');
 const label=document.createElement('strong');label.className='feedback-label';
 label.textContent={success:'Success',error:'Error',pending:'In progress',info:'Info',warning:'Note'}[kind];
 const text=document.createElement('span');text.textContent=message;el.replaceChildren(label,text);
}
const savedFields=['ssid','host','port','utcOffsetMinutes','chamber','aux','light'];
const secretFields=['password','apiKey'];
const memoryKey='klipper-smartdeck-setup-v1';
function restoreFields(storage,fields){
 try{const saved=JSON.parse(storage.getItem(memoryKey)||'{}');
  for(const name of fields){const field=$('setup').elements.namedItem(name),value=saved?.[name];
   if(!field||typeof value!=='string'||value.length>1024)continue;
   if(field.tagName==='SELECT'&&!Array.from(field.options).some(o=>o.value===value))field.add(new Option(value,value));
   field.value=value;
  }
 }catch{/* Browser storage can be disabled. Setup still works. */}
}
function rememberFields(){
 if($('setup-status').dataset.state==='success')status('setup-status','warning','Settings changed. Save again to update the screen.');
 for(const [type,fields] of [['localStorage',savedFields],['sessionStorage',secretFields]]){
  try{const saved={};for(const name of fields)saved[name]=$('setup').elements.namedItem(name).value;
   window[type].setItem(memoryKey,JSON.stringify(saved));
  }catch{/* Never block USB setup when storage is unavailable. */}
 }
}

$('utc-offset').value=-new Date().getTimezoneOffset();
try{restoreFields(window.localStorage,savedFields);}catch{}
try{restoreFields(window.sessionStorage,secretFields);}catch{}
$('setup').addEventListener('input',rememberFields);
$('setup').addEventListener('change',rememberFields);
const boards=await fetch('./boards.json').then(r=>r.json());
for(const b of boards){const option=new Option(b.name,b.id);$('board').add(option);}
let selection=0;
async function selectBoard(){
 const token=++selection,b=boards.find(b=>b.id===$('board').value);
 $('board-status').textContent=b.status;$('install').hidden=true;
 status('firmware-status','pending','Checking firmware availability…');
 if(!b.build){status('firmware-status','warning','No firmware is available for this board yet.');return;}
 const path=`./firmware/${encodeURIComponent(b.id)}/manifest.json`;
 try{const r=await fetch(path);if(!r.ok)throw Error();await r.json();if(token!==selection)return;$('install').setAttribute('manifest',path);$('install').hidden=false;status('firmware-status','info','Firmware available. A clean install erases saved settings.');}
 catch{if(token===selection)status('firmware-status','error','Could not load firmware for this board. Try selecting it again.');}
}
$('board').addEventListener('change',selectBoard);selectBoard();
async function importFiles(files){
 try{
 const list=[...files];if(list.some(f=>f.size>2*1024*1024))throw Error('Each configuration file must be under 2 MB.');
 const result=parseConfigs(await Promise.all(list.map(f=>f.text())));
 for(const role of ['chamber','aux','light']){const select=$(role);select.replaceChildren(new Option('Automatic discovery',''));for(const name of result[role])select.add(new Option(name,name));}
 status('import-status',result.includes.length?'warning':'success',`Read ${result.objects.length} sections from ${list.length} files. ${result.includes.length?'Add the files referenced by include directives too. ':''}Select component mappings below.`);
 }catch(e){status('import-status','error',e.message);}
}
$('configs').addEventListener('change',e=>importFiles(e.target.files));
$('drop').addEventListener('dragover',e=>e.preventDefault());$('drop').addEventListener('drop',e=>{e.preventDefault();importFiles(e.dataTransfer.files);});
$('setup').addEventListener('submit',async e=>{
 e.preventDefault();if(!navigator.serial){status('setup-status','error','Web Serial is unavailable. Use desktop Chrome or Edge over HTTPS or localhost.');return;}
 const data=Object.fromEntries(new FormData(e.target));data.op='configure';data.host=data.host.trim();data.port=Number(data.port);data.utcOffsetMinutes=Number(data.utcOffsetMinutes);
 if(/[\s/:]/.test(data.host)){status('setup-status','error','Enter only the hostname or IP; put the port in its own field.');return;}
 rememberFields();$('save').disabled=true;status('setup-status','pending','Select your display’s USB port to save settings.');
 try{
  await saveToSerial(navigator.serial,data,message=>status('setup-status','pending',message),15000,$('board').value);
  status('setup-status','success','Settings saved on the screen. Check the display for Wi-Fi and Moonraker connection status.');
 }catch(error){status('setup-status','error',error.message);}
 finally{$('save').disabled=false;}
});

$('save').disabled=false;

$('toggle-password').addEventListener('click',()=>{
 const show=$('wifi-password').type==='password';
 $('wifi-password').type=show?'text':'password';
 $('toggle-password').setAttribute('aria-label',show?'Hide Wi-Fi password':'Show Wi-Fi password');
 $('toggle-password').title=show?'Hide password':'Show password';
 $('password-eye-slash').toggleAttribute('hidden',!show);
});

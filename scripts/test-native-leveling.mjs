import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import readline from 'node:readline';
const runtime=path.resolve('tools/native-ui-build/zlplay-native-prototype_artefacts/Release/runtime');
const child=spawn(process.execPath,[path.join(runtime,'remote-helper.cjs'),'--loopback'],{windowsHide:true,stdio:['pipe','pipe','pipe']});
const lines=readline.createInterface({input:child.stdout});let id=0;const pending=new Map();
lines.on('line',line=>{const reply=JSON.parse(line),item=pending.get(reply.id);if(item){pending.delete(reply.id);clearTimeout(item.timer);reply.ok?item.resolve(reply.result):item.reject(Error(reply.error));}});
function rpc(op,extra={}){return new Promise((resolve,reject)=>{const token=++id,timer=setTimeout(()=>reject(Error('Analysis timeout')),45000);pending.set(token,{resolve,reject,timer});child.stdin.write(JSON.stringify({id:token,op,...extra})+'\n');});}
const source=path.resolve('tools/native-ui-tests/Synthetic.wav');assert(fs.existsSync(source));
try{const project={duration:4,sampleRate:48000,tracks:[{gain:1,pan:0,pitch:0,items:[{path:source,position:0,offset:0,length:4,rate:1}],outputLeft:0,outputRight:1}]};const first=await rpc('analyzeLoudness',{project});project.tracks[0].gain=.5;const second=await rpc('analyzeLoudness',{project});assert(Number.isFinite(first.lufs)&&Number.isFinite(first.truePeak));assert(Math.abs(first.lufs-second.lufs-6.0206)<.02);assert(Math.abs(first.truePeak-second.truePeak-6.0206)<.02);console.log('PASS optional native leveling worker: LUFS and true peak track a 6.02 dB gain change');await rpc('cancelAnalysis');}finally{lines.close();child.kill();for(const item of pending.values())clearTimeout(item.timer);}

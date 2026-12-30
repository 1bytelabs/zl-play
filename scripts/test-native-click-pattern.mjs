import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import readline from 'node:readline';
const rate=44100,root=path.resolve('tools/native-ui-tests');
fs.mkdirSync(root,{recursive:true});
function sample(name,level){const data=Buffer.alloc(44+882*2);data.write('RIFF');data.writeUInt32LE(data.length-8,4);data.write('WAVEfmt ',8);data.writeUInt32LE(16,16);data.writeUInt16LE(1,20);data.writeUInt16LE(1,22);data.writeUInt32LE(rate,24);data.writeUInt32LE(rate*2,28);data.writeUInt16LE(2,32);data.writeUInt16LE(16,34);data.write('data',36);data.writeUInt32LE(data.length-44,40);for(let i=0;i<882;i++)data.writeInt16LE(Math.round(level*Math.exp(-i/100)*Math.cos(i*.2)),44+i*2);const file=path.join(root,name);fs.writeFileSync(file,data);return file;}
const worker=spawn(path.resolve(process.argv[2]||'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/runtime/zlplay-audio.exe'),[],{stdio:['pipe','pipe','ignore'],windowsHide:true});
let serial=0;const pending=new Map();const lines=readline.createInterface({input:worker.stdout});lines.on('line',line=>{const reply=JSON.parse(line),call=pending.get(reply.id);if(call){pending.delete(reply.id);clearTimeout(call.timer);reply.ok?call.resolve(reply.result):call.reject(Error(reply.error));}});
function command(value){return new Promise((resolve,reject)=>{const id=++serial,timer=setTimeout(()=>reject(Error('Click pattern timeout')),60000);pending.set(id,{resolve,reject,timer});worker.stdin.write(JSON.stringify({...value,id})+'\n');});}
try{
 await command({op:'clickSounds',normal:sample('Pattern-normal.wav',5000),accent:sample('Pattern-accent.wav',20000)});
 for(const [meter,denominator,pattern] of [[4,4,[false,true,false,true]],[6,8,[false,true,false,true,false,true]],[6,8,Array(6).fill(false)]]){
  const step=60/120*4/denominator;
  await command({op:'load',offline:true,allowEmpty:true,sampleRate:rate,duration:4,tracks:[],master:1,masterLeft:0,masterRight:1,click:true,clickGain:1,clickLeft:0,clickRight:1,meter,clickDenominator:denominator,clickPattern:pattern,tempos:[{time:0,bpm:120}]});
  const result=await command({op:'renderTest',frames:Math.round(rate*step*meter),capture:true});
  const peaks=pattern.map((_,beat)=>{let peak=0;for(let i=Math.round(beat*step*rate);i<Math.round(beat*step*rate)+1000;i++)peak=Math.max(peak,Math.abs(result.samples[i*2]));return peak;});
  assert.ok(peaks.every(x=>x>.03),`missing pulses ${peaks}`);
  const normal=Math.min(...peaks);for(let i=0;i<meter;i++)assert.ok(pattern[i]?peaks[i]>normal*3:Math.abs(peaks[i]-normal)<.01,`accent mismatch ${peaks}`);
 }
 console.log('PASS native click 4/4 and 6/8 arbitrary accent positions and all-normal pattern');
}finally{for(const call of pending.values())clearTimeout(call.timer);lines.close();worker.kill();}

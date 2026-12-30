import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import readline from 'node:readline';
const executable=path.resolve(process.argv[2]||'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/runtime/zlplay-audio.exe');
const fixture=path.resolve('tools/native-ui-tests/Shaker-synthetic-test.wav');
const rate=44100,frames=441,wav=Buffer.alloc(44+frames*2);
wav.write('RIFF');wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22);wav.writeUInt32LE(rate,24);wav.writeUInt32LE(rate*2,28);wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(frames*2,40);
for(let i=0;i<frames;i++)wav.writeInt16LE(30000,44+i*2);
fs.mkdirSync(path.dirname(fixture),{recursive:true});fs.writeFileSync(fixture,wav);
const worker=spawn(executable,[],{stdio:['pipe','pipe','ignore'],windowsHide:true});
const lines=readline.createInterface({input:worker.stdout});let serial=0;const pending=new Map();
lines.on('line',line=>{try{const reply=JSON.parse(line),p=pending.get(reply.id);if(p){clearTimeout(p.timer);pending.delete(reply.id);reply.ok?p.resolve(reply.result):p.reject(Error(reply.error));}}catch{}});
function command(data){return new Promise((resolve,reject)=>{const id=++serial,timer=setTimeout(()=>{pending.delete(id);reject(Error('Shaker worker timeout'));},60000);pending.set(id,{resolve,reject,timer});worker.stdin.write(JSON.stringify({...data,id})+'\n');});}
function config(bpm,half=false,strong=true){return {op:'aux',offline:true,master:0,padEnabled:false,soloEnabled:false,soloBpm:bpm,shakerEnabled:true,shakerPath:fixture,shakerMeter:4,shakerDenominator:4,shakerLeft:2,shakerRight:3,shaker:{division:2,halfSpeed:half,accent:strong?'strong':'soft',volume:.7,pattern:[false,false,false,true]}};}
function peaks(samples){const events=[];let last=-Infinity;for(let i=0;i<samples.length/4;i++){const value=Math.abs(samples[i*4+2]);if(value>.0001){if(i-last>rate*.05)events.push({frame:i,peak:value});else events.at(-1).peak=Math.max(events.at(-1).peak,value);last=i;}assert.equal(samples[i*4],0,'shaker must respect the configured direct output');assert.equal(samples[i*4+1],0,'shaker must not leak into Master');}return events;}
try{
 await command({op:'load',offline:true,sampleRate:rate,duration:60,tracks:[],allowEmpty:true});
 for(const [bpm,half] of [[104,false],[120,false],[136,false],[180,false],[212,false],[212,true]]){
  await command({op:'aux',offline:true,shakerEnabled:false});await command(config(bpm,half));
  const n=Math.floor(8*60/bpm*rate)-10,result=await command({op:'auxRenderTest',frames:n,channels:4});const found=peaks(result.samples);assert.equal(found.length,half?8:16,`hit count at ${bpm}, half=${half}`);assert.ok(result.samples.every(Number.isFinite));assert.ok(found[6].peak>found[0].peak*2,'strong fourth-beat accent');console.log(`PASS shaker ${bpm} BPM${half?' at half speed':''}: ${found.length} sample-clock hits, direct routing, finite output`);
 }
 await command({op:'aux',offline:true,shakerEnabled:false});await command(config(120,false,false));const soft=peaks((await command({op:'auxRenderTest',frames:88200,channels:4})).samples);assert.ok(soft[6].peak>soft[0].peak&&soft[6].peak<soft[0].peak*2);console.log('PASS previous soft accent remains independently selectable');
 // A cached one-shot is reused after the source file changes; no source read occurs on toggles.
 fs.writeFileSync(fixture,'changed fixture');await command({op:'aux',offline:true,shakerEnabled:false});await command(config(120));assert.ok(peaks((await command({op:'auxRenderTest',frames:22050,channels:4})).samples).length>0);console.log('PASS shaker toggles reuse the decoded sample without re-reading source audio');
 await command({op:'aux',offline:true,shakerEnabled:false});await command({op:'auxRenderTest',frames:22050,channels:4,capture:false});const silent=await command({op:'auxRenderTest',frames:22050,channels:4});assert.ok(silent.samples.every(v=>v===0));
 const off=await command({op:'auxRenderTest',frames:441000,channels:4,capture:false});await command(config(212));const on=await command({op:'auxRenderTest',frames:441000,channels:4,capture:false});console.log(`MEASURE isolated auxiliary callback, 10 s of audio: off ${off.callbackMs.toFixed(2)} ms; shaker ${on.callbackMs.toFixed(2)} ms (${(on.callbackMs/100).toFixed(3)}% of one core-equivalent audio time; excludes device/GUI)`);
}finally{worker.kill();lines.close();for(const p of pending.values()){clearTimeout(p.timer);p.reject(Error('Worker closed'));}fs.rmSync(fixture,{force:true});}

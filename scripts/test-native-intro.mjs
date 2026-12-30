import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import readline from 'node:readline';
const executable=path.resolve(process.argv[2]||'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/runtime/zlplay-audio.exe');
const root=path.resolve('tools/native-ui-tests'),rate=44100;
const wave=Buffer.alloc(44+rate*8*2);wave.write('RIFF');wave.writeUInt32LE(wave.length-8,4);wave.write('WAVEfmt ',8);wave.writeUInt32LE(16,16);wave.writeUInt16LE(1,20);wave.writeUInt16LE(1,22);wave.writeUInt32LE(rate,24);wave.writeUInt32LE(rate*2,28);wave.writeUInt16LE(2,32);wave.writeUInt16LE(16,34);wave.write('data',36);wave.writeUInt32LE(wave.length-44,40);
for(let i=0;i<rate*8;i++){const age=i%(rate/2);if(age<441)wave.writeInt16LE(Math.round(20000*Math.exp(-age/80)),44+i*2);}
const clickFile=path.join(root,'Intro-click.wav');fs.writeFileSync(clickFile,wave);
const worker=spawn(executable,[],{stdio:['pipe','pipe','ignore'],windowsHide:true});const pending=new Map();let serial=0;readline.createInterface({input:worker.stdout}).on('line',line=>{try{const reply=JSON.parse(line),call=pending.get(reply.id);if(call){pending.delete(reply.id);clearTimeout(call.timer);reply.ok?call.resolve(reply.result):call.reject(Error(reply.error));}}catch{}});
function command(value){return new Promise((resolve,reject)=>{const id=++serial,timer=setTimeout(()=>reject(Error('Intro timeout')),60000);pending.set(id,{resolve,reject,timer});worker.stdin.write(JSON.stringify({...value,id})+'\n');});}
try{
 for(const native of [true,false]){
  const mix={master:1,masterLeft:0,masterRight:1,clickLeft:64,clickRight:65,click:native,clickGain:1,meter:4,tempos:[{time:0,bpm:120}],loop:{enabled:false},jump:{enabled:false},mix:native?[]:[{gain:1,pan:0,pitch:0,outputLeft:64,outputRight:65,special:'click',effectId:'track:Click',pitchProfile:'instrument'}]};
  await command({...mix,op:'load',offline:true,allowEmpty:true,sampleRate:rate,duration:8,tracks:native?[]:[{...mix.mix[0],items:[{path:clickFile,position:0,offset:0,length:8}]}]});
  await command({op:'clickSounds',normal:clickFile});await command({op:'introSource',native,path:clickFile,barSeconds:2,offset:0,rate:1,gain:1,pan:0});await command({op:'aux',offline:true,soloEnabled:true,soloBpm:120,soloGain:1,soloMeter:4,soloLeft:64,soloRight:65});
  await command({op:'auxRenderTest',frames:rate,channels:2,capture:false});const armed=await command({...mix,op:'play',position:0,handoff:true});assert.ok(Math.abs(armed.launchWaitFrames-rate)<=1);assert.equal(armed.position,0);
  const rendered=await command({op:'auxRenderTest',frames:rate*3,channels:2,capture:true,keepPlaying:true});const samples=rendered.samples;const onsets=[];let prev=0;for(let i=0;i<samples.length/2;i++){const value=Math.abs(samples[i*2]);if(value>.02&&prev<=.02&&(!onsets.length||i-onsets.at(-1)>1000))onsets.push(i);prev=value;}
  assert.ok(onsets.length>=5,JSON.stringify(onsets));for(let i=1;i<onsets.length;i++)assert.ok(Math.abs(onsets[i]-onsets[i-1]-rate/2)<=2,`broken phase ${native}: ${onsets}`);const status=await command({op:'status'});assert.equal(status.underruns,0);assert.equal(status.soloEnabled,false);assert.ok(status.position>1.99&&status.position<2.01);
  await command({...mix,op:'stop'});await command({op:'aux',offline:true,soloEnabled:false,soloImmediateStop:true});console.log(`PASS ${native?'native':'recorded project'} Intro click crosses into song at the next bar with sample-clock beat continuity and zero underruns`);
 }
}finally{worker.kill();}

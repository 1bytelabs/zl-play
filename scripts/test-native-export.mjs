import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import crypto from 'node:crypto';
import {execFileSync,spawn} from 'node:child_process';
import readline from 'node:readline';
const executable=path.resolve(process.argv[2]||'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/ZLPlay Nativo Teste.exe');
const root=path.resolve('tools/native-ui-tests');
const source=path.join(root,'Synthetic.zlplay');
const hash=file=>crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex');
const original=hash(source),audioHash=hash(path.join(root,'Synthetic.wav'));
function render(project,name,args=[]){const report=path.join(root,name+'.json'),output=path.join(root,name+'.mp3');execFileSync(executable,['--project',project,'--export-report',report,'--export-target',output,...args],{windowsHide:true,timeout:120000});const result=JSON.parse(fs.readFileSync(report));assert.equal(result.ok,true,result.error);return {output,result};}
const plain=render(source,'export-plain');assert.equal(plain.result.progress,1);assert.ok(plain.result.bytes>10000);
const routed=JSON.parse(fs.readFileSync(source));routed.settings={...routed.settings,masterOutput:'none',guideOutput:'none',clickOutput:'mono:3',vsOutput:'mono:2'};for(const track of routed.tracks)track.output='none';
const routedFile=path.join(root,'Export-routed.zlplay');fs.writeFileSync(routedFile,JSON.stringify(routed));const ignored=render(routedFile,'export-ignore-live-routes');
const medium=render(source,'export-192',['--export-kbps','192']);assert.ok(medium.result.bytes>plain.result.bytes*1.5);
const high=render(source,'export-320',['--export-kbps','320']);assert.ok(high.result.bytes>plain.result.bytes*1.3);
const silent=render(source,'export-no-channels',['--export-no-tracks','--export-no-click']);assert.equal(silent.result.peak,0,'unselected channels must not be re-enabled by the initial mixer state');
const withAux=structuredClone(routed);withAux.song.key='C';const auxFile=path.join(root,'Export-aux.zlplay');fs.writeFileSync(auxFile,JSON.stringify(withAux));const auxiliary=render(auxFile,'export-with-aux',['--export-no-tracks','--export-no-click','--export-pad-path',path.join(root,'Synthetic.wav'),'--export-shaker']);assert.ok(auxiliary.result.peak>0);
const cancelTarget=path.join(root,'export-cancel.mp3');fs.writeFileSync(cancelTarget,'keep-existing-export');const previous=hash(cancelTarget);const cancelled=render(source,'export-cancel',['--export-cancel']);assert.equal(cancelled.result.peak,-1);assert.equal(hash(cancelTarget),previous);
const worker=spawn(path.join(path.dirname(executable),'runtime',process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio'),[],{stdio:['pipe','pipe','ignore'],windowsHide:true});
const pending=new Map();let serial=0;readline.createInterface({input:worker.stdout}).on('line',line=>{try{const reply=JSON.parse(line),call=pending.get(reply.id);if(call){pending.delete(reply.id);clearTimeout(call.timer);reply.ok?call.resolve(reply.result):call.reject(Error(reply.error));}}catch{}});
function command(value){return new Promise((resolve,reject)=>{const id=++serial,timer=setTimeout(()=>reject(Error('export verification timeout')),60000);pending.set(id,{resolve,reject,timer});worker.stdin.write(JSON.stringify({...value,id})+'\n');});}
try{
 async function inspect(file){const [probe]=await command({op:'probe',files:[{path:file,token:'export'}]});assert.equal(probe.numberOfChannels,2);assert.equal(probe.sampleRate,44100);assert.ok(probe.duration>=3.9&&probe.duration<5.6,`duration ${probe.duration}`);await command({op:'load',offline:true,sampleRate:44100,duration:probe.duration,tracks:[{gain:1,pan:0,pitch:0,outputLeft:0,outputRight:1,items:[{path:file,position:0,offset:0,length:probe.duration}]}]});const audio=await command({op:'renderTest',frames:88200});assert.ok(audio.rms>0&&Number.isFinite(audio.peak));return audio;}
 const a=await inspect(plain.output),b=await inspect(ignored.output);assert.ok(Math.abs(a.rms-b.rms)<1e-6,'physical output assignments must not affect exported audio');await inspect(medium.output);await inspect(high.output);await inspect(auxiliary.output);
 assert.equal(hash(source),original);assert.equal(hash(path.join(root,'Synthetic.wav')),audioHash);
 console.log('PASS native MP3 96/192/320 kbps, stereo decoding, aux pad/shaker, ignored live routes, finite tail, cancellation preserving existing output and unchanged source media');
}finally{worker.kill();}

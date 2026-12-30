// Uses only the application's generated TTS clips, never user recordings.
import path from 'node:path';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createRequire} from 'node:module';
const require=createRequire(import.meta.url),{createSpeechRunner}=require('../native-ui/speech-helper.cjs');
const regionVocabulary=JSON.parse(fs.readFileSync(path.resolve('native-ui/RegionCatalogue.h'),'utf8').split('R\"ZL_CATALOG(')[1].split(')ZL_CATALOG\"')[0]).presets.flatMap(group=>group.items.map(item=>item.name));
const root=path.resolve('app/guide-banks/en/1/sections');
const executable=path.resolve(process.env.ZLPLAY_NATIVE_ENGINE||'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/runtime/zlplay-audio.exe');
const runner=createSpeechRunner(()=>{},{executable});
const {NativeAudio}=require('../desktop/native-audio.cjs');
const probe=new NativeAudio(executable);
const names=['Verse one.mp3','Chorus one.mp3','Bridge.mp3'];
const metadata=await probe.request({op:'probe',files:names.map((name,i)=>({path:path.join(root,name),token:String(i)}))});probe.close();
try{
  const regions=await runner.recognize({regionVocabulary,language:'en',duration:9,tempo:{bpm:120,points:[{time:0,bpm:120}]},tracks:[{items:names.map((file,i)=>({nativeRef:path.join(root,file),position:i*3,offset:0,length:metadata[i].duration,rate:1}))}]});
  assert(regions.length>=2,'Generated guide did not produce enough region suggestions');
  assert(regions.every(region=>region.end>region.start&&region.reviewed===false&&Math.abs(region.start*2-Math.round(region.start*2))<1e-7));
  assert.ok(regions.at(-1).end<=9&&regions.at(-1).end>regions.at(-1).start,'normalized final region stays within the source duration');
  console.log('PASS native speech export/recognition with generated guide clips: '+regions.map(region=>region.name).join(', '));
}finally{runner.close();}

// Portuguese catalogue cues must remain distinct, particularly Coro/Refrão.
const ptRoot=path.resolve('app/guide-banks/pt/2/sections');
const ptNames=['Intro.mp3','Coro.mp3','Refrão.mp3','Final.mp3'];
const ptProbe=new NativeAudio(executable);
const ptMeta=await ptProbe.request({op:'probe',files:ptNames.map((name,i)=>({path:path.join(ptRoot,name),token:String(i)}))});ptProbe.close();
const progressEvents=[];const ptRunner=createSpeechRunner(event=>{if(event.event==='speechProgress')progressEvents.push(event.percent);},{executable});
try{
 const regions=await ptRunner.recognize({regionVocabulary,language:'pt',duration:12,tempo:{bpm:120,points:[{time:0,bpm:120}]},tracks:[{items:ptNames.map((file,i)=>({nativeRef:path.join(ptRoot,file),position:i*3,offset:0,length:ptMeta[i].duration,rate:1}))}]});
 assert.deepEqual(regions.map(r=>r.name),['Intro','Coro','Refrão','Final']);
 assert.ok(progressEvents.includes(100)&&progressEvents.every((value,index)=>Number.isFinite(value)&&(index===0||value>=progressEvents[index-1])),'real speech progress is monotonic and completes');
 console.log('PASS Portuguese generated voice cues: '+regions.map(r=>r.name).join(', '));
}finally{ptRunner.close();}

// Repeat identical cues and vary their surrounding silence; unknown guide commands must stay unknown.
const cues=['Intro','Pré-refrão','Refrão','Instrumental','Verso','Grande pausa','Coro','Pré-refrão','Instrumental','Final','Refrão','Final','Grande pausa','Rap','Sobe o tom'];
const samples=[1,2].flatMap(voice=>cues.map((name,index)=>({voice,name,index,position:(voice-1)*cues.length*3+(index===5?13:index*3)})));
const files=samples.map(({voice,name})=>path.resolve(`app/guide-banks/pt/${voice}/${['Sobe o tom','Grande pausa'].includes(name)?'cues':'sections'}/${name}.mp3`));
const sampleProbe=new NativeAudio(executable);const sampleMeta=await sampleProbe.request({op:'probe',files:files.map(path=>({path}))});sampleProbe.close();
const events=[],repeatRunner=createSpeechRunner(event=>events.push(event),{executable});const started=Date.now();
try{
 const duration=samples.length*3;
 const result=await repeatRunner.recognize({regionVocabulary,language:'pt',duration,tempo:{bpm:232},tracks:[{items:files.map((nativeRef,i)=>({nativeRef,position:samples[i].position,offset:0,length:sampleMeta[i].duration,rate:1}))}]});
 assert.deepEqual(result.map(r=>r.name),samples.filter(({index})=>index!==5).map(({name})=>['Rap','Sobe o tom'].includes(name)?'Não identificado':name==='Pré-refrão'?'Pre-Refrão':name==='Grande pausa'?'Grande Pausa':name),JSON.stringify(result.map(r=>({name:r.name,text:r.text}))));
 assert.ok(events.length>2&&events.every((e,i)=>Number.isFinite(e.throughTime)&&e.throughTime>=0&&e.throughTime<=duration&&(!i||e.throughTime>=events[i-1].throughTime)),'guide coverage follows real monotonic processed source positions');
 assert.equal(events.at(-1).throughTime,duration);
 console.log(`PASS Portuguese Pre-Refrão/Refrão/Final/Instrumental in both voices, close Verso/Grande Pausa keeps Verso, distant Grande Pausa remains, unknown cues and actual guide coverage (${((Date.now()-started)/1000).toFixed(1)} s for ${samples.length} synthetic cues)`);
}finally{repeatRunner.close();}

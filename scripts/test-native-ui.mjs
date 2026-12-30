import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawn, execFileSync} from 'node:child_process';
import readline from 'node:readline';
import crypto from 'node:crypto';

const root = path.resolve('.');
const executable = path.resolve(process.argv[2] || 'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/ZLPlay Nativo Teste.exe');
const fixture = path.join(root, 'tools/native-ui-tests');
fs.mkdirSync(fixture, {recursive:true});
fs.copyFileSync(path.join(root,'tests/fixtures/track-role-names.tsv'),path.join(fixture,'track-role-names.tsv'));
const rate = 48000, frames = rate * 4, wav = Buffer.alloc(44 + frames * 4);
wav.write('RIFF'); wav.writeUInt32LE(wav.length - 8, 4); wav.write('WAVEfmt ', 8); wav.writeUInt32LE(16, 16);
wav.writeUInt16LE(1, 20); wav.writeUInt16LE(2, 22); wav.writeUInt32LE(rate, 24); wav.writeUInt32LE(rate * 4, 28);
wav.writeUInt16LE(4, 32); wav.writeUInt16LE(16, 34); wav.write('data', 36); wav.writeUInt32LE(frames * 4, 40);
for (let i = 0; i < frames; i++) {
  const value = Math.round(Math.sin(2 * Math.PI * 110 * i / rate) * 4000);
  wav.writeInt16LE(value, 44 + i * 4); wav.writeInt16LE(value, 46 + i * 4);
}
const audio = path.join(fixture, 'Synthetic.wav'); fs.writeFileSync(audio, wav);
const longWave=Buffer.alloc(44+rate*40*4);wav.copy(longWave,0,0,44);longWave.writeUInt32LE(longWave.length-8,4);longWave.writeUInt32LE(longWave.length-44,40);for(let offset=44;offset<longWave.length;offset+=wav.length-44)wav.copy(longWave,offset,44,Math.min(wav.length,44+longWave.length-offset));fs.writeFileSync(path.join(fixture,'Long.wav'),longWave);

const document = {customTop:'preserve-top',settings:{customSetting:'preserve-setting'},format:'tom-certo-project', formatVersion:1, song:{title:'Native prototype test', bpm:120},
  tracks:['Click_1', 'Voz Guia_1', 'Bass', 'Piano', 'Keys Strings', 'Drums'].map(name => ({name, volume:.12,customTrack:'preserve-track',
    items:[{file:'Synthetic.wav', position:.02, offset:.1, length:2.8,customClip:'preserve-clip'}, {file:'Synthetic.wav', muted:true, length:3.9}]})),
  regions:[{name:'Verso',presetId:'Verso 1', start:0, end:1.4, color:'#4478c0'}, {name:'Refrão', start:1.4, end:2.82, color:'#329b6c'}]};
const project = path.join(fixture, 'Synthetic.zlplay'); fs.writeFileSync(project, JSON.stringify(document));
const digest = file => crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex');
const originalAudio = digest(audio), originalProject = digest(project);
const report = path.join(fixture, 'report.json');
function run(file, pitch=0, language='pt-BR', valid=true) {
  fs.rmSync(report, {force:true});
  try { execFileSync(executable, ['--project', file, '--offline-report', report, '--transpose', String(pitch), '--language', language], {timeout:60000, windowsHide:true}); }
  catch (error) { if (valid) throw error; }
  assert.ok(fs.existsSync(report), 'Prototype did not write its offline result');
  const data = JSON.parse(fs.readFileSync(report)); assert.equal(data.ok, valid); return data;
}
const enginePath = process.env.ZLPLAY_NATIVE_ENGINE || path.join(root, 'native/bin', process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio');
const worker = spawn(enginePath, [], {stdio:['pipe','pipe','ignore'], windowsHide:true});
const lines = readline.createInterface({input:worker.stdout});
let serial = 0; const pending = new Map();
lines.on('line', line => { try { const reply = JSON.parse(line); const item = pending.get(reply.id); if (item) { clearTimeout(item.timer); pending.delete(reply.id); reply.ok ? item.resolve(reply.result) : item.reject(Error(reply.error)); } } catch {} });
function command(data) { return new Promise((resolve, reject) => { const id=++serial; const timer=setTimeout(()=>{pending.delete(id);reject(Error('Engine timeout'));},60000);pending.set(id,{resolve,reject,timer}); worker.stdin.write(JSON.stringify({...data,id})+'\n'); }); }
try {
  for (const pitch of [0,3]) {
    const data = run(project,pitch);
    assert.equal(data.tracks,6); assert.equal(data.regions,2); assert.ok(Math.abs(data.duration-3.9)<1e-8);
    assert.equal(data.request.tracks[0].special,'click'); assert.equal(data.request.tracks[1].special,'guide');
    assert.deepEqual(data.request.tracks.map(t=>t.pitchProfile),['instrument','instrument','bass','piano','instrument','instrument']);
    assert.deepEqual(data.request.tracks.map(t=>t.pitch),[0,0,pitch,pitch,pitch,0]);
    assert.equal(data.request.tracks[2].items.length,1); assert.equal(data.request.tracks[2].items[0].offset,.1);
    await command(data.request);
    const expected=await command({op:'renderTest',frames:4096,capture:true});
    assert.equal(data.rendered.samples.length,expected.samples.length);
    let error=0; for(let i=0;i<expected.samples.length;i++) error=Math.max(error,Math.abs(expected.samples[i]-data.rendered.samples[i]));
    assert.ok(error<1e-6,`Prototype and standalone engine differ: ${error}`);
    assert.ok(data.rendered.rms>.001, 'Synthetic render is silent');
    console.log(`PASS native/standalone sample parity, ${pitch} semitones; max difference ${error}`);
  }
  const missing=path.join(fixture,'Missing.zlplay'); const broken=structuredClone(document); broken.tracks[0].items[0].file='absent.wav'; fs.writeFileSync(missing,JSON.stringify(broken));
  assert.equal(run(missing,0,'en').request.tracks[0].items.length,0);
  assert.equal(run(missing,0,'es').tracks,6);
  const empty=path.join(fixture,'empty');fs.mkdirSync(empty,{recursive:true});assert.match(run(empty,0,'pt-BR',false).error,/Nenhum áudio/);
  for(const name of ['rpp','rpp-no-click'])fs.mkdirSync(path.join(fixture,name),{recursive:true});
  fs.copyFileSync(audio,path.join(fixture,'rpp','Click_1.wav'));fs.copyFileSync(audio,path.join(fixture,'rpp','Piano.wav'));fs.copyFileSync(audio,path.join(fixture,'rpp-no-click','Piano.wav'));
  const rpp=['<REAPER_PROJECT 0.1','TEMPO 120 4 4','MARKER 1 0 "Intro" 1 16777471 R','MARKER 1 2 "" 1 0','<TRACK','NAME "Click"','<ITEM','POSITION 0','LENGTH 4','<SOURCE CLICK','>','>','>','<TRACK','NAME "Keys"','VOLPAN 0.5 0','ISBUS 1 1','>','<TRACK','NAME "Piano"','ISBUS 2 -1','<ITEM','POSITION 0','SOFFS 0.1','LENGTH 3.9','<SOURCE WAVE','FILE "Piano.wav"','>','>','>','>'].join('\n');
  for(const name of ['rpp','rpp-no-click'])fs.writeFileSync(path.join(fixture,name,'Source.rpp'),rpp);
  fs.writeFileSync(path.join(fixture,'Set.zlset'),JSON.stringify({type:'zlplay-library',order:['Second','First'],songs:[{name:'First',folder:'rpp',source:'rpp/Source.rpp'},{name:'Second',folder:'rpp-no-click',source:'rpp-no-click/Source.rpp'}]}));
  const scan=path.join(fixture,'setlist-scan');
  for(const name of ['Song 2','Song 10','Song 20'])fs.mkdirSync(path.join(scan,name),{recursive:true});
  fs.writeFileSync(path.join(scan,'Song 2','Source.zlplay'),JSON.stringify(document));fs.writeFileSync(path.join(scan,'Song 2','Source.rpp'),rpp);fs.writeFileSync(path.join(scan,'Song 10','Source.rpp'),rpp);
  fs.mkdirSync(path.join(scan,'Song 2','Audio'),{recursive:true});fs.copyFileSync(audio,path.join(scan,'Song 2','Audio','Piano.wav'));fs.copyFileSync(audio,path.join(scan,'Song 20','Piano.wav'));
  fs.mkdirSync(path.join(fixture,'rpp-vs'),{recursive:true});fs.writeFileSync(path.join(fixture,'rpp-vs','Source.rpp'),rpp.replace('TEMPO 120 4 4','TEMPO 120 4 4\n<TRACK\nNAME "VS"\nVOLPAN 0.6 0\nISBUS 1 1\n>'));
  const models=path.join(fixture,'models.json');execFileSync(executable,['--model-report',models,'--fixtures',fixture],{timeout:60000,windowsHide:true});const checked=JSON.parse(fs.readFileSync(models));assert.equal(checked.ok,true,checked.error);console.log('PASS '+checked.checks.length+' native persistence/RPP/setlist/automation checks');
  const padReport=path.join(fixture,"pad-policy.json");execFileSync(executable,["--pad-report",padReport,"--fixtures",fixture],{timeout:60000,windowsHide:true});assert.equal(JSON.parse(fs.readFileSync(padReport)).ok,true);console.log("PASS silent opening, global Auto Pad transitions, effective key and unconditional song markers");
  const uiReport=path.join(fixture,'ui-report.txt');execFileSync(executable,['--ui-report',uiReport,'--fixtures',fixture],{timeout:60000,windowsHide:true});assert.equal(fs.readFileSync(uiReport,'utf8').trim(),'OK');console.log('PASS native EQ/controls/groups rendering with missing settings and empty meters');
  const layoutReport=path.join(fixture,'layout.json');execFileSync(executable,['--layout-report',layoutReport],{timeout:30000,windowsHide:true});const layout=JSON.parse(fs.readFileSync(layoutReport));assert.equal(layout.ok,true,layout.error);assert.equal(layout.sizes.length,4);console.log('PASS performance layout order and transport bounds at notebook and desktop sizes');
  process.stdout.write(execFileSync(process.execPath,[path.join(root,'scripts/test-native-sequence.mjs'),path.join(path.dirname(executable),'runtime',process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio')],{timeout:120000,windowsHide:true}));
  process.stdout.write(execFileSync(process.execPath,[path.join(root,'scripts/test-native-shaker.mjs'),path.join(path.dirname(executable),'runtime',process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio')],{timeout:120000,windowsHide:true}));
  process.stdout.write(execFileSync(process.execPath,[path.join(root,'scripts/test-native-click-pattern.mjs'),path.join(path.dirname(executable),'runtime',process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio')],{timeout:120000,windowsHide:true}));
  process.stdout.write(execFileSync(process.execPath,[path.join(root,'scripts/test-native-intro.mjs'),path.join(path.dirname(executable),'runtime',process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio')],{timeout:120000,windowsHide:true}));
  process.stdout.write(execFileSync(process.execPath,[path.join(root,'scripts/test-native-export.mjs'),executable],{timeout:120000,windowsHide:true}));
  assert.equal(digest(audio),originalAudio);assert.equal(digest(project),originalProject);
  console.log('PASS missing media, empty folder, languages and read-only loading');
} finally {
  for (const item of pending.values()) clearTimeout(item.timer);
  lines.close(); worker.stdin.end(); worker.kill();
}

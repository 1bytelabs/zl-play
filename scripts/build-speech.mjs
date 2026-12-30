import {spawnSync} from 'node:child_process';
import fs from 'node:fs';
import crypto from 'node:crypto';
import path from 'node:path';
const source=path.resolve(process.env.ZLPLAY_WHISPER_SOURCE_DIR||'.cache/whisper.cpp'),build=path.join(source,'build'),cmake=process.env.CMAKE||'cmake',revision='9386f239401074690479731c1e41683fbbeac557';
function run(exe,args,cwd=process.cwd()){const r=spawnSync(exe,args,{cwd,stdio:'inherit'});if(r.error||r.status!==0)throw Error('Command failed: '+exe);}
const archive=process.env.ZLPLAY_WHISPER_SOURCE_ARCHIVE;
if(archive&&!fs.existsSync(path.join(source,'.git'))){
  const expected='eba56cee551b83832a5185928610e3560e151520e153e20f347a4adc658cd0a1';
  if(crypto.createHash('sha256').update(fs.readFileSync(archive)).digest('hex')!==expected)throw Error('Unexpected offline whisper source archive');
  fs.mkdirSync(source,{recursive:true});const marker=path.join(source,'.zlplay-source-sha256');
  if(!fs.existsSync(marker)){
    if(fs.readdirSync(source).length)throw Error('Offline whisper source directory must be empty');
    run(cmake,['-E','tar','xf',path.resolve(archive)],source);fs.writeFileSync(marker,expected+'\n');
  }else if(fs.readFileSync(marker,'utf8').trim()!==expected)throw Error('Offline whisper source marker mismatch');
}else{
  if(!fs.existsSync(path.join(source,'.git'))){fs.mkdirSync(source,{recursive:true});run('git',['init',source]);run('git',['remote','add','origin','https://github.com/ggml-org/whisper.cpp.git'],source);run('git',['fetch','--depth','1','origin',revision],source);run('git',['checkout','--detach','FETCH_HEAD'],source);}
  const head=spawnSync('git',['rev-parse','HEAD'],{cwd:source,encoding:'utf8'});if(head.status!==0||head.stdout.trim()!==revision)throw Error('Unexpected whisper.cpp revision. Use a clean .cache/whisper.cpp directory.');
}
if(process.argv.includes('--verify-source')){console.log('PASS pinned Whisper source '+revision);process.exit(0);}
const common=path.join(source,'examples/common.cpp');let text=fs.readFileSync(common,'utf8');if(!text.includes('#include <algorithm>'))fs.writeFileSync(common,'#include <algorithm>\n'+text);
run(cmake,['-S',source,'-B',build,'-DCMAKE_BUILD_TYPE=Release','-DBUILD_SHARED_LIBS=OFF','-DGGML_STATIC=ON','-DGGML_OPENMP=OFF','-DGGML_NATIVE=OFF','-DGGML_METAL=OFF','-DGGML_BLAS=OFF','-DGGML_AVX=OFF','-DGGML_AVX2=OFF','-DGGML_FMA=OFF','-DGGML_F16C=OFF','-DGGML_BMI2=OFF','-DWHISPER_BUILD_TESTS=OFF']);
run(cmake,['--build',build,'--config','Release','--target','whisper-cli','--parallel','4']);
const name=process.platform==='win32'?'whisper-cli.exe':'whisper-cli',from=[path.join(build,'bin/Release',name),path.join(build,'bin',name)].find(p=>fs.existsSync(p));if(!from)throw Error('whisper-cli output was not found.');fs.mkdirSync('native/speech',{recursive:true});const dest=path.join('native/speech',name);fs.copyFileSync(from,dest);if(process.platform!=='win32')fs.chmodSync(dest,0o755);fs.copyFileSync(path.join(source,'LICENSE'),'native/speech/WHISPER-LICENSE.txt');

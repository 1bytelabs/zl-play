// Optional LAN transport. Playback and rendering remain in the native process.
'use strict';
const readline=require('node:readline'),fs=require('node:fs'),path=require('node:path');
const {RemoteHost}=require(fs.existsSync(path.join(__dirname,'remote-host.cjs'))?'./remote-host.cjs':'../desktop/remote-host.cjs');
let serial=0,closed=false,bridge=null,socketServer=null,speech=null,analysis=null;const pending=new Map();
const send=value=>{if(!closed)(bridge||process.stdout).write(JSON.stringify(value)+'\n');};
const host=new RemoteHost({host:process.argv.includes('--loopback')?'127.0.0.1':'0.0.0.0',command:command=>new Promise((resolve,reject)=>{const token=++serial,timer=setTimeout(()=>{pending.delete(token);reject(Error('Native command timeout'));},8000);pending.set(token,{resolve,reject,timer});send({event:'command',token,command});})});
async function request(message){
  if(message.op==='answer'){const item=pending.get(message.token);if(item){clearTimeout(item.timer);pending.delete(message.token);message.error?item.reject(Error('Command rejected')):item.resolve(message.state);}return;}
  if(message.op==='publish'){host.publish(message.state);if(message.id)send({id:message.id,ok:true,result:true});return;}
  let result;
  if(message.op==='start'){await host.start();const invitation=host.invite(),qr=require('qrcode').create(invitation,{errorCorrectionLevel:'M'});result={...host.status(),invitation,qr:{size:qr.modules.size,data:Array.from(qr.modules.data)}};}
  else if(message.op==='recognizeGuide'){speech||=require('./speech-helper.cjs').createSpeechRunner(send);result=await speech.recognize(message);}
  else if(message.op==='cancelGuide'){result=speech?speech.cancel():true;}
  else if(message.op==='analyzeLoudness'){
    if(analysis)throw Error('ANALYSIS_BUSY');
    const {NativeAudio}=require(fs.existsSync(path.join(__dirname,'native-audio.cjs'))?'./native-audio.cjs':'../desktop/native-audio.cjs');
    const executable=path.join(__dirname,process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio');
    const worker=new NativeAudio(executable);analysis=worker;
    try{const data=structuredClone(message.project);if(!Array.isArray(data?.tracks)||!data.tracks.length||data.tracks.length>256||!Number.isFinite(data.duration)||data.duration<=0||data.duration>21600)throw Error('INVALID_ANALYSIS_PROJECT');
      data.op='load';data.offline=true;data.master=1;data.click=false;
      await worker.request(data,60000);result=await worker.request({op:'analyzeLoudness'},600000,event=>send({event:'analysisProgress',percent:Number(event.percent)||0}));
    }finally{worker.close();if(analysis===worker)analysis=null;}
  }
  else if(message.op==='cancelAnalysis'){analysis?.close();analysis=null;result=true;}
  else if(message.op==='status')result=host.status();
  else if(message.op==='stop'){await host.stop();result=host.status();}
  else if(message.op==='close'){await shutdown();return;}
  else throw Error('Unknown helper operation');
  if(message.id)send({id:message.id,ok:true,result});
}
async function shutdown(){if(closed)return;speech?.close();analysis?.close();closed=true;for(const item of pending.values()){clearTimeout(item.timer);item.reject(Error('Closed'));}pending.clear();await host.stop();process.exit(0);}
function attach(input){const lines=readline.createInterface({input,crlfDelay:Infinity});lines.on('line',line=>{if(line.length>2*1024*1024){void shutdown();return;}let message;try{message=JSON.parse(line);}catch{return;}request(message).catch(error=>{if(message.id)send({id:message.id,ok:false,error:String(error.message||error).slice(0,500)});});});lines.on('close',()=>void shutdown());}
if(process.argv.includes('--native-socket')){
 const net=require('node:net'),crypto=require('node:crypto'),nonce=crypto.randomBytes(32).toString('hex');
 socketServer=net.createServer(socket=>{let buffer='';const timeout=setTimeout(()=>socket.destroy(),3000);const authenticate=chunk=>{buffer+=chunk.toString('utf8');if(buffer.length>8192){socket.destroy();return;}const end=buffer.indexOf('\n');if(end<0)return;let hello;try{hello=JSON.parse(buffer.slice(0,end));}catch{socket.destroy();return;}if(bridge||hello.op!=='hello'||hello.nonce!==nonce){socket.destroy();return;}clearTimeout(timeout);socket.removeListener('data',authenticate);bridge=socket;socketServer.close();attach(socket);send({event:'ready'});const rest=buffer.slice(end+1);if(rest)socket.emit('data',Buffer.from(rest));};socket.on('error',()=>{});socket.on('close',()=>clearTimeout(timeout));socket.on('data',authenticate);});
 socketServer.listen(0,'127.0.0.1',()=>process.stdout.write(JSON.stringify({event:'bridge',port:socketServer.address().port,nonce})+'\n'));
}else attach(process.stdin);
process.on('SIGTERM',()=>void shutdown());process.on('SIGINT',()=>void shutdown());

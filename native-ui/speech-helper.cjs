'use strict';
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url');
// Whisper can split one speech clip into several text parts. Classify the clip
// together so an unknown prefix cannot hide a later, valid musical command.
function coalesceGuideSegments(segments){const result=[];for(const segment of segments){const previous=result.at(-1);if(previous&&previous.start===segment.start&&previous.end===segment.end&&previous.speechStart===segment.speechStart){previous.text=[previous.text,segment.text].filter(Boolean).join(' ');previous.tokens.push(...(segment.tokens||[]));previous.unidentified=!!previous.unidentified&&!!segment.unidentified;}else result.push({...segment,tokens:[...(segment.tokens||[])]});}return result;}
function createSpeechRunner(send,options={}){
  const bundled=fs.existsSync(path.join(__dirname,'speech.cjs')),desktop=bundled?__dirname:path.resolve(__dirname,'../desktop'),root=bundled?__dirname:path.resolve(__dirname,'..');
  const {setupSpeech}=require(path.join(desktop,'speech.cjs')),{NativeAudio}=require(path.join(desktop,'native-audio.cjs'));
  const handlers=new Map(),cleanup=[];
  const executable=options.executable||(bundled?path.join(__dirname,process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio'):path.join(root,'native/bin',process.platform==='win32'?'zlplay-audio.exe':'zlplay-audio'));
  const {recoverRepeatedGuideCues}=require(path.join(desktop,'guide-cue-consensus.cjs'));
  const finalizeSpeech=async(segments,clips,message)=>{const {guideSuggestions}=await import(pathToFileURL(path.join(root,'app/queue-model.mjs')));const tempo=message.tempo||{bpm:120},bar=(tempo.numerator||4)*4/(tempo.denominator||4);const detected=guideSuggestions(coalesceGuideSegments(segments),message.duration,tempo,{includeUnknown:true,minCommandBeats:bar});return recoverRepeatedGuideCues(detected,clips);};
  setupSpeech({finalizeSpeech,app:{isPackaged:false,getAppPath:()=>root,on:(_,callback)=>cleanup.push(callback)},ipcMain:{handle:(name,handler)=>handlers.set(name,handler)},authorize:()=>{},lookup:reference=>reference,NativeAudio,executable,window:{on:()=>{},isDestroyed:()=>false,webContents:{send:(_,percent,progress)=>send({event:'speechProgress',percent,throughTime:progress?.throughTime||0})}}});
  return {
    async recognize(message){
      const detected=await handlers.get('zlplay:recognize-guide')({},{...message,allowUnknown:true});
      const {ceilToBeat,normalizeRecognizedBars}=await import(pathToFileURL(path.join(root,'app/beat-grid.mjs'))),{regionColor}=await import(pathToFileURL(path.join(root,'app/performance-model.mjs')));
      const tempo=message.tempo||{bpm:120};
      const regions=detected.map((region,i)=>({...region,name:region.unidentified?(message.language==='en'?'Unidentified':message.language==='es'?'No identificado':'Não identificado'):region.name,start:region.inferred?0:ceilToBeat(region.start,tempo,message.duration),end:ceilToBeat(region.end??(i+1<detected.length?detected[i+1].start:message.duration),tempo,message.duration),color:regionColor(region.presetId||region.name)})).filter(region=>region.end>region.start);
      return normalizeRecognizedBars(regions,tempo,message.duration);
    },
    cancel:()=>handlers.get('zlplay:cancel-guide')({}),
    close:()=>{for(const callback of cleanup)callback();}
  };
}
module.exports={createSpeechRunner,coalesceGuideSegments};

'use strict';
const {pcmData}=require('./guide-segments.cjs');

// Compare only short, nearly equal complete cues. This runs after speech
// recognition, in its helper process; neither source files nor playback change.
function signal(clip){
  const {pcm,rate}=pcmData(clip.wav),seconds=pcm.length/2/rate;
  if(seconds<.28||seconds>2.5)return null;
  const samples=new Float32Array(pcm.length/2);let energy=0,mean=0;
  for(let i=0;i<samples.length;i++){const value=pcm.readInt16LE(i*2)/32768;samples[i]=value;mean+=value;}
  mean/=Math.max(1,samples.length);for(let i=0;i<samples.length;i++){samples[i]-=mean;energy+=samples[i]*samples[i];}
  return energy>1e-8?{samples,energy,rate,seconds}:null;
}
function similarity(a,b){
  if(!a||!b||a.rate!==b.rate||Math.abs(a.seconds-b.seconds)>.06)return 0;
  const denominator=Math.sqrt(a.energy*b.energy),limit=Math.round(a.rate*.06);
  const score=(lag,step)=>{let dot=0;const first=Math.max(0,-lag),last=Math.min(a.samples.length,b.samples.length-lag);for(let i=first;i<last;i+=step)dot+=a.samples[i]*b.samples[i+lag];return Math.abs(dot)*step/denominator;};
  let at=0,best=-1;for(let lag=-limit;lag<=limit;lag+=16){const value=score(lag,4);if(value>best){best=value;at=lag;}}
  let exact=0;const first=Math.max(-limit,at-16),last=Math.min(limit,at+16);
  for(let lag=first;lag<=last;lag++)exact=Math.max(exact,score(lag,1));
  return Math.min(1,exact);
}
function recoverRepeatedGuideCues(regions,clips,{maxComparisons=128}={}){
  if(!regions.some(region=>region.unidentified&&!region.reviewed))return regions;
  const profiles=new Map(),shapes=new Map();
  const shape=index=>{if(!shapes.has(index)){const {pcm,rate}=pcmData(clips[index].wav),seconds=pcm.length/2/rate;shapes.set(index,seconds>=.28&&seconds<=2.5?{seconds,rate}:null);}return shapes.get(index);};
  const profile=index=>{if(!profiles.has(index))profiles.set(index,signal(clips[index]));return profiles.get(index);};
  const order=clips.map((clip,index)=>({clip,index})).sort((a,b)=>a.clip.start-b.clip.start);
  const clipFor=region=>{let low=0,high=order.length;while(low<high){const mid=(low+high)>>>1;if(order[mid].clip.start<=region.start)low=mid+1;else high=mid;}const found=order[low-1];return found&&region.start<=found.clip.end?found.index:-1;};
  const indices=regions.map(clipFor),counts=new Map();for(const index of indices)counts.set(index,(counts.get(index)||0)+1);
  const groups=new Map();
  regions.forEach((region,at)=>{if(region.unidentified||region.recoveredFromRepeat||!region.presetId)return;const index=indices[at];if(index<0||counts.get(index)!==1)return;const list=groups.get(region.presetId)||[];if(!list.some(other=>Math.abs(clips[other].speechStart-clips[index].speechStart)<.5)){list.push(index);if(list.length>8)list.splice(4,1);groups.set(region.presetId,list);}});
  if(![...groups.values()].some(list=>list.length>=2))return regions;
  let comparisons=0;
  return regions.map((region,at)=>{
    if(!region.unidentified||region.reviewed||comparisons>=maxComparisons)return region;
    const index=indices[at];if(index<0)return region;const targetShape=shape(index);if(!targetShape)return region;
    let matched=null,ambiguous=false;
    for(const [name,references] of groups){
      let matches=0;
      for(const reference of references){
        const otherShape=shape(reference);if(!otherShape||otherShape.rate!==targetShape.rate||Math.abs(targetShape.seconds-otherShape.seconds)>.06)continue;
        if(comparisons++>=maxComparisons)return region;
        if(similarity(profile(index),profile(reference))>=.98)matches++;
        if(matches>=2)break;
      }
      if(matches){if(matched&&matched.name!==name)ambiguous=true;else matched={name,matches};}
    }
    if(ambiguous||!matched||matched.matches<2)return region;
    return {...region,name:matched.name,presetId:matched.name,unidentified:false,recoveredFromRepeat:true};
  });
}
module.exports={recoverRepeatedGuideCues,signal,similarity};

export function snapToBeat(time,tempo,duration=Infinity){const points=tempo.points?.length?tempo.points:[{time:0,bpm:tempo.bpm||120}];let point=points[0],next=Infinity;for(let i=0;i<points.length;i++){if(points[i].time<=time){point=points[i];next=points[i+1]?.time??Infinity;}else break;}const step=60/point.bpm,value=point.time+Math.round((time-point.time)/step)*step;return Math.max(0,Math.min(duration,next,value));}

export function ceilToBeat(time,tempo,duration=Infinity){const points=tempo.points?.length?tempo.points:[{time:0,bpm:tempo.bpm||120}];const point=[...points].reverse().find(p=>p.time<=time)||points[0],step=60/point.bpm,next=points.find(p=>p.time>time)?.time??Infinity;return Math.max(0,Math.min(duration,next,point.time+Math.ceil((time-point.time)/step-1e-8)*step));}

// Convert through the existing tempo map; region normalization never reads audio.
export function normalizeRecognizedBars(regions,tempo,duration){
 const points=(tempo.points?.length?tempo.points:[{time:0,bpm:tempo.bpm||120}]).slice().sort((a,b)=>a.time-b.time);
 const beatAt=time=>{let value=0;for(let i=0;i<points.length;i++){const a=points[i],end=Math.min(time,points[i+1]?.time??time);if(end>a.time)value+=(end-a.time)*a.bpm/60;if(end>=time)break;}return value;};
 const timeAt=beat=>{let value=0;for(let i=0;i<points.length;i++){const a=points[i],next=points[i+1]?.time??Infinity,count=(next-a.time)*a.bpm/60;if(beat<=value+count)return a.time+(beat-value)*60/a.bpm;value+=count;}return duration;};
 const bar=(tempo.numerator||4)*4/(tempo.denominator||4),result=regions.map(r=>({...r}));
 for(let i=0;i<result.length;i++){const region=result[i];if(region.reviewed)continue;const count=(beatAt(region.end)-beatAt(region.start))/bar,fraction=count-Math.floor(count);if(Math.abs(fraction-.25)>1e-6&&Math.abs(fraction-.75)>1e-6)continue;const bars=Math.round(count);if(bars<1)continue;const end=timeAt(beatAt(region.start)+bars*bar),next=result[i+1];if(end>duration+1e-7||next&&end>=next.end-1e-7)continue;const shared=next&&Math.abs(next.start-region.end)<1e-6;if(shared&&next.reviewed)continue;region.end=end;if(shared)next.start=end;}
 return result;
}

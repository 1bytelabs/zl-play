#pragma once
#include "Editing.h"
namespace nativeui {
// A repertoire arrangement is a view over immutable source intervals. Rendering
// uses the existing clip reader; it never creates or rewrites audio media.
inline bool hasRegionSequence(const Project& p){return p.settings["repertoireSequence"].isObject();}
inline var sequenceOccurrence(const Region& region,double factor){return record({{"id",Uuid().toString()},{"name",region.name},{"start",region.start*factor},{"end",region.end*factor},{"color","#"+region.colour.toDisplayString(false)}});}
inline var newRegionSequence(const Project& source){
    auto base=editSnapshot(source);auto config=editableObject(base.settings);config.getDynamicObject()->removeProperty("repertoireSequence");base.settings=config;Array<var> order;double end=0;
    for(auto& region:base.regions){if(region.start<end-.001||region.end<=region.start)throw std::runtime_error("SEQUENCE_OVERLAPPING_REGIONS");if(region.start>end+.001)order.add(sequenceOccurrence({tr("Trecho","Section","Sección"),end,region.start,Colour(0xff667388),{}},base.executionFactor));order.add(sequenceOccurrence(region,base.executionFactor));end=region.end;}
    if(base.duration>end+.001)order.add(sequenceOccurrence({tr("Trecho","Section","Sección"),end,base.duration,Colour(0xff667388),{}},base.executionFactor));
    auto payload=base.payload(base.sourceFile);
    // Keep the immutable source paths independent of a repertoire's location.
    if(auto* tracks=payload["tracks"].getArray())for(int t=0;t<tracks->size();++t)if(auto* clips=(*tracks)[t]["items"].getArray())for(int i=0;i<clips->size();++i)property(clips->getReference(i),"file",base.tracks[size_t(t)].items[size_t(i)].file.getFullPathName());
    return record({{"version",1},{"base",payload},{"order",order}});
}
inline Project sequenceBase(const Project& p,AudioFormatManager& formats){if(!hasRegionSequence(p))return editSnapshot(p);auto base=Project::open(p.sourceFile,formats,p.settings["repertoireSequence"]["base"]);base.scaleExecution(p.executionFactor);return base;}
inline Project renderRegionSequence(const Project& current,const var& sequence,AudioFormatManager& formats){
    if(int(sequence["version"])!=1||!sequence["base"].isObject()||!sequence["order"].isArray()||sequence["order"].size()<1||sequence["order"].size()>4096)throw std::runtime_error("INVALID_REGION_SEQUENCE");
    auto base=Project::open(current.sourceFile,formats,sequence["base"]);base.scaleExecution(current.executionFactor);auto out=editSnapshot(current);for(auto& track:out.tracks)if(!track.original.hasProperty("sequenceSourceName"))for(auto& source:base.tracks)if(source.name==track.name||source.name==track.original["name"].toString()){property(track.original,"sequenceSourceName",source.name);break;}out.regions.clear();for(auto& track:out.tracks)track.items.clear();out.padMarkers=Array<var>();out.arrangement=record({{"version",1},{"rules",Array<var>()}});Array<var> tempo;double cursor=0;String emittedPad=current.key;
    auto points=base.tempoPoints();
    struct Interval{double first,last,at;};std::vector<Interval> intervals;
    for(auto& occurrence:*sequence["order"].getArray()){
        double first=number(occurrence,"start")/base.executionFactor,last=number(occurrence,"end")/base.executionFactor;if(!std::isfinite(first)||!std::isfinite(last)||first<0||last>base.duration+.001||last-first<.001)throw std::runtime_error("INVALID_SEQUENCE_RANGE");
        intervals.push_back({first,last,cursor});
        Region region{occurrence["name"].toString(),cursor,cursor+last-first,Colour::fromString("ff"+occurrence["color"].toString().replace("#","")),occurrence.clone()};property(region.original,"occurrenceId",occurrence["id"]);out.regions.push_back(region);
        // Existing occurrences retain edits made in this repertoire. Only a
        // newly inserted occurrence reads its clips from the immutable source.
        const Project* audioSource=&base;double clipFirst=first,clipLast=last;if(hasRegionSequence(current))for(auto& r:current.regions)if(r.original["occurrenceId"]==occurrence["id"]){audioSource=&current;clipFirst=r.start;clipLast=r.end;break;}
        for(size_t t=0;t<out.tracks.size();++t){auto found=std::find_if(audioSource->tracks.begin(),audioSource->tracks.end(),[&](const TrackState& source){return source.name==out.tracks[t].name||source.name==out.tracks[t].original["name"].toString();});if(found==audioSource->tracks.end())continue;for(auto& original:found->items){double a=std::max(clipFirst,original.position),b=std::min(clipLast,original.position+original.length);if(b-a<.000001)continue;auto clip=original;clip.position=cursor+a-clipFirst;clip.offset+=(a-original.position)*clip.rate;clip.length=b-a;clip.id=occurrence["id"].toString()+":"+String(int(t))+":"+String(int(out.tracks[t].items.size()));out.tracks[t].items.push_back(std::move(clip));}}
        String pad=audioSource->key;double padAt=-1;if(auto* markers=audioSource->padMarkers.getArray())for(auto& marker:*markers)if(number(marker,"time")<=clipFirst+.000001&&number(marker,"time")>=padAt){pad=marker["note"].toString();padAt=number(marker,"time");}if(noteIndex(pad)>=0&&pad!=emittedPad){out.padMarkers.getArray()->add(record({{"id",Uuid().toString()},{"time",cursor},{"note",pad}}));emittedPad=pad;}if(auto* markers=audioSource->padMarkers.getArray())for(auto& marker:*markers)if(number(marker,"time")>clipFirst+.000001&&number(marker,"time")<clipLast-.000001){auto copy=marker.clone();property(copy,"time",cursor+number(marker,"time")-clipFirst);property(copy,"id",Uuid().toString());out.padMarkers.getArray()->add(copy);if(number(marker,"time")>padAt){padAt=number(marker,"time");emittedPad=marker["note"].toString();}}
        double bpm=base.bpm;if(auto* list=points.getArray())for(auto& point:*list)if(number(point,"time")<=first+.000001)bpm=number(point,"bpm",bpm);tempo.add(record({{"time",cursor*base.executionFactor},{"bpm",bpm/base.executionFactor}}));if(auto* list=points.getArray())for(auto& point:*list)if(number(point,"time")>first+.000001&&number(point,"time")<last-.000001)tempo.add(record({{"time",(cursor+number(point,"time")-first)*base.executionFactor},{"bpm",number(point,"bpm")/base.executionFactor}}));cursor+=last-first;
    }
    // At a splice, replace the old next-section guide by the chosen section's
    // pre-cue. Audio is trimmed by reference, without decoding or rewriting it.
    for(size_t n=1;n<intervals.size();++n){auto& prev=intervals[n-1];auto& next=intervals[n];if(std::abs(prev.last-next.first)<.000001)continue;double window=std::min(prev.last-prev.first,2.*60./base.bpm*base.beats*4./base.denominator),edge=next.at,begin=edge-window;
        for(auto& track:out.tracks)if(track.special=="guide"){
            std::vector<Item> kept;for(auto clip:track.items){double a=clip.position,b=a+clip.length;if(b<=begin||a>=edge){kept.push_back(clip);continue;}if(a<begin){auto left=clip;left.length=begin-a;kept.push_back(left);}if(b>edge){clip.offset+=(edge-a)*clip.rate;clip.position=edge;clip.length=b-edge;kept.push_back(clip);}}
            auto source=std::find_if(base.tracks.begin(),base.tracks.end(),[&](const TrackState& t){return t.name==track.name||t.name==track.original["name"].toString();});
            if(source!=base.tracks.end())for(auto clip:source->items){double a=std::max({0.,next.first-window,clip.position}),b=std::min(next.first,clip.position+clip.length);if(b-a<.000001)continue;clip.offset+=(a-clip.position)*clip.rate;clip.position=edge+a-next.first;clip.length=b-a;clip.id+=":cue:"+String(n);kept.push_back(std::move(clip));}track.items=std::move(kept);
        }
    }
    for(auto& track:out.tracks){std::stable_sort(track.items.begin(),track.items.end(),[](const Item& a,const Item& b){return a.position<b.position;});std::vector<Item> merged;for(auto& clip:track.items){if(!merged.empty()){auto& prev=merged.back();if(prev.file==clip.file&&prev.muted==clip.muted&&std::abs(prev.rate-clip.rate)<.00000001&&std::abs(prev.position+prev.length-clip.position)<.000001&&std::abs(prev.offset+prev.length*prev.rate-clip.offset)<.000001&&JSON::toString(prev.effects)==JSON::toString(clip.effects)){prev.length+=clip.length;continue;}}merged.push_back(clip);}track.items=std::move(merged);}
    if(cursor>21600)throw std::runtime_error("SEQUENCE_TOO_LONG");
    out.duration=cursor;auto definition=editableObject(out.settings["originalTempo"]);property(definition,"points",tempo);property(out.settings,"originalTempo",definition);property(out.settings,"repertoireSequence",sequence.clone());return out;
}
inline int sequenceOrderIndex(const Project& p,const var& sequence,int index){if(!isPositiveAndBelow(index,int(p.regions.size())))return -1;if(hasRegionSequence(p))return index;auto& r=p.regions[size_t(index)];auto* order=sequence["order"].getArray();if(order)for(int i=0;i<order->size();++i)if(std::abs(number((*order)[i],"start")-r.start*p.executionFactor)<.000001&&std::abs(number((*order)[i],"end")-r.end*p.executionFactor)<.000001)return i;return -1;}
inline bool removeSequenceOccurrence(Project& p,int index,AudioFormatManager& formats){auto sequence=hasRegionSequence(p)?p.settings["repertoireSequence"].clone():newRegionSequence(p);index=sequenceOrderIndex(p,sequence,index);auto* order=sequence["order"].getArray();if(!order||order->size()<2||!isPositiveAndBelow(index,order->size()))return false;order->remove(index);p=renderRegionSequence(p,sequence,formats);return true;}
inline bool insertSequenceOccurrence(Project& p,int after,const Region& source,AudioFormatManager& formats){auto sequence=hasRegionSequence(p)?p.settings["repertoireSequence"].clone():newRegionSequence(p);after=sequenceOrderIndex(p,sequence,after);auto* order=sequence["order"].getArray();if(!order||order->size()>=4096||after<0)return false;order->insert(after+1,sequenceOccurrence(source,p.executionFactor));p=renderRegionSequence(p,sequence,formats);return true;}
}

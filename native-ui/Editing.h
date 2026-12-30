#pragma once
#include "Project.h"
#include <set>
namespace nativeui {
inline Project editSnapshot(const Project& project){auto copy=project;copy.effects=project.effects.clone();copy.settings=project.settings.clone();copy.arrangement=project.arrangement.clone();copy.padMarkers=project.padMarkers.clone();for(auto& t:copy.tracks){t.original=t.original.clone();for(auto& item:t.items){item.effects=item.effects.clone();item.original=item.original.clone();}}for(auto& region:copy.regions)region.original=region.original.clone();return copy;}
struct EditHistory {
    std::vector<Project> past,future;
    void push(const Project& p){past.push_back(editSnapshot(p));if(past.size()>64)past.erase(past.begin());future.clear();}
    bool undo(Project& p){if(past.empty())return false;future.push_back(editSnapshot(p));p=std::move(past.back());past.pop_back();return true;}
    bool redo(Project& p){if(future.empty())return false;past.push_back(editSnapshot(p));p=std::move(future.back());future.pop_back();return true;}
};
inline double snapTime(const Project& p,double time,bool enabled,bool clampEnd=true){
    double limit=clampEnd?p.duration:std::numeric_limits<double>::infinity();if(!enabled)return std::max(0.,std::min(limit,time));double start=0,bpm=p.bpm,next=limit;auto effective=p.tempoPoints();auto* points=effective.getArray();
    for(int i=0;i<points->size();++i){auto& point=(*points)[i];double at=number(point,"time");if(at<=time){start=at;bpm=number(point,"bpm",p.bpm);next=i+1<points->size()?number((*points)[i+1],"time"):limit;}else break;}
    double beat=60/std::max(20.,bpm);return std::max(0.,std::min({limit,next,start+std::round((time-start)/beat)*beat}));
}
inline void extendEditedDuration(Project& project,double minimum){project.duration=minimum;for(auto& track:project.tracks)for(auto& item:track.items)project.duration=std::max(project.duration,item.position+item.length);}
struct GridLine {double time;int bar;bool major;};
inline std::vector<GridLine> beatGrid(const var& points,int beats,double from,double to,double minSpacing){std::vector<GridLine> lines;double accumulated=0;if(auto* array=points.getArray())for(int i=0;i<array->size();++i){auto& point=(*array)[i];double start=number(point,"time"),end=i+1<array->size()?number((*array)[i+1],"time"):to+.00001,step=60/std::max(20.,number(point,"bpm",120));int stride=step>=minSpacing?1:std::max(1,beats)*std::max(1,int(std::ceil(minSpacing/(step*std::max(1,beats)))));int first=std::max(0,int(std::ceil((from-start)/step/stride)))*stride;for(int n=first;start+n*step<end-.000001&&start+n*step<=to+.000001;n+=stride){int index=roundToInt(accumulated)+n;lines.push_back({start+n*step,index/std::max(1,beats)+1,index%std::max(1,beats)==0});}if(end>to)break;accumulated+=(end-start)/step;}return lines;}
inline bool splitItems(Project& p,const std::set<String>& selection,double time){bool changed=false;for(auto& t:p.tracks){std::vector<Item> split;for(auto& item:t.items){if((selection.empty()||selection.count(item.id))&&time>item.position+.001&&time<item.position+item.length-.001){Item right=item;right.id=Uuid().toString();right.original=item.original.clone();double cut=time-item.position;right.position=time;right.offset=item.offset+cut*item.rate;right.length=item.length-cut;item.length=cut;split.push_back(item);split.push_back(std::move(right));changed=true;}else split.push_back(item);}t.items=std::move(split);}return changed;}
inline bool trimItem(Item& item,const Item& original,bool startEdge,double time){
    if(item.missing||original.rate<=0)return false;double end=original.position+original.length;
    if(startEdge){double earliest=std::max(0.,original.position-original.offset/original.rate);double at=jlimit(earliest,end-.001,time);item.position=at;item.offset=original.offset+(at-original.position)*original.rate;item.length=end-at;}
    else {double latest=original.sourceDuration>0?original.position+(original.sourceDuration-original.offset)/original.rate:original.position+original.length;item.length=jlimit(.001,std::max(.001,latest-original.position),time-original.position);}
    return item.position!=original.position||item.length!=original.length;
}
inline bool duplicateItems(Project& p,const std::set<String>& selection){bool changed=false;for(auto& track:p.tracks){auto source=track.items;for(auto item:source)if(selection.count(item.id)){item.id=Uuid().toString();item.original=item.original.clone();item.position+=item.length;track.items.push_back(std::move(item));changed=true;}}return changed;}
inline bool eraseTrack(Project& project,const String& name){auto found=std::find_if(project.tracks.begin(),project.tracks.end(),[&](const TrackState& track){return track.name==name;});if(found==project.tracks.end())return false;project.tracks.erase(found);if(auto* effects=project.effects.getDynamicObject())effects->removeProperty(Identifier("track:"+name));return true;}
inline bool eraseItems(Project& p,const std::set<String>& selection){bool changed=false;for(auto& track:p.tracks){auto count=track.items.size();track.items.erase(std::remove_if(track.items.begin(),track.items.end(),[&](const Item& item){return selection.count(item.id)>0;}),track.items.end());changed=changed||count!=track.items.size();}return changed;}
inline TrackState importedTrack(const Project& project,const File& file,AudioFormatManager& formats){
    TrackState result;auto base=file.getFileNameWithoutExtension();result.name=base;
    int suffix=2;auto exists=[&]{for(auto& track:project.tracks)if(track.name==result.name)return true;return false;};
    while(exists())result.name=base+" ("+String(suffix++)+")";
    result.special=role(base);result.profile=pitchProfile(base);result.pitchEnabled=tonal(base);
    auto clip=Project::readItem(record({{"file",file.getFullPathName()}}),file.getParentDirectory(),formats);
    clip.rate*=project.executionFactor;clip.length/=project.executionFactor;
    result.items.push_back(std::move(clip));return result;
}
inline void restoreOriginalMix(Project& project){
    for(auto& track:project.tracks){track.volume=number(track.original,"originalVolume",number(track.original,"volume",1));track.mute=bool(track.original.hasProperty("originalMute")?track.original["originalMute"]:track.original["mute"]);track.solo=bool(track.original.hasProperty("originalSolo")?track.original["originalSolo"]:track.original["solo"]);track.pan=0;}
    project.vsVolume=1;project.vsPan=0;project.vsMute=project.vsSolo=false;
    for(auto& pair:project.groups){pair.second.volume=1;pair.second.pan=0;pair.second.mute=pair.second.solo=false;}
}
inline String audioLayout(const Project& p){Array<var> tracks;for(auto& t:p.tracks){Array<var> clips;for(auto& clip:t.items)clips.add(record({{"file",clip.file.getFullPathName()},{"position",clip.position},{"offset",clip.offset},{"length",clip.length},{"rate",clip.rate},{"muted",clip.muted},{"missing",clip.missing}}));tracks.add(record({{"name",t.name},{"clips",clips}}));}return JSON::toString(record({{"duration",p.duration},{"tracks",tracks}}),true);}
}

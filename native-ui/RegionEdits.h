#pragma once
#include "Editing.h"
#include "Session.h"
namespace nativeui {
inline var regionRef(const Region& r){return record({{"name",r.name},{"start",r.start},{"end",r.end}});}
inline bool sameRegionRef(const var& ref,const Region& r){return ref["name"].toString()==r.name&&std::abs(number(ref,"start")-r.start)<.001&&std::abs(number(ref,"end")-r.end)<.001;}
inline void updateRegionRefs(Project& p,const Region& before,const Region& after){if(auto* rules=p.arrangement["rules"].getArray())for(auto& rule:*rules)for(auto key:{"from","to"})if(sameRegionRef(rule[key],before))property(rule,key,regionRef(after));}
inline void removeRegionRefs(Project& p,const Region& region){if(auto* rules=p.arrangement["rules"].getArray())for(int i=rules->size();--i>=0;)if(sameRegionRef((*rules)[i]["from"],region)||sameRegionRef((*rules)[i]["to"],region))rules->remove(i);}
inline bool regionBoundsFree(const Project& p,double start,double end,int except=-1){if(start<0||end>p.duration+.001||end-start<.01)return false;for(size_t i=0;i<p.regions.size();++i)if(int(i)!=except&&p.regions[i].start<end-.001&&p.regions[i].end>start+.001)return false;return true;}
inline bool resizeRegion(Project& p,int index,double start,double end){if(!isPositiveAndBelow(index,int(p.regions.size()))||!regionBoundsFree(p,start,end,index))return false;auto before=p.regions[size_t(index)];auto& r=p.regions[size_t(index)];r.start=start;r.end=end;updateRegionRefs(p,before,r);return true;}
// A shared boundary moves both neighbours. Shift trims only the selected region.
inline bool moveRegionBoundary(Project& p,int index,bool left,double point,bool independent){
    if(!isPositiveAndBelow(index,int(p.regions.size())))return false;
    auto before=p.regions[size_t(index)];
    if(independent)return resizeRegion(p,index,left?point:before.start,left?before.end:point);
    int neighbour=-1;double boundary=left?before.start:before.end;
    for(size_t i=0;i<p.regions.size();++i)if(int(i)!=index&&std::abs((left?p.regions[i].end:p.regions[i].start)-boundary)<.001){neighbour=int(i);break;}
    if(neighbour<0)return resizeRegion(p,index,left?point:before.start,left?before.end:point);
    auto adjacent=p.regions[size_t(neighbour)];
    double low=left?adjacent.start+.01:before.start+.01,high=left?before.end-.01:adjacent.end-.01;
    point=jlimit(low,high,point);
    auto current=before,other=adjacent;if(left){current.start=point;other.end=point;}else{current.end=point;other.start=point;}
    p.regions[size_t(index)]=current;p.regions[size_t(neighbour)]=other;updateRegionRefs(p,before,current);updateRegionRefs(p,adjacent,other);return true;
}
// Offset selected edges and the identical edge on each adjacent region.
// Outside neighbours retain their opposite edge; source audio is unchanged.
inline bool offsetSelectedRegionBoundaries(Project& p,const std::vector<Region>& before,const std::set<int>& selected,double delta){
    if(before.size()!=p.regions.size()||selected.empty())return false;
    std::vector<bool> starts(before.size()),ends(before.size());
    for(auto index:selected)if(isPositiveAndBelow(index,int(before.size())))starts[size_t(index)]=ends[size_t(index)]=true;
    for(size_t i=0;i<before.size();++i)for(auto index:selected)if(isPositiveAndBelow(index,int(before.size()))&&int(i)!=index){auto& other=before[size_t(index)];if(std::abs(before[i].start-other.end)<.001)starts[i]=true;if(std::abs(before[i].end-other.start)<.001)ends[i]=true;}
    for(size_t i=0;i<before.size();++i)if(std::abs(before[i].end-p.duration)<.001)ends[i]=false;
    double low=-p.duration,high=p.duration;
    for(size_t i=0;i<before.size();++i){auto& r=before[i];if(starts[i])low=std::max(low,-r.start);if(ends[i])high=std::min(high,p.duration-r.end);if(starts[i]&&!ends[i])high=std::min(high,r.end-r.start-.01);if(ends[i]&&!starts[i])low=std::max(low,.01-(r.end-r.start));
        for(size_t j=0;j<before.size();++j)if(i!=j&&r.end<=before[j].start+.000001){double gap=std::max(0.,before[j].start-r.end);if(ends[i]&&!starts[j])high=std::min(high,gap);if(!ends[i]&&starts[j])low=std::max(low,-gap);}}
    if(high<low)return false;delta=jlimit(low,high,delta);bool changed=false;
    for(size_t i=0;i<before.size();++i){auto after=before[i];if(starts[i])after.start+=delta;if(ends[i])after.end+=delta;p.regions[i]=after;changed=changed||std::abs(after.start-before[i].start)>.000001||std::abs(after.end-before[i].end)>.000001;}
    return changed;
}
inline bool insertRegion(Project& p,Region region){
    if(region.start<0||region.end>p.duration+.001||region.end-region.start<.01)return false;
    int containing=-1;for(size_t i=0;i<p.regions.size();++i){auto& r=p.regions[i];if(r.start<region.end-.001&&r.end>region.start+.001){if(containing>=0||r.start>region.start+.001||r.end<region.end-.001)return false;containing=int(i);}}
    if(containing>=0){auto old=p.regions[size_t(containing)];removeRegionRefs(p,old);p.regions.erase(p.regions.begin()+containing);if(region.start-old.start>.01){auto left=old;left.end=region.start;p.regions.push_back(left);}if(old.end-region.end>.01){auto right=old;right.start=region.end;p.regions.push_back(right);}}
    p.regions.push_back(std::move(region));std::stable_sort(p.regions.begin(),p.regions.end(),[](const Region& a,const Region& b){return a.start<b.start;});return true;
}
inline std::set<String> guideSelection(const Project& p,const std::set<String>& selected,bool allWhenEmpty=false){std::set<String> result;for(auto& t:p.tracks)if(t.special=="guide")for(auto& clip:t.items)if(selected.count(clip.id)||(allWhenEmpty&&selected.empty()))result.insert(clip.id);return result;}
inline bool splitGuide(Project& p,const std::set<String>& selected,double time){auto ids=guideSelection(p,selected,true);return !ids.empty()&&splitItems(p,ids,time);}
inline bool appendGuide(Project& p,const File& file,double at,AudioFormatManager& formats){
    auto clip=Project::readItem(record({{"file",file.getFullPathName()},{"position",std::max(0.,at)},{"playbackRate",p.executionFactor}}),p.mediaRoot,formats);if(clip.missing)return false;
    if(file.isAChildOf(File::getSpecialLocation(File::currentExecutableFile).getParentDirectory().getChildFile("guide-banks")))property(clip.original,"nativeGuideAsset",true);
    auto found=std::find_if(p.tracks.begin(),p.tracks.end(),[](const TrackState& t){return t.special=="guide";});if(found==p.tracks.end()){TrackState track;track.name="Guide";track.special="guide";track.pitchEnabled=false;track.profile="instrument";p.tracks.push_back(track);found=std::prev(p.tracks.end());}found->items.push_back(std::move(clip));extendEditedDuration(p,p.duration);return true;
}
}

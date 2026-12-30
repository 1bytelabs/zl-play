#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>
namespace zlplay {
// Virtual song order only. Audio readers retain the original source timeline.
struct SequenceSpan { double start=0,end=0,source=0,guideLead=0; };
struct SequenceGuide { double source=0;bool preview=false,mute=false; };
class PlaybackSequence {
public:
    std::vector<SequenceSpan> spans;std::vector<int> nextHops;
    double duration=0,sourceDuration=0;
    void load(const juce::var& value,double length,double originalLength){
        spans.clear();nextHops.clear();duration=length;sourceDuration=originalLength;
        if(value.isVoid()||value.isUndefined())return;
        if(!value.isArray()||value.size()<1||value.size()>4096)throw std::runtime_error("Invalid playback sequence");
        if(!std::isfinite(length)||!std::isfinite(originalLength)||length<=0||originalLength<=0)throw std::runtime_error("Invalid playback sequence duration");
        double at=0;for(auto& v:*value.getArray()){SequenceSpan s{double(v["start"]),double(v["end"]),double(v["source"]),double(v["guideLead"])};
            if(!std::isfinite(s.start)||!std::isfinite(s.end)||!std::isfinite(s.source)||!std::isfinite(s.guideLead)||std::abs(s.start-at)>.00001||s.end<=s.start||s.source<0||s.source+s.end-s.start>originalLength+.00001||s.guideLead<0||s.guideLead>(spans.empty()?0:spans.back().end-spans.back().start)+.00001)throw std::runtime_error("Invalid playback sequence range");
            spans.push_back(s);at=s.end;
        }if(std::abs(at-length)>.00001)throw std::runtime_error("Invalid playback sequence duration");nextHops.resize(spans.size(),-1);int next=-1;for(int i=int(spans.size())-1;i>=0;--i){nextHops[size_t(i)]=next;if(hop(i))next=i;}
    }
    int indexAt(double at)const{if(spans.empty())return -1;auto it=std::upper_bound(spans.begin(),spans.end(),at,[](double p,const SequenceSpan& s){return p<s.start;});return int(std::max(std::ptrdiff_t(0),(it-spans.begin())-1));}
    double sourceAt(double at)const{if(spans.empty())return at;if(at>=duration)return sourceDuration+at-duration;auto& s=spans[size_t(indexAt(at))];return s.source+at-s.start;}
    bool hop(int index)const{return index>0&&index<int(spans.size())&&std::abs(spans[size_t(index-1)].source+spans[size_t(index-1)].end-spans[size_t(index-1)].start-spans[size_t(index)].source)>.00001;}
    int nextHop(double at)const{return spans.empty()?-1:nextHops[size_t(indexAt(at))];}
    SequenceGuide guideAt(double at)const{int next=nextHop(at);if(next>=0){auto& s=spans[size_t(next)];if(at>=s.start-s.guideLead&&at<s.start)return {s.source-(s.start-at),true,s.source-(s.start-at)<0};}return {sourceAt(at),false,false};}
};
}

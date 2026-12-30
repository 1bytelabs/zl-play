#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <limits>
// A bounded one-shot scheduler. Samples are loaded by the control thread.
// render() performs no disk I/O, allocation, or locking.
class ShakerPlayer {
    struct Voice {double position=0;float gain=0;bool active=false;};
    std::array<Voice,16> voices{};
    juce::AudioBuffer<float> sample;
    double sourceRate=44100,freeBeat=0,lastPhase=0;long long lastStep=std::numeric_limits<long long>::min();
    float gate=0;int voiceIndex=0;
public:
    bool enabled=false,strong=true,half=false;
    int division=2,meter=4,denominator=4,left=64,right=65;
    float volume=.7f;double bpm=120;
    std::array<bool,32> pattern{};int patternSize=0;
    int loadedFrames()const{return sample.getNumSamples();}
    void setSample(juce::AudioBuffer<float> data,double rate){sample=std::move(data);sourceRate=rate;}
    void resetPlayback(){enabled=false;gate=0;voices={};freeBeat=lastPhase=0;lastStep=std::numeric_limits<long long>::min();}
    void setEnabled(bool value){if(value&&!enabled){freeBeat=0;lastStep=std::numeric_limits<long long>::min();voices={};}enabled=value;}
    float accentFor(long long step)const{int beat=int((step/division)%std::max(1,meter));if(beat<0)beat+=meter;bool accented=patternSize>beat?pattern[size_t(beat)]:beat==meter-1;bool onBeat=step%division==0;return strong?(onBeat?(accented?1.35f:.55f):(accented?.48f:.37f)):(onBeat?(accented?1.f:.65f):(accented?.55f:.43f));}
    void render(double songPosition,double sampleRate,float& l,float& r){l=r=0;if(!enabled&&gate<=0)return;float target=enabled?1.f:0.f;float ramp=float(1./(.008*sampleRate));gate=gate<target?std::min(target,gate+ramp):std::max(target,gate-ramp);double factor=(half?.5:1.)*denominator/4.;double phase=songPosition>=0?songPosition*bpm/60*factor:freeBeat;freeBeat=phase+bpm/60*factor/sampleRate;long long step=static_cast<long long>(std::floor(phase*division+1e-8));bool first=lastStep==std::numeric_limits<long long>::min();bool discontinuity=!first&&std::abs(phase-lastPhase)>std::max(.001,4*bpm/60*factor/sampleRate);bool boundary=!first&&step!=lastStep&&!discontinuity;if(discontinuity){voices={};if(std::abs(phase*division-step)<1e-4)boundary=true;}if(first&&std::abs(phase*division-step)<1e-4)boundary=true;if(enabled&&boundary&&sample.getNumSamples()>1){auto& voice=voices[size_t(voiceIndex++%voices.size())];voice={0,accentFor(step),true};}lastStep=step;lastPhase=phase;
        for(auto& voice:voices){if(!voice.active)continue;int i=int(voice.position);if(i>=sample.getNumSamples()-1){voice.active=false;continue;}float fraction=float(voice.position-i);for(int ch=0;ch<2;++ch){int source=std::min(ch,sample.getNumChannels()-1);float v=sample.getSample(source,i)*(1-fraction)+sample.getSample(source,i+1)*fraction;v*=voice.gain*volume*.32f*gate;if(ch==0)l+=v;else r+=v;}voice.position+=sourceRate/sampleRate;}
    }
};

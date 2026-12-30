#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#include "vendor/dr_libs/dr_mp3.h"
// MPEG-2/2.5 use 576 samples per frame. Read their real PCM length and seek
// through dr_mp3 rather than treating every MP3 frame as 1152 samples.
class ZLPlayMp3Reader final:public juce::AudioFormatReader {
    drmp3 decoder{};
    bool opened=false;
    juce::int64 position=0;
    std::array<float,8192> scratch{};
public:
    explicit ZLPlayMp3Reader(juce::InputStream* stream):AudioFormatReader(stream,"MP3 (dr_mp3)"){
        auto read=[](void* user,void* out,size_t bytes)->size_t{return size_t(std::max(0,static_cast<juce::InputStream*>(user)->read(out,int(std::min(bytes,size_t(0x7fffffff))))));};
        auto seek=[](void* user,int offset,drmp3_seek_origin origin)->drmp3_bool32{auto* input=static_cast<juce::InputStream*>(user);auto base=origin==DRMP3_SEEK_SET?juce::int64(0):origin==DRMP3_SEEK_CUR?input->getPosition():input->getTotalLength();return base>=0&&base+offset>=0&&input->setPosition(base+offset);};
        auto tell=[](void* user,drmp3_int64* cursor)->drmp3_bool32{*cursor=static_cast<juce::InputStream*>(user)->getPosition();return *cursor>=0;};
        opened=drmp3_init(&decoder,read,seek,tell,nullptr,stream,nullptr)!=0;if(!opened)return;
        sampleRate=decoder.sampleRate;numChannels=decoder.channels;bitsPerSample=32;usesFloatingPointData=true;lengthInSamples=juce::int64(drmp3_get_pcm_frame_count(&decoder));if(!drmp3_seek_to_pcm_frame(&decoder,0))lengthInSamples=0;
    }
    ~ZLPlayMp3Reader()override{if(opened)drmp3_uninit(&decoder);}
    bool readSamples(int* const* output,int channels,int offset,juce::int64 start,int frames)override{
        clearSamplesBeyondAvailableLength(output,channels,offset,start,frames,lengthInSamples);if(frames<=0)return true;if(!opened||start<0)return false;if(start!=position){if(!drmp3_seek_to_pcm_frame(&decoder,drmp3_uint64(start)))return false;position=start;}
        while(frames>0){int count=std::min(frames,4096);int read=int(drmp3_read_pcm_frames_f32(&decoder,drmp3_uint64(count),scratch.data()));for(int c=0;c<channels;++c)if(output[c]){auto* dest=reinterpret_cast<float*>(output[c])+offset;for(int i=0;i<read;++i)dest[i]=scratch[size_t(i)*numChannels+std::min(unsigned(c),numChannels-1)];std::fill(dest+read,dest+count,0.f);}position+=read;offset+=count;frames-=count;if(read<count)return position>=lengthInSamples;}
        return true;
    }
};
class ZLPlayMp3Format final:public juce::AudioFormat {
public:
    ZLPlayMp3Format():AudioFormat("MP3 (dr_mp3)",".mp3"){}
    juce::Array<int> getPossibleSampleRates()override{return {8000,11025,12000,16000,22050,24000,32000,44100,48000};}
    juce::Array<int> getPossibleBitDepths()override{return {32};}
    bool canDoMono()override{return true;}
    bool canDoStereo()override{return true;}
    bool isCompressed()override{return true;}
    juce::AudioFormatReader* createReaderFor(juce::InputStream* stream,bool deleteOnFailure)override{auto reader=std::make_unique<ZLPlayMp3Reader>(stream);if(reader->lengthInSamples>0)return reader.release();if(!deleteOnFailure)reader->input=nullptr;return nullptr;}
    std::unique_ptr<juce::AudioFormatWriter> createWriterFor(std::unique_ptr<juce::OutputStream>&,const juce::AudioFormatWriterOptions&)override{return nullptr;}
};
inline void registerZLPlayFormats(juce::AudioFormatManager& formats){formats.registerFormat(new ZLPlayMp3Format(),false);formats.registerBasicFormats();}

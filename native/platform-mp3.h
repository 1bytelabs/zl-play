#pragma once
// Windows' own MP3 encoder; loaded only by an explicit offline export.
#if defined(_WIN32)
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#endif
namespace zlplay {
#if defined(_WIN32)
inline void mp3Check(HRESULT result){if(FAILED(result))throw std::runtime_error("MP3 encoder: 0x"+juce::String::toHexString(int(result)).toStdString());}
struct Mp3Platform {
    bool com=false,media=false;
    Mp3Platform(){auto hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);com=SUCCEEDED(hr);if(FAILED(hr)&&hr!=RPC_E_CHANGED_MODE)mp3Check(hr);hr=MFStartup(MF_VERSION);media=SUCCEEDED(hr);if(FAILED(hr)){if(com)CoUninitialize();mp3Check(hr);}}
    ~Mp3Platform(){if(media)MFShutdown();if(com)CoUninitialize();}
};
class Mp3Writer {
    Mp3Platform platform;
    Microsoft::WRL::ComPtr<IMFSinkWriter> writer;
    DWORD stream=0;juce::int64 frames=0;int rate;
public:
    Mp3Writer(const juce::File& file,int sampleRate,int kbps):rate(sampleRate){
        using Microsoft::WRL::ComPtr;
        ComPtr<IMFAttributes> attributes;mp3Check(MFCreateAttributes(&attributes,2));mp3Check(attributes->SetGUID(MF_TRANSCODE_CONTAINERTYPE,MFTranscodeContainerType_MP3));mp3Check(attributes->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING,TRUE));
        mp3Check(MFCreateSinkWriterFromURL(file.getFullPathName().toWideCharPointer(),nullptr,attributes.Get(),&writer));
        ComPtr<IMFCollection> types;mp3Check(MFTranscodeGetAudioOutputAvailableTypes(MFAudioFormat_MP3,MFT_ENUM_FLAG_ALL,nullptr,&types));DWORD count=0;mp3Check(types->GetElementCount(&count));ComPtr<IMFMediaType> output;
        for(DWORD i=0;i<count;++i){ComPtr<IUnknown> element;ComPtr<IMFMediaType> type;mp3Check(types->GetElement(i,&element));mp3Check(element.As(&type));UINT32 channels=0,hz=0,bytes=0;type->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&channels);type->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&hz);type->GetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,&bytes);if(channels==2&&hz==UINT32(rate)&&bytes==UINT32(kbps*1000/8)){output=type;break;}}
        if(!output)throw std::runtime_error("MP3 encoder does not offer the selected stereo format.");mp3Check(writer->AddStream(output.Get(),&stream));
        ComPtr<IMFMediaType> input;mp3Check(MFCreateMediaType(&input));mp3Check(input->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio));mp3Check(input->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_PCM));mp3Check(input->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2));mp3Check(input->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,rate));mp3Check(input->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16));mp3Check(input->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,4));mp3Check(input->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,rate*4));mp3Check(writer->SetInputMediaType(stream,input.Get(),nullptr));mp3Check(writer->BeginWriting());
    }
    void write(const float* left,const float* right,int count){
        Microsoft::WRL::ComPtr<IMFMediaBuffer> buffer;Microsoft::WRL::ComPtr<IMFSample> sample;mp3Check(MFCreateMemoryBuffer(DWORD(count*4),&buffer));BYTE* bytes=nullptr;mp3Check(buffer->Lock(&bytes,nullptr,nullptr));auto* pcm=reinterpret_cast<short*>(bytes);for(int i=0;i<count;++i){pcm[i*2]=short(juce::jlimit(-32768,32767,juce::roundToInt(left[i]*32767)));pcm[i*2+1]=short(juce::jlimit(-32768,32767,juce::roundToInt(right[i]*32767)));}mp3Check(buffer->Unlock());mp3Check(buffer->SetCurrentLength(DWORD(count*4)));mp3Check(MFCreateSample(&sample));mp3Check(sample->AddBuffer(buffer.Get()));mp3Check(sample->SetSampleTime(frames*10000000/rate));mp3Check(sample->SetSampleDuration((frames+count)*10000000/rate-frames*10000000/rate));mp3Check(writer->WriteSample(stream,sample.Get()));frames+=count;
    }
    void finish(){mp3Check(writer->Finalize());writer.Reset();}
};
#else
class Mp3Writer {public:Mp3Writer(const juce::File&,int,int){throw std::runtime_error("MP3 export is not implemented on this platform yet.");}void write(const float*,const float*,int){}void finish(){}};
#endif
}

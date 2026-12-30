#pragma once
#include "Project.h"
#include <mutex>
namespace nativeui {
// Only peak envelopes live here. Neither audio files nor projects are written.
class WaveCache {
    File root;
    inline static std::mutex mutex;
    inline static std::atomic<uint64> epoch{0};
public:
    static constexpr int64 limit=128*1024*1024;
    explicit WaveCache(File profile):root(profile.getChildFile("waveforms")){}
    static String digest(const String& text){uint64 hash=14695981039346656037ull;const auto* bytes=reinterpret_cast<const unsigned char*>(text.toRawUTF8());const auto count=text.getNumBytesAsUTF8();for(size_t i=0;i<count;++i){hash^=bytes[i];hash*=1099511628211ull;}return String::toHexString(hash);}
    static String stamp(const File& file){return file.getFullPathName()+":"+String(file.getSize())+":"+String(file.getLastModificationTime().toMilliseconds());}
    static String projectKey(const Project& project){String key="wave-v2:"+String(project.duration,9);for(auto& track:project.tracks)for(auto& clip:track.items)key+="|"+stamp(clip.file)+":"+String(clip.position,9)+":"+String(clip.offset,9)+":"+String(clip.length,9)+":"+String(clip.rate,9);return digest(key);}
    static uint64 generation(){return epoch.load();}
    bool read(String key,std::vector<float>& peaks,int bins=2048){std::lock_guard<std::mutex> lock(mutex);auto file=root.getChildFile(key+".wfp");if(file.getSize()!=12+int64(bins)*4)return false;auto stream=file.createInputStream();if(!stream||stream->readInt()!=0x5a4c5732||stream->readInt()!=bins||stream->readInt()!=2)return false;std::vector<float> result(size_t(bins),0);for(auto& value:result){value=stream->readFloat();if(!std::isfinite(value)||value<0||value>16)return false;}peaks=std::move(result);file.setLastModificationTime(Time::getCurrentTime());return true;}
    void write(String key,const std::vector<float>& peaks,uint64 ticket){std::lock_guard<std::mutex> lock(mutex);if(ticket!=epoch.load()||peaks.empty()||peaks.size()>65536)return;if(root.createDirectory().failed())return;auto target=root.getChildFile(key+".wfp");TemporaryFile temporary(target);{auto output=temporary.getFile().createOutputStream();if(!output)return;output->writeInt(0x5a4c5732);output->writeInt(int(peaks.size()));output->writeInt(2);for(auto value:peaks)output->writeFloat(value);output->flush();if(output->getStatus().failed())return;}if(!temporary.overwriteTargetFileWithTemporary())return;auto files=root.findChildFiles(File::findFiles,false,"*.wfp");int64 total=0;for(auto& file:files)total+=file.getSize();if(total>limit){std::vector<File> ordered;for(auto& file:files)ordered.push_back(file);std::sort(ordered.begin(),ordered.end(),[](const File& a,const File& b){return a.getLastModificationTime()<b.getLastModificationTime();});for(auto& file:ordered){if(total<=limit)break;auto size=file.getSize();if(file.deleteFile())total-=size;}}}
    int64 used()const{std::lock_guard<std::mutex> lock(mutex);int64 total=0;for(auto& file:root.findChildFiles(File::findFiles,false,"*.wfp"))total+=file.getSize();return total;}
    int clear(){std::lock_guard<std::mutex> lock(mutex);++epoch;int count=0;for(auto& file:root.findChildFiles(File::findFiles,false,"*.wfp"))if(file.deleteFile())++count;return count;}
};
}

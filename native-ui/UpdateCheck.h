#pragma once
#include "EditorShell.h"
#include <juce_cryptography/juce_cryptography.h>
namespace nativeui {
// Atualização pela release mais recente no GitHub. Só baixa quando a pessoa pede e só instala
// depois de confirmar; o arquivo precisa bater com o SHA-256 que o GitHub informa.
struct UpdateInfo { bool ok=false,newer=false; juce::String version,url,sha256,notes; };
inline const juce::String updateAddress="https://api.github.com/repos/1bytelabs/zl-play/releases/latest";
inline const juce::String updateDownloads="https://github.com/1bytelabs/zl-play/releases/download/";

inline bool newerVersion(const juce::String& candidate,const juce::String& current){
    auto a=juce::StringArray::fromTokens(candidate,".",""),b=juce::StringArray::fromTokens(current,".","");
    for(int i=0;i<std::max(a.size(),b.size());++i){const int x=a[i].getIntValue(),y=b[i].getIntValue();if(x!=y)return x>y;}
    return false;
}

inline UpdateInfo readRelease(const juce::String& text,const juce::String& current,const juce::String& downloads){
    UpdateInfo info;const auto json=juce::JSON::parse(text);
    info.version=json["tag_name"].toString().trim().trimCharactersAtStart("vV");
    if(info.version.isEmpty()||info.version.length()>20||!info.version.containsOnly("0123456789."))return info;
    info.notes=json["body"].toString().substring(0,600);
    const auto wanted="ZLPlay-Setup-"+info.version+".exe";
    if(auto* assets=json["assets"].getArray())for(auto& asset:*assets){
        if(asset["name"].toString()!=wanted)continue;
        const auto url=asset["browser_download_url"].toString(),digest=asset["digest"].toString();
        if(url.startsWith(downloads)&&digest.startsWith("sha256:")&&digest.length()==71){info.url=url;info.sha256=digest.substring(7).toLowerCase();}
    }
    info.ok=true;
    // versão sem instalador conferível não é oferecida
    info.newer=info.url.isNotEmpty()&&newerVersion(info.version,current);
    return info;
}

inline std::unique_ptr<juce::InputStream> openWeb(const juce::String& address,int& status){
    return juce::URL(address).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
        .withConnectionTimeoutMs(8000).withExtraHeaders("User-Agent: ZLPlay\r\n").withStatusCode(&status).withNumRedirectsToFollow(8));
}

inline UpdateInfo fetchRelease(const juce::String& address,const juce::String& current,const juce::String& downloads){
    int status=0;auto stream=openWeb(address,status);
    if(stream==nullptr||status!=200)return {};
    juce::MemoryBlock bytes;stream->readIntoMemoryBlock(bytes,256*1024);
    return readRelease(bytes.toString(),current,downloads);
}

// Devolve o instalador já conferido, ou um File vazio se algo falhar.
inline juce::File downloadInstaller(const UpdateInfo& info,const juce::File& folder,const std::function<bool(int)>& keepGoing){
    int status=0;auto stream=openWeb(info.url,status);
    if(stream==nullptr||status!=200||!folder.createDirectory())return {};
    auto target=folder.getChildFile("ZLPlay-Setup-"+info.version+".exe");target.deleteFile();
    const auto total=stream->getTotalLength();juce::int64 done=0;bool complete=false;
    {
        juce::FileOutputStream out(target);if(out.failedToOpen())return {};
        juce::HeapBlock<char> buffer(65536);
        while(keepGoing(total>0?int(done*100/total):-1)){
            const int read=stream->read(buffer.getData(),65536);
            if(read<=0){complete=stream->isExhausted()||(total>0&&done==total);break;}
            if(!out.write(buffer.getData(),size_t(read)))break;
            done+=read;if(done>600*1024*1024)break;
        }
        out.flush();
    }
    if(!complete||juce::SHA256(target).toHexString().toLowerCase()!=info.sha256){target.deleteFile();return {};}
    return target;
}
}

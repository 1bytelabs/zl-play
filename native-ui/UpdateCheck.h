#pragma once
#include "EditorShell.h"
namespace nativeui {
// Só avisa que há release nova no GitHub; a pessoa baixa pela própria página.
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
}

#pragma once
#include "Strings.h"
#include <juce_core/juce_core.h>
#include <regex>
namespace nativeui {
inline int noteIndex(juce::String note){note=note.trim().replace(juce::String::fromUTF8("♯"),"#").replace(juce::String::fromUTF8("♭"),"b");if(note.endsWithIgnoreCase("maj")||note.endsWithIgnoreCase("min"))note=note.dropLastCharacters(3);else if(note.endsWithIgnoreCase("m"))note=note.dropLastCharacters(1);note=note.toUpperCase();const char* sharp[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};const char* flat[]{"C","DB","D","EB","E","F","GB","G","AB","A","BB","B"};for(int i=0;i<12;++i)if(note==sharp[i]||note==flat[i])return i;if(note=="B#")return 0;if(note=="CB")return 11;if(note=="E#")return 5;if(note=="FB")return 4;return -1;}
inline juce::String noteName(int index){const char* notes[]{"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};return notes[(index%12+12)%12];}
inline juce::String sharpNoteName(int index){const char* notes[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};return notes[(index%12+12)%12];}
inline int shortestPitch(int from,int to){return ((to-from+18)%12)-6;}
template<class Box,class Quiet> inline void fillKeyItems(Box& box,Quiet quiet,const juce::String& notInformed,const juce::String& current){int n=noteIndex(current);auto c=current.trim();bool minor=n>=0&&c.endsWithIgnoreCase("m")&&!c.endsWithIgnoreCase("maj");if(box.getNumItems()==13+(minor?1:0)&&(!minor||box.indexOfItemId(n+14)>=0))return;box.clear(quiet);box.addItem(notInformed,1);for(int i=0;i<12;++i)box.addItem(noteName(i),i+2);if(minor)box.addItem(noteName(n)+"m",n+14);}
inline bool minorKey(const juce::String& key){return !key.endsWithIgnoreCase("maj")&&(key.endsWithIgnoreCase("m")||key.endsWithIgnoreCase("min"));}
inline juce::String soundingKey(const juce::String& original,int pitch){auto index=noteIndex(original);return index<0?juce::String():noteName(index+pitch)+(minorKey(original)?"m":"");}
inline juce::String rppNameKey(juce::String name){if(!name.endsWithIgnoreCase(".rpp"))return {};auto input=name.replace(juce::String::fromUTF8("♭"),"b").replace(juce::String::fromUTF8("♯"),"#").toStdString();std::regex pattern("\\(([A-G])([#b]?)(m|maj|min)?\\)",std::regex::icase);juce::String result;for(auto i=std::sregex_iterator(input.begin(),input.end(),pattern);i!=std::sregex_iterator();++i)result=juce::String((*i)[1].str())+juce::String((*i)[2].str())+juce::String((*i)[3].str());if(result.isEmpty()){std::smatch found;std::regex tom("(?:^|[ _-])tom[ _:=.\\-]*([A-G])([#b]?)(m)?(?=$|[ _.\\-])",std::regex::icase);if(std::regex_search(input,found,tom))result=juce::String(found[1].str())+juce::String(found[2].str())+juce::String(found[3].str());}return noteIndex(result)<0?juce::String():soundingKey(result,0);}
}

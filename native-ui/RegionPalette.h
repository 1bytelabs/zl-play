// Generated with the desktop region catalogue.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace nativeui {
inline juce::Colour detectedRegionColour(const juce::var& value,juce::Colour current){
    if(!value.hasProperty("reviewed")||bool(value["reviewed"])||bool(value["customColour"]))return current;
    struct Entry {const char* name;juce::uint32 oldColour,newColour;};
    static const Entry entries[]={
    {"Contagem",0xff7568ad,0xffA9AEB8},
    {"Intro",0xff338eae,0xffC8A832},
    {"Instrumental",0xff479b7b,0xff1FA89A},
    {"Interlúdio",0xff338eae,0xff91A94E},
    {"Turnaround",0xff7568ad,0xffB9739C},
    {"Verso",0xff486fc0,0xff477FB8},
    {"Verso 1",0xff486fc0,0xff477FB8},
    {"Verso 2",0xff486fc0,0xff4274A9},
    {"Verso 3",0xff486fc0,0xff568AB8},
    {"Verso 4",0xff486fc0,0xff396A9A},
    {"Verso 5",0xff486fc0,0xff608BB0},
    {"Pre-Refrão",0xff309b97,0xffB057C9},
    {"Pre-Refrão 1",0xff309b97,0xffB057C9},
    {"Pre-Refrão 2",0xff309b97,0xff9B4FB8},
    {"Rampa",0xff7568ad,0xffD16D40},
    {"Refrão",0xffc44e8c,0xff3D9756},
    {"Refrão 1",0xffc44e8c,0xff3D9756},
    {"Refrão 2",0xffc44e8c,0xff37874D},
    {"Refrão 3",0xffc44e8c,0xff539C63},
    {"Refrão 4",0xffc44e8c,0xff307645},
    {"Refrão 5",0xffc44e8c,0xff619F6E},
    {"Coro",0xffc44e8c,0xffCC5A89},
    {"Ponte",0xff875ac6,0xffB1854C},
    {"Ponte 1",0xff875ac6,0xffB1854C},
    {"Ponte 2",0xff875ac6,0xffA27943},
    {"Ponte 3",0xff875ac6,0xffB68F60},
    {"Ponte 4",0xff875ac6,0xff916B3B},
    {"Ponte 5",0xff875ac6,0xffB69A75},
    {"Riff",0xff1B9A9B,0xff7C6CE0},
    {"Solo",0xff479b7b,0xffD89432},
    {"Grande Pausa",0xff7568ad,0xff56606E},
    {"Repete",0xff7568ad,0xff8A9B79},
    {"Tag",0xff7568ad,0xffAB9470},
    {"Final",0xff768297,0xffBA4855},
    {"Saida",0xff768297,0xff88636F},
    {"Outro",0xff768297,0xffAF8B7B}
    };
    for(auto& entry:entries)if(value["presetId"].toString()==juce::String::fromUTF8(entry.name)&&current==juce::Colour(entry.oldColour))return juce::Colour(entry.newColour);
    return current;
}
}

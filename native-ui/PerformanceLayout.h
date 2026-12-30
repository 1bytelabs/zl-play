#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
namespace nativeui {
// Geometry is computed only on resize, shared by painting and hit targets.
struct PerformanceHeader {
    juce::Rectangle<int> outer,songs,previous,nextSong,repertoire,actions,key;
    static PerformanceHeader fit(int width,int y,bool full,bool){
        PerformanceHeader result;result.outer={12,y,width-24,104};auto area=result.outer.reduced(12,10);
        auto keyArea=area.removeFromRight(218);result.key={keyArea.getX(),y+12,keyArea.getWidth(),40};result.repertoire={keyArea.getX(),y+58,keyArea.getWidth(),32};area.removeFromRight(12);
        ignoreUnused(full);
        result.previous=area.removeFromLeft(30);area.removeFromLeft(8);result.nextSong=area.removeFromRight(30);area.removeFromRight(8);result.songs=area;return result;
    }
};
class BrandLockup final:public juce::Component {
    std::unique_ptr<juce::Drawable> mark;juce::Image cache;
public:
    BrandLockup(){for(int i=0;i<BinaryData::namedResourceListSize;++i)if(juce::String(BinaryData::originalFilenames[i])=="zlplay-logo.png"){int size=0;auto* data=BinaryData::getNamedResource(BinaryData::namedResourceList[i],size);mark=juce::Drawable::createFromImageData(data,size_t(size));break;}setInterceptsMouseClicks(false,false);}
    void paint(juce::Graphics& g)override{if(cache.isValid())g.drawImageAt(cache,0,0);}
    void resized()override{if(getWidth()<1||getHeight()<1)return;cache=juce::Image(juce::Image::ARGB,getWidth(),getHeight(),true);juce::Graphics g(cache);juce::Font font(juce::FontOptions(getWidth()<140?24.f:28.f,juce::Font::bold));g.setFont(font);const int first=juce::GlyphArrangement::getStringWidthInt(font,"ZL");g.setColour(juce::Colours::white);g.drawText("ZL",8,0,first+2,getHeight(),juce::Justification::centredLeft);g.setColour(juce::Colour(0xff9d63ff));g.drawText("Play",8+first,0,getWidth()-8-first,getHeight(),juce::Justification::centredLeft);}
};
}

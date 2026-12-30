#pragma once
#include "EditorShell.h"
namespace nativeui {
class BeatAccents final:public Component {
    OwnedArray<TextButton> buttons;
public:
    std::function<void()> onChange;
    Array<var> pattern()const{Array<var> result;for(auto* button:buttons)result.add(button->getToggleState());return result;}
    bool any()const{for(auto* button:buttons)if(button->getToggleState())return true;return false;}
    void setPattern(int count,const Array<var>& values){buttons.clear();for(int i=0;i<jlimit(1,32,count);++i){auto* button=buttons.add(new TextButton(String(i+1)));button->setComponentID("accent-beat-"+String(i+1));button->setClickingTogglesState(true);button->setToggleState(i<values.size()&&bool(values[i]),dontSendNotification);button->setTooltip(tr("Acentuar batida ","Accent beat ","Acentuar pulso ")+String(i+1));button->onClick=[this]{if(onChange)onChange();};addAndMakeVisible(button);}resized();}
    void setMeter(int count){setPattern(count,pattern());}
    void resized()override{int cell=std::min(42,std::max(20,getWidth()/std::max(1,buttons.size())));for(int i=0;i<buttons.size();++i)buttons[i]->setBounds(i*cell,0,cell-4,std::min(32,getHeight()));}
};
}

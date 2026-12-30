#pragma once
#include "PointerInput.h"
#include "EditorShell.h"
namespace nativeui {
// A transparent selection layer. Only eligible controls intercept clicks;
// selecting one never activates transport or changes a fader.
class MappingOverlay final:public Component {
public:
    struct Target {Component::SafePointer<Component> control;String action;};
    std::vector<Target> targets;
    String learning;
    std::function<bool(String)> isMapped;
    std::function<void(String)> onChoose;
    juce::Rectangle<int> box(const Target& target)const{
        if(!target.control||!target.control->isShowing())return {};
        auto result=getLocalArea(target.control.getComponent(),target.control->getLocalBounds()).expanded(3);
        for(auto* parent=target.control->getParentComponent();parent&&parent!=getParentComponent();parent=parent->getParentComponent())
            if(dynamic_cast<Viewport*>(parent))result=result.getIntersection(getLocalArea(parent,parent->getLocalBounds()));
        return result;
    }
    bool hitTest(int x,int y)override{for(auto& target:targets)if(box(target).contains(x,y))return true;return false;}
    void mouseDown(const MouseEvent& e)override{if(!primaryPointer(e))return;for(auto& target:targets)if(box(target).contains(e.position.toInt())){if(onChoose)onChoose(target.action);return;}}
    void paint(Graphics& g)override{for(auto& target:targets){auto bounds=box(target);if(bounds.isEmpty())continue;g.setColour(target.action==learning?Colour(0xffffe18a):isMapped&&isMapped(target.action)?Colour(0xff51d891):Colour(0xffffad32));g.drawRoundedRectangle(bounds.toFloat().reduced(1),8,target.action==learning?2.5f:1.5f);}}
};
}

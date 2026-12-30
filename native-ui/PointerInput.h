#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace nativeui {
inline bool primaryPointer(const juce::MouseEvent& event){return event.mods.isLeftButtonDown()&&!event.mods.isPopupMenu();}
inline bool secondaryPointer(const juce::MouseEvent& event){return event.mods.isPopupMenu()||event.mods.isMiddleButtonDown();}
}

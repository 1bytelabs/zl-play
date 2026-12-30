#pragma once
#include "EditorShell.h"
namespace nativeui {
class BpmField final:public Component {
    TextButton minus{"-"},plus{"+"};
public:
    TextEditor editor;
    BpmField(){for(auto* c:std::vector<Component*>{&minus,&editor,&plus})addAndMakeVisible(c);editor.setInputRestrictions(8,"0123456789.");editor.setJustification(Justification::centred);editor.setColour(TextEditor::textColourId,Colour(0xff9eb0c8));editor.setColour(TextEditor::backgroundColourId,Colour(0xff172333));minus.onClick=[this]{step(-1);};plus.onClick=[this]{step(1);};setValue(120);}
    static String format(double value){return String(value,2).trimCharactersAtEnd("0").trimCharactersAtEnd(".");}
    void setValue(double value){editor.setText(format(value),false);}
    double value()const{return editor.getText().getDoubleValue();}
    void step(int direction){editor.setText(format(jlimit(20.,400.,value()+direction)),false);if(editor.onFocusLost)editor.onFocusLost();}
    void resized()override{minus.setBounds(0,0,28,getHeight());plus.setBounds(getWidth()-28,0,28,getHeight());editor.setBounds(28,0,getWidth()-56,getHeight());}
};
}

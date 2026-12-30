#pragma once
#include "EditorShell.h"
namespace nativeui {
class TrackMenu final:public Component{
    Label title,groupLabel;TextButton pitch,replace,erase;ComboBox group;
    void choose(int id,bool close){auto callback=onAction;if(close)if(auto* box=findParentComponentOfClass<CallOutBox>())box->dismiss();if(callback)callback(id);}
public:
    std::function<void(int)> onAction;
    TrackMenu(String name,bool musical,bool transposed,const StringArray& names,String selected):pitch(tr("Alterar tom","Transpose","Cambiar tono")),replace(tr("Substituir áudio","Replace audio","Reemplazar audio")),erase(tr("Excluir track","Delete track","Eliminar pista")){
        for(auto* c:std::vector<Component*>{&title,&pitch,&groupLabel,&group,&replace,&erase})addAndMakeVisible(c);title.setText(name,dontSendNotification);title.setFont(FontOptions(15.f,Font::bold));pitch.setClickingTogglesState(true);pitch.setToggleState(transposed,dontSendNotification);pitch.setEnabled(musical);pitch.setColour(TextButton::buttonOnColourId,Colour(0xff7544b5));pitch.onClick=[this]{choose(1,false);};groupLabel.setText(tr("Mover para grupo","Move to group","Mover a grupo"),dontSendNotification);for(int i=0;i<names.size();++i)group.addItem(names[i],100+i);group.setSelectedItemIndex(names.indexOf(selected),dontSendNotification);group.setEnabled(musical);group.onChange=[this]{choose(group.getSelectedId(),true);};replace.onClick=[this]{choose(2,true);};erase.setColour(TextButton::textColourOffId,Colour(0xffff8e9e));erase.onClick=[this]{choose(3,true);};setSize(280,268);
    }
    void resized()override{int w=getWidth();title.setBounds(12,8,w-24,28);pitch.setBounds(12,45,w-24,38);groupLabel.setBounds(12,94,w-24,24);group.setBounds(12,121,w-24,36);replace.setBounds(12,171,w-24,36);erase.setBounds(12,218,w-24,36);}
};
}

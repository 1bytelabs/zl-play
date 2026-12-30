#pragma once
#include "EditorShell.h"
#include "Session.h"
namespace nativeui {
inline bool clickPadSong(const SongEntry& s){return s.original["kind"].toString()=="click-pad";
}
inline var clickPadProject(String name,double bpm,int beats,int denominator,String key,bool accent,bool last){
    if(!std::isfinite(bpm)||bpm<20||bpm>400||beats<1||beats>16||(denominator!=4&&denominator!=8)||noteIndex(key)<0)throw std::runtime_error("INVALID_CLICK_PAD");

    return record({{"format","tom-certo-project"},{"tracks",Array<var>()},{"regions",Array<var>()},{"song",record({{"title",name.trim().isEmpty()?String("Click + Pad"):name.trim()},{"duration",21600.},{"bpm",bpm},{"key",key},{"timeSignature",record({{"numerator",beats},{"denominator",denominator}})}})},{"settings",record({{"clickPad",true},{"click",record({{"source","native"},{"accent",accent},{"accentPosition",last?"last":"first"}})}})}});

}
class ClickPadView final:public Component {
    Label heading,nameLabel,bpmLabel,meterLabel,keyLabel,accentLabel,help,errorStatus;
TextEditor name;
Slider bpm;
ComboBox meter,key,accentPosition;
PreciseToggleButton accent;
TextButton cancel,accept;

public:
    std::function<void(var)> onAccept;
std::function<void()> onCancel;

    explicit ClickPadView(var initial={}):cancel(tr("Cancelar","Cancel","Cancelar")),accept(tr("Adicionar ao repertório","Add to setlist","Añadir al repertorio")){
        for(auto* c:std::vector<Component*>{&heading,&nameLabel,&bpmLabel,&meterLabel,&keyLabel,&accentLabel,&help,&errorStatus,&name,&bpm,&meter,&key,&accentPosition,&accent,&cancel,&accept})addAndMakeVisible(c);

        heading.setText(tr("Click + Pad","Click + Pad","Clic + Pad"),dontSendNotification);
heading.setFont(FontOptions(23.f,Font::bold));
nameLabel.setText(tr("Nome (opcional)","Name (optional)","Nombre (opcional)"),dontSendNotification);
bpmLabel.setText("BPM",dontSendNotification);
meterLabel.setText(tr("Compasso","Time signature","Compás"),dontSendNotification);
keyLabel.setText(tr("Tom do pad","Pad key","Tono del pad"),dontSendNotification);
accentLabel.setText(tr("Posição da acentuação","Accent position","Posición del acento"),dontSendNotification);

        name.setText(initial["song"]["title"].toString());
bpm.setSliderStyle(Slider::IncDecButtons);
bpm.setTextBoxStyle(Slider::TextBoxLeft,false,120,34);
bpm.setRange(20,400,.1);
bpm.setValue(number(initial["song"],"bpm",120),dontSendNotification);

        for(auto pair:std::initializer_list<std::pair<int,int>>{{2,4},{3,4},{4,4},{5,4},{6,8},{7,8},{9,8},{12,8}})meter.addItem(String(pair.first)+"/"+String(pair.second),pair.first*100+pair.second);
meter.setSelectedId(int(number(initial["song"]["timeSignature"],"numerator",4))*100+int(number(initial["song"]["timeSignature"],"denominator",4)),dontSendNotification);

        for(int i=0;
i<12;
++i)key.addItem(noteName(i),i+1);
key.setSelectedId(std::max(0,noteIndex(initial["song"]["key"].toString()))+1,dontSendNotification);

        accent.setButtonText(tr("Usar acentuação","Use accent","Usar acento"));
accent.setToggleState(bool(initial["settings"]["click"]["accent"]),dontSendNotification);
accentPosition.addItem(tr("Primeira batida","First beat","Primer pulso"),1);
accentPosition.addItem(tr("Última batida","Last beat","Último pulso"),2);
accentPosition.setSelectedId(initial["settings"]["click"]["accentPosition"].toString()=="last"?2:1,dontSendNotification);
accentPosition.setEnabled(accent.getToggleState());
accent.onClick=[this]{accentPosition.setEnabled(accent.getToggleState());
};
help.setText(tr("Usa os volumes, efeitos e saídas configurados para Click e Pad.","Uses the volumes, effects and outputs configured for Click and Pad.","Usa los volúmenes, efectos y salidas configurados para Clic y Pad."),dontSendNotification);
help.setFont(FontOptions(12.f));

        if(initial.isObject())accept.setButtonText(tr("Salvar alterações","Save changes","Guardar cambios"));
primaryButton(accept);
accept.onClick=[this,initial]{try{auto value=clickPadProject(name.getText(),bpm.getValue(),meter.getSelectedId()/100,meter.getSelectedId()%100,noteName(key.getSelectedId()-1),accent.getToggleState(),accentPosition.getSelectedId()==2);
if(initial.isObject()){auto merged=initial.clone();auto song=editableObject(merged["song"]);for(auto key:{"title","duration","bpm","key","timeSignature"})property(song,key,value["song"][key]);property(merged,"song",song);auto settings=editableObject(merged["settings"]);auto click=editableObject(settings["click"]);for(auto key:{"source","accent","accentPosition"})property(click,key,value["settings"]["click"][key]);property(settings,"click",click);property(settings,"clickPad",true);property(settings,"executionFactor",1.);property(settings,"liveTranspose",0);Array<var> points;points.add(record({{"time",0},{"bpm",bpm.getValue()}}));property(settings,"originalTempo",record({{"bpm",bpm.getValue()},{"points",points}}));property(merged,"settings",settings);value=merged;}if(onAccept)onAccept(value);
}catch(const std::exception& e){errorStatus.setText(String::fromUTF8(e.what()),dontSendNotification);
}};
cancel.onClick=[this]{if(onCancel)onCancel();
};
name.onFocusLost=[this]{name.setText(name.getText().trim(),false);};
name.onReturnKey=[this]{accept.triggerClick();
};
setSize(590,450);

    }
    void resized()override{int w=getWidth();
heading.setBounds(24,16,w-48,34);
nameLabel.setBounds(24,65,w-48,25);
name.setBounds(24,94,w-48,35);
bpmLabel.setBounds(24,142,240,24);
bpm.setBounds(24,170,240,35);
meterLabel.setBounds(290,142,w-314,24);
meter.setBounds(290,170,w-314,35);
keyLabel.setBounds(24,216,240,24);
key.setBounds(24,244,240,35);
accent.setBounds(290,216,w-314,28);
accentLabel.setBounds(290,249,w-314,24);
accentPosition.setBounds(290,279,w-314,35);
help.setBounds(24,327,w-48,32);
errorStatus.setBounds(24,361,w-48,25);
cancel.setBounds(150,398,130,34);
accept.setBounds(290,398,w-314,34);
}
};

}

#pragma once
#include "BeatAccents.h"
namespace nativeui {
inline var defaultShakerSettings(){return record({{"accent","strong"},{"division",2},{"halfSpeed",false},{"volume",.7},{"output","master"},{"pattern",Array<var>{false,false,false,true}}});}
class ShakerView final:public Component {
    var initial;
    Label title,accentLabel,rateLabel,divisionLabel,patternLabel;
    ComboBox accent,rate,division;TextButton apply{tr("Aplicar","Apply","Aplicar")};
    BeatAccents accents;int beats=4;
public:
    std::function<void(var)> onApply;
    explicit ShakerView(var settings,int meter=4):initial(settings.isObject()?settings.clone():defaultShakerSettings()){
        for(auto* c:std::vector<Component*>{&title,&accentLabel,&rateLabel,&divisionLabel,&patternLabel,&accent,&rate,&division,&apply,&accents})addAndMakeVisible(c);
        title.setText("Shaker",dontSendNotification);title.setFont(FontOptions(16.f,Font::bold));accentLabel.setText(tr("Acentuação","Accent","Acento"),dontSendNotification);rateLabel.setText(tr("Andamento","Tempo","Tempo"),dontSendNotification);divisionLabel.setText(tr("Ritmo","Rhythm","Ritmo"),dontSendNotification);patternLabel.setText(tr("Posição do acento","Accent position","Posición del acento"),dontSendNotification);
        accent.addItem(tr("Suave","Soft","Suave"),1);accent.addItem(tr("Forte","Strong","Fuerte"),2);accent.setSelectedId(initial["accent"].toString()=="soft"?1:2,dontSendNotification);
        rate.addItem(tr("Mesmo BPM","Same BPM","Mismo BPM"),1);rate.addItem(tr("Metade do BPM","Half BPM","Mitad del BPM"),2);rate.setSelectedId(bool(initial["halfSpeed"])?2:1,dontSendNotification);
        division.addItem(tr("Uma por tempo","One per beat","Una por pulso"),1);division.addItem(tr("Colcheias","Eighth notes","Corcheas"),2);division.addItem(tr("Semicolcheias","Sixteenth notes","Semicorcheas"),4);division.setSelectedId(int(number(initial,"division",2)),dontSendNotification);
        for(auto* label:{&accentLabel,&rateLabel,&divisionLabel,&patternLabel}){label->setFont(FontOptions(12.f));label->setColour(Label::textColourId,Colour(0xff9eb0c8));}apply.setComponentID("preview-shaker");accent.setComponentID("shaker-accent");rate.setComponentID("shaker-rate");division.setComponentID("shaker-division");apply.onClick=[this]{if(onApply)onApply(state());};if(!settings.isObject()){Array<var> p;for(int i=0;i<meter;++i)p.add(i==meter-1);property(initial,"pattern",p);}setMeter(meter);initial=state();
    }
    void setMeter(int count){auto pattern=statePattern();beats=jlimit(1,32,count);accents.setPattern(beats,pattern);resized();}
    Array<var> statePattern()const{auto values=accents.pattern();if(values.isEmpty()&&initial["pattern"].isArray())return *initial["pattern"].getArray();return values;}
    var state()const{auto result=editableObject(initial);property(result,"accent",accent.getSelectedId()==1?"soft":"strong");property(result,"halfSpeed",rate.getSelectedId()==2);property(result,"division",division.getSelectedId());property(result,"pattern",statePattern());return result;}
    bool modified()const{return JSON::toString(state())!=JSON::toString(initial);}
    void resized()override{int w=getWidth(),c=(w-72)/3;title.setBounds(20,12,w-190,26);apply.setBounds(w-150,12,130,32);accentLabel.setBounds(20,46,c,20);accent.setBounds(20,70,c,32);rateLabel.setBounds(36+c,46,c,20);rate.setBounds(36+c,70,c,32);divisionLabel.setBounds(52+c*2,46,c,20);division.setBounds(52+c*2,70,c,32);patternLabel.setBounds(20,110,w-40,23);accents.setBounds(20,140,w-40,32);}
};
}

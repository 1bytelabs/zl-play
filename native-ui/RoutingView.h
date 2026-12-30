#pragma once
#include "Session.h"
#include "LocalRouting.h"
#include <juce_gui_basics/juce_gui_basics.h>
namespace nativeui {
inline void routingChoices(ComboBox& combo,StringArray& ids,const var& outputs,String selected,bool allowMaster){
    combo.clear(dontSendNotification);ids.clear();auto add=[&](String id,String label){ids.add(id);combo.addItem(label,ids.size());};
    if(allowMaster)add("master",tr("Seguir Master","Follow Master","Seguir Master"));add("none",tr("Sem saída","No output","Sin salida"));
    for(int i=0;i<std::min(64,outputs.size());++i){if(i+1<outputs.size())add("stereo:"+String(i),tr("Estéreo · ","Stereo · ","Estéreo · ")+String(i+1)+"/"+String(i+2));add("mono:"+String(i),tr("Mono · ","Mono · ","Mono · ")+String(i+1)+String::fromUTF8(" · ")+outputs[i].toString());}
    if(selected.isEmpty())selected=allowMaster?"master":"stereo:0";if(!ids.contains(selected))add(selected,tr("Indisponível · ","Unavailable · ","No disponible · ")+selected);combo.setSelectedItemIndex(ids.indexOf(selected),dontSendNotification);
}
class RoutingView final:public Component {
    Preferences& prefs;var outputs;Project* project;TextButton individual{tr("Saídas de grupos e faixas","Group and track outputs","Salidas de grupos y pistas")};Component::SafePointer<DialogWindow> localWindow;
    Label title,help,status;
    const String keys[6]{"master","click","guide","pad","shaker","vs"};
    std::array<Label,6> labels;
    std::array<ComboBox,6> choices;
    std::array<StringArray,6> values;
public:
    std::function<void(var)> onChange;
    std::function<void()> onLocalChange;
    RoutingView(Preferences& preferences,const var& available,Project* source=nullptr):prefs(preferences),outputs(available),project(source){
        for(auto* c:{&title,&help,&status})addAndMakeVisible(c);title.setText(tr("Roteamento de saída","Output routing","Enrutamiento de salida"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));help.setText(tr("Estas saídas são globais para todas as músicas e repertórios neste computador. Saídas diretas não passam pelo Master.","These outputs apply to every song and setlist on this computer. Direct outputs bypass Master.","Estas salidas se aplican a todas las canciones y repertorios de este equipo. Las salidas directas no pasan por Master."),dontSendNotification);
        for(int i=0;i<6;++i){addAndMakeVisible(labels[size_t(i)]);addAndMakeVisible(choices[size_t(i)]);labels[size_t(i)].setText(i==0?"Master":i==1?"Click":i==2?tr("Guia","Guide","Guía"):i==3?"Pad":i==4?"Shaker":"Bus VS",dontSendNotification);routingChoices(choices[size_t(i)],values[size_t(i)],outputs,prefs.data["routing"][Identifier(keys[i])].toString(),i>0);choices[size_t(i)].onChange=[this,i]{auto selected=choices[size_t(i)].getSelectedItemIndex();if(!isPositiveAndBelow(selected,values[size_t(i)].size()))return;try{auto routes=editableObject(prefs.data["routing"]);property(routes,keys[i].toRawUTF8(),values[size_t(i)][selected]);property(prefs.data,"routing",routes);prefs.save();if(onChange)onChange(routes);status.setText(tr("Roteamento salvo neste computador.","Routing saved on this computer.","Enrutamiento guardado en este equipo."),dontSendNotification);}catch(const std::exception& e){status.setText(String::fromUTF8(e.what()),dontSendNotification);}};}
        if(project){addAndMakeVisible(individual);individual.setEnabled(!project->tracks.empty());individual.onClick=[this]{if(localWindow){localWindow->toFront(true);return;}auto view=std::make_unique<LocalRouting>(*project,outputs);view->onChange=[this]{if(onLocalChange)onLocalChange();};DialogWindow::LaunchOptions options;options.content.setOwned(view.release());options.dialogTitle="ZLPlay";options.dialogBackgroundColour=Colour(0xff131c2a);options.escapeKeyTriggersCloseButton=true;options.useNativeTitleBar=true;options.componentToCentreAround=this;localWindow=options.launchAsync();localWindow->setLookAndFeel(&getLookAndFeel());};}setSize(780,524);
    }
    ~RoutingView()override{if(localWindow)delete localWindow.getComponent();}
    void setOutputs(var available){outputs=available;for(int i=0;i<6;++i)routingChoices(choices[size_t(i)],values[size_t(i)],outputs,prefs.data["routing"][Identifier(keys[i])].toString(),i>0);}
    void resized()override{int w=getWidth();title.setBounds(22,12,w-44,35);help.setBounds(22,54,w-44,58);for(int i=0;i<6;++i){labels[size_t(i)].setBounds(22,130+i*54,150,36);choices[size_t(i)].setBounds(185,130+i*54,w-207,36);}individual.setBounds(22,getHeight()-68,w-44,33);status.setBounds(22,getHeight()-29,w-44,24);}
};
}

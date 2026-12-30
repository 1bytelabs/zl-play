#pragma once
#include "EditorShell.h"
#include "Session.h"
namespace nativeui {
class ArrangementView final:public EditPanel,private ListBoxModel {
    const Project& project;ArrangementState state;
    String initial;bool embedded=false;
    Label title,help;ComboBox from,to;PreciseToggleButton enabled;
    ListBox list;
    TextButton playbackMode;TextButton add,remove,up,down,accept,cancel;
public:
    std::function<void(var)> onAccept;
    ArrangementView(const Project& source,bool compact=false):project(source),embedded(compact),add(tr("Adicionar salto","Add jump","Añadir salto")),remove(tr("Remover","Remove","Quitar")),up(tr("Subir","Move up","Subir")),down(tr("Descer","Move down","Bajar")),accept(tr("Aplicar alterações","Apply changes","Aplicar cambios")),cancel(tr("Cancelar","Cancel","Cancelar")){
        state.read(project.arrangement);
        addAndMakeVisible(playbackMode);playbackMode.setButtonText(state.mode=="live"?tr("Ao vivo","Live","En vivo"):tr("Ensaio","Rehearsal","Ensayo"));
        playbackMode.onClick=[this]{state.setMode(state.mode=="live"?"rehearsal":"live",0);playbackMode.setButtonText(state.mode=="live"?tr("Ao vivo","Live","En vivo"):tr("Ensaio","Rehearsal","Ensayo"));};
        initial=JSON::toString(state.payload());for(auto* c:std::vector<Component*>{&title,&help,&from,&to,&enabled,&list,&add,&remove,&up,&down,&accept,&cancel})addAndMakeVisible(c);
        title.setText(tr("Saltos automáticos","Automatic jumps","Saltos automáticos"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));help.setText(tr("Os saltos seguem a ordem da lista. Ao vivo desativa os já executados; Ensaio os reativa.","Jumps follow list order. Live deactivates executed jumps; Rehearsal rearms them.","Los saltos siguen el orden de la lista. En vivo desactiva los ejecutados; Ensayo los reactiva."),dontSendNotification);enabled.setButtonText(tr("Ativar automações","Enable automations","Activar automatizaciones"));enabled.setToggleState(state.enabled,dontSendNotification);enabled.onClick=[this]{state.enabled=enabled.getToggleState();};
        for(size_t i=0;i<project.regions.size();++i){auto& region=project.regions[i];auto label=String(i+1)+String::fromUTF8(" · ")+region.name;from.addItem(label,int(i)+1);to.addItem(label,int(i)+1);}from.setSelectedId(1,dontSendNotification);to.setSelectedId(std::min(2,int(project.regions.size())),dontSendNotification);
        add.onClick=[this]{int a=from.getSelectedItemIndex(),b=to.getSelectedItemIndex();if(a<0||b<0||a==b)return;auto ref=[](const Region& r){return record({{"name",r.name},{"start",r.start},{"end",r.end}});};state.rules.push_back({Uuid().toString(),ref(project.regions[size_t(a)]),ref(project.regions[size_t(b)]),record({})});list.updateContent();list.repaint();};remove.onClick=[this]{int index=list.getSelectedRow();if(!isPositiveAndBelow(index,int(state.rules.size())))return;auto safe=Component::SafePointer<ArrangementView>(this);confirmAction(*this,tr("Remover o salto selecionado?","Remove the selected jump?","¿Quitar el salto seleccionado?"),tr("Remover","Remove","Quitar"),[safe,index]{if(safe&&isPositiveAndBelow(index,int(safe->state.rules.size()))){safe->state.rules.erase(safe->state.rules.begin()+index);safe->list.updateContent();safe->list.repaint();}});};up.onClick=[this]{move(-1);};down.onClick=[this]{move(1);};primaryButton(accept);accept.onClick=[this]{request(true);};cancel.onClick=[this]{request(false);};list.setModel(this);list.setRowHeight(47);list.setColour(ListBox::backgroundColourId,Colour(0xff101824));setSize(860,620);if(embedded){accept.setVisible(false);cancel.setVisible(false);title.setFont(FontOptions(16.f,Font::bold));}
    }
    var payload()const{return state.payload();}
    int getNumRows()override{return int(state.rules.size());}
    void paintListBoxItem(int i,Graphics& g,int width,int height,bool selected)override{if(!isPositiveAndBelow(i,int(state.rules.size())))return;auto& rule=state.rules[size_t(i)];g.setColour(selected?Colour(0xff3b2b56):Colour(0xff1a273a));g.fillRoundedRectangle(2,2,float(width-4),float(height-4),7);g.setColour(Colours::white);g.setFont(FontOptions(14.f));g.drawText(String(i+1)+". "+rule.from["name"].toString()+String::fromUTF8(" → ")+rule.to["name"].toString(),14,0,width-28,height,Justification::centredLeft,true);}
    void move(int direction){int i=list.getSelectedRow(),j=i+direction;if(!isPositiveAndBelow(i,int(state.rules.size()))||!isPositiveAndBelow(j,int(state.rules.size())))return;std::swap(state.rules[size_t(i)],state.rules[size_t(j)]);list.repaint();list.selectRow(j);}
    bool modified()const override{return initial!=JSON::toString(state.payload());}
    void apply()override{if(onAccept)onAccept(state.payload());}
    void discard()override{}
    void resized()override{int w=getWidth(),h=getHeight();title.setBounds(22,12,w-44,35);help.setBounds(22,52,w-44,45);enabled.setBounds(22,103,w-174,28);playbackMode.setBounds(w-142,100,120,32);from.setBounds(22,143,(w-202)/2,36);to.setBounds(32+(w-202)/2,143,(w-202)/2,36);add.setBounds(w-160,143,138,36);list.setBounds(22,197,w-44,h-(embedded?258:326));remove.setBounds(22,h-(embedded?49:116),120,34);up.setBounds(152,h-(embedded?49:116),84,34);down.setBounds(246,h-(embedded?49:116),84,34);cancel.setBounds(w-342,h-61,145,38);accept.setBounds(w-185,h-61,163,38);}
};
}

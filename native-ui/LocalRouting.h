#pragma once
#include "Project.h"
#include <juce_gui_basics/juce_gui_basics.h>
namespace nativeui {
class LocalRouting final:public Component {
    struct Row:Component {
        Label name;TextButton toggle;ComboBox route;StringArray ids;bool grouped=false,header=false,caption=false,open=true;String owner,title;
        Row(String text):title(text),caption(true){addAndMakeVisible(name);name.setText(text,dontSendNotification);name.setColour(Label::textColourId,Colour(0xff9fb0cc));}
        Row(String text,String selected,const var& outputs,String follow,bool isHeader,bool child):grouped(child),header(isHeader),title(text){addChildComponent(name);addChildComponent(toggle);addAndMakeVisible(route);name.setText(text,dontSendNotification);name.setVisible(!header);toggle.setVisible(header);refreshTitle();auto add=[&](String id,String label){ids.add(id);route.addItem(label,ids.size());};add("",follow);add("master",tr("Master","Master","Master"));add("none",tr("Sem saída","No output","Sin salida"));for(int i=0;i<std::min(64,outputs.size());++i){if(i+1<outputs.size())add("stereo:"+String(i),tr("Estéreo · ","Stereo · ","Estéreo · ")+String(i+1)+"/"+String(i+2));add("mono:"+String(i),"Mono "+String(i+1));}if(!ids.contains(selected))add(selected,tr("Indisponível · ","Unavailable · ","No disponible · ")+selected);route.setSelectedItemIndex(ids.indexOf(selected),dontSendNotification);mark();}
        void refreshTitle(){toggle.setButtonText(String::fromUTF8(open?"\xe2\x96\xbe  ":"\xe2\x96\xb8  ")+title);}
        void mark(){const bool own=grouped&&route.getSelectedItemIndex()>0;route.getProperties().set("ownOutput",own);route.repaint();}
        void paint(Graphics& g)override{if(grouped){g.setColour(Colour(0xff6d3fe0));g.fillRect(5,0,2,getHeight());}}
        void resized()override{toggle.setBounds(0,3,214,31);name.setBounds(grouped?16:0,0,grouped?204:220,37);if(!caption)route.setBounds(232,0,getWidth()-232,37);else name.setBounds(0,6,getWidth(),30);}
    };
    Project& project;Label title,help;
    Viewport viewport;Component body;OwnedArray<Row> rows;
    void arrange(){int y=0;for(auto* row:rows){bool visible=true;if(row->grouped)for(auto* head:rows)if(head->header&&head->title==row->owner)visible=head->open;row->setVisible(visible);if(!visible)continue;const int height=row->grouped?49:row->caption?40:49;row->setBounds(0,y,body.getWidth(),height);y+=height;}body.setSize(viewport.getWidth()-14,std::max(viewport.getHeight(),y));}
public:
    std::function<void()> onChange;
    LocalRouting(Project& source,const var& outputs):project(source){for(auto* c:std::vector<Component*>{&title,&help,&viewport})addAndMakeVisible(c);title.setText(tr("Saídas de grupos e faixas","Group and track outputs","Salidas de grupos y pistas"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));help.setText(tr("Estas saídas pertencem somente à música atual. Click, Guia, Pad e Bus VS usam as saídas globais.","These outputs belong only to the current song. Click, Guide, Pad and Bus VS use the global outputs.","Estas salidas pertenecen solo a la canción actual. Clic, Guía, Pad y Bus VS usan las salidas globales."),dontSendNotification);viewport.setViewedComponent(&body,false);
        auto addTrack=[this,&outputs](size_t i,String owner){auto& track=project.tracks[i];const bool child=owner.isNotEmpty();auto* row=rows.add(new Row(track.name,track.output,outputs,child?tr("Seguir grupo","Follow group","Seguir grupo"):tr("Seguir Bus VS","Follow Bus VS","Seguir Bus VS"),false,child));row->owner=owner;body.addAndMakeVisible(row);row->route.onChange=[this,row,i]{if(i<project.tracks.size()){project.tracks[i].output=row->ids[row->route.getSelectedItemIndex()];row->mark();if(onChange)onChange();}};};
        const auto groups=project.groupNames();
        for(auto& group:groups){auto* head=rows.add(new Row(group,project.groups[group].output,outputs,tr("Seguir Bus VS","Follow Bus VS","Seguir Bus VS"),true,false));body.addAndMakeVisible(head);head->route.onChange=[this,head,group]{project.groups[group].output=head->ids[head->route.getSelectedItemIndex()];if(onChange)onChange();};head->toggle.onClick=[this,head]{head->open=!head->open;head->refreshTitle();arrange();};for(size_t i=0;i<project.tracks.size();++i)if(project.tracks[i].special.isEmpty()&&project.tracks[i].group==group)addTrack(i,group);}
        bool captioned=false;for(size_t i=0;i<project.tracks.size();++i){auto& track=project.tracks[i];if(track.special.isNotEmpty()||groups.contains(track.group))continue;if(!captioned&&!groups.isEmpty()){auto* row=rows.add(new Row(tr("Faixas sem grupo","Tracks without a group","Pistas sin grupo")));body.addAndMakeVisible(row);captioned=true;}addTrack(i,{});}
        setSize(820,570);}
    void resized()override{title.setBounds(22,12,getWidth()-44,36);help.setBounds(22,56,getWidth()-44,52);viewport.setBounds(22,122,getWidth()-44,getHeight()-144);body.setSize(viewport.getWidth()-14,std::max(viewport.getHeight(),body.getHeight()));arrange();}
};
}

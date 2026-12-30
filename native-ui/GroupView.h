#pragma once
#include "EditorShell.h"
namespace nativeui {
class GroupView final:public EditPanel,private ListBoxModel {
    Project working;
    ListBox list;
    Label title,help;
    TextEditor groupName;
    ComboBox destination;
    TextButton create,assign,up,down,remove,accept,cancel;
    struct Row {String group;int track=-1;bool fixed=false;};
    std::vector<Row> rows;
    bool dirty=false;
public:
    std::function<void(const Project&)> onAccept;
    GroupView(const Project& state):working(state),create(tr("Criar grupo","Create group","Crear grupo")),assign(tr("Mover para grupo","Move to group","Mover a grupo")),up(tr("Subir","Move up","Subir")),down(tr("Descer","Move down","Bajar")),remove(tr("Remover grupo","Remove group","Quitar grupo")),accept(tr("Aplicar alterações","Apply changes","Aplicar cambios")),cancel(tr("Cancelar","Cancel","Cancelar")){
        for(auto* c:std::vector<Component*>{&title,&help,&list,&groupName,&destination,&create,&assign,&up,&down,&remove,&accept,&cancel})addAndMakeVisible(c);
        title.setText(tr("Organizar faixas","Organize tracks","Organizar pistas"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));
        help.setText(tr("Click, guia e pad têm posições fixas. Os grupos ficam dentro do Bus VS.","Click, guide and pad have fixed positions. Groups belong inside Bus VS.","Click, guía y pad tienen posiciones fijas. Los grupos pertenecen al Bus VS."),dontSendNotification);
        list.setModel(this);list.setRowHeight(39);list.setColour(ListBox::backgroundColourId,Colour(0xff101824));groupName.setTextToShowWhenEmpty(tr("Nome do novo grupo","New group name","Nombre del nuevo grupo"),Colour(0xff93a4bc));
        create.onClick=[this]{auto name=groupName.getText().trim();if(name.isEmpty()||name=="VS"||working.groups.count(name))return;working.groups[name]=GroupState();working.groupOrder.add(name);groupName.clear();dirty=true;refresh();};
        groupName.onFocusLost=[this]{groupName.setText(groupName.getText().trim(),false);};groupName.onReturnKey=[this]{create.onClick();};
        assign.onClick=[this]{auto row=selected();if(!row||row->fixed||row->track<0)return;working.tracks[size_t(row->track)].group=destination.getText();dirty=true;refresh();};
        up.onClick=[this]{move(-1);};down.onClick=[this]{move(1);};remove.onClick=[this]{auto row=selected();if(!row||row->track>=0||row->group=="VS"||row->fixed)return;auto group=row->group;auto safe=Component::SafePointer<GroupView>(this);AlertWindow::showAsync(MessageBoxOptions().withTitle("ZLPlay").withAssociatedComponent(this).withMessage(tr("Remover este grupo? As faixas passam para o Bus VS.","Remove this group? Its tracks will move to Bus VS.","¿Quitar este grupo? Sus pistas pasarán al Bus VS.")).withButton(tr("Remover","Remove","Quitar"),1).withButton(tr("Cancelar","Cancel","Cancelar"),0),[safe,group](int answer){if(safe&&answer==1){for(auto& t:safe->working.tracks)if(t.group==group)t.group="VS";safe->working.groups.erase(group);safe->working.groupOrder.removeString(group);safe->dirty=true;safe->refresh();}});};
        primaryButton(accept);accept.onClick=[this]{request(true);};cancel.onClick=[this]{request(false);};setSize(880,640);refresh();
    }
    Row* selected(){auto i=list.getSelectedRow();return isPositiveAndBelow(i,int(rows.size()))?&rows[size_t(i)]:nullptr;}
    void refresh(){rows.clear();rows.push_back({"CLICK / GUIA / PAD",-1,true});for(size_t i=0;i<working.tracks.size();++i)if(working.tracks[i].special.isNotEmpty())rows.push_back({{},int(i),true});rows.push_back({"VS",-1,true});
        destination.clear(dontSendNotification);destination.addItem("VS",1);for(auto& name:working.groupNames()){destination.addItem(name,destination.getNumItems()+1);rows.push_back({name,-1,false});for(size_t i=0;i<working.tracks.size();++i)if(working.tracks[i].special.isEmpty()&&working.tracks[i].group==name)rows.push_back({name,int(i),false});}for(size_t i=0;i<working.tracks.size();++i)if(working.tracks[i].special.isEmpty()&&working.tracks[i].group=="VS")rows.push_back({"VS",int(i),false});destination.setSelectedId(1,dontSendNotification);list.updateContent();list.repaint();selectedRowsChanged(list.getSelectedRow());}
    int getNumRows()override{return int(rows.size());}
    void paintListBoxItem(int index,Graphics& g,int width,int height,bool selected)override{if(!isPositiveAndBelow(index,int(rows.size())))return;auto& row=rows[size_t(index)];g.setColour(selected?Colour(0xff392b54):row.track<0?Colour(0xff243248):Colour(0xff152131));g.fillRoundedRectangle(2,2,float(width-4),float(height-4),6);g.setColour(row.fixed?Colour(0xffa4b2c8):Colours::white);g.setFont(FontOptions(row.track<0?14.f:13.f,row.track<0?Font::bold:Font::plain));g.drawText(row.track<0?row.group:working.tracks[size_t(row.track)].name,row.track<0?14:32,0,width-120,height,Justification::centredLeft);if(row.fixed)g.drawText(tr("Fixo","Fixed","Fijo"),width-75,0,60,height,Justification::centredRight);}
    void selectedRowsChanged(int)override{auto* row=selected();bool editable=row&&!row->fixed;assign.setEnabled(editable&&row->track>=0);destination.setEnabled(editable&&row->track>=0);up.setEnabled(editable);down.setEnabled(editable);remove.setEnabled(editable&&row->track<0);if(row&&row->track>=0)destination.setText(working.tracks[size_t(row->track)].group,dontSendNotification);}
    void move(int direction){auto* row=selected();if(!row||row->fixed)return;if(row->track<0){auto names=working.groupNames();int index=names.indexOf(row->group),next=index+direction;if(!isPositiveAndBelow(next,names.size()))return;auto name=names[index];names.set(index,names[next]);names.set(next,name);working.groupOrder=names;dirty=true;refresh();return;}int index=list.getSelectedRow(),next=index+direction;if(!isPositiveAndBelow(next,int(rows.size())))return;auto other=rows[size_t(next)];if(other.fixed||other.track<0||other.group!=row->group)return;std::swap(working.tracks[size_t(row->track)],working.tracks[size_t(other.track)]);dirty=true;refresh();list.selectRow(next);}
    bool modified()const override{return dirty;}
    void apply()override{if(onAccept)onAccept(working);}
    void discard()override{}
    void resized()override{int w=getWidth(),h=getHeight();title.setBounds(22,12,w-44,35);help.setBounds(22,50,w-44,30);groupName.setBounds(22,91,w-204,35);create.setBounds(w-170,91,148,35);list.setBounds(22,140,w-44,h-274);destination.setBounds(22,h-119,185,35);assign.setBounds(216,h-119,180,35);up.setBounds(405,h-119,80,35);down.setBounds(494,h-119,80,35);remove.setBounds(w-190,h-119,168,35);cancel.setBounds(w-342,h-61,145,38);accept.setBounds(w-185,h-61,163,38);}
};
}

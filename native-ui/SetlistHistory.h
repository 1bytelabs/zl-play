#pragma once
#include "EditorShell.h"
#include "Session.h"
namespace nativeui {
inline void forgetSetlists(Preferences& prefs,const StringArray& paths){auto before=prefs.data.clone();auto history=prefs.data["setlists"].clone();if(auto* list=history.getArray())for(int i=list->size();--i>=0;)if(paths.contains((*list)[i].toString()))list->remove(i);property(prefs.data,"setlists",history);if(paths.contains(prefs.data["last"].toString()))property(prefs.data,"last",var());try{prefs.save();}catch(...){prefs.data=before;throw;}}
class SetlistHistory final:public Component,private ListBoxModel {
    Preferences& prefs;StringArray paths;
    Label title,help,status;
    ListBox list;
    TextButton open,remove,clear;
public:
    std::function<void(File)> onOpen;
    explicit SetlistHistory(Preferences& p):prefs(p),open(tr("Abrir repertório","Open setlist","Abrir repertorio")),remove(tr("Remover da lista","Remove from list","Quitar de la lista")),clear(tr("Limpar lista","Clear list","Limpiar lista")){
        for(auto* c:std::vector<Component*>{&title,&help,&status,&list,&open,&remove,&clear})addAndMakeVisible(c);title.setText(tr("Repertórios salvos","Saved setlists","Repertorios guardados"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));help.setText(tr("Remover desta lista preserva os projetos, repertórios e áudios no disco.","Removing an entry preserves the projects, setlists and audio files on disk.","Quitar una entrada conserva los proyectos, repertorios y audios en disco."),dontSendNotification);list.setModel(this);list.setRowHeight(62);primaryButton(open);open.onClick=[this]{int i=list.getSelectedRow();if(isPositiveAndBelow(i,paths.size())&&onOpen)onOpen(File(paths[i]));};remove.onClick=[this]{int i=list.getSelectedRow();if(!isPositiveAndBelow(i,paths.size()))return;auto path=paths[i];confirmAction(*this,tr("Remover este repertório da lista?","Remove this setlist from the list?","¿Quitar este repertorio de la lista?"),tr("Remover","Remove","Quitar"),[this,path]{forget({path});});};clear.onClick=[this]{if(paths.isEmpty())return;confirmAction(*this,tr("Limpar a lista de repertórios salvos?","Clear the list of saved setlists?","¿Limpiar la lista de repertorios guardados?"),tr("Limpar lista","Clear list","Limpiar lista"),[this]{forget(paths);});};refresh();setSize(820,550);
    }
    void refresh(){paths.clear();if(auto* items=prefs.data["setlists"].getArray())for(auto& item:*items)paths.add(item.toString());list.updateContent();list.repaint();}
    void forget(StringArray entries){try{forgetSetlists(prefs,entries);refresh();}catch(const std::exception& e){status.setText(String::fromUTF8(e.what()),dontSendNotification);}}
    int getNumRows()override{return paths.size();}
    void paintListBoxItem(int index,Graphics& g,int w,int h,bool selected)override{if(!isPositiveAndBelow(index,paths.size()))return;File file(paths[index]);g.setColour(selected?Colour(0xff392955):Colour(0xff172436));g.fillRoundedRectangle(2,2,float(w-4),float(h-4),7);g.setColour(Colours::white);g.setFont(FontOptions(16.f,Font::bold));g.drawText(file.getFileNameWithoutExtension(),14,6,w-28,25,Justification::left);g.setColour(Colour(0xff9eb0c8));g.setFont(FontOptions(11.f));g.drawText(file.existsAsFile()?paths[index]:tr("Arquivo indisponível · ","File unavailable · ","Archivo no disponible · ")+paths[index],14,32,w-28,20,Justification::left,true);}
    void resized()override{int w=getWidth(),h=getHeight();title.setBounds(22,12,w-44,36);help.setBounds(22,57,w-44,42);list.setBounds(22,110,w-44,h-225);remove.setBounds(22,h-99,175,36);clear.setBounds(207,h-99,140,36);open.setBounds(w-215,h-99,193,36);status.setBounds(22,h-51,w-44,31);}
};
}

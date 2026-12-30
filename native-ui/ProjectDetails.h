#pragma once
#include "Editing.h"
#include "EditorShell.h"
#include "BpmField.h"
namespace nativeui {
class ProjectDetails final:public EditPanel {
    Project initial;
    Label artistLabel;TextEditor artist;Label heading,nameLabel,keyLabel,bpmLabel,meterLabel,hint;
    TextEditor name;BpmField bpm;
    ComboBox key,meter,accentPosition;PreciseToggleButton accent;Label accentLabel;
    TextButton accept,cancel;
public:
    std::function<void(const Project&)> onAccept;
    explicit ProjectDetails(const Project& project,bool creating=false):initial(editSnapshot(project)),accept(tr("Aplicar alterações","Apply changes","Aplicar cambios")),cancel(tr("Cancelar","Cancel","Cancelar")){
        for(auto* c:std::vector<Component*>{&artistLabel,&artist,&heading,&nameLabel,&keyLabel,&bpmLabel,&meterLabel,&hint,&name,&bpm,&key,&meter,&accept,&cancel})addAndMakeVisible(c);
        heading.setText(tr("Dados do projeto","Project details","Datos del proyecto"),dontSendNotification);heading.setFont(FontOptions(22.f,Font::bold));nameLabel.setText(tr("Nome da música","Song name","Nombre de canción"),dontSendNotification);keyLabel.setText(tr("Tom original","Original key","Tono original"),dontSendNotification);bpmLabel.setText(tr("BPM original","Original BPM","BPM original"),dontSendNotification);meterLabel.setText(tr("Compasso","Time signature","Compás"),dontSendNotification);
        artistLabel.setText(tr("Artista","Artist","Artista"),dontSendNotification);artist.setComponentID("project-artist");artist.setText(initial.original["song"]["artist"].toString(),false);commitTextOnBlur(artist,[](String){return true;});name.setComponentID("project-title");key.setComponentID("original-key");meter.setComponentID("time-signature");bpm.editor.setComponentID("original-bpm");name.setText(initial.title,false);bpm.setValue(initial.originalBpm());fillKeyItems(key,dontSendNotification,tr("Não informado","Not specified","Sin especificar"),initial.key);int index=noteIndex(initial.key);key.setSelectedId(index<0?1:index+(minorKey(initial.key)?14:2),dontSendNotification);
        for(auto pair:std::vector<std::pair<int,int>>{{2,4},{3,4},{4,4},{5,4},{6,8},{7,8},{9,8},{12,8}})meter.addItem(String(pair.first)+"/"+String(pair.second),pair.first*100+pair.second);int id=initial.beats*100+initial.denominator;if(meter.indexOfItemId(id)<0)meter.addItem(String(initial.beats)+"/"+String(initial.denominator),id);meter.setSelectedId(id,dontSendNotification);

        commitTextOnBlur(name,[this](String text){auto value=text.trim();if(value.isEmpty()){hint.setText(tr("Informe um nome.","Enter a name.","Indica un nombre."),dontSendNotification);return false;}name.setText(value,false);hint.setText({},dontSendNotification);return true;});commitTextOnBlur(bpm.editor,[this](String text){double value=text.getDoubleValue();if(value<20||value>400){hint.setText(tr("Use um BPM entre 20 e 400.","Use a BPM between 20 and 400.","Usa un BPM entre 20 y 400."),dontSendNotification);return false;}bpm.setValue(value);hint.setText({},dontSendNotification);return true;});
        if(creating){heading.setText(tr("Novo projeto","New project","Nuevo proyecto"),dontSendNotification);accept.setButtonText(tr("Criar projeto","Create project","Crear proyecto"));}
        primaryButton(accept);accept.onClick=[this]{double tempo=bpm.value();if(name.getText().trim().isEmpty()||tempo<20||tempo>400){hint.setText(tr("Informe um nome e BPM entre 20 e 400.","Enter a name and a BPM between 20 and 400.","Indica un nombre y BPM entre 20 y 400."),dontSendNotification);return;}request(true);};cancel.onClick=[this]{request(false);};setSize(780,500);getProperties().set("minHeight",500);
    }
    bool modified()const override{int index=noteIndex(initial.key),id=index<0?1:index+(minorKey(initial.key)?14:2);return artist.getText()!=initial.original["song"]["artist"].toString()||name.getText()!=initial.title||std::abs(bpm.value()-initial.originalBpm())>.0001||key.getSelectedId()!=id||meter.getSelectedId()!=initial.beats*100+initial.denominator;}
    void apply()override{auto edited=editSnapshot(initial);edited.title=name.getText().trim();auto song=editableObject(edited.original["song"]);property(song,"artist",artist.getText().trim());property(edited.original,"song",song);if(edited.title!=initial.title)property(edited.settings,"customSongTitle",true);int id=key.getSelectedId();edited.key=id==1?String():noteName(id>=14?id-14:id-2)+(id>=14?"m":"");edited.beats=meter.getSelectedId()/100;edited.denominator=meter.getSelectedId()%100;if(meter.getSelectedId()!=initial.beats*100+initial.denominator){auto click=editableObject(edited.settings["click"]);property(click,"meter",edited.beats);property(edited.settings,"click",click);}double tempo=bpm.value();if(std::abs(tempo-initial.originalBpm())>.0001){double factor=edited.executionFactor;edited.scaleExecution(1);edited.defineTempo(tempo);edited.scaleExecution(factor);}if(onAccept)onAccept(edited);}
    void discard()override{}
    void resized()override{int w=getWidth(),h=getHeight();heading.setBounds(22,16,w-44,35);nameLabel.setBounds(22,70,w-44,21);name.setBounds(22,94,w-44,34);artistLabel.setBounds(22,133,w-44,21);artist.setBounds(22,157,w-44,34);keyLabel.setBounds(22,202,(w-54)/2,25);key.setBounds(22,230,(w-54)/2,40);meterLabel.setBounds(32+(w-54)/2,202,(w-54)/2,25);meter.setBounds(32+(w-54)/2,230,(w-54)/2,40);bpmLabel.setBounds(22,276,w-44,25);bpm.setBounds(22,305,122,36);accent.setBounds(22,373,(w-54)/2,36);accentLabel.setBounds(32+(w-54)/2,360,(w-54)/2,25);accentPosition.setBounds(32+(w-54)/2,388,(w-54)/2,36);hint.setBounds(22,362,w-44,45);cancel.setBounds(w-342,h-61,145,38);accept.setBounds(w-185,h-61,163,38);}
};
}

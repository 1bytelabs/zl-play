#pragma once
#include "ArrangementView.h"
#include "Editing.h"
#include "BpmDetection.h"
#include "BpmField.h"
#include "ShakerView.h"
namespace nativeui {
class ArrangementWorkspace final:public EditPanel {
    Project initial,previewed;
    Component::SafePointer<EditorWindow> detectorWindow;
    Viewport viewport;
    struct Body:Component {std::vector<juce::Rectangle<int>> cards;void paint(Graphics& g)override{for(auto box:cards){g.setColour(Colour(0xff121c2a));g.fillRoundedRectangle(box.toFloat(),9);g.setColour(Colour(0xff2d3c52));g.drawRoundedRectangle(box.toFloat().reduced(.5f),9,1);}}} body;
    Label title,subtitle,dataTitle,nameLabel,keyLabel,sourceLabel,meterLabel,originalLabel,accentLabel,accentPositionLabel,originalHelp,tempoTitle,tempoLabel,tempoHelp,editTitle,status;
    TextEditor name;
    ComboBox key,source,meter;
    BeatAccents clickAccents;
    BpmField originalTempo,tempo;
    ShakerView shaker;
    TextButton detectBpm{tr("Detectar BPM original","Detect original BPM","Detectar BPM original")};
    TextButton applyData,applyTempo,tracks,regions,groups,level,accept,cancel;
    bool detected=false;double lastOriginal=120;
    void label(Label& target,String text,bool heading=false){target.setInterceptsMouseClicks(false,false);target.setText(text,dontSendNotification);target.setFont(FontOptions(heading?16.f:12.f,heading?Font::bold:Font::plain));if(!heading)target.setColour(Label::textColourId,Colour(0xff9eb0c8));}
    bool valid(){bool ok=name.getText().trim().isNotEmpty()&&originalTempo.value()>=20&&originalTempo.value()<=400&&tempo.value()>=20&&tempo.value()<=400&&(bool(initial.settings["clickPad"])||(tempo.value()/originalTempo.value()>=.5&&tempo.value()/originalTempo.value()<=2));if(!ok){status.setText(tr("Confira o nome e os BPMs. A reprodução deve ficar entre metade e o dobro do original.","Check name and BPMs. Playback must be between half and twice the original.","Revisa el nombre y los BPM. La reproducción debe estar entre la mitad y el doble del original."),dontSendNotification);viewport.setViewPosition(0,0);}return ok;}
public:
    std::function<bool(const Project&)> onPreview;std::function<bool(int)> canNavigate;int nextAction=0;
    std::function<void(const Project&)> onAccept;std::function<void()> onDiscard;
    ArrangementWorkspace(const Project& project,bool canLevel):initial(editSnapshot(project)),previewed(editSnapshot(project)),shaker(project.settings["shaker"],project.beats),applyData(tr("Aplicar","Apply","Aplicar")),applyTempo(tr("Aplicar","Apply","Aplicar")),tracks(tr("Editar tracks","Edit tracks","Editar pistas")),regions(tr("Editar regiões","Edit regions","Editar regiones")),groups(tr("Organizar faixas","Organize tracks","Organizar pistas")),level(tr("Abrir nivelamento","Open leveling","Abrir nivelación")),accept(tr("Aplicar alterações","Apply changes","Aplicar cambios")),cancel(tr("Descartar alterações","Discard changes","Descartar cambios")){
        for(auto* c:std::vector<Component*>{&title,&subtitle,&viewport,&accept,&cancel})addAndMakeVisible(c);viewport.setViewedComponent(&body,false);viewport.setScrollBarsShown(true,false);
        for(auto* c:std::vector<Component*>{&dataTitle,&nameLabel,&keyLabel,&sourceLabel,&meterLabel,&originalLabel,&accentLabel,&accentPositionLabel,&originalHelp,&tempoTitle,&tempoLabel,&tempoHelp,&editTitle,&status,&name,&key,&source,&meter,&clickAccents,&originalTempo,&detectBpm,&applyData,&applyTempo,&tracks,&regions,&groups,&level,&shaker,&tempo})body.addAndMakeVisible(c);
        label(title,tr("Arranjo","Arrangement","Arreglo"),true);title.setFont(FontOptions(23.f,Font::bold));label(subtitle,tr("Prepare a música e organize a execução.","Prepare the song and organize playback.","Prepara la canción y organiza la reproducción."));
        label(dataTitle,tr("Dados do projeto","Project details","Datos del proyecto"),true);label(nameLabel,tr("Nome da música","Song name","Nombre de canción"));label(keyLabel,tr("Tom original","Original key","Tono original"));label(sourceLabel,tr("Fonte do click","Click source","Fuente del clic"));label(meterLabel,tr("Compasso","Time signature","Compás"));label(originalLabel,tr("BPM original","Original BPM","BPM original"));label(accentLabel,tr("Acentuação","Accent","Acento"));label(accentPositionLabel,tr("Posição do acento","Accent position","Posición del acento"));label(originalHelp,tr("Define a grade sem alterar a velocidade do áudio.","Sets the grid without changing audio speed.","Define la rejilla sin cambiar la velocidad del audio."));
        name.setComponentID("project-title");key.setComponentID("original-key");meter.setComponentID("time-signature");originalTempo.editor.setComponentID("original-bpm");tempo.editor.setComponentID("playback-bpm");name.setText(project.title,false);fillKeyItems(key,dontSendNotification,tr("Não informado","Not specified","Sin especificar"),project.key);int note=noteIndex(project.key);key.setSelectedId(note<0?1:note+(minorKey(project.key)?14:2),dontSendNotification);
        source.setComponentID("click-source");source.addItem("Click ZLPlay",1);source.addItem(tr("Click do projeto","Project click","Clic del proyecto"),2);source.setSelectedId(project.nativeClick?1:2,dontSendNotification);
        for(auto pair:std::vector<std::pair<int,int>>{{2,4},{3,4},{4,4},{5,4},{6,8},{7,8},{9,8},{12,8}})meter.addItem(String(pair.first)+"/"+String(pair.second),pair.first*100+pair.second);int id=project.beats*100+project.denominator;if(meter.indexOfItemId(id)<0)meter.addItem(String(project.beats)+"/"+String(project.denominator),id);meter.setSelectedId(id,dontSendNotification);shaker.setMeter(project.beats);meter.onChange=[this]{shaker.setMeter(meter.getSelectedId()/100);clickAccents.setMeter(meter.getSelectedId()/100);};
        clickAccents.setComponentID("click-accents");clickAccents.setPattern(project.beats,project.clickAccentPattern());
        originalTempo.setValue(project.originalBpm());lastOriginal=project.originalBpm();tempo.setValue(project.bpm);
        commitTextOnBlur(name,[this](String text){return text.trim().isNotEmpty();});
        commitTextOnBlur(originalTempo.editor,[this](String text){double value=text.getDoubleValue();if(!std::isfinite(value)||value<20||value>400)return false;double factor=tempo.value()/lastOriginal;tempo.setValue(value*factor);originalTempo.setValue(value);lastOriginal=value;return true;});
        commitTextOnBlur(tempo.editor,[this](String text){double value=text.getDoubleValue();if(!std::isfinite(value)||value<20||value>400||(!bool(initial.settings["clickPad"])&&(value/originalTempo.value()<.5||value/originalTempo.value()>2)))return false;tempo.setValue(value);if(bool(initial.settings["clickPad"])){originalTempo.setValue(value);lastOriginal=value;if(originalTempo.editor.onFocusLost)originalTempo.editor.onFocusLost();}return true;});
        label(tempoTitle,tr("Ritmo e acompanhamento","Rhythm and accompaniment","Ritmo y acompañamiento"),true);label(tempoLabel,tr("BPM de reprodução","Playback BPM","BPM de reproducción"));label(tempoHelp,tr("Altera o andamento da música.","Changes the song tempo.","Cambia el tempo de la canción."));label(editTitle,tr("Edição da música","Song editing","Edición de la canción"),true);
        applyData.setComponentID("preview-project-data");applyTempo.setComponentID("preview-rhythm");
        shaker.onApply=[this](var){if(valid())testState(state());};
        applyData.onClick=[this]{if(valid())testState(state());};
        detectBpm.onClick=[this]{showBpmDetector();};applyTempo.onClick=[this]{if(valid())testState(state());};level.setEnabled(canLevel);
        for(auto pair:std::initializer_list<std::pair<TextButton*,int>>{{&tracks,1},{&regions,5},{&groups,2},{&level,6}})pair.first->onClick=[this,id=pair.second]{if((!canNavigate||canNavigate(id))&&valid()){nextAction=id;request(true);}};
        if(bool(project.settings["clickPad"])){tracks.setEnabled(false);regions.setEnabled(false);groups.setEnabled(false);detectBpm.setEnabled(false);source.setSelectedId(1,dontSendNotification);source.setEnabled(false);}
        primaryButton(accept);accept.onClick=[this]{if(valid())request(true);};cancel.onClick=[this]{request(false);};setSize(1120,850);getProperties().set("minWidth",980);getProperties().set("minHeight",640);
    }
    ~ArrangementWorkspace()override{if(detectorWindow){detectorWindow->abandon();if(detectorWindow)delete detectorWindow.getComponent();}}
    void showBpmDetector(){if(detectorWindow){detectorWindow->toFront(true);return;}auto view=std::make_unique<BpmDetectorView>(state());auto owner=Component::SafePointer<ArrangementWorkspace>(this);view->onAccept=[owner](double value){if(owner)owner->setDetectedBpm(value);};detectorWindow=new EditorWindow("ZLPlay",std::move(view),*this,false);}
    void setDetectedBpm(double value){double factor=tempo.value()/originalTempo.value();originalTempo.setValue(value);tempo.setValue(value*factor);lastOriginal=value;if(originalTempo.editor.onFocusLost)originalTempo.editor.onFocusLost();if(tempo.editor.onFocusLost)tempo.editor.onFocusLost();detected=true;status.setText(tr("BPM original definido. A velocidade do áudio foi preservada.","Original BPM set. Audio speed was preserved.","BPM original definido. Se conservó la velocidad del audio."),dontSendNotification);}
    int scrollPosition()const{return viewport.getViewPositionY();}void restoreScroll(int y){viewport.setViewPosition(0,y);}
    Project metadataState(Project result)const{result.title=name.getText().trim();if(result.title!=initial.title)property(result.settings,"customSongTitle",true);int id=key.getSelectedId();result.key=id<2?String():noteName(id>=14?id-14:id-2)+(id>=14?"m":"");result.transpose=initial.transpose;double oldTarget=noteIndex(soundingKey(initial.key,initial.transpose));if(result.key!=initial.key&&noteIndex(initial.key)>=0&&noteIndex(result.key)>=0)result.transpose=oldTarget==noteIndex(initial.key)?0:shortestPitch(noteIndex(result.key),int(oldTarget));if(std::abs(originalTempo.value()-result.originalBpm())>.0001)defineDetectedTempo(result,originalTempo.value());result.nativeClick=source.getSelectedId()==1;result.accent=clickAccents.any();result.beats=meter.getSelectedId()/100;result.denominator=meter.getSelectedId()%100;auto click=editableObject(result.settings["click"]);property(click,"meter",result.beats);property(click,"pattern",clickAccents.pattern());property(result.settings,"click",click);return result;}
    void testState(const Project& next){if(onPreview&&!onPreview(next)){status.setText(tr("Não foi possível aplicar o teste. Revise as configurações.","Could not apply the preview. Check the settings.","No se pudo aplicar la prueba. Revisa los ajustes."),dontSendNotification);return;}previewed=editSnapshot(next);status.setText(tr("Teste aplicado. Confirme ou descarte no rodapé.","Preview applied. Confirm or discard below.","Prueba aplicada. Confirma o descarta abajo."),dontSendNotification);}
    Project testedState()const{return editSnapshot(previewed);}
    Project state()const{auto result=metadataState(editSnapshot(initial));property(result.settings,"shaker",shaker.state());if(bool(result.settings["clickPad"])){result.executionFactor=1;result.defineTempo(tempo.value());result.bpm=tempo.value();}else result.scaleExecution(tempo.value()/result.originalBpm());return result;}
    bool modified()const override{return detected||name.getText().trim()!=initial.title||key.getSelectedId()!=(noteIndex(initial.key)<0?1:noteIndex(initial.key)+(minorKey(initial.key)?14:2))||std::abs(originalTempo.value()-initial.originalBpm())>.0001||std::abs(tempo.value()-initial.bpm)>.0001||(source.getSelectedId()==1)!=initial.nativeClick||JSON::toString(var(clickAccents.pattern()))!=JSON::toString(var(initial.clickAccentPattern()))||meter.getSelectedId()!=initial.beats*100+initial.denominator||shaker.modified();}
    void apply()override{if(onAccept)onAccept(state());}void discard()override{if(onDiscard)onDiscard();}
    void paint(Graphics& g)override{g.fillAll(Colour(0xff111b29));}
    void resized()override{int w=getWidth(),h=getHeight();title.setBounds(24,12,w-48,34);subtitle.setBounds(24,48,w-48,24);viewport.setBounds(18,88,w-36,h-153);int width=viewport.getWidth()-16,c=(width-72)/3,x1=20,x2=x1+c+16,x3=x2+c+16;body.setSize(width,850);body.cards={{0,0,width,314},{0,330,width,384},{0,730,width,115}};
        dataTitle.setBounds(20,12,width-190,28);applyData.setBounds(width-150,12,130,32);nameLabel.setBounds(20,50,width-40,20);name.setBounds(20,74,width-40,34);
        keyLabel.setBounds(x1,120,c,20);key.setBounds(x1,145,c,34);sourceLabel.setBounds(x2,120,c,20);source.setBounds(x2,145,c,34);originalLabel.setBounds(x3,120,c,20);originalTempo.setBounds(x3,145,122,34);detectBpm.setBounds(x3+130,145,std::max(130,c-130),34);originalHelp.setBounds(x3,182,c,38);
        meterLabel.setBounds(x1,224,c,20);meter.setBounds(x1,250,c,34);accentLabel.setVisible(false);accentPositionLabel.setBounds(x2,224,c*2+16,20);clickAccents.setBounds(x2,250,c*2+16,34);
        tempoTitle.setBounds(20,342,width-40,27);tempoLabel.setBounds(20,376,180,20);tempo.setBounds(20,401,122,34);applyTempo.setBounds(158,401,165,34);tempoHelp.setBounds(20,439,400,24);status.setBounds(343,401,width-363,50);
        editTitle.setBounds(20,742,width-40,27);int x=20;for(auto* b:{&tracks,&regions,&groups,&level}){b->setBounds(x,790,168,34);x+=180;}
        shaker.setBounds(0,476,width,224);cancel.setBounds(w-377,h-52,177,35);accept.setBounds(w-188,h-52,164,35);body.repaint();}
};
}

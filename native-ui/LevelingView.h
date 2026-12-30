#pragma once
#include "Editing.h"
#include "RemoteBridge.h"
namespace nativeui {
inline Project levelingPreview(const Project& source,String target,double db=0){
    auto result=editSnapshot(source);result.nativeClick=false;result.vsMute=result.vsSolo=false;result.vsVolume=1;
    result.sharedRoutes=record({{"master","stereo:0"},{"guide","master"},{"vs","master"}});
    result.effects=editableObject(result.effects);result.effects.getDynamicObject()->removeProperty("master");
    for(auto& pair:result.groups){pair.second.volume=1;pair.second.mute=pair.second.solo=false;pair.second.output.clear();}
    for(auto& track:result.tracks){track.volume=1;track.solo=false;track.mute=target=="guide"?track.special!="guide":track.special.isNotEmpty();track.output.clear();}
    double gain=std::pow(10.,db/20.);if(target=="guide"){for(auto& track:result.tracks)if(track.special=="guide")track.volume=gain;}else result.vsVolume=gain;
    property(result.settings,"normalization",record({{"guide",0},{"vs",0}}));return result;
}
inline var levelingRequest(const Project& source,String target){
    auto neutral=levelingPreview(source,target);auto request=neutral.loadRequest(1);auto mix=neutral.mix(1,neutral.transpose,false,false);
    Array<var> tracks;for(int i=0;i<int(neutral.tracks.size());++i){auto& track=neutral.tracks[size_t(i)];if(target=="guide"?track.special!="guide":track.special.isNotEmpty())continue;
        auto spec=request["tracks"][i].clone();auto state=mix["mix"][i];
        property(spec,"gain",1);property(spec,"pan",state["pan"]);property(spec,"pitch",state["pitch"]);property(spec,"outputLeft",0);property(spec,"outputRight",1);tracks.add(spec);
    }
    if(tracks.isEmpty())throw std::runtime_error(tr("A música não contém faixas deste tipo.","The song has no tracks of this type.","La canción no contiene pistas de este tipo.").toStdString());
    // Filtering tracks also changes their indexes. Keep the mix in that same
    // order, otherwise a removed click's muted mix can silence the first VS.
    property(request,"sampleRate",48000);property(request,"tracks",tracks);property(request,"mix",tracks);property(request,"offline",true);property(request,"channelEffects",neutral.effects);return request;
}
class LevelingView final:public EditPanel,private ListBoxModel {
    struct Entry{SongEntry song;Project project;String error;bool loaded=false,selected=true,measured=false;double lufs=0,peak=0,gain=0;};
    std::vector<Entry> entries;
    RemoteBridge analyzer{true};
    ListBox list;
    Label title,help,status,targetLabel,referenceLabel,gainLabel;
    ComboBox target,reference;
    Slider gain;
    TextButton analyze,cancelAnalysis,original,suggested,stop,applyButton,cancel;
    int epoch=0;bool busy=false,changed=false;
    String analysisTarget;
    struct Strip final:Component{double value=0;void paint(Graphics& g)override{auto r=getLocalBounds().toFloat();g.setColour(Colour(0xff2a3a58));g.fillRoundedRectangle(r,r.getHeight()/2);g.setColour(Colour(0xff8b6df0));g.fillRoundedRectangle(r.withWidth(r.getWidth()*float(jlimit(0.,1.,value))),r.getHeight()/2);}} strip;
    int totalJobs=0,doneJobs=0,currentIndex=-1;double currentPercent=0,currentStart=0;bool preparing=false;
public:
    std::function<void(const std::vector<std::pair<int,Project>>&)> onAccept;
    std::function<void(const Project&)> onListen;
    std::function<void()> onStop,onDiscard;
    LevelingView(const Setlist& setlist):analyze(tr("Analisar selecionadas","Analyze selected","Analizar seleccionadas")),cancelAnalysis(tr("Cancelar análise","Cancel analysis","Cancelar análisis")),original(tr("Ouvir original","Listen to original","Escuchar original")),suggested(tr("Ouvir sugestão","Listen to suggestion","Escuchar sugerencia")),stop("Stop"),applyButton(tr("Aplicar ao repertório","Apply to setlist","Aplicar al repertorio")),cancel(tr("Fechar","Close","Cerrar")){
        for(auto& song:setlist.songs)entries.push_back({song});
        for(auto* c:std::vector<Component*>{&title,&help,&status,&list,&targetLabel,&referenceLabel,&gainLabel,&target,&reference,&gain,&analyze,&cancelAnalysis,&original,&suggested,&stop,&applyButton,&cancel})addAndMakeVisible(c);addChildComponent(strip);
        title.setText(tr("Nivelar volumes","Level volumes","Nivelar volúmenes"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));
        help.setText(tr("Mede a música inteira com faders neutros. Compare antes de aplicar. Salve o repertório para guardar o resultado; os áudios permanecem intactos.","Measures the entire song with neutral faders. Compare before applying. Save the setlist to retain the result; audio files remain intact.","Mide la canción completa con faders neutros. Compara antes de aplicar. Guarda el repertorio para conservar el resultado; los audios permanecen intactos."),dontSendNotification);
        targetLabel.setText(tr("Alvo","Target","Destino"),dontSendNotification);referenceLabel.setText(tr("Música de referência","Reference song","Canción de referencia"),dontSendNotification);
        target.addItem(tr("Guia","Guide","Guía"),1);target.addItem("Bus VS",2);target.setSelectedId(1,dontSendNotification);
        for(int i=0;i<int(entries.size());++i)reference.addItem(entries[size_t(i)].song.name,i+1);reference.setSelectedId(entries.empty()?0:1,dontSendNotification);
        list.setModel(this);list.setRowHeight(56);list.setColour(ListBox::backgroundColourId,Colour(0xff101824));
        gain.setRange(-60,24,.1);gain.setSliderStyle(Slider::LinearHorizontal);gain.setTextBoxStyle(Slider::TextBoxRight,false,85,28);gain.setTextValueSuffix(" dB");gainLabel.setText(tr("Fader sugerido","Suggested fader","Fader sugerido"),dontSendNotification);
        gain.onValueChange=[this]{int row=list.getSelectedRow();if(isPositiveAndBelow(row,int(entries.size()))&&entries[size_t(row)].measured){entries[size_t(row)].gain=gain.getValue();changed=true;list.repaint();}};
        target.onChange=reference.onChange=[this]{reset();};analyze.onClick=[this]{begin();};cancelAnalysis.onClick=[this]{abort();};original.onClick=[this]{listen(false);};suggested.onClick=[this]{listen(true);};stop.onClick=[this]{if(onStop)onStop();};
        primaryButton(applyButton);applyButton.onClick=[this]{request(true);};cancel.onClick=[this]{request(false);};setSize(940,680);refresh();
    }
    ~LevelingView()override{analyzer.shutdown();}
    void showProgressForQa(int index,int done,int total,double percent){busy=true;totalJobs=total;doneJobs=done;currentIndex=index;currentPercent=percent;preparing=false;currentStart=Time::getMillisecondCounterHiRes()-10000;for(int i=0;i<done&&i<int(entries.size());++i){entries[size_t(i)].measured=i!=0;entries[size_t(i)].lufs=-14.2-i;entries[size_t(i)].peak=-3.1;entries[size_t(i)].gain=-1.4*i;}refresh();updateProgress();}
    String destination()const{return target.getSelectedId()==1?"guide":"vs";}
    void reset(){if(busy)return;for(auto& entry:entries){entry.measured=false;entry.error.clear();}changed=false;if(onStop)onStop();refresh();}
    void refresh(){strip.setVisible(busy);target.setEnabled(!busy);reference.setEnabled(!busy);analyze.setEnabled(!busy&&!entries.empty());cancelAnalysis.setEnabled(busy);list.setEnabled(!busy);list.updateContent();list.repaint();selectedRowsChanged(list.getSelectedRow());applyButton.setEnabled(!busy&&changed);}
    void abort(){++epoch;busy=false;changed=false;analyzer.shutdown();status.setText(tr("Análise cancelada. O repertório foi preservado.","Analysis cancelled. The setlist was preserved.","Análisis cancelado. Se conservó el repertorio."),dontSendNotification);refresh();}
    Project& load(int index){auto& row=entries.at(size_t(index));if(!row.loaded){AudioFormatManager formats;registerZLPlayFormats(formats);row.project=Project::open(row.song.source,formats,row.song.sessionProject);int from=noteIndex(row.song.originalKey),to=noteIndex(row.song.targetKey);if(from>=0&&to>=0)row.project.transpose=shortestPitch(from,to);row.loaded=true;}return row.project;}
    void begin(){if(busy||entries.empty())return;if(onStop)onStop();changed=false;for(auto& row:entries){row.measured=false;row.error.clear();}busy=true;analysisTarget=destination();int ref=reference.getSelectedItemIndex();totalJobs=1;for(int i=0;i<int(entries.size());++i)if(i!=ref&&entries[size_t(i)].selected)++totalJobs;doneJobs=0;currentIndex=-1;currentPercent=0;preparing=true;strip.value=0;analyzer.onAnalysisProgress=[safe=Component::SafePointer<LevelingView>(this)](double percent){if(safe)safe->progress(percent);};refresh();int token=++epoch;measure(ref,token,[safe=Component::SafePointer<LevelingView>(this),ref,token](var result,String error){if(!safe||token!=safe->epoch)return;if(error.isNotEmpty()){safe->busy=false;safe->status.setText(error,dontSendNotification);safe->refresh();return;}++safe->doneJobs;safe->next(0,ref,double(result["lufs"]),token);});}
    void progress(double percent){if(!busy||currentIndex<0)return;preparing=false;currentPercent=jlimit(0.,100.,percent);updateProgress();}
    void updateProgress(){if(currentIndex<0||currentIndex>=int(entries.size()))return;double overall=(doneJobs+currentPercent/100.)/std::max(1,totalJobs);strip.value=overall;strip.repaint();status.setText(tr("Analisando: ","Analyzing: ","Analizando: ")+entries[size_t(currentIndex)].song.name+"  ·  "+tr("música ","song ","canción ")+String(std::min(doneJobs+1,totalJobs))+tr(" de "," of "," de ")+String(totalJobs)+"  ·  "+String(roundToInt(overall*100))+"%",dontSendNotification);list.repaint();}
    String remainingText()const{double elapsed=(Time::getMillisecondCounterHiRes()-currentStart)/1000.;if(currentPercent<5||elapsed<3)return {};int seconds=std::max(1,roundToInt(elapsed*(100-currentPercent)/currentPercent));auto amount=seconds<90?String(seconds)+" s":String((seconds+30)/60)+" min";return tr("Analisando · faltam cerca de ","Analyzing · about ","Analizando · faltan unos ")+amount+tr(""," left","");}
    void measure(int index,int token,std::function<void(var,String)> callback){
        try{entries.at(size_t(index));currentIndex=index;currentPercent=0;preparing=true;currentStart=Time::getMillisecondCounterHiRes();updateProgress();auto request=levelingRequest(load(index),analysisTarget);
            analyzer.request("analyzeLoudness",[safe=Component::SafePointer<LevelingView>(this),token,callback=std::move(callback)](var result,String error){if(safe&&safe->epoch==token)callback(result,error);},record({{"project",request}}),660000);
        }catch(const std::exception& e){callback({},String::fromUTF8(e.what()));}
    }
    void next(int index,int ref,double referenceLufs,int token){
        while(index<int(entries.size())&&(index==ref||!entries[size_t(index)].selected))++index;
        if(index>=int(entries.size())){busy=false;currentIndex=-1;status.setText(tr("Análise concluída. Sugestões limitadas a −1 dBTP antes do Master.","Analysis complete. Suggestions limited to −1 dBTP before Master.","Análisis completado. Sugerencias limitadas a −1 dBTP antes del Master."),dontSendNotification);refresh();return;}
        measure(index,token,[safe=Component::SafePointer<LevelingView>(this),index,ref,referenceLufs,token](var result,String error){if(!safe||safe->epoch!=token)return;auto& row=safe->entries[size_t(index)];row.error=error;++safe->doneJobs;if(error.isEmpty()){row.lufs=double(result["lufs"]);row.peak=double(result["truePeak"]);row.gain=std::floor(jlimit(-60.,24.,std::min(referenceLufs-row.lufs,-1-row.peak))*10)/10;row.measured=true;safe->changed=true;}safe->list.repaint();MessageManager::callAsync([safe,index,ref,referenceLufs,token]{if(safe&&safe->epoch==token)safe->next(index+1,ref,referenceLufs,token);});});
    }
    int getNumRows()override{return int(entries.size());}
    void paintListBoxItem(int index,Graphics& g,int width,int height,bool selected)override{if(!isPositiveAndBelow(index,int(entries.size())))return;auto& row=entries[size_t(index)];g.setColour(selected?Colour(0xff382950):Colour(0xff192536));g.fillRoundedRectangle(3,3,float(width-6),float(height-6),6);g.setColour(row.selected?Colour(0xffb99af2):Colour(0xff68788d));g.drawRect(15,19,17,17,1);if(row.selected)g.fillRect(19,23,9,9);g.setColour(Colours::white);g.setFont(FontOptions(14.f,Font::bold));g.drawText(row.song.name,47,6,width-60,23,Justification::left);g.setColour(Colour(0xffadbed4));g.setFont(FontOptions(12.f));auto detail=row.error.isNotEmpty()?row.error:row.measured?String(row.lufs,1)+" LUFS  /  "+String(row.peak,1)+" dBTP  /  "+String(row.gain,1)+" dB":index==reference.getSelectedItemIndex()?tr("Referência","Reference","Referencia"):tr("Aguardando análise","Awaiting analysis","Esperando análisis");bool current=busy&&index==currentIndex;if(current){String text=preparing?tr("Preparando faixas…","Preparing tracks…","Preparando pistas…"):remainingText();if(text.isEmpty())text=tr("Analisando…","Analyzing…","Analizando…");g.drawText(text,47,29,width-120,19,Justification::left);g.setColour(Colour(0xffc9b8ff));g.setFont(FontOptions(13.f,Font::bold));g.drawText(String(roundToInt(currentPercent))+"%",width-70,6,56,23,Justification::right);auto track=juce::Rectangle<float>(47.f,float(height-8),float(width-120),4.f);g.setColour(Colour(0xff2a3a58));g.fillRoundedRectangle(track,2.f);g.setColour(Colour(0xff8b6df0));g.fillRoundedRectangle(track.withWidth(track.getWidth()*float(currentPercent/100.)),2.f);}else g.drawText(detail,47,29,width-60,19,Justification::left);}
    void listBoxItemClicked(int row,const MouseEvent& event)override{if(!busy&&event.position.x<42&&isPositiveAndBelow(row,int(entries.size()))){entries[size_t(row)].selected=!entries[size_t(row)].selected;list.repaint();}}
    void selectedRowsChanged(int index)override{bool valid=!busy&&isPositiveAndBelow(index,int(entries.size()));original.setEnabled(valid);suggested.setEnabled(valid&&entries[size_t(index)].measured);gain.setEnabled(valid&&entries[size_t(index)].measured);if(valid){auto& row=entries[size_t(index)];gain.setRange(-60,row.measured?std::max(-60.,std::min(24.,-1-row.peak)):24,.1);gain.setValue(row.gain,dontSendNotification);}}
    void listen(bool after){int index=list.getSelectedRow();if(busy||!isPositiveAndBelow(index,int(entries.size())))return;try{auto preview=levelingPreview(load(index),destination(),after?entries[size_t(index)].gain:0);if(onListen)onListen(preview);}catch(const std::exception& e){status.setText(String::fromUTF8(e.what()),dontSendNotification);}}
    bool modified()const override{return changed;}
    void apply()override{if(busy)return;std::vector<std::pair<int,Project>> updates;for(int i=0;i<int(entries.size());++i){auto& row=entries[size_t(i)];if(!row.measured||!row.selected)continue;auto state=editSnapshot(row.project);double db=row.gain;if(!std::isfinite(db)||db< -60||db>std::min(24.,-1-row.peak)+.001)return;double value=std::pow(10.,db/20.);if(destination()=="guide"){for(auto& track:state.tracks)if(track.special=="guide")track.volume=value;}else state.vsVolume=value;updates.emplace_back(i,std::move(state));}if(onAccept)onAccept(updates);}
    void discard()override{++epoch;analyzer.shutdown();if(onDiscard)onDiscard();}
    void resized()override{int w=getWidth(),h=getHeight();title.setBounds(22,10,w-44,35);help.setBounds(22,49,w-44,55);targetLabel.setBounds(22,112,70,24);target.setBounds(95,108,150,34);referenceLabel.setBounds(265,112,165,24);reference.setBounds(438,108,w-460,34);list.setBounds(22,155,w-44,h-378);analyze.setBounds(22,h-211,190,34);cancelAnalysis.setBounds(222,h-211,180,34);status.setBounds(22,h-170,w-44,20);strip.setBounds(22,h-146,w-44,8);gainLabel.setBounds(22,h-130,145,30);gain.setBounds(170,h-130,w-192,30);original.setBounds(22,h-85,145,34);suggested.setBounds(177,h-85,155,34);stop.setBounds(342,h-85,80,34);cancel.setBounds(w-326,h-48,110,34);applyButton.setBounds(w-206,h-48,184,34);}
};
}

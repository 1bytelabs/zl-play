#pragma once
#include "EditorShell.h"
#include "Session.h"
#include "WaveCache.h"
#include <thread>
namespace nativeui {
class GeneralOptions final:public Component {
    Preferences& prefs;Label title,languageLabel,status,cacheTitle,cacheInfo,cacheHelp;ComboBox locale;
    PreciseToggleButton restore;TextButton clearWaveforms{tr("Limpar cache","Clear cache","Limpiar caché")},about{tr("Sobre e licenças","About and licenses","Acerca de y licencias")};
    double occupancy=0;ProgressBar usage{occupancy};std::thread cacheWorker;
    void scan(bool clear){if(cacheWorker.joinable())cacheWorker.join();clearWaveforms.setEnabled(false);auto profile=prefs.file.getParentDirectory();auto safe=Component::SafePointer<GeneralOptions>(this);cacheWorker=std::thread([profile,safe,clear]{WaveCache disk(profile);int count=clear?disk.clear():0;auto bytes=disk.used();MessageManager::callAsync([safe,bytes,count,clear]{if(!safe)return;safe->occupancy=jlimit(0.,1.,double(bytes)/WaveCache::limit);safe->usage.repaint();safe->cacheInfo.setText(File::descriptionOfSizeInBytes(bytes)+" / "+File::descriptionOfSizeInBytes(WaveCache::limit),dontSendNotification);safe->clearWaveforms.setEnabled(true);if(clear)safe->status.setText(tr("Cache limpo. Áudios e projetos preservados.","Cache cleared. Audio and projects preserved.","Caché limpia. Audio y proyectos conservados."),dontSendNotification);});});}
public:
    std::function<void()> onAbout;
    explicit GeneralOptions(Preferences& p):prefs(p){for(auto* c:std::vector<Component*>{&title,&languageLabel,&status,&locale,&restore,&clearWaveforms,&about,&cacheTitle,&cacheInfo,&cacheHelp,&usage})addAndMakeVisible(c);
        title.setText(tr("Preferências","Preferences","Preferencias"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));languageLabel.setText("Idioma / Language",dontSendNotification);
        locale.addItem(String::fromUTF8("Português (Brasil)"),1);locale.addItem("English",2);locale.addItem(String::fromUTF8("Español"),3);refresh();
        locale.onChange=[this]{save([&]{property(prefs.data,"language",locale.getSelectedId()==2?"en":locale.getSelectedId()==3?"es":"pt-BR");});status.setText(tr("Reabra o ZLPlay para aplicar o idioma.","Reopen ZLPlay to apply the language.","Vuelve a abrir ZLPlay para aplicar el idioma."),dontSendNotification);};
        restore.setButtonText(tr("Retomar último projeto ou repertório","Resume last project or setlist","Retomar el último proyecto o repertorio"));restore.onClick=[this]{save([&]{property(prefs.data,"restoreLast",restore.getToggleState());});};
        cacheTitle.setText(tr("Cache de waveforms","Waveform cache","Caché de ondas"),dontSendNotification);cacheTitle.setFont(FontOptions(14.f,Font::bold));usage.setPercentageDisplay(false);
        cacheHelp.setText(tr("Ao atingir o limite, os arquivos mais antigos são removidos automaticamente.","At the limit, the oldest files are removed automatically.","Al alcanzar el límite, los archivos más antiguos se eliminan automáticamente."),dontSendNotification);cacheHelp.setFont(FontOptions(12.f));cacheHelp.setColour(Label::textColourId,Colour(0xffaabbd1));
        clearWaveforms.onClick=[this]{scan(true);};about.onClick=[this]{if(onAbout)onAbout();};cacheInfo.setText(tr("Calculando… / 128 MB","Calculating… / 128 MB","Calculando… / 128 MB"),dontSendNotification);setSize(780,280);scan(false);
    }
    ~GeneralOptions()override{if(cacheWorker.joinable())cacheWorker.join();}
    void refresh(){auto selected=prefs.data["language"].toString();if(selected.isEmpty())selected=language;locale.setSelectedId(selected.startsWith("en")?2:selected.startsWith("es")?3:1,dontSendNotification);restore.setToggleState(!prefs.data.hasProperty("restoreLast")||bool(prefs.data["restoreLast"]),dontSendNotification);}
    void save(std::function<void()> action){auto before=prefs.data.clone();try{action();prefs.save();status.setText(tr("Preferências salvas neste computador.","Preferences saved on this computer.","Preferencias guardadas en este equipo."),dontSendNotification);}catch(const std::exception& e){prefs.data=before;status.setText(String::fromUTF8(e.what()),dontSendNotification);}}
    void paint(Graphics& g)override{g.setColour(Colour(0xff304056));g.drawHorizontalLine(102,22,float(getWidth()-22));}
    void resized()override{int w=getWidth();title.setBounds(22,12,w-240,30);about.setBounds(w-204,12,182,32);languageLabel.setBounds(22,54,140,32);locale.setBounds(164,54,std::min(300,w/2-164),34);restore.setBounds(w/2+12,54,w/2-34,34);cacheTitle.setBounds(22,113,240,26);cacheInfo.setBounds(w-260,113,238,26);cacheInfo.setJustificationType(Justification::centredRight);usage.setBounds(22,147,w-220,12);clearWaveforms.setBounds(w-182,142,160,32);cacheHelp.setBounds(22,176,w-44,25);status.setBounds(22,210,w-44,30);}
};
}

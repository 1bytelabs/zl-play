#pragma once
#include "MidiControls.h"
#include "EditorShell.h"
namespace nativeui {
inline String bindingDescription(const var& binding){
    auto type=binding["type"].toString();
    if(type=="key"){auto code=binding["code"].toString();if(code.startsWith("Key"))return code.substring(3);if(code.startsWith("Digit"))return code.substring(5);return code;}
    String text=type=="midi-note"?String("MIDI Note ")+binding["note"].toString():type=="midi-cc"?String("MIDI CC ")+binding["cc"].toString():String("MIDI Pitch Bend");
    text+=String::fromUTF8(" · ")+binding["portName"].toString()+String::fromUTF8(" · ")+tr("Canal ","Channel ","Canal ")+String(int(binding["channel"])+1);
    auto mode=binding["mode"].toString();if(mode.isNotEmpty())text+=String::fromUTF8(" · ")+tr("Relativo ","Relative ","Relativo ")+(mode=="twos-complement"?"1 / 127":mode=="binary-offset"?"65 / 63":"1 / 65");return text;
}
class MidiDeviceRow final:public Component{
    Label name,status;TextButton enabled;ComboBox channel;MidiControls& controls;MidiDeviceInfo device;
public:
    MidiDeviceRow(MidiControls& midi,MidiDeviceInfo d,bool connected=true):controls(midi),device(d){
        for(auto* c:std::vector<Component*>{&name,&status,&enabled,&channel})addAndMakeVisible(c);
        name.setText(d.name,dontSendNotification);status.setText(connected?tr("Conectado","Connected","Conectado"):tr("Desconectado","Disconnected","Desconectado"),dontSendNotification);status.setColour(Label::textColourId,connected?Colour(0xff66dca6):Colour(0xff96a3b8));
        enabled.setClickingTogglesState(true);enabled.setColour(TextButton::buttonOnColourId,Colour(0xff245d48));
        channel.addItem(tr("Todos os canais","All channels","Todos los canales"),1);for(int i=1;i<=16;++i)channel.addItem(String(i),i+1);
        bool use=false;int selected=-1;auto ports=controls.ports();for(auto& port:*ports.getArray())if(port["id"].toString()==d.identifier){use=bool(port["enabled"]);selected=int(number(port,"channel",-1));}
        enabled.setToggleState(use,dontSendNotification);enabled.setButtonText(use?"ON":"OFF");channel.setSelectedId(selected+2,dontSendNotification);
        enabled.onClick=channel.onChange=[this]{enabled.setButtonText(enabled.getToggleState()?"ON":"OFF");controls.setPort(device,enabled.getToggleState(),channel.getSelectedId()-2);};
    }
    void paint(Graphics& g)override{g.setColour(Colour(0xff283243));g.drawHorizontalLine(getHeight()-1,8,float(getWidth()-8));}
    void resized()override{int w=getWidth();name.setBounds(8,7,w*24/100,38);status.setBounds(w/4,7,w/4,38);enabled.setBounds(w*60/100,10,54,32);channel.setBounds(w*79/100,9,w*21/100-12,34);}
};
class MappedControlRow final:public Component{
    Label name,description;TextButton edit,remove;
public:
    MappedControlRow(String title,String detail,bool editable,std::function<void()> onEdit,std::function<void()> onRemove):edit(tr("Editar","Edit","Editar")),remove(tr("Remover","Remove","Quitar")){
        for(auto* c:std::vector<Component*>{&name,&description,&edit,&remove})addAndMakeVisible(c);name.setText(title,dontSendNotification);name.setFont(FontOptions(14.f,Font::bold));description.setText(detail,dontSendNotification);description.setColour(Label::textColourId,Colour(0xffa8b8cf));description.setFont(FontOptions(12.f));edit.setEnabled(editable);edit.onClick=std::move(onEdit);remove.onClick=std::move(onRemove);
    }
    void paint(Graphics& g)override{auto r=getLocalBounds().toFloat().reduced(.5f);g.setColour(Colour(0xff131e2c));g.fillRoundedRectangle(r,7);g.setColour(Colour(0xff33455c));g.drawRoundedRectangle(r,7,1);}
    void resized()override{int w=getWidth();name.setBounds(10,5,w-205,23);description.setBounds(10,28,w-205,23);edit.setBounds(w-186,12,78,34);remove.setBounds(w-100,12,88,34);}
};
class ControlsContent final:public Component{public:int deviceHeight=220;void paint(Graphics& g)override{auto area=juce::Rectangle<float>(0,0,float(getWidth()),float(deviceHeight));g.setColour(Colour(0xff0f1723));g.fillRoundedRectangle(area,9);g.setColour(Colour(0xff28364b));g.drawRoundedRectangle(area.reduced(.5f),9,1);}};
class ControlsView final:public Component,private Timer{
    MidiControls& controls;Label title,help,deviceTitle,deviceHelp,deviceName,deviceStatus,deviceUse,deviceChannel,mappedTitle,mappedHelp,emptyDevices,emptyMappings,notice;
    Viewport viewport;ControlsContent content;OwnedArray<MidiDeviceRow> devices;OwnedArray<MappedControlRow> mappings;
    TextButton clear,importButton,exportButton;String deviceSignature,mappingSignature;std::unique_ptr<FileChooser> picker;
public:
    std::function<void(String)> onEdit;
    ControlsView(MidiControls& midi):controls(midi),clear(tr("Limpar mapeamentos","Clear mappings","Limpiar mapeos")),importButton(tr("Importar","Import","Importar")),exportButton(tr("Exportar","Export","Exportar")){
        for(auto* c:std::vector<Component*>{&title,&help,&viewport,&notice,&clear,&importButton,&exportButton})addAndMakeVisible(c);
        for(auto* c:std::vector<Component*>{&deviceTitle,&deviceHelp,&deviceName,&deviceStatus,&deviceUse,&deviceChannel,&mappedTitle,&mappedHelp,&emptyDevices,&emptyMappings})content.addAndMakeVisible(c);
        title.setText(tr("Controles · MIDI e teclado","Controls · MIDI and keyboard","Controles · MIDI y teclado"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));help.setText(tr("Os mapeamentos são globais e salvos automaticamente neste computador.","Mappings are global and saved automatically on this computer.","Los mapeos son globales y se guardan automáticamente en este equipo."),dontSendNotification);
        deviceTitle.setText(tr("Entradas MIDI","MIDI inputs","Entradas MIDI"),dontSendNotification);deviceHelp.setText(tr("Habilite os dispositivos que você quer usar no modo Mapear. O canal filtra a entrada.","Enable the devices you want to use in Map mode. Channel filters incoming messages.","Habilita los dispositivos que quieras usar en el modo Asignar. El canal filtra la entrada."),dontSendNotification);
        deviceName.setText(tr("Dispositivo","Device","Dispositivo"),dontSendNotification);deviceStatus.setText(tr("Status","Status","Estado"),dontSendNotification);deviceUse.setText(tr("Usar para controle","Use for control","Usar para control"),dontSendNotification);deviceChannel.setText(tr("Canal MIDI","MIDI channel","Canal MIDI"),dontSendNotification);
        mappedTitle.setText(tr("Controles mapeados","Mapped controls","Controles asignados"),dontSendNotification);mappedHelp.setText(tr("Associações criadas pelo botão Mapear na tela principal.","Bindings created using Map controls on the main screen.","Asociaciones creadas con Asignar en la pantalla principal."),dontSendNotification);
        emptyDevices.setText(tr("Nenhuma entrada MIDI disponível.","No MIDI inputs available.","No hay entradas MIDI disponibles."),dontSendNotification);emptyMappings.setText(tr("Nenhum controle mapeado. Use Mapear na tela principal.","No controls mapped. Use Map controls on the main screen.","No hay controles asignados. Usa Asignar en la pantalla principal."),dontSendNotification);
        for(auto* label:{&deviceTitle,&mappedTitle,&deviceName,&deviceStatus,&deviceUse,&deviceChannel})label->setFont(FontOptions(label==&deviceTitle||label==&mappedTitle?16.f:13.f,Font::bold));
        for(auto* label:{&help,&deviceHelp,&mappedHelp,&emptyDevices,&emptyMappings,&notice})label->setColour(Label::textColourId,Colour(0xffa7b8cf));
        viewport.setViewedComponent(&content,false);viewport.setScrollBarsShown(true,false);
        clear.onClick=[this]{auto safe=Component::SafePointer<ControlsView>(this);confirmAction(*this,tr("Limpar todos os mapeamentos? Os dispositivos habilitados serão mantidos.","Clear all mappings? Enabled devices will be kept.","¿Limpiar todos los mapeos? Se conservarán los dispositivos habilitados."),tr("Limpar","Clear","Limpiar"),[safe]{if(safe){safe->controls.clearBindings();safe->refreshMappings();}});};importButton.onClick=[this]{choose(false);};exportButton.onClick=[this]{choose(true);};setSize(1000,650);refreshDevices();refreshMappings();startTimer(400);
    }
    void refreshDevices(){auto available=MidiInput::getAvailableDevices();StringArray connected;for(auto& d:available)connected.add(d.identifier);auto saved=controls.ports();for(auto& p:*saved.getArray())if(!connected.contains(p["id"].toString()))available.add({p["name"].toString(),p["id"].toString()});String signature=JSON::toString(saved);for(auto& d:available)signature+=d.identifier+d.name+String(int(connected.contains(d.identifier)));if(signature==deviceSignature)return;deviceSignature=signature;devices.clear();for(auto& d:available){auto* row=devices.add(new MidiDeviceRow(controls,d,connected.contains(d.identifier)));content.addAndMakeVisible(row);}resized();}
    void refreshMappings(){auto bindings=controls.bindings();String signature=JSON::toString(bindings);for(auto& action:controls.actions)signature+=action.id+action.label;if(signature==mappingSignature)return;mappingSignature=signature;mappings.clear();StringArray ids;for(auto id:{"transport-play","transport-pause","transport-stop","transport-solo-click","transport-loop","transport-start","transport-pad-play"})if(bindings.hasProperty(Identifier(id)))ids.add(id);for(auto& action:controls.actions)if(bindings.hasProperty(Identifier(action.id))&&!ids.contains(action.id))ids.add(action.id);if(auto* object=bindings.getDynamicObject())for(auto& item:object->getProperties())if(!ids.contains(item.name.toString()))ids.add(item.name.toString());for(auto& id:ids){auto* action=controls.action(id);auto safe=Component::SafePointer<ControlsView>(this);auto* row=mappings.add(new MappedControlRow(action?action->label:id,bindingDescription(bindings[Identifier(id)]),action!=nullptr,[safe,id]{if(safe&&safe->onEdit)safe->onEdit(id);},[safe,id]{if(!safe)return;safe->controls.erase(id);MessageManager::callAsync([safe]{if(safe)safe->refreshMappings();});}));content.addAndMakeVisible(row);}resized();}
    int mappedCount()const{return mappings.size();}
    void timerCallback()override{refreshDevices();refreshMappings();}
    void choose(bool save){picker=std::make_unique<FileChooser>(save?tr("Exportar mapeamento","Export mappings","Exportar mapeo"):tr("Importar mapeamento","Import mappings","Importar mapeo"),File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("ZLPlay-Mapeamento.zlmap"),"*.zlmap");picker->launchAsync((save?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode)|FileBrowserComponent::canSelectFiles,[safe=Component::SafePointer<ControlsView>(this),save](const FileChooser& c){if(!safe||c.getResult()==File())return;try{if(save)safe->controls.exportTo(c.getResult().withFileExtension("zlmap"));else safe->controls.importFrom(c.getResult());safe->notice.setText(save?tr("Mapeamento exportado.","Mappings exported.","Mapeo exportado."):tr("Mapeamento importado. Habilite os dispositivos desejados.","Mappings imported. Enable the desired devices.","Mapeo importado. Habilita los dispositivos deseados."),dontSendNotification);safe->refreshMappings();}catch(const std::exception& e){safe->notice.setText(String::fromUTF8(e.what()),dontSendNotification);}});}
    void resized()override{int w=getWidth();title.setBounds(22,12,w-44,35);help.setBounds(22,51,w-44,30);viewport.setBounds(22,92,w-44,std::max(120,getHeight()-166));int cw=viewport.getWidth()-16;int y=138;for(int i=0;i<devices.size();++i)devices[i]->setBounds(8,y+i*54,cw-16,52);y+=std::max(1,devices.size())*54;deviceTitle.setBounds(10,6,cw-20,28);deviceHelp.setBounds(10,40,cw-20,40);deviceName.setBounds(16,94,cw/4-16,30);deviceStatus.setBounds(cw/4+8,94,cw/4,30);deviceUse.setBounds(cw*60/100,94,cw/5,30);deviceChannel.setBounds(cw*79/100,94,cw/5-10,30);emptyDevices.setBounds(16,138,cw-32,46);emptyDevices.setVisible(devices.isEmpty());content.deviceHeight=y+8;content.repaint();y+=30;mappedTitle.setBounds(0,y,cw,28);mappedHelp.setBounds(0,y+34,cw,30);y+=76;for(auto* row:mappings){row->setBounds(0,y,cw,60);y+=68;}emptyMappings.setBounds(0,y,cw,48);emptyMappings.setVisible(mappings.isEmpty());if(mappings.isEmpty())y+=58;content.setSize(cw,std::max(viewport.getHeight(),y+12));int bottom=getHeight()-52;clear.setBounds(22,bottom,180,36);importButton.setBounds(w-242,bottom,104,36);exportButton.setBounds(w-126,bottom,104,36);notice.setBounds(216,bottom,std::max(20,w-470),36);}
};
}

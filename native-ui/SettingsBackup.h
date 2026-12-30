#pragma once
#include "SoundBanks.h"
#include <thread>
namespace nativeui {
// Backups contain global preferences and optional audio, never song projects.
struct RestoredSettings {
    var data;
    StringArray missing;
    File assets;
    bool committed=false;
    ~RestoredSettings(){if(!committed&&assets!=File())assets.deleteRecursively();}
};
class SettingsBackup {
    static constexpr int64 maxSound=128*1024*1024,maxTotal=1024*1024*1024;
    static String slotPath(const var& data,String slot){return slot.startsWith("pad:")?data["pads"][Identifier(slot.substring(4))].toString():data[Identifier(slot)].toString();}
    static void setSlot(var& data,String slot,String path){if(slot.startsWith("pad:")){auto pads=editableObject(data["pads"]);property(pads,slot.substring(4).toRawUTF8(),path);property(data,"pads",pads);}else property(data,slot.toRawUTF8(),path);}
public:
    static StringArray slots(){StringArray result;for(int i=0;i<12;++i)result.add("pad:"+noteName(i));result.add("clickNormal");result.add("clickAccent");return result;}
    static var globals(const var& data){auto result=editableObject(data);for(auto key:{"last","lastSong","setlists","keepPad","padFollowMarkersOff","padFollowSongOff"})result.getDynamicObject()->removeProperty(key);return result;}
    static void write(const File& file,const var& settings,bool includeSounds){
        auto data=globals(settings);Array<var> assets;ZipFile::Builder zip;int64 total=0;
        if(includeSounds)for(auto slot:slots()){auto path=slotPath(data,slot);if(path.isEmpty())continue;if(!File::isAbsolutePath(path))throw std::runtime_error("INVALID_SOUND_PATH");File sound(path);if(!sound.existsAsFile())throw std::runtime_error((tr("Som não encontrado: ","Sound not found: ","Sonido no encontrado: ")+path).toStdString());auto size=sound.getSize();total+=size;if(size<1||size>maxSound||total>maxTotal)throw std::runtime_error("BACKUP_SOUND_SIZE_LIMIT");auto entry="sounds/"+String(assets.size())+sound.getFileExtension().toLowerCase();zip.addFile(sound,1,entry);assets.add(record({{"slot",slot},{"entry",entry}}));}
        auto manifest=JSON::toString(record({{"format","zlplay-settings-backup"},{"version",1},{"settings",data},{"assets",assets}}));zip.addEntry(std::make_unique<MemoryInputStream>(manifest.toRawUTF8(),manifest.getNumBytesAsUTF8(),true),5,"settings.json",Time::getCurrentTime());
        TemporaryFile temporary(file);{auto output=temporary.getFile().createOutputStream();if(!output||!zip.writeToStream(*output,nullptr))throw std::runtime_error("BACKUP_WRITE_FAILED");output->flush();if(output->getStatus().failed())throw std::runtime_error("BACKUP_WRITE_FAILED");}if(!temporary.overwriteTargetFileWithTemporary())throw std::runtime_error("BACKUP_WRITE_FAILED");
    }
    static std::shared_ptr<RestoredSettings> read(const File& file,const File& profile){
        ZipFile zip(file);if(zip.getNumEntries()<1||zip.getNumEntries()>15)throw std::runtime_error("INVALID_SETTINGS_BACKUP");int64 total=0;StringArray names;
        for(int i=0;i<zip.getNumEntries();++i){auto* entry=zip.getEntry(i);auto name=entry->filename;if(entry->isSymbolicLink||names.contains(name,true)||name.contains("..")||name.containsChar('\\')||name.startsWithChar('/')||name.containsChar(':')||entry->uncompressedSize<0||entry->uncompressedSize>maxSound)throw std::runtime_error("INVALID_BACKUP_ENTRY");names.add(name);total+=entry->uncompressedSize;if(total>maxTotal)throw std::runtime_error("BACKUP_SOUND_SIZE_LIMIT");}
        int index=zip.getIndexOfFileName("settings.json");if(index<0||zip.getEntry(index)->uncompressedSize>2*1024*1024)throw std::runtime_error("INVALID_SETTINGS_BACKUP");std::unique_ptr<InputStream> input(zip.createStreamForEntry(index));if(!input)throw std::runtime_error("INVALID_SETTINGS_BACKUP");auto manifest=JSON::parse(input->readEntireStreamAsString());if(manifest["format"].toString()!="zlplay-settings-backup"||int(manifest["version"])!=1||!manifest["settings"].isObject()||!manifest["assets"].isArray()||manifest["assets"].size()>14)throw std::runtime_error("INVALID_SETTINGS_BACKUP");
        auto result=std::make_shared<RestoredSettings>();result->data=globals(manifest["settings"]);StringArray used,entries;AudioFormatManager formats;registerZLPlayFormats(formats);
        for(auto asset:*manifest["assets"].getArray()){auto slot=asset["slot"].toString(),entry=asset["entry"].toString();int at=zip.getIndexOfFileName(entry);if(!slots().contains(slot)||used.contains(slot)||entries.contains(entry)||!entry.startsWith("sounds/")||at<0||!File::isAbsolutePath(profile.getFullPathName()))throw std::runtime_error("INVALID_BACKUP_ASSET");auto extension=File::getSpecialLocation(File::tempDirectory).getChildFile(entry).getFileExtension();if(!StringArray{".wav",".mp3",".flac",".ogg",".aif",".aiff"}.contains(extension,true))throw std::runtime_error("INVALID_BACKUP_SOUND");used.add(slot);entries.add(entry);
            if(result->assets==File()){result->assets=profile.getChildFile("sounds").getChildFile("restore-"+Uuid().toString());if(result->assets.createDirectory().failed())throw std::runtime_error("BACKUP_RESTORE_FAILED");}
            auto target=result->assets.getChildFile(String(used.size())+extension);std::unique_ptr<InputStream> source(zip.createStreamForEntry(at));{auto output=target.createOutputStream();if(!source||!output||output->writeFromInputStream(*source,zip.getEntry(at)->uncompressedSize)!=zip.getEntry(at)->uncompressedSize)throw std::runtime_error("BACKUP_RESTORE_FAILED");output->flush();if(output->getStatus().failed())throw std::runtime_error("BACKUP_RESTORE_FAILED");}SoundBanks::validate(target,slot.startsWith("pad:")?60:10,formats);setSlot(result->data,slot,target.getFullPathName());
        }
        if(entries.size()+1!=zip.getNumEntries())throw std::runtime_error("INVALID_BACKUP_ENTRY");
        for(auto slot:slots()){auto path=slotPath(result->data,slot);if(path.isNotEmpty()&&(!File::isAbsolutePath(path)||!File(path).existsAsFile()))result->missing.add(slot);}
        return result;
    }
};
class SettingsBackupView final:public Component {
    Preferences& prefs;
    Label title,help,status;
    PreciseToggleButton includeSounds;
    TextButton exportButton,importButton;
    std::unique_ptr<FileChooser> chooser;
    std::thread worker;
    bool busy=false;
    void working(bool value){busy=value;exportButton.setEnabled(!value);importButton.setEnabled(!value);includeSounds.setEnabled(!value);}
    void start(bool importing,const File& file){
        if(busy)return;if(importing&&canImport&&!canImport()){status.setText(tr("Pare a música e o pad antes de importar configurações.","Stop the song and pad before importing settings.","Detén la canción y el pad antes de importar la configuración."),dontSendNotification);return;}if(worker.joinable())worker.join();working(true);status.setText(tr("Preparando backup…","Preparing backup…","Preparando copia…"),dontSendNotification);auto data=prefs.data.clone();auto profile=prefs.file.getParentDirectory();bool sounds=includeSounds.getToggleState();auto safe=Component::SafePointer<SettingsBackupView>(this);
        worker=std::thread([safe,importing,file,data,profile,sounds]{std::shared_ptr<RestoredSettings> restored;String error;try{if(importing)restored=SettingsBackup::read(file,profile);else SettingsBackup::write(file,data,sounds);}catch(const std::exception& e){error=String::fromUTF8(e.what());}MessageManager::callAsync([safe,restored,importing,error]{if(!safe)return;safe->working(false);if(error.isNotEmpty()){safe->status.setText(error,dontSendNotification);return;}if(importing){if(safe->canImport&&!safe->canImport())return;auto before=safe->prefs.data.clone();try{auto data=restored->data.clone();for(auto key:{"last","lastSong","setlists"})if(before.hasProperty(key))property(data,key,before[key].clone());safe->prefs.data=data;safe->prefs.save();restored->committed=true;String message=tr("Configurações e mapeamentos restaurados.","Settings and mappings restored.","Configuración y asignaciones restauradas.");if(!restored->missing.isEmpty())message+=tr(" Sons não encontrados: "," Missing sounds: "," Sonidos no encontrados: ")+restored->missing.joinIntoString(", ");if(safe->onImported)message+=" "+safe->onImported();if(safe)safe->status.setText(message,dontSendNotification);}catch(const std::exception& e){if(!restored->committed)safe->prefs.data=before;safe->status.setText(String::fromUTF8(e.what()),dontSendNotification);}}else safe->status.setText(tr("Backup exportado.","Backup exported.","Copia exportada."),dontSendNotification);});});
    }
public:
    std::function<bool()> canImport;
    std::function<String()> onImported;
    explicit SettingsBackupView(Preferences& p):prefs(p),includeSounds(tr("Incluir pads e sons de clique personalizados","Include pads and custom click sounds","Incluir pads y sonidos de clic personalizados")),exportButton(tr("Exportar configurações","Export settings","Exportar configuración")),importButton(tr("Importar configurações","Import settings","Importar configuración")){
        for(auto* c:std::vector<Component*>{&title,&help,&status,&includeSounds,&exportButton,&importButton})addAndMakeVisible(c);title.setText(tr("Backup de configurações","Settings backup","Copia de configuración"),dontSendNotification);title.setFont(FontOptions(20.f,Font::bold));help.setText(tr("Preferências globais, áudio, roteamento e mapeamentos. Projetos e repertórios não são incluídos. Importar substitui as preferências e os mapeamentos.","Global preferences, audio, routing and mappings. Projects and setlists are not included. Import replaces preferences and mappings.","Preferencias globales, audio, enrutamiento y asignaciones. No incluye proyectos ni repertorios. Importar reemplaza las preferencias y asignaciones."),dontSendNotification);help.setColour(Label::textColourId,Colour(0xff9eb0c8));includeSounds.setToggleState(true,dontSendNotification);
        exportButton.onClick=[this]{chooser=std::make_unique<FileChooser>(exportButton.getButtonText(),File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("ZLPlay-settings.zip"),"*.zip");auto safe=Component::SafePointer<SettingsBackupView>(this);chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles|FileBrowserComponent::warnAboutOverwriting,[safe](const FileChooser& picker){if(safe&&picker.getResult()!=File())safe->start(false,picker.getResult().withFileExtension("zip"));});};
        importButton.onClick=[this]{
            if(canImport&&!canImport()){status.setText(tr("Pare a música e o pad antes de importar configurações.","Stop the song and pad before importing settings.","Detén la canción y el pad antes de importar la configuración."),dontSendNotification);return;}
            chooser=std::make_unique<FileChooser>(importButton.getButtonText(),File(),"*.zip");auto safe=Component::SafePointer<SettingsBackupView>(this);
            chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[safe](const FileChooser& picker){auto file=picker.getResult();if(!safe||!file.existsAsFile())return;MessageManager::callAsync([safe,file]{if(safe)safe->start(true,file);});});
        };
    }
    ~SettingsBackupView()override{if(worker.joinable())worker.join();}
    void resized()override{int w=getWidth();title.setBounds(22,10,w-44,30);help.setBounds(22,44,w-44,40);includeSounds.setBounds(22,86,w-44,30);exportButton.setBounds(22,124,210,35);importButton.setBounds(244,124,210,35);status.setBounds(22,168,w-44,50);}
};
}

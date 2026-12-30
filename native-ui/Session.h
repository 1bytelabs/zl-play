#pragma once
#include "Project.h"
namespace nativeui {
struct JumpRule { String id; var from, to, original; };
struct ArrangementState {
    std::vector<JumpRule> rules;
    String mode = "live";
    bool enabled = true;
    int cursor = 0, run = 0, executed = 0;
    StringArray completed;
    var original;
    void read(const var& data) {
        original = editableObject(data); rules.clear(); mode = data["mode"].toString() == "rehearsal" ? "rehearsal" : "live";
        enabled = !data.hasProperty("enabled") || bool(data["enabled"]);
        if (auto* values = data["rules"].getArray()) for (auto& value : *values) if (value["from"].isObject() && value["to"].isObject()) {
            auto id = value["id"].toString(); rules.push_back({id.isEmpty() ? Uuid().toString() : id,value["from"].clone(),value["to"].clone(),value.clone()});
        } restart();
    }
    void restart() { cursor = 0; ++run; executed = 0; completed.clear(); }
    void advance(double position) { while (cursor < int(rules.size()) && (number(rules[size_t(cursor)].from,"end") <= position || (mode == "live" && completed.contains(rules[size_t(cursor)].id)))) ++cursor; }
    void seek(double position) { if (mode == "rehearsal") restart(); else { cursor = 0; ++run; } advance(position); }
    void setMode(String next, double position) { if (mode == next) return; mode = next; restart(); advance(position); }
    bool cancel(const String& id){if(cursor>=int(rules.size())||rules[size_t(cursor)].id!=id)return false;completed.add(id);++cursor;advance(-std::numeric_limits<double>::infinity());return true;}
    bool complete(const String& id) { if (cursor >= int(rules.size()) || rules[size_t(cursor)].id != id) return false; completed.add(id); ++executed; ++cursor; advance(-std::numeric_limits<double>::infinity()); return true; }
    static int find(const Project& project, const var& reference) { for (size_t i = 0; i < project.regions.size(); ++i) { auto& r = project.regions[i]; if (std::abs(r.start-number(reference,"start"))<.01 && std::abs(r.end-number(reference,"end"))<.01) return int(i); } return -1; }
    var payload() const { auto value = editableObject(original); property(value,"version",1); property(value,"mode",mode); property(value,"enabled",enabled); Array<var> array; for (auto& r : rules) { auto rule = editableObject(r.original); property(rule,"id",r.id); property(rule,"from",r.from); property(rule,"to",r.to); array.add(rule); } property(value,"rules",array); return value; }
};
struct SongEntry { String name, folder, originalKey, targetKey; File source; var original, sessionProject; };
struct Setlist {
    String title;
    File file, root;
    var original;
    std::vector<SongEntry> songs;
    // One song per directory; prefer a ZLPlay project, then RPP, then clean audio.
    static Setlist fromFolder(const File& folder){
        Setlist result;result.root=folder;result.title=folder.getFileName();std::map<String,File> chosen;
        auto projects=folder.findChildFiles(File::findFiles,true,"*.rpp;*.zlplay");projects.sort();
        for(auto& file:projects){auto directory=file.getParentDirectory().getFullPathName();auto found=chosen.find(directory);if(found==chosen.end()||(!found->second.hasFileExtension("zlplay")&&file.hasFileExtension("zlplay")))chosen[directory]=file;}
        auto audio=folder.findChildFiles(File::findFiles,true,"*.wav;*.mp3;*.flac;*.ogg;*.aif;*.aiff");
        for(auto& file:audio){auto directory=file.getParentDirectory();bool represented=false;for(auto& entry:chosen)if(directory==File(entry.first)||directory.isAChildOf(File(entry.first))){represented=true;break;}if(!represented)chosen[directory.getFullPathName()]=directory;}
        StringArray order;for(auto& entry:chosen)order.add(entry.first);order.sortNatural();std::set<String> names;
        for(auto& directory:order){auto source=chosen.at(directory);SongEntry song;song.source=source;song.folder=File(directory).getRelativePathFrom(folder).replace("\\","/");auto base=File(directory).getFileName();song.name=base;int suffix=2;while(names.count(song.name))song.name=base+" ("+String(suffix++)+")";names.insert(song.name);song.originalKey=rppNameKey(source.getFileName());if(source.hasFileExtension("zlplay")&&source.getSize()<=16*1024*1024)song.originalKey=JSON::parse(source)["song"]["key"].toString();song.targetKey=song.originalKey;result.songs.push_back(std::move(song));}
        return result;
    }
    static File resolve(File base, String source, String folder = {}) {
        if (File::isAbsolutePath(source)) { File direct(source); if (direct.exists()) return direct; }
        auto candidate = base.getChildFile(source.replace("\\","/")); if (source.isNotEmpty() && candidate.exists()) return candidate;
        auto normalized = source.replace("\\","/"); auto rootName = base.getFileName()+"/";
        if (normalized.startsWith(rootName)) { candidate = base.getChildFile(normalized.substring(rootName.length())); if (candidate.exists()) return candidate; }
        auto directory = base.getChildFile(folder.replace("\\","/"));
        if (folder.startsWith(rootName)) directory = base.getChildFile(folder.substring(rootName.length()));
        auto name = normalized.fromLastOccurrenceOf("/",false,false); if (name.isEmpty()) name = normalized;
        if (directory.getChildFile(name).existsAsFile()) return directory.getChildFile(name);
        auto matches = base.findChildFiles(File::findFiles,true,name); if (matches.size()==1) return matches[0];
        return directory;
    }
    static Setlist read(const File& input) {
        Setlist result; result.file = input; result.root = input.getParentDirectory(); result.title = input.getFileNameWithoutExtension(); result.original = JSON::parse(input);
        if (result.original["type"].toString() != "zlplay-library") throw std::runtime_error("INVALID_SETLIST");
        auto* values = result.original["songs"].getArray(); if (!values) throw std::runtime_error("INVALID_SETLIST");
        auto append = [&](const var& value) { SongEntry s; s.original = value.clone(); s.name = value["name"].toString(); s.folder = value["folder"].toString(); if (s.folder.isEmpty()) s.folder=s.name;
            String source; for (auto key : {"sessionSource","source","project","rpp"}) if (value[key].toString().isNotEmpty()) { source=value[key].toString(); break; }
            s.source = value["kind"].toString()=="click-pad"?result.root.getChildFile(source):resolve(result.root,source,s.folder); s.originalKey=value["originalKey"].toString(); s.targetKey=value["tonalKey"].toString(); s.sessionProject=value["sessionProject"].clone(); result.songs.push_back(std::move(s)); };
        if (auto* order=result.original["order"].getArray()) { for (auto& name : *order) for (auto& song : *values) if (song["name"].toString()==name.toString()) { append(song); break; } }
        else { for (auto& song : *values) append(song); }
        return result;
    }
    var payload() const { auto data=editableObject(original); property(data,"type","zlplay-library"); property(data,"version",1); Array<var> order,values;
        for (auto& s:songs) { order.add(s.name); auto item=editableObject(s.original); property(item,"id",s.name); property(item,"name",s.name); property(item,"folder",s.folder); property(item,"source",s.source.getRelativePathFrom(root).replace("\\","/"));if(item.hasProperty("sessionSource"))property(item,"sessionSource",s.source.getRelativePathFrom(root).replace("\\","/")); property(item,"originalKey",s.originalKey); property(item,"tonalKey",s.targetKey); if(s.sessionProject.isObject()) property(item,"sessionProject",s.sessionProject); values.add(item); }
        property(data,"order",order); property(data,"songs",values); return data; }
    void save(const File& destination) {
        auto before=root;root=destination.getParentDirectory();
        try{auto data=payload();if(auto* values=data["songs"].getArray())for(int i=0;i<values->size()&&i<int(songs.size());++i){auto session=(*values)[i]["sessionProject"].clone();if(!session.isObject())continue;auto source=songs[size_t(i)].source;auto base=source.isDirectory()?source:source.getParentDirectory();Project::materializeGuides(session,base,destination.getSiblingFile(destination.getFileNameWithoutExtension()+".assets").getChildFile("guides"));property((*values)[i],"sessionProject",session);}TemporaryFile temporary(destination);if(!temporary.getFile().replaceWithText(JSON::toString(data))||!temporary.overwriteTargetFileWithTemporary())throw std::runtime_error("SETLIST_WRITE_FAILED");file=destination;title=destination.getFileNameWithoutExtension();original=data;for(size_t i=0;i<songs.size();++i)songs[i].sessionProject=data["songs"][int(i)]["sessionProject"].clone();}
        catch(...){root=before;throw;}
    }

};
class Preferences {
public:
    File file;
    var data;
    explicit Preferences(File directory = {}) { file=(directory==File()?File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("ZLPlay-Native"):directory).getChildFile("settings.json"); data=editableObject(JSON::parse(file)); }
    bool autoPadEnabled()const{return !data.hasProperty("autoPad")||bool(data["autoPad"]);}
    void save() { file.getParentDirectory().createDirectory(); TemporaryFile temporary(file); if(!temporary.getFile().replaceWithText(JSON::toString(data))||!temporary.overwriteTargetFileWithTemporary()) throw std::runtime_error("SETTINGS_WRITE_FAILED"); }
    void remember(const File& source) { if(source.hasFileExtension("zlset;zlplaylibrary")){auto value=data["setlists"].isArray()?data["setlists"].clone():var(Array<var>()); bool found=false; for(auto& item:*value.getArray())found=found||item.toString()==source.getFullPathName(); if(!found)value.getArray()->add(source.getFullPathName()); property(data,"setlists",value);}property(data,"last",source.getFullPathName()); save(); }
};
}

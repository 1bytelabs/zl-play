#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "Strings.h"
#include "../native/audio-formats.h"
#include "Notes.h"
#include "RegionPalette.h"
#include <map>
#include "RppImport.h"
using namespace juce;

namespace nativeui {
inline var record(std::initializer_list<std::pair<const char*, var>> fields) {
    auto* result = new DynamicObject();
    for (auto& field : fields) result->setProperty(field.first, field.second);
    return var(result);
}
inline double number(const var& v, const char* key, double fallback = 0) {
    return v.hasProperty(key) ? double(v[key]) : fallback;
}
inline String latinLower(const String& value){String result;result.preallocateBytes(value.getNumBytesAsUTF8()+8);for(auto c:value){if((c>='A'&&c<='Z')||(c>=0xc0&&c<=0xd6)||(c>=0xd8&&c<=0xde))c+=32;result+=c;}return result;}
inline String words(String value){static const auto accents=String::fromUTF8("áàâãäåéèêëíìîïóòôõöúùûüçñ");static const String bases("aaaaaaeeeeiiiiooooouuuucn");String result;result.preallocateBytes(value.getNumBytesAsUTF8()+8);for(auto c:latinLower(value)){if(c>=0x300&&c<=0x36f)continue;int at=accents.indexOfChar(c);if(at>=0)c=bases[at];result+=(c>='a'&&c<='z')?c:juce_wchar(' ');}return result;}
inline bool hasWord(const String& value, const String& options) {
    auto tokens = StringArray::fromTokens(words(value), false);
    for (auto& option : StringArray::fromTokens(options, false)) if (tokens.contains(option)) return true;
    return false;
}
inline String roleName(String name){return latinLower(name).replace(String::fromUTF8("o\u0302"),String::fromUTF8("ô")).replace(String::fromUTF8("o\u0301"),String::fromUTF8("ó")).replace(String::fromUTF8("e\u0302"),String::fromUTF8("ê"));}
inline bool roleToken(const String& input,const StringArray& tokens){auto name=roleName(input);auto word=[](juce_wchar c){return (c>='a'&&c<='z')||(c>='0'&&c<='9');};for(int i=0;i<name.length();++i){if(i>0&&word(name[i-1]))continue;for(auto& token:tokens){int end=i+token.length();if(end<=name.length()&&name.substring(i,end)==token&&(end==name.length()||!word(name[end])))return true;}}return false;}
inline bool isClickName(const String& name){static const auto tokens=StringArray::fromTokens(String::fromUTF8("click claqueta metronom metronome metronomo metrónom metrónome metrónomo metrônom metrônome metrônomo"),false);return roleToken(name,tokens);}
inline bool isGuideName(const String& name){static const auto tokens=StringArray::fromTokens(String::fromUTF8("guia guide regencia regência"),false);return roleToken(name,tokens);}
inline String role(const String& name){return isClickName(name)?String("click"):isGuideName(name)?String("guide"):String();}
inline String pitchProfile(const String& name, String explicitProfile = {}) {
    if (explicitProfile.isNotEmpty() && explicitProfile != "instrument" && explicitProfile != "general") return explicitProfile;
    if (hasWord(name, "vocal vocals vox bgv bgvs vozes voz") && role(name).isEmpty()) return "voice";
    if (hasWord(name, "bass baixo contrabaixo bajo contrabajo")) return "bass";
    if (hasWord(name, "string strings corda cordas cuerdas pad pads")) return "instrument";
    if (hasWord(name, "piano pianos")) return "piano";
    if (hasWord(name, "key keys keyboard keyboards teclado teclados tecla teclas")) return "keys";
    return "instrument";
}
inline bool tonal(const String& name) {
    return role(name).isEmpty() && !hasWord(name,
        "loop drum drums bateria percussao percussion perc shaker tambourine pandeiro cajon clap snare kick hihat cymbal cymbals prato pratos toms tom");
}
inline var editableObject(const var& original) { return original.isObject() ? original.clone() : record({}); }
inline void property(var& target, const char* key, const var& value) { if (!target.isObject()) target = record({}); target.getDynamicObject()->setProperty(key, value); }
struct Item { File file; double position = 0, offset = 0, length = 0, rate = 1, sourceDuration = 0; var effects, original; bool muted = false, missing = false; String id; };
struct TrackState {
    String name, group = "VS", special, profile;
    std::vector<Item> items;
    double volume = 1, pan = 0, basePitch = 0, localPitch = 0;
    bool mute = false, solo = false, pitchEnabled = true;
    String output;
    var original;
};
struct Region { String name; double start = 0, end = 0; Colour colour; var original; };
struct GroupState { double volume = 1, pan = 0; bool mute = false, solo = false; String output; var original; };
inline std::pair<int,int> outputPair(String value) {
    if (value == "none") return {-1,-1}; if (value.isEmpty() || value == "master") return {64,65};
    auto at = value.fromFirstOccurrenceOf(":", false, false).getIntValue();
    if (at < 0 || at > 63 || (value.startsWith("stereo:") && at > 62)) return {64,65};
    if (value.startsWith("mono:")) return {at,-1}; if (value.startsWith("stereo:")) return {at,at+1}; return {64,65};
}
struct Project {
    String title, key, warning;
    double duration = 0, bpm = 120, executionFactor = 1;
    int beats = 4, denominator = 4;
    std::vector<TrackState> tracks;
    std::vector<Region> regions;
    var effects;
    var original, settings, arrangement, padMarkers, sharedRoutes;
    File sourceFile, mediaRoot;
    String sourceText;
    std::map<String,GroupState> groups;
    StringArray groupOrder;
    double vsVolume = 1, vsPan = 0;
    bool vsMute = false, vsSolo = false, nativeClick = true, accent = false;
    double clickVolume=.5,clickPan=0;
    bool clickMuted=false;
    int transpose = 0;

    static Item readItem(const var& value, const File& base, AudioFormatManager& formats) {
        auto path = value["file"].toString();
        File file = File::isAbsolutePath(path) ? File(path) : base.getChildFile(path);
        Item item; item.original = value.clone(); item.file = file; item.id = value["nativeId"].toString(); if (item.id.isEmpty()) item.id = Uuid().toString();
        item.muted = bool(value["muted"]);
        if (!file.existsAsFile()) {
            auto name = path.replace("\\", "/").fromLastOccurrenceOf("/", false, false); if (name.isEmpty()) name = path;
            auto alternatives = base.findChildFiles(File::findFiles, true, name); if (alternatives.size() == 1) { file = alternatives[0]; item.file = file; }
        }
        if (!file.existsAsFile()) { item.missing = true; item.position = number(value,"position"); item.offset = number(value,"offset"); item.length = number(value,"length"); item.rate = number(value,"playbackRate",1); item.effects = value["effects"]; return item; }
        std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(file));
        if (!reader) throw std::runtime_error((text(juce::String::fromUTF8("Formato não suportado: ")) + file.getFileName()).toStdString());
        item.position = number(value, "position"); item.offset = number(value, "offset");
        item.sourceDuration=double(reader->lengthInSamples)/reader->sampleRate;
        item.rate = number(value, "playbackRate", 1);
        if (item.rate <= 0 || item.rate > 4 || item.position < 0 || item.offset < 0) throw std::runtime_error(text(juce::String::fromUTF8("Posição ou velocidade inválida.")).toStdString());
        item.length = number(value, "length", std::max(0.0, double(reader->lengthInSamples) / reader->sampleRate - item.offset) / item.rate);
        if (!std::isfinite(item.length) || item.length <= 0) throw std::runtime_error(text(juce::String::fromUTF8("Trecho sem duração válida.")).toStdString());
        item.effects = value["effects"];
        return item;
    }
    static Project open(const File& file, AudioFormatManager& formats, const var& session = {}) {
        Project p;
        p.mediaRoot = file.isDirectory() ? file : file.getParentDirectory();
        if (file.isDirectory() && !session.isObject()) {
            p.title = file.getFileName();
            auto files = file.findChildFiles(File::findFiles, false, "*.wav;*.mp3;*.flac;*.ogg;*.aif;*.aiff");
            files.sort();
            for (auto& audio : files) {
                TrackState track; track.name = audio.getFileNameWithoutExtension();
                track.items.push_back(readItem(record({{"file", audio.getFullPathName()}}), file, formats));
                track.special = role(track.name); track.profile = pitchProfile(track.name); track.pitchEnabled = tonal(track.name);
                p.duration = std::max(p.duration, track.items.front().length);
                p.tracks.push_back(std::move(track));
            }
            p.warning = text(juce::String::fromUTF8("Pasta de áudios carregada"));
        } else {
            auto data = session.isObject() ? session.clone() : file.hasFileExtension("rpp") ? importRpp(file, role) : JSON::parse(file);
            if (data["format"].toString() != "tom-certo-project" || !data["tracks"].isArray())
                throw std::runtime_error(text(juce::String::fromUTF8("Selecione um projeto .zlplay ou uma pasta de áudios.")).toStdString());
            p.title = data["song"]["title"].toString(); p.key = data["song"]["key"].toString();
            p.duration=std::max(0.,number(data["song"],"duration"));
            p.original = data.clone(); p.settings = editableObject(data["settings"]); p.arrangement = editableObject(data["arrangement"]); p.padMarkers = data["padMarkers"].clone();
            p.clickVolume=jlimit(0.,4.,number(p.settings["click"],"volume",.5));p.clickPan=jlimit(-1.,1.,number(p.settings["click"],"pan",number(p.settings,"metroPan")));p.clickMuted=bool(p.settings["click"]["mute"]);
            if(noteIndex(p.key)<0)p.key=noteIndex(p.settings["originalKey"].toString())>=0?p.settings["originalKey"].toString():rppNameKey(file.getFileName());
            if(!p.settings.hasProperty("tempoDefinitionEditable"))property(p.settings,"tempoDefinitionEditable",!file.hasFileExtension("rpp"));
            p.sourceFile = file; p.sourceText = file.loadFileAsString(); p.transpose = int(number(p.settings,"liveTranspose"));
            p.nativeClick = p.settings["click"]["source"].toString() != "project"; p.accent = bool(p.settings["click"]["accent"]);
            p.vsVolume = number(data["mixer"],"vsVolume",1); p.vsPan = number(data["mixer"],"vsPan"); p.vsMute = bool(data["mixer"]["vsMute"]); p.vsSolo = bool(data["mixer"]["vsSolo"]);
            if (auto* states = data["mixer"]["groupStates"].getArray()) for (auto& pair : *states) {if(!pair.isArray()||pair.size()<2)continue; auto value = pair[1]; GroupState group; group.original = value.clone(); group.volume = number(value,"volume",1); group.pan = number(value,"pan"); group.mute = bool(value["mute"]); group.solo = bool(value["solo"]); group.output = value["output"].toString();auto name=pair[0].toString(); p.groups[name] = group;if(!p.groupOrder.contains(name))p.groupOrder.add(name); }
            // Older native/session snapshots retained a REAPER VS folder as a
            // subgroup, so its gain affected only ungrouped tracks. Merge its
            // controls into the main bus once. Saving serializes the neutralized
            // folder controls, retaining unknown fields and output metadata.
            if(auto found=p.groups.find("VS");found!=p.groups.end()){
                auto& group=found->second;p.vsVolume*=group.volume;p.vsPan=jlimit(-1.,1.,p.vsPan+group.pan);p.vsMute=p.vsMute||group.mute;p.vsSolo=p.vsSolo||group.solo;group.volume=1;group.pan=0;group.mute=group.solo=false;

            }
            p.bpm = jlimit(20.0, 400.0, number(data["song"], "bpm", 120));
            p.beats = jlimit(1, 16, int(number(data["song"]["timeSignature"], "numerator", 4)));
            p.denominator = jlimit(1, 16, int(number(data["song"]["timeSignature"], "denominator", 4)));
            for (auto& value : *data["tracks"].getArray()) {
                TrackState t; t.original = value.clone(); t.name = value["name"].toString(); t.group = value["group"].toString(); t.output = value["output"].toString();
                if (t.group.isEmpty()) t.group = "VS";
                t.special = role(t.name); t.profile = pitchProfile(t.name, value["pitchProfile"].toString());
                t.volume = jlimit(0.0, 4.0, number(value, "volume", 1)); t.pan = jlimit(-1.0, 1.0, number(value, "pan"));
                t.localPitch=jlimit(-24.,24.,number(value,"localPitch"));t.mute = bool(value["mute"]); t.solo = bool(value["solo"]);
                t.pitchEnabled = t.special.isEmpty() && (value.hasProperty("pitchEnabled") ? bool(value["pitchEnabled"]) : tonal(t.name));
                if (auto* items = value["items"].getArray()) for (auto& item : *items) {
                    if (t.items.empty()) t.basePitch = number(item, "pitch");
                    t.items.push_back(readItem(item, file.getParentDirectory(), formats));
                    p.duration = std::max(p.duration, t.items.back().position + t.items.back().length);
                }
                p.tracks.push_back(std::move(t));
            }
            if (auto* regions = data["regions"].getArray()) for (auto& value : *regions) {
                Region r; r.original = value.clone(); r.name = value["name"].toString(); r.start = number(value, "start"); r.end = number(value, "end");
                r.colour = Colour::fromString(value["color"].toString().replace("#", "ff"));
                if (r.colour.isTransparent()) r.colour = Colour(0xff6076bc);
                r.colour=detectedRegionColour(value,r.colour);
                if (r.start >= 0 && r.end > r.start){p.duration=std::max(p.duration,r.end);p.regions.push_back(std::move(r));}
            }
            p.effects = data["settings"]["channelEffects"].clone();
            p.warning = tr("Projeto carregado","Project loaded","Proyecto cargado");
        }
        if (p.tracks.empty()&&!bool(p.settings["emptyProject"])&&!bool(p.settings["clickPad"])) throw std::runtime_error(text(juce::String::fromUTF8("Nenhum áudio compatível foi encontrado.")).toStdString());
        if (p.tracks.size() > 256 || p.duration > 21600) throw std::runtime_error(text(juce::String::fromUTF8("Projeto acima do limite deste protótipo.")).toStdString());
        for (auto& t : p.tracks) if (t.special.isEmpty()){if(!p.groups.count(t.group))p.groups[t.group] = GroupState();if(!p.groupOrder.contains(t.group))p.groupOrder.add(t.group);}
        // Older projects store leveling separately. Fold it into the visible faders once,
        // as the desktop loader does, so repeated saves never compound the gain.
        auto normalization=p.settings["normalization"];
        auto level=[&](const char* key){double db=number(normalization,key);return std::pow(10.,jlimit(-60.,24.,std::isfinite(db)?db:0.)/20.);};
        for(auto& track:p.tracks)if(track.special=="guide")track.volume*=level("guide");
        p.vsVolume*=level("vs");
        property(p.settings,"normalization",record({{"guide",0},{"vs",0}}));
        p.duration=std::max(.001,p.duration);
        double factor=number(p.settings,"executionFactor",1);if(std::isfinite(factor)&&factor>=.5&&factor<=2&&factor!=1)p.scaleExecution(factor);
        return p;
    }
    double originalBpm()const{return number(settings["originalTempo"],"bpm",bpm/executionFactor);}
    int barBeats()const{return beats==6&&denominator==8?3:beats;}
    StringArray groupNames()const{StringArray result;for(auto& name:groupOrder)if(name!="VS"&&groups.count(name)&&!result.contains(name))result.add(name);for(auto& pair:groups)if(pair.first!="VS"&&!result.contains(pair.first))result.add(pair.first);return result;}
    var tempoPoints()const{Array<var> points;if(auto* source=settings["originalTempo"]["points"].getArray())for(auto& value:*source){auto point=editableObject(value);property(point,"time",number(value,"time")/executionFactor);property(point,"bpm",number(value,"bpm",originalBpm())*executionFactor);points.add(point);}if(points.isEmpty())points.add(record({{"time",0},{"bpm",bpm}}));return points;}
    void defineTempo(double value){bpm=jlimit(20.,400.,value);auto tempo=editableObject(settings["originalTempo"]);property(tempo,"bpm",bpm);property(tempo,"points",Array<var>{record({{"time",0},{"bpm",bpm}})});property(settings,"originalTempo",tempo);property(settings,"tempoDefinitionEditable",true);}
    void scaleExecution(double factor){
        if(!std::isfinite(factor)||factor<.5||factor>2)throw std::runtime_error("INVALID_EXECUTION_TEMPO");
        double base=originalBpm();if(!settings["originalTempo"].isObject()){
            Array<var> points;points.add(record({{"time",0},{"bpm",base}}));
            property(settings,"originalTempo",record({{"bpm",base},{"points",points}}));
        }
        double ratio=executionFactor/factor;duration*=ratio;for(auto& track:tracks)for(auto& clip:track.items){clip.position*=ratio;clip.length*=ratio;clip.rate/=ratio;}for(auto& region:regions){region.start*=ratio;region.end*=ratio;}
        arrangement=editableObject(arrangement);if(auto* rules=arrangement["rules"].getArray())for(auto& rule:*rules)for(auto key:{"from","to"}){auto ref=editableObject(rule[key]);property(ref,"start",number(ref,"start")*ratio);property(ref,"end",number(ref,"end")*ratio);property(rule,key,ref);}
        padMarkers=padMarkers.clone();if(auto* markers=padMarkers.getArray())for(auto& marker:*markers)property(marker,"time",number(marker,"time")*ratio);
        executionFactor=factor;bpm=base*factor;
    }
    Array<var> clickAccentPattern()const{Array<var> pattern;auto saved=settings["click"]["pattern"];for(int i=0;i<beats;++i)pattern.add(saved.isArray()?i<saved.size()&&bool(saved[i]):accent&&i==(settings["click"]["accentPosition"].toString()=="last"?beats-1:0));return pattern;}
    bool anyMixerSolo(bool padSolo=false,bool clickSolo=false)const{if(padSolo||clickSolo||vsSolo||bool(settings["shaker"]["solo"]))return true;for(auto& t:tracks)if(t.solo)return true;for(auto& group:groups)if(group.second.solo)return true;return false;}
    var mix(double master, int semitones, bool click, bool loop,bool isolateClick=false,bool padSolo=false,bool clickSolo=false) const {
        Array<var> values;const bool anySolo=anyMixerSolo(padSolo,clickSolo);
        auto route = [&](String key) { auto value = sharedRoutes[Identifier(key)].toString(); if (value.isNotEmpty()) return value; auto legacy = settings[Identifier(key + "Output")].toString(); return legacy.isNotEmpty() ? legacy : key == "master" ? String("stereo:0") : String("master"); };
        for (auto& t : tracks) {
            auto found = groups.find(t.group); auto group = found == groups.end() ? GroupState() : found->second; const bool special = t.special.isNotEmpty();
            auto muted = t.mute || (anySolo&&!t.solo&&!(!special&&(vsSolo||group.solo))) || (isolateClick&&t.special!="click") || (click && t.special == "click") || (loop && t.special == "guide") || (!special && (vsMute || group.mute));
            auto output = outputPair(special ? route(t.special) : t.output.isNotEmpty() ? t.output : group.output.isNotEmpty() ? group.output : route("vs"));
            values.add(record({
            {"gain", muted ? 0.0 : t.volume * (special ? 1 : vsVolume * group.volume)},
            {"pan", jlimit(-1.0,1.0,t.pan + (special ? 0 : vsPan + group.pan))}, {"pitch", t.basePitch + t.localPitch + (t.pitchEnabled ? semitones : 0)-12*std::log2(executionFactor)},
            {"pitchProfile", t.profile}, {"special", t.special}, {"bus", t.special.isEmpty() ? t.group : String()},
            {"effectId", "track:" + t.name}, {"outputLeft", output.first}, {"outputRight", output.second}})); }
        auto masterOut = outputPair(route("master")), clickOut = outputPair(route("click"));
        int meter=beats;auto pattern=clickAccentPattern();bool accents=false;for(auto& value:pattern)accents=accents||bool(value);
        return record({{"master", master}, {"mix", values}, {"click", click&&!clickMuted&&(!anySolo||clickSolo||isolateClick)}, {"clickGain", clickVolume},{"clickPan",clickPan}, {"meter", meter},{"accentPosition",settings["click"]["accentPosition"].toString()=="last"?meter-1:0},
            {"masterLeft",masterOut.first == 64 ? 0 : masterOut.first}, {"masterRight",masterOut.second == 65 ? 1 : masterOut.second}, {"clickLeft",clickOut.first}, {"clickRight",clickOut.second},
            {"accent", accents},{"clickPattern",pattern},{"clickDenominator",denominator}, {"tempos", tempoPoints()},
            {"jump",record({{"enabled",false}})},
            {"loop", record({{"enabled", loop}, {"start", 0}, {"end", duration}})}, {"channelEffects", effects}});
    }
    var loadRequest(double master) const {
        auto data=mix(master,0,false,false);Array<var> values;auto sequence=settings["repertoireSequence"];bool arranged=sequence.isObject();auto originalTracks=sequence["base"]["tracks"];
        if(arranged&&(int(sequence["version"])!=1||!sequence["order"].isArray()||!originalTracks.isArray()))throw std::runtime_error("INVALID_REGION_SEQUENCE");
        for(size_t i=0;i<tracks.size();++i){auto t=data["mix"][int(i)].clone();Array<var> items;var originalTrack;
            if(arranged)for(auto& source:*originalTracks.getArray())if(source["name"].toString()==tracks[i].name||source["name"].toString()==tracks[i].original["sequenceSourceName"].toString()||source["name"].toString()==tracks[i].original["name"].toString()){originalTrack=source;break;}
            if(originalTrack.isObject()){
                if(auto* clips=originalTrack["items"].getArray())for(auto& clip:*clips){if(bool(clip["muted"]))continue;auto name=clip["file"].toString();auto file=File::isAbsolutePath(name)?File(name):sourceFile.getParentDirectory().getChildFile(name);if(!file.existsAsFile())for(auto& candidate:tracks[i].items)if(candidate.file.getFileName()==file.getFileName()&&candidate.file.existsAsFile()){file=candidate.file;break;}if(!file.existsAsFile())continue;
                    items.add(record({{"path",file.getFullPathName()},{"position",number(clip,"position")/executionFactor},{"offset",number(clip,"offset")},{"length",number(clip,"length")/executionFactor},{"rate",number(clip,"playbackRate",1)*executionFactor},{"effects",clip["effects"]}}));
                }property(t,"sourceMapped",true);
            }else for(auto& item:tracks[i].items)if(!item.muted&&!item.missing)items.add(record({{"path",item.file.getFullPathName()},{"position",item.position},{"offset",item.offset},{"length",item.length},{"rate",item.rate},{"effects",item.effects}}));
            property(t,"items",items);values.add(t);
        }
        if(arranged){Array<var> spans;double cursor=0,previousLength=0;for(auto& occurrence:*sequence["order"].getArray()){double start=number(occurrence,"start")/executionFactor,end=number(occurrence,"end")/executionFactor,length=end-start;spans.add(record({{"start",cursor},{"end",cursor+length},{"source",start},{"guideLead",std::min(previousLength,8./executionFactor)}}));cursor+=length;previousLength=length;}
            property(data,"sequence",spans);property(data,"sourceDuration",number(sequence["base"]["song"],"duration")/executionFactor);
        }
        property(data,"op","load");property(data,"allowEmpty",bool(settings["clickPad"])||bool(settings["emptyProject"]));property(data,"tracks",values);property(data,"duration",duration);property(data,"sampleRate",44100);return data;
    }
    var payload(const File& destination) const {
        auto data = editableObject(original); property(data,"format","tom-certo-project"); property(data,"formatVersion",1); property(data,"appVersion","2.8.3-native");
        auto song = editableObject(data["song"]); property(song,"title",title); property(song,"key",key); property(song,"bpm",originalBpm()); property(song,"duration",duration*executionFactor); property(song,"timeSignature",record({{"numerator",beats},{"denominator",denominator}})); property(data,"song",song);
        Array<var> savedTracks; for (auto& t : tracks) { auto value = editableObject(t.original); property(value,"name",t.name); property(value,"group",t.group); property(value,"volume",t.volume); property(value,"pan",t.pan); property(value,"mute",t.mute); property(value,"solo",t.solo); property(value,"pitchProfile",t.profile); property(value,"pitchEnabled",t.pitchEnabled);property(value,"localPitch",t.localPitch); property(value,"output",t.output.isEmpty()?var():var(t.output));
            Array<var> savedItems; for (auto& item : t.items) { auto clip = editableObject(item.original); property(clip,"file",item.file.getRelativePathFrom(destination.getParentDirectory()).replace("\\","/")); property(clip,"position",item.position*executionFactor); property(clip,"offset",item.offset); property(clip,"length",item.length*executionFactor); property(clip,"playbackRate",item.rate/executionFactor); property(clip,"muted",item.muted); property(clip,"effects",item.effects); property(clip,"nativeId",item.id); savedItems.add(clip); } property(value,"items",savedItems); savedTracks.add(value); } property(data,"tracks",savedTracks);
        Array<var> savedRegions; for (auto& r : regions) { auto region = editableObject(r.original); property(region,"name",r.name); property(region,"start",r.start*executionFactor); property(region,"end",r.end*executionFactor); property(region,"color","#"+r.colour.toDisplayString(false)); savedRegions.add(region); } property(data,"regions",savedRegions);
        auto config = editableObject(settings);property(config,"originalKey",key);property(config,"lastTonalKey",soundingKey(key,transpose));property(config,"executionFactor",executionFactor); property(config,"liveTranspose",transpose); property(config,"channelEffects",effects); auto c = editableObject(config["click"]); property(c,"source",nativeClick?"native":"project"); property(c,"accent",accent);property(c,"volume",clickVolume);property(c,"pan",clickPan);property(c,"mute",clickMuted);property(config,"metroPan",clickPan); property(config,"click",c); property(data,"settings",config);
        auto mixer = editableObject(data["mixer"]); property(mixer,"vsVolume",vsVolume); property(mixer,"vsPan",vsPan); property(mixer,"vsMute",vsMute); property(mixer,"vsSolo",vsSolo); Array<var> states;
        auto names=groupNames();if(groups.count("VS"))names.insert(0,"VS");Array<var> pans;for(auto& name:names){auto& group=groups.at(name);auto state=editableObject(group.original);property(state,"volume",group.volume);property(state,"pan",group.pan);property(state,"mute",group.mute);property(state,"solo",group.solo);property(state,"output",group.output.isEmpty()?var():var(group.output));states.add(Array<var>{name,state});pans.add(Array<var>{name,group.pan});}property(mixer,"groupPans",pans);property(mixer,"groupStates",states); property(data,"mixer",mixer);
        auto savedArrangement=editableObject(arrangement);if(auto* rules=savedArrangement["rules"].getArray())for(auto& rule:*rules)for(auto key:{"from","to"}){auto ref=editableObject(rule[key]);property(ref,"start",number(ref,"start")*executionFactor);property(ref,"end",number(ref,"end")*executionFactor);property(rule,key,ref);}auto markers=padMarkers.clone();if(auto* array=markers.getArray())for(auto& marker:*array)property(marker,"time",number(marker,"time")*executionFactor);property(data,"arrangement",savedArrangement); property(data,"padMarkers",markers); return data;
    }
    static void materializeGuides(var& data,const File& base,const File& assetDirectory){
        if(auto* list=data["tracks"].getArray())for(auto& track:*list)if(isGuideName(track["name"].toString()))if(auto* clips=track["items"].getArray())for(auto& clip:*clips){
            auto name=clip["file"].toString();auto source=File::isAbsolutePath(name)?File(name):base.getChildFile(name);
            if(!source.existsAsFile()||(!bool(clip["nativeGuideAsset"])&&source.isAChildOf(base)))continue;
            FileInputStream stream(source);if(!stream.openedOk())throw std::runtime_error("GUIDE_READ_FAILED");uint64 hash=14695981039346656037ull;char bytes[16384];for(;;){int read=stream.read(bytes,int(sizeof(bytes)));if(read<0)throw std::runtime_error("GUIDE_READ_FAILED");if(read==0)break;for(int i=0;i<read;++i){hash^=static_cast<unsigned char>(bytes[i]);hash*=1099511628211ull;}}
            if(assetDirectory.createDirectory().failed())throw std::runtime_error("GUIDE_DIRECTORY_FAILED");auto target=assetDirectory.getChildFile(String::toHexString(hash)+source.getFileExtension().toLowerCase());if(target.existsAsFile()&&!target.hasIdenticalContentTo(source))target=assetDirectory.getNonexistentChildFile(String::toHexString(hash),source.getFileExtension());
            if(!target.existsAsFile()){TemporaryFile temp(target);if(!source.copyFileTo(temp.getFile())||!temp.overwriteTargetFileWithTemporary())throw std::runtime_error("GUIDE_COPY_FAILED");}
            property(clip,"file",target.getRelativePathFrom(base).replace("\\","/"));property(clip,"nativeGuideAsset",true);
        }
        // A repertoire sequence also retains immutable original guide clips.
        // Materialize them with the same managed assets as the audible view.
        auto sequence=data["settings"]["repertoireSequence"].clone();if(sequence.isObject()&&sequence["base"].isObject()){auto original=sequence["base"].clone();materializeGuides(original,base,assetDirectory);property(sequence,"base",original);auto config=editableObject(data["settings"]);property(config,"repertoireSequence",sequence);property(data,"settings",config);}
    }
    void save(const File& destination, bool allowExternalChange = false) {
        if (destination == sourceFile && !allowExternalChange && destination.existsAsFile() && destination.loadFileAsString() != sourceText) throw std::runtime_error("EXTERNAL_PROJECT_CHANGE");
        auto data = payload(destination); materializeGuides(data,destination.getParentDirectory(),destination.getSiblingFile(destination.getFileNameWithoutExtension()+".assets").getChildFile("guides"));auto encoded = JSON::toString(data); if (encoded.getNumBytesAsUTF8() > 16*1024*1024) throw std::runtime_error("PROJECT_TOO_LARGE");
        TemporaryFile temporary(destination); if (!temporary.getFile().replaceWithText(encoded) || !temporary.overwriteTargetFileWithTemporary()) throw std::runtime_error("PROJECT_WRITE_FAILED");
        sourceFile = destination; sourceText = destination.loadFileAsString(); original = data; mediaRoot = destination.getParentDirectory();for(size_t t=0;t<tracks.size();++t)for(size_t i=0;i<tracks[t].items.size();++i){auto& clip=tracks[t].items[i];auto saved=data["tracks"][int(t)]["items"][int(i)];clip.original=saved.clone();clip.file=mediaRoot.getChildFile(saved["file"].toString());}
    }
};
}

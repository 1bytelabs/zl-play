#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
namespace nativeui {
using namespace juce;
// Import the same REAPER item fields supported by the desktop player. Plug-ins
// remain a REAPER concern. A generated CLICK source can recover its real audio
// file, but new RPP imports default to the native metronome. A saved ZLPlay
// project keeps its per-song choice.
inline var importRpp(const File& file, const std::function<String(const String&)>& role) {
    auto make = [](std::initializer_list<std::pair<const char*, var>> fields) { auto* o = new DynamicObject(); for (auto& p : fields) o->setProperty(p.first, p.second); return var(o); };
    Array<var> tracks, regions, points; StringArray stack, groups; var track, item;
    std::map<String, var> openRegions; double bpm = 120; int numerator = 4, denominator = 4;
    bool tempoEnvelope=false,generatedClick=false;double vsVolume=1,vsPan=0;bool vsMute=false,vsSolo=false;
    auto audios = file.getParentDirectory().findChildFiles(File::findFiles, true, "*.wav;*.mp3;*.flac;*.ogg;*.aif;*.aiff");
    auto tokens = [](const String& line) { auto t = StringArray::fromTokens(line, " \t", "\""); t.removeEmptyStrings(); for (auto& s : t) s = s.unquoted().replace("\\\"", "\""); return t; };
    auto set = [](var& target, const char* key, var value) { if (auto* o = target.getDynamicObject()) o->setProperty(key, value); };
    auto lines = StringArray::fromLines(file.loadFileAsString());
    for (auto& raw : lines) {
        auto line = raw.trim(); auto t = tokens(line); if (t.isEmpty()) continue;
        if (line.startsWith("<")) {
            auto type = t[0].substring(1); stack.add(type);
            if (type == "TEMPOENVEX") tempoEnvelope = true;
            if (type == "TRACK") { track = make({{"name", ""}, {"volume", 1}, {"pan", 0}, {"mute", false}, {"solo", false}, {"folderDelta", 0}, {"items", Array<var>()}}); tracks.add(track); }
            if (type == "ITEM" && track.isObject()) { item = make({{"position", 0}, {"offset", 0}, {"playbackRate", 1}, {"pitch", 0}, {"file", ""}}); track["items"].getArray()->add(item); }
            if (type == "SOURCE" && t.size() > 1 && t[1] == "CLICK" && item.isObject()) { set(item, "builtinClick", true); generatedClick = true; }
            continue;
        }
        if (line == ">") {
            auto type = stack.isEmpty() ? String() : stack[stack.size() - 1]; if (!stack.isEmpty()) stack.remove(stack.size() - 1);
            if (type == "ITEM") item = var(); if (type == "TRACK") { track = var(); item = var(); } if (type == "TEMPOENVEX") tempoEnvelope = false;
            continue;
        }
        auto value = [&](int i, double fallback = 0) { return i < t.size() ? t[i].getDoubleValue() : fallback; };
        if (t[0] == "TEMPO") { bpm = value(1, 120); numerator = int(value(2, 4)); denominator = int(value(3, 4)); }
        if (tempoEnvelope && t[0] == "PT" && t.size() > 2) points.add(make({{"time", value(1)}, {"bpm", value(2, 120)}}));
        if (t[0] == "MARKER" && t.size() >= 4) {
            auto id = t[1]; auto at = value(2); auto name = t[3];
            auto colour = int(value(5)); String html;
            if ((colour & 0x1000000) != 0) html = "#" + String::toHexString(colour & 255).paddedLeft('0', 2) + String::toHexString((colour >> 8) & 255).paddedLeft('0', 2) + String::toHexString((colour >> 16) & 255).paddedLeft('0', 2);
            if (t.contains("R") && name.isNotEmpty()) openRegions[id] = make({{"name", name}, {"start", at}, {"color", html}});
            else if (name.isEmpty() && openRegions.count(id)) { auto r = openRegions[id].clone(); set(r, "end", at); if (at > double(r["start"])) regions.add(r); openRegions.erase(id); }
        }
        if (!track.isObject()) continue;
        if (t[0] == "NAME" && t.size() > 1) { if (item.isObject()) set(item, "displayName", t[1]); else set(track, "name", t[1]); }
        if (!item.isObject()) {
            if (t[0] == "VOLPAN") { set(track, "volume", value(1, 1)); set(track, "pan", value(2)); }
            if (t[0] == "MUTESOLO") { set(track, "mute", value(1) == 1); set(track, "solo", value(2) > 0); }
            if (t[0] == "ISBUS") set(track, "folderDelta", int(value(2)));
        } else {
            if (t[0] == "POSITION") set(item, "position", value(1)); if (t[0] == "SOFFS") set(item, "offset", value(1));
            if (t[0] == "LENGTH") set(item, "length", value(1)); if (t[0] == "MUTE") set(item, "muted", value(1) != 0);
            if (t[0] == "VOLPAN") set(item, "sourceGain", value(1, 1));
            if (t[0] == "PLAYRATE") { set(item, "playbackRate", value(1, 1)); set(item, "pitch", value(3)); }
            if (t[0] == "FILE" && t.size() > 1) set(item, "file", t[1]);
        }
    }
    Array<var> playable, groupStates;
    for (auto& tr : tracks) {
        auto group = groups.isEmpty() || groups[groups.size() - 1].equalsIgnoreCase("VS") ? String("VS") : groups[groups.size() - 1]; set(tr, "group", group);
        const int delta = int(tr["folderDelta"]);
        if (delta > 0) { auto name = tr["name"].toString(); groups.add(name);if(name.equalsIgnoreCase("VS")){vsVolume*=double(tr["volume"]);vsPan=double(tr["pan"]);vsMute=vsMute||bool(tr["mute"]);vsSolo=vsSolo||bool(tr["solo"]);}else groupStates.add(Array<var>{name, make({{"volume", tr["volume"]}, {"pan", tr["pan"]}, {"mute", tr["mute"]}, {"solo", tr["solo"]}})}); }
        Array<var> clips;
        for (auto& clip : *tr["items"].getArray()) {
            auto source = clip["file"].toString();
            if (source.isEmpty() && bool(clip["builtinClick"])) {
                File replacement;
                for (auto& audio : audios) if (audio.getFileNameWithoutExtension().equalsIgnoreCase(tr["name"].toString())) { replacement = audio; break; }
                if (!replacement.existsAsFile()) for (auto& audio : audios) if (role(audio.getFileNameWithoutExtension()) == "click") { replacement = audio; break; }
                if (replacement.existsAsFile()) { source = replacement.getFullPathName(); set(clip, "file", source); set(clip, "position", 0); set(clip, "offset", 0); clip.getDynamicObject()->removeProperty("length"); }
            }
            if (source.isNotEmpty()) clips.add(clip);
        }
        set(tr, "items", clips); if (!clips.isEmpty()) playable.add(tr);
        for (int i = 0; i < -delta && !groups.isEmpty(); ++i) groups.remove(groups.size() - 1);
    }
    if (points.isEmpty() || double(points[0]["time"]) > 0) points.insert(0, make({{"time", 0}, {"bpm", bpm}}));
    auto clickFile = false; for (auto& t : playable) clickFile = clickFile || role(t["name"].toString()) == "click";
    return make({{"format", "tom-certo-project"}, {"formatVersion", 1}, {"song", make({{"title", file.getFileNameWithoutExtension()}, {"bpm", bpm}, {"timeSignature", make({{"numerator", numerator}, {"denominator", denominator}})}})},
        {"tracks", playable}, {"regions", regions}, {"mixer", make({{"groupStates", groupStates},{"vsVolume",vsVolume},{"vsPan",vsPan},{"vsMute",vsMute},{"vsSolo",vsSolo}})},
        {"settings", make({{"originalTempo", make({{"bpm", bpm}, {"points", points}, {"numerator", numerator}, {"denominator", denominator}})}, {"click", make({{"source", "native"}, {"accent", false}})}})}});
}
}

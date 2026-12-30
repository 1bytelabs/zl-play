#pragma once
#include "Session.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
namespace nativeui {
struct MidiEvent { String portId,portName,type; int channel=0,number=0,value=0; };
inline String resolvedMidiPort(const var& binding,const Array<MidiDeviceInfo>& devices){auto id=binding["portId"].toString();for(auto& device:devices)if(device.identifier==id)return id;String match;int count=0;for(auto& device:devices)if(device.name==binding["portName"].toString()){match=device.identifier;++count;}return count==1?match:id;}
inline String keyboardCode(const KeyPress& key){int code=key.getKeyCode();if(code>='A'&&code<='Z')return "Key"+String::charToString(juce_wchar(code));if(code>='a'&&code<='z')return "Key"+String::charToString(juce_wchar(code)).toUpperCase();if(code>='0'&&code<='9')return "Digit"+String::charToString(juce_wchar(code));
    for(auto pair:std::initializer_list<std::pair<int,const char*>>{{KeyPress::spaceKey,"Space"},{KeyPress::returnKey,"Enter"},{KeyPress::escapeKey,"Escape"},{KeyPress::tabKey,"Tab"},{KeyPress::backspaceKey,"Backspace"},{KeyPress::deleteKey,"Delete"},{KeyPress::leftKey,"ArrowLeft"},{KeyPress::rightKey,"ArrowRight"},{KeyPress::upKey,"ArrowUp"},{KeyPress::downKey,"ArrowDown"},{KeyPress::homeKey,"Home"},{KeyPress::endKey,"End"},{KeyPress::pageUpKey,"PageUp"},{KeyPress::pageDownKey,"PageDown"},{KeyPress::insertKey,"Insert"},{61,"Equal"},{45,"Minus"},{44,"Comma"},{46,"Period"},{47,"Slash"},{92,"Backslash"},{59,"Semicolon"},{39,"Quote"},{91,"BracketLeft"},{93,"BracketRight"},{96,"Backquote"}})if(code==pair.first)return pair.second;
    if(code>=KeyPress::F1Key&&code<=KeyPress::F16Key)return "F"+String(code-KeyPress::F1Key+1);return {};}
inline std::optional<MidiEvent> midiEvent(String id,String name,const MidiMessage& m){
    MidiEvent e;e.portId=id;e.portName=name;e.channel=m.getChannel()-1;
    if(m.isNoteOn()){e.type="midi-note";e.number=m.getNoteNumber();e.value=m.getVelocity();}
    else if(m.isController()){e.type="midi-cc";e.number=m.getControllerNumber();e.value=m.getControllerValue();}
    else if(m.isPitchWheel()){e.type="midi-pitch-bend";e.value=m.getPitchWheelValue();}
    else return {};return e;
}
inline bool bindingMatches(const var& binding,const MidiEvent& e){
    if(binding["portId"].toString().isEmpty()||binding["portId"].toString()!=e.portId||int(binding["channel"])!=e.channel||binding["type"].toString()!=e.type)return false;
    return e.type=="midi-pitch-bend"||int(binding[e.type=="midi-note"?"note":"cc"])==e.number;
}
inline std::optional<double> controlValue(const var& binding,int value,double current){
    auto type=binding["type"].toString();if(type=="midi-note")return jlimit(0.,1.,(value-1)/126.0);if(type=="midi-pitch-bend")return jlimit(0.,1.,value/16383.0);
    auto mode=binding["mode"].toString();double delta=0;
    if(mode=="twos-complement")delta=value==64?0:value>64?value-128:value;
    else if(mode=="binary-offset")delta=value-64;
    else if(mode=="sign-magnitude")delta=value>=64?64-value:value;
    else return jlimit(0.,1.,value/127.0);
    if(delta==0)return {};return jlimit(0.,1.,current+delta/127.0);
}
struct ControlAction {String id,label;bool continuous=false;std::function<double()> current;std::function<void(double)> set;std::function<void()> trigger;};
class MidiControls final:private MidiInputCallback,private Timer{
    Preferences& prefs;
    std::map<String,std::unique_ptr<MidiInput>> inputs;
    struct Dispatch{std::atomic<bool> alive{true};std::function<void(MidiEvent)> callback;};
    std::shared_ptr<Dispatch> dispatch=std::make_shared<Dispatch>();
    std::map<String,int> previous;
public:
    std::vector<ControlAction> actions;
    String learning,typeFilter,relativeMode;bool choosingTarget=false;
    std::function<void()> onChanged;
    explicit MidiControls(Preferences& p):prefs(p){dispatch->callback=[this](MidiEvent e){receive(e);};refresh();startTimer(3000);}
    ~MidiControls()override{stopTimer();dispatch->alive=false;inputs.clear();}
    void clearBindings(){learning.clear();previous.clear();property(prefs.data,"mappings",record({}));save();}
    var bindings()const{return prefs.data["mappings"].isObject()?prefs.data["mappings"]:record({});}
    var ports()const{return prefs.data["midiPorts"].isArray()?prefs.data["midiPorts"]:var(Array<var>());}
    void save(){prefs.save();if(onChanged)onChanged();}
    void setPort(const MidiDeviceInfo& device,bool enabled,int channel){auto list=ports().clone();bool found=false;for(auto& item:*list.getArray())if(item["id"].toString()==device.identifier){property(item,"enabled",enabled);property(item,"channel",channel);property(item,"name",device.name);found=true;}if(!found)list.getArray()->add(record({{"id",device.identifier},{"name",device.name},{"enabled",enabled},{"channel",channel}}));property(prefs.data,"midiPorts",list);save();refresh();}
    bool allowed(const MidiEvent& e)const{auto list=ports();for(auto& p:*list.getArray())if(p["id"].toString()==e.portId&&bool(p["enabled"]))return int(number(p,"channel",-1))<0||int(p["channel"])==e.channel;return false;}
    void refresh(){auto devices=MidiInput::getAvailableDevices();auto list=ports().clone();bool changed=false;
        for(auto& p:*list.getArray()){bool exact=false;for(auto& d:devices)exact=exact||d.identifier==p["id"].toString();if(!exact){int matches=0;MidiDeviceInfo replacement;for(auto& d:devices)if(d.name==p["name"].toString()){++matches;replacement=d;}if(matches==1){auto old=p["id"].toString();property(p,"id",replacement.identifier);auto maps=bindings().clone();if(auto* obj=maps.getDynamicObject())for(auto& field:obj->getProperties())if(field.value["portId"].toString()==old)field.value.getDynamicObject()->setProperty("portId",replacement.identifier);property(prefs.data,"mappings",maps);changed=true;}}}
        auto maps=bindings().clone();if(auto* object=maps.getDynamicObject())for(auto& pair:object->getProperties())if(pair.value["type"].toString().startsWith("midi-")){auto resolved=resolvedMidiPort(pair.value,devices);if(resolved!=pair.value["portId"].toString()){pair.value.getDynamicObject()->setProperty("portId",resolved);changed=true;}}if(changed){property(prefs.data,"mappings",maps);previous.clear();}
        if(changed){property(prefs.data,"midiPorts",list);save();}
        StringArray active;for(auto& d:devices)for(auto& p:*list.getArray())if(p["id"].toString()==d.identifier&&bool(p["enabled"]))active.add(d.identifier);
        for(auto it=inputs.begin();it!=inputs.end();)if(!active.contains(it->first))it=inputs.erase(it);else++it;
        for(auto& id:active)if(!inputs.count(id)){auto input=MidiInput::openDevice(id,this);if(input){input->start();inputs[id]=std::move(input);}}
    }
    void timerCallback()override{refresh();}
    void handleIncomingMidiMessage(MidiInput* source,const MidiMessage& message)override{if(auto e=midiEvent(source->getIdentifier(),source->getName(),message)){auto shared=dispatch;MessageManager::callAsync([shared,event=*e]{if(shared->alive&&shared->callback)shared->callback(event);});}}
    ControlAction* action(const String& id){for(auto& a:actions)if(a.id==id)return &a;return nullptr;}
    void learn(String id,String filter,String mode){learning=id;typeFilter=filter;relativeMode=mode;if(onChanged)onChanged();}
    void erase(const String& id){previous.erase(id);auto map=bindings().clone();if(auto* o=map.getDynamicObject())o->removeProperty(Identifier(id));property(prefs.data,"mappings",map);save();}
    void receive(const MidiEvent& e){if(!allowed(e)||(choosingTarget&&learning.isEmpty()))return;
        if(learning.isNotEmpty()){
            if(typeFilter.isNotEmpty()&&typeFilter!=e.type)return;auto* target=action(learning);if(!target)return;
            auto binding=record({{"type",e.type},{"portId",e.portId},{"portName",e.portName},{"channel",e.channel}});if(e.type!="midi-pitch-bend")property(binding,e.type=="midi-note"?"note":"cc",e.number);if(target->continuous&&e.type=="midi-cc"&&relativeMode.isNotEmpty())property(binding,"mode",relativeMode);
            auto map=bindings().clone();if(auto* object=map.getDynamicObject()){StringArray duplicates;for(auto& pair:object->getProperties())if(bindingMatches(pair.value,e))duplicates.add(pair.name.toString());for(auto& name:duplicates)object->removeProperty(Identifier(name));object->setProperty(Identifier(learning),binding);}property(prefs.data,"mappings",map);learning.clear();previous.clear();save();return;
        }
        auto map=bindings();if(auto* object=map.getDynamicObject())for(auto& pair:object->getProperties())if(bindingMatches(pair.value,e))if(auto* target=action(pair.name.toString())){
            if(target->continuous&&target->set){auto set=target->set;auto current=target->current;if(auto value=controlValue(pair.value,e.value,current?current():0))set(*value);}
            else{auto old=previous[pair.name.toString()];previous[pair.name.toString()]=e.value;auto trigger=target->trigger;if(trigger&&(e.type=="midi-note"||(e.value>=64&&old<64)))trigger();}
        }
    }
    bool key(const KeyPress& key){if(choosingTarget&&learning.isEmpty())return false;auto code=keyboardCode(key);if(code.isEmpty())return false;
        if(learning.isNotEmpty()){auto* target=action(learning);if(!target||target->continuous||typeFilter.isNotEmpty())return false;auto map=bindings().clone();if(auto* object=map.getDynamicObject()){StringArray duplicates;for(auto& p:object->getProperties())if(p.value["type"].toString()=="key"&&p.value["code"].toString()==code)duplicates.add(p.name.toString());for(auto& name:duplicates)object->removeProperty(Identifier(name));}property(map,learning.toRawUTF8(),record({{"type","key"},{"code",code}}));property(prefs.data,"mappings",map);learning.clear();previous.clear();save();return true;}
        auto map=bindings();if(auto* object=map.getDynamicObject())for(auto& pair:object->getProperties())if(pair.value["type"].toString()=="key"&&pair.value["code"].toString()==code)if(auto* target=action(pair.name.toString()))if(target->trigger){auto trigger=target->trigger;trigger();return true;}return false;
    }
    void exportTo(const File& file){TemporaryFile temp(file);if(!temp.getFile().replaceWithText(JSON::toString(record({{"format","zlplay-control-mappings"},{"version",1},{"mappings",bindings()}})))||!temp.overwriteTargetFileWithTemporary())throw std::runtime_error("MAPPING_WRITE_FAILED");}
    void importFrom(const File& file){auto value=JSON::parse(file);if(value["format"].toString()!="zlplay-control-mappings"||!value["mappings"].isObject())throw std::runtime_error("INVALID_MAPPINGS");auto clean=record({});auto devices=MidiInput::getAvailableDevices();for(auto& p:value["mappings"].getDynamicObject()->getProperties()){auto b=p.value.clone();auto type=b["type"].toString();if(type.startsWith("midi-"))property(b,"portId",resolvedMidiPort(b,devices));if(type=="key"||((type=="midi-note"||type=="midi-cc"||type=="midi-pitch-bend")&&b["portId"].toString().isNotEmpty()&&int(b["channel"])>=0&&int(b["channel"])<16))property(clean,p.name.toString().toRawUTF8(),b.clone());}property(prefs.data,"mappings",clean);save();}
};
}

#pragma once
#include "EditorShell.h"
#include <thread>
namespace nativeui {
class RemoteBridge final:public Component,private Timer {
    ChildProcess process;
    StreamingSocket socket;
    std::thread reader;
    std::atomic<bool> ending{false},connected{false};
    int serial=0;uint64 epoch=0;
    struct Pending{var message;double expires;std::function<void(var,String)> callback;};
    std::map<int,Pending> requests;
    bool sent=false,testLoopback=false;
public:
    bool enabled=false;
    std::function<var(const var&)> onCommand;
    std::function<void()> onStopped;
    std::function<void(double,double)> onProgress;
    std::function<void(double)> onAnalysisProgress;
    explicit RemoteBridge(bool loopback=false):testLoopback(loopback){}
    ~RemoteBridge()override{shutdown();}
    void write(var message){auto line=JSON::toString(message,true)+"\n";if(!connected||socket.write(line.toRawUTF8(),int(line.getNumBytesAsUTF8()))!=int(line.getNumBytesAsUTF8()))throw std::runtime_error("REMOTE_CONNECTION_CLOSED");}
    void launch(){
        if(process.isRunning())return;shutdown();ending=false;auto directory=File::getSpecialLocation(File::currentExecutableFile).getParentDirectory().getChildFile("runtime");auto runtime=directory.getChildFile(
#if JUCE_WINDOWS
        "node.exe"
#else
        "node"
#endif
        ),script=directory.getChildFile("remote-helper.cjs");if(!runtime.existsAsFile()||!script.existsAsFile())throw std::runtime_error(tr("O runtime do controle remoto não está instalado.","The remote-control runtime is not installed.","El runtime del control remoto no está instalado.").toStdString());
        StringArray arguments{runtime.getFullPathName(),script.getFullPathName(),"--native-socket"};if(testLoopback)arguments.add("--loopback");if(!process.start(arguments,ChildProcess::wantStdOut))throw std::runtime_error("REMOTE_START_FAILED");auto safe=Component::SafePointer<RemoteBridge>(this);auto current=epoch;
        reader=std::thread([this,safe,current]{String hello;char block[8192];while(!ending&&process.isRunning()&&!hello.containsChar('\n')&&hello.length()<8192){int read=process.readProcessOutput(block,1);if(read>0)hello+=String::fromUTF8(block,read);else Thread::sleep(10);}auto identity=JSON::parse(hello.upToFirstOccurrenceOf("\n",false,false));int port=int(identity["port"]);if(ending||identity["event"].toString()!="bridge"||port<1||port>65535||!socket.connect("127.0.0.1",port,3000)){MessageManager::callAsync([safe,current]{if(safe&&safe->epoch==current)safe->failed();});return;}connected=true;auto auth=JSON::toString(record({{"op","hello"},{"nonce",identity["nonce"]}}),true)+"\n";socket.write(auth.toRawUTF8(),int(auth.getNumBytesAsUTF8()));std::string buffer;while(!ending&&process.isRunning()){int ready=socket.waitUntilReady(true,200);if(ready<0)break;if(!ready)continue;int read=socket.read(block,int(sizeof(block)),false);if(read<=0)break;buffer.append(block,size_t(read));if(buffer.size()>2*1024*1024)break;size_t at;while((at=buffer.find('\n'))!=std::string::npos){auto message=JSON::parse(String::fromUTF8(buffer.data(),int(at)));buffer.erase(0,at+1);MessageManager::callAsync([safe,current,message]{if(safe&&safe->epoch==current)safe->receive(message);});}}connected=false;if(!ending)MessageManager::callAsync([safe,current]{if(safe&&safe->epoch==current)safe->failed();});});startTimer(200);
    }
    void request(String operation,std::function<void(var,String)> callback,var payload={},double timeout=12000){try{launch();int id=++serial;auto message=editableObject(payload);property(message,"id",id);property(message,"op",operation);requests.emplace(id,Pending{message,Time::getMillisecondCounterHiRes()+timeout,std::move(callback)});if(connected&&sent)write(requests.at(id).message);}catch(const std::exception& e){if(callback)callback({},String::fromUTF8(e.what()));}}
    void publish(var state){if(enabled&&connected){try{write(record({{"op","publish"},{"state",state}}));}catch(...){failed();}}}
    void receive(var message){if(message["event"].toString()=="analysisProgress"){if(onAnalysisProgress)onAnalysisProgress(double(message["percent"]));return;}if(message["event"].toString()=="speechProgress"){if(onProgress)onProgress(double(message["percent"]),number(message,"throughTime"));return;}if(message["event"].toString()=="ready"){sent=true;for(auto& item:requests)write(item.second.message);return;}if(message["event"].toString()=="command"){var answer=record({{"op","answer"},{"token",message["token"]}});try{if(!onCommand)throw std::runtime_error("REMOTE_UNAVAILABLE");property(answer,"state",onCommand(message["command"]));}catch(...){property(answer,"error",true);}try{write(answer);}catch(...){failed();}return;}int id=int(message["id"]);auto it=requests.find(id);if(it==requests.end())return;auto callback=std::move(it->second.callback);requests.erase(it);auto result=message["result"];if(bool(message["ok"])&&result.isObject()&&result.hasProperty("enabled"))enabled=bool(result["enabled"]);if(callback)callback(result,bool(message["ok"])?String():message["error"].toString());}
    void failed(){enabled=false;connected=false;auto pending=std::move(requests);requests.clear();for(auto& request:pending)if(request.second.callback)request.second.callback({},tr("Controle remoto desconectado.","Remote control disconnected.","Control remoto desconectado."));if(onStopped)onStopped();}
    void shutdown(){++epoch;stopTimer();ending=true;if(connected&&process.isRunning()){auto close=String("{\"op\":\"close\"}\n");socket.write(close.toRawUTF8(),int(close.getNumBytesAsUTF8()));process.waitForProcessToFinish(1200);}connected=false;enabled=false;sent=false;socket.close();if(process.isRunning())process.kill();if(reader.joinable())reader.join();requests.clear();}
    void timerCallback()override{auto now=Time::getMillisecondCounterHiRes();std::vector<std::function<void(var,String)>> expired;for(auto it=requests.begin();it!=requests.end();)if(now>it->second.expires){expired.push_back(std::move(it->second.callback));it=requests.erase(it);}else ++it;for(auto& callback:expired)if(callback)callback({},tr("O controle remoto demorou para responder.","Remote control timed out.","El control remoto tardó en responder."));}
};
class RemoteView final:public Component,private Timer {
    RemoteBridge& bridge;
    Label title,help,status;
    TextButton generate,off;
    var qr;
public:
    std::function<void()> onStarted;
    explicit RemoteView(RemoteBridge& b):bridge(b),generate(tr("Gerar QR de conexão","Generate connection QR","Generar QR de conexión")),off(tr("Desconectar","Disconnect","Desconectar")){
        for(auto* c:std::vector<Component*>{&title,&help,&status,&generate,&off})addAndMakeVisible(c);title.setText(tr("Controle remoto","Remote control","Control remoto"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));help.setText(tr("Use a aba Controle remoto no celular ou tablet conectado à mesma rede. O código expira em 10 minutos.","Open Remote control on a phone or tablet connected to the same network. The code expires in 10 minutes.","Abre Control remoto en un teléfono o tableta de la misma red. El código caduca en 10 minutos."),dontSendNotification);primaryButton(generate);generate.onClick=[this]{auto safe=Component::SafePointer<RemoteView>(this);generate.setEnabled(false);bridge.request("start",[safe](var result,String error){if(!safe)return;safe->generate.setEnabled(true);if(error.isNotEmpty()){safe->status.setText(error,dontSendNotification);return;}safe->qr=result["qr"].clone();safe->repaint();safe->renderStatus(result);if(safe->onStarted)safe->onStarted();});};off.onClick=[this]{bridge.shutdown();qr=var();status.setText(tr("Controle remoto desativado.","Remote control disabled.","Control remoto desactivado."),dontSendNotification);repaint();};setSize(620,650);startTimer(1500);
    }
    void renderStatus(var result){int devices=int(result["devices"]);status.setText(bool(result["enabled"])?tr("Conectados: ","Connected: ","Conectados: ")+String(devices):tr("Controle remoto desativado.","Remote control disabled.","Control remoto desactivado."),dontSendNotification);}
    void timerCallback()override{if(!bridge.enabled)return;bridge.request("status",[safe=Component::SafePointer<RemoteView>(this)](var result,String error){if(safe&&error.isEmpty())safe->renderStatus(result);});}
    void paint(Graphics& g)override{int size=int(qr["size"]);auto* data=qr["data"].getArray();if(size<1||size>177||!data||data->size()!=size*size)return;int scale=std::max(1,std::min(getWidth()-70,getHeight()-235)/(size+8)),left=(getWidth()-(size+8)*scale)/2,top=144;g.setColour(Colours::white);g.fillRect(left,top,(size+8)*scale,(size+8)*scale);g.setColour(Colours::black);for(int y=0;y<size;++y)for(int x=0;x<size;++x)if(int((*data)[y*size+x]))g.fillRect(left+(x+4)*scale,top+(y+4)*scale,scale,scale);}
    void resized()override{int w=getWidth(),h=getHeight();title.setBounds(24,14,w-48,38);help.setBounds(24,62,w-48,66);status.setBounds(24,h-103,w-48,31);generate.setBounds(24,h-59,w-210,38);off.setBounds(w-174,h-59,150,38);}
};
}

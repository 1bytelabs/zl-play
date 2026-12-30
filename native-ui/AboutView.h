#pragma once
#include "EditorShell.h"
#include "UpdateCheck.h"
#include "BinaryData.h"
#include "Session.h"
namespace nativeui {
// Mesmo desenho da aba Sobre de todos os programas ZL: programa, atualizações, três botões e rodapé.
class AboutView final:public Component {
    static constexpr juce::uint32 cardColour=0xff1b2736,lineColour=0xff2e3d50,textColour=0xffe6edf3,mutedColour=0xff8c9aab,accent=0xff8fa8f5,strong=0xff365cc5;
    static juce::Image picture(const String& filename){for(int i=0;i<BinaryData::namedResourceListSize;++i)if(filename==BinaryData::originalFilenames[i]){int bytes=0;auto* data=BinaryData::getNamedResource(BinaryData::namedResourceList[i],bytes);return ImageFileFormat::loadFrom(data,size_t(bytes));}return {};}
    static std::unique_ptr<Drawable> drawing(const String& filename){for(int i=0;i<BinaryData::namedResourceListSize;++i)if(filename==BinaryData::originalFilenames[i]){int bytes=0;auto* data=BinaryData::getNamedResource(BinaryData::namedResourceList[i],bytes);return Drawable::createFromImageData(data,size_t(bytes));}return {};}
    static void card(Graphics& g,juce::Rectangle<float> r,juce::Colour edgeColour){g.setColour(Colour(cardColour));g.fillRoundedRectangle(r,12);g.setColour(edgeColour);g.drawRoundedRectangle(r.reduced(.5f),12,1);}
    static void line(Graphics& g,const String& s,juce::Rectangle<int> r,float size,juce::Colour colour,bool bold=false){g.setColour(colour);g.setFont(FontOptions(size,bold?Font::bold:Font::plain));g.drawText(s,r,Justification::centredLeft,true);}
    static void icon(Graphics& g,juce::Rectangle<float> box,int kind,juce::Colour fill,juce::Colour ink){
        g.setColour(fill);g.fillRoundedRectangle(box,10);g.setColour(ink);auto c=box.getCentre();Path p;
        if(kind==0){p.addCentredArc(c.x,c.y,7.f,7.f,0,-1.9f,.9f,true);p.addCentredArc(c.x,c.y,7.f,7.f,0,1.25f,4.05f,true);p.startNewSubPath(c.x-7,c.y-7);p.lineTo(c.x-7,c.y-2);p.lineTo(c.x-2,c.y-2);p.startNewSubPath(c.x+7,c.y+7);p.lineTo(c.x+7,c.y+2);p.lineTo(c.x+2,c.y+2);}
        else if(kind==1){p.startNewSubPath(c.x,c.y+7);p.cubicTo(c.x-12,c.y-1,c.x-6,c.y-11,c.x,c.y-4);p.cubicTo(c.x+6,c.y-11,c.x+12,c.y-1,c.x,c.y+7);p.closeSubPath();}
        else{p.startNewSubPath(c.x-6,c.y-8);p.lineTo(c.x+2,c.y-8);p.lineTo(c.x+7,c.y-3);p.lineTo(c.x+7,c.y+8);p.lineTo(c.x-6,c.y+8);p.closeSubPath();p.startNewSubPath(c.x-3,c.y+1);p.lineTo(c.x+4,c.y+1);p.startNewSubPath(c.x-3,c.y+4.5f);p.lineTo(c.x+4,c.y+4.5f);}
        g.strokePath(p,PathStrokeType(1.7f,PathStrokeType::curved,PathStrokeType::rounded));
    }
    struct Tile final:Button{
        String title,subtitle;int kind;std::unique_ptr<Drawable> logo;
        Tile(String t,String s,int k,std::unique_ptr<Drawable> image={}):Button(t),title(t),subtitle(s),kind(k),logo(std::move(image)){setMouseCursor(MouseCursor::PointingHandCursor);}
        void paintButton(Graphics& g,bool over,bool down)override{auto r=getLocalBounds().toFloat();card(g,r,Colour(kind==1||over||down||hasKeyboardFocus(false)?accent:lineColour));juce::Rectangle<float> box(12.f,(r.getHeight()-36)/2,36.f,36.f);
            if(logo)logo->drawWithin(g,box.reduced(2),RectanglePlacement::centred,1);else icon(g,box,kind,kind==1?Colour(strong):Colour(accent).withAlpha(.18f),kind==1?Colours::white:Colour(accent));
            line(g,title,{58,getHeight()/2-17,getWidth()-62,18},13.f,Colour(textColour),true);line(g,subtitle,{58,getHeight()/2+2,getWidth()-62,16},11.f,Colour(mutedColour));}
    };
    struct Switch final:Button{
        Switch():Button("checkUpdates"){setClickingTogglesState(true);setMouseCursor(MouseCursor::PointingHandCursor);}
        void paintButton(Graphics& g,bool,bool)override{auto r=getLocalBounds().toFloat().withSizeKeepingCentre(34,19);g.setColour(Colour(getToggleState()?strong:lineColour));g.fillRoundedRectangle(r,9.5f);g.setColour(Colours::white);g.fillEllipse(getToggleState()?r.getRight()-16:r.getX()+3,r.getY()+3,13,13);}
    };
    Preferences& preferences;TextButton updateButton,sources;Switch autoCheck;Tile site,support,licences;Label legalHelp;ComboBox document;TextEditor text;
    Array<File> files;Image logo,labsImage;std::unique_ptr<Drawable> labs;String updateTitle,updateText;bool expanded=false;
    void idle(){updateTitle=tr("Atualizações","Updates","Actualizaciones");updateText=tr("Você está usando a versão ","You are using version ","Estás usando la versión ")+JUCEApplication::getInstance()->getApplicationVersion()+".";}
    void toggleLicences(){expanded=!expanded;if(auto* window=dynamic_cast<DialogWindow*>(getTopLevelComponent())){auto* display=Desktop::getInstance().getDisplays().getDisplayForRect(window->getBounds());int height=expanded?760:470;if(display)height=std::min(height,display->userArea.getHeight()-60);window->setContentComponentSize(getWidth(),height);}else setSize(getWidth(),expanded?760:470);resized();repaint();}
public:
    // Busca e download rodam fora da tela; o resultado volta pela fila de mensagens.
    struct Worker final:juce::Thread{Worker():juce::Thread("zlplay-update"){}std::function<void(Worker&)> task;void run()override{if(task)task(*this);}~Worker()override{stopThread(12000);}};
    UpdateInfo found;Worker worker;
    void status(const String& title_,const String& text_,const String& button,bool enabled=true){updateTitle=title_;updateText=text_;updateButton.setButtonText(button);updateButton.setEnabled(enabled);repaint();}
    String searchLabel()const{return tr("Procurar atualização","Check for updates","Buscar actualización");}
    static void postProgress(juce::Component::SafePointer<AboutView> safe,int percent){juce::MessageManager::callAsync([safe,percent]{if(safe!=nullptr&&percent>=0){safe->updateText=juce::String(percent)+"%";safe->repaint();}});}
    static void postFinished(juce::Component::SafePointer<AboutView> safe,juce::File file){juce::MessageManager::callAsync([safe,file]{if(safe!=nullptr)safe->askToInstall(file);});}
    void download(){
        if(worker.isThreadRunning())return;
        status(tr("Baixando a versão ","Downloading version ","Descargando la versión ")+found.version,tr("Não feche esta janela.","Do not close this window.","No cierres esta ventana."),tr("Baixando…","Downloading…","Descargando…"),false);
        auto safe=Component::SafePointer<AboutView>(this);const auto info=found;
        worker.task=[safe,info](Worker& thread){
            int shown=-1;
            std::function<bool(int)> keepGoing=[&thread,&shown,safe](int percent){
                if(percent!=shown){shown=percent;postProgress(safe,percent);}
                return !thread.threadShouldExit();};
            auto file=downloadInstaller(info,juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("ZLPlay-atualizacao"),keepGoing);
            if(!thread.threadShouldExit())postFinished(safe,file);
        };
        worker.startThread();
    }
    void askToInstall(const File& file){
        if(!file.existsAsFile()){status(tr("Não foi possível baixar","Download failed","No se pudo descargar"),tr("Verifique a internet e tente de novo.","Check your internet connection and try again.","Verifica tu conexión e inténtalo de nuevo."),tr("Atualizar agora","Update now","Actualizar ahora"));return;}
        status(tr("Versão baixada: ","Version downloaded: ","Versión descargada: ")+found.version,tr("O ZL Play fecha para instalar.","ZL Play closes to install.","ZL Play se cierra para instalar."),tr("Instalar","Install","Instalar"));
        ready=file;
        AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon,tr("Instalar atualização","Install update","Instalar actualización"),
            tr("Instalar a versão ","Install version ","¿Instalar la versión ")+found.version+tr(" agora? O ZL Play será fechado."," now? ZL Play will close."," ahora? ZL Play se cerrará."),
            tr("Instalar","Install","Instalar"),tr("Depois","Later","Después"),this,
            ModalCallbackFunction::create([safe=Component::SafePointer<AboutView>(this)](int yes){if(safe&&yes&&safe->onInstall)safe->onInstall(safe->ready);}));
    }
    File ready;
    void pressed(){if(ready.existsAsFile())askToInstall(ready);else if(found.newer)download();else search();}
public:
    std::function<void(juce::File)> onInstall;
    void search(){
        if(worker.isThreadRunning())return;
        status(tr("Procurando…","Checking…","Buscando…"),{},searchLabel(),false);
        auto safe=Component::SafePointer<AboutView>(this);const auto current=JUCEApplication::getInstance()->getApplicationVersion();
        worker.task=[safe,current](Worker&){auto info=fetchRelease(updateAddress,current,updateDownloads);MessageManager::callAsync([safe,info]{if(safe)safe->showResult(info);});};
        worker.startThread();
    }
    void showResult(const UpdateInfo& info){
        found=info;ready=File();
        if(!info.ok)status(tr("Não foi possível procurar agora","Could not check right now","No fue posible buscar ahora"),tr("Verifique a internet e tente de novo.","Check your internet connection and try again.","Verifica tu conexión e inténtalo de nuevo."),searchLabel());
        else if(info.newer)status(tr("Versão nova disponível: ","New version available: ","Nueva versión disponible: ")+info.version,info.notes,tr("Atualizar agora","Update now","Actualizar ahora"));
        else status(tr("Você está na versão mais recente","You are on the latest version","Tienes la versión más reciente"),tr("Versão ","Version ","Versión ")+JUCEApplication::getInstance()->getApplicationVersion(),searchLabel());
    }
    explicit AboutView(Preferences& p):preferences(p),sources(tr("Abrir pasta das licenças e fontes","Open licenses and source folder","Abrir carpeta de licencias y fuentes")),
        site("Site","1bytelabs.com.br",0,drawing("1byte-labs.svg")),support(tr("Apoiar o projeto","Support the project","Apoyar el proyecto"),tr("Contribua pelo LivePix","Contribute via LivePix","Contribuye por LivePix"),1),licences(tr("Licenças","Licenses","Licencias"),tr("Componentes usados","Components used","Componentes usados"),2){
        logo=picture("zlplay-logo.png");labs=drawing("1byte-labs.svg");idle();
        for(auto* c:std::vector<Component*>{&updateButton,&autoCheck,&site,&support,&licences,&legalHelp,&document,&text,&sources})addAndMakeVisible(c);
        updateButton.setButtonText(tr("Procurar atualização","Check for updates","Buscar actualización"));updateButton.onClick=[this]{pressed();};support.onClick=[]{URL("https://livepix.gg/1bytelabs").launchInDefaultBrowser();};
        autoCheck.setTitle(tr("Procurar ao abrir o programa","Check when the program opens","Buscar al abrir el programa"));autoCheck.setToggleState(!preferences.data.hasProperty("checkUpdates")||bool(preferences.data["checkUpdates"]),dontSendNotification);
        autoCheck.onClick=[this]{property(preferences.data,"checkUpdates",autoCheck.getToggleState());try{preferences.save();}catch(const std::exception&){}};
        site.onClick=[]{URL("https://1bytelabs.com.br/").launchInDefaultBrowser();};licences.onClick=[this]{toggleLicences();};
        legalHelp.setText(tr("ZL Play · AGPLv3. Textos originais e fontes correspondentes incluídos no pacote.","ZL Play · AGPLv3. Original texts and corresponding source are included in the package.","ZL Play · AGPLv3. Textos originales y fuentes correspondientes incluidos en el paquete."),dontSendNotification);legalHelp.setColour(Label::textColourId,Colour(mutedColour));
        text.setMultiLine(true);text.setReadOnly(true);text.setScrollbarsShown(true);text.setCaretVisible(false);
        auto directory=File::getSpecialLocation(File::currentExecutableFile).getParentDirectory().getChildFile("licenses");files=directory.findChildFiles(File::findFiles,false,"*.txt;*.md");files.sort();for(int i=0;i<files.size();++i)document.addItem(files[i].getFileName(),i+1);
        document.onChange=[this]{int i=document.getSelectedItemIndex();if(isPositiveAndBelow(i,files.size())&&files[i].getSize()<=2*1024*1024)text.setText(files[i].loadFileAsString(),false);};int selected=0;for(int i=0;i<files.size();++i)if(files[i].getFileName()=="ZLPlay-AGPL-3.0.txt")selected=i;if(!files.isEmpty())document.setSelectedItemIndex(selected,sendNotificationSync);else text.setText(tr("As licenças estarão disponíveis no instalador. No código-fonte, consulte LICENSE e THIRD_PARTY_NOTICES.md.","Licenses will be available in the installer. In the source tree, see LICENSE and THIRD_PARTY_NOTICES.md.","Las licencias estarán disponibles en el instalador. En el código fuente, consulta LICENSE y THIRD_PARTY_NOTICES.md."),false);
        sources.onClick=[directory]{if(directory.isDirectory())directory.revealToUser();};setSize(660,470);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff16202c));const int w=getWidth();
        juce::Rectangle<float> hero(22,20,float(w-44),124);card(g,hero,Colour(lineColour));
        {Graphics::ScopedSaveState state(g);Path clip;clip.addRoundedRectangle(hero.reduced(1),13);g.reduceClipRegion(clip);g.setGradientFill(ColourGradient(Colour(strong).withAlpha(.45f),hero.getX(),hero.getY(),Colour(strong).withAlpha(0.f),hero.getX()+hero.getWidth()*.65f,hero.getY(),true));g.fillRect(hero);}
        g.setImageResamplingQuality(Graphics::highResamplingQuality);if(logo.isValid())g.drawImage(logo,juce::Rectangle<float>(40,38,88,88));
        AttributedString name;auto font=Font(FontOptions(30.f,Font::bold));name.append("ZL ",font,Colour(textColour));name.append("Play",font,Colour(accent));name.setJustification(Justification::centredLeft);name.draw(g,{144,44,170,40});
        const int after=144+GlyphArrangement::getStringWidthInt(font,"ZL Play")+10;juce::Rectangle<int> badge(after,54,100,21);g.setColour(Colour(0x44000000));g.fillRoundedRectangle(badge.toFloat(),10.5f);g.setColour(Colour(lineColour));g.drawRoundedRectangle(badge.toFloat(),10.5f,1);g.setColour(Colour(mutedColour));g.setFont(FontOptions(11.f,Font::bold));g.drawText(tr("Versão ","Version ","Versión ")+JUCEApplication::getInstance()->getApplicationVersion(),badge,Justification::centred);
        line(g,tr("Suas multitracks prontas para o palco.","Your multitracks, ready for the stage.","Tus multitracks listas para el escenario."),{144,90,w-180,22},13.f,Colour(mutedColour));
        card(g,{22,160,float(w-44),128},Colour(lineColour));icon(g,{36,174,36,36},0,Colour(accent).withAlpha(.18f),Colour(accent));
        line(g,updateTitle,{84,174,w-292,18},13.f,Colour(textColour),true);g.setColour(Colour(mutedColour));g.setFont(FontOptions(11.5f));g.drawFittedText(updateText,{84,193,w-292,28},Justification::topLeft,2);
        g.setColour(Colour(lineColour));g.fillRect(23,230,w-46,1);
        line(g,tr("Procurar ao abrir o programa","Check when the program opens","Buscar al abrir el programa"),{36,240,w-130,18},13.f,Colour(textColour));
        line(g,tr("Só avisa; nada é instalado sem você mandar.","It only notifies; nothing is installed without your say.","Solo avisa; no se instala nada sin tu permiso."),{36,259,w-130,16},11.5f,Colour(mutedColour));
        const String foot=tr("Um produto 1Byte Labs","A 1Byte Labs product","Un producto 1Byte Labs");g.setFont(FontOptions(11.5f));const int fw=GlyphArrangement::getStringWidthInt(g.getCurrentFont(),foot),fx=(w-fw-23)/2;
        if(labs)labs->drawWithin(g,juce::Rectangle<float>(float(fx),378,16,16),RectanglePlacement::centred,1);g.setColour(Colour(mutedColour));g.drawText(foot,fx+23,376,fw+4,20,Justification::centredLeft);
    }
    void resized()override{
        const int w=getWidth(),h=getHeight();updateButton.setBounds(w-22-14-170,176,170,32);autoCheck.setBounds(w-22-14-40,244,40,26);
        const int tile=(w-44-20)/3;site.setBounds(22,300,tile,62);support.setBounds(32+tile,300,tile,62);licences.setBounds(42+tile*2,300,w-64-tile*2,62);
        for(auto* c:std::vector<Component*>{&legalHelp,&document,&text,&sources})c->setVisible(expanded);
        legalHelp.setBounds(22,406,w-44,34);document.setBounds(22,444,w-44,34);text.setBounds(22,486,w-44,std::max(40,h-546));sources.setBounds(22,h-50,w-44,34);
    }
};
}

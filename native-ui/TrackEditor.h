#pragma once
#include "PointerInput.h"
#include "Editing.h"
#include "EqView.h"
#include "Alignment.h"
#include "UiPalette.h"
#include <thread>
namespace nativeui {
class EditorPlayhead final:public Component {
public:
    bool primaryDrag=false;
    std::function<void(float)> onMove;std::function<void()> onBegin,onEnd;
    EditorPlayhead(){setInterceptsMouseClicks(true,false);setMouseCursor(MouseCursor::LeftRightResizeCursor);}
    void mouseDown(const MouseEvent& e)override{if(!primaryPointer(e))return;primaryDrag=true;if(onBegin)onBegin();if(onMove)onMove(e.getEventRelativeTo(getParentComponent()).position.x);}
    void mouseDrag(const MouseEvent& e)override{if(!primaryDrag||!primaryPointer(e))return;if(onMove)onMove(e.getEventRelativeTo(getParentComponent()).position.x);}
    void mouseUp(const MouseEvent& e)override{if(secondaryPointer(e)||!primaryDrag)return;primaryDrag=false;if(onEnd)onEnd();}
    bool hitTest(int px,int py)override{return py>=0&&py<getHeight()&&px>=4&&px<=13;}
    void paint(Graphics& g)override{g.setColour(Colours::white);g.fillRect(8,0,2,getHeight());g.fillEllipse(5.f,0.f,8.f,8.f);}
};
class TrackCanvas final:public Component {
    Project& project;
    EditorPlayhead head;
    std::map<String,std::vector<float>> peaks;
    std::thread reader;
    std::atomic<bool> cancelled{false};
    Item dragItem;
    String dragId;
    std::map<String,double> dragPositions;
    Point<float> origin;
    enum Gesture {idle,cursor,move,trimStart,trimEnd} gesture=idle;
    bool started=false;
    double playhead=0;
public:
    static constexpr int rowHeight=90,rulerHeight=27;
    bool magnetic=true;
    String filterRole;double recognitionThrough=-1;
    void setRecognitionProgress(double through){recognitionThrough=through<0?-1:jlimit(0.,project.duration,through);repaint();}
    std::function<void()> onPeaks;
    std::vector<size_t> visibleTracks()const{std::vector<size_t> result;for(size_t i=0;i<project.tracks.size();++i)if(filterRole.isEmpty()||project.tracks[i].special==filterRole)result.push_back(i);return result;}
    void paintOverview(Graphics& g,juce::Rectangle<int> box){auto visible=g.getClipBounds().getIntersection(box);g.setColour(Colour(0xff75adca));for(int px=visible.getX();px<visible.getRight();px+=2){double at=time(float(px));float height=0;for(auto& track:project.tracks)if(track.special.isEmpty())for(auto& clip:track.items){if(clip.muted||clip.missing||at<clip.position||at>clip.position+clip.length||clip.sourceDuration<=0)continue;auto found=peaks.find(clip.file.getFullPathName());if(found==peaks.end())continue;int bin=jlimit(0,2047,int((clip.offset+(at-clip.position)*clip.rate)/clip.sourceDuration*2048));height=std::max(height,found->second[size_t(bin)]);}height=std::sqrt(height)*box.getHeight()*.43f;g.fillRect(float(px),box.getCentreY()-height,1.f,height*2);}}

    std::set<String> selected;String selectionAnchor;
    std::function<void(double)> onSeek;
    std::function<void(float,float,bool)> onWheel;
    std::function<void()> onBegin,onEnd,onSelection,onSeekEnd;
    bool scrubbing=false;
    explicit TrackCanvas(Project& source):project(source){setOpaque(true);setWantsKeyboardFocus(true);addAndMakeVisible(head);setMouseCursor(MouseCursor::NormalCursor);head.setMouseCursor(MouseCursor::LeftRightResizeCursor);head.onBegin=[this]{scrubbing=true;gesture=cursor;};head.onMove=[this](float px){if(onSeek)onSeek(snapTime(project,time(px),magnetic));};head.onEnd=[this]{scrubbing=false;gesture=idle;if(onSeekEnd)onSeekEnd();};}
    ~TrackCanvas()override{cancelled=true;if(reader.joinable())reader.join();}
    double time(float x)const{return jlimit(0.,project.duration,double(x)/std::max(1,getWidth())*project.duration);}
    float x(double t)const{return float(t/std::max(.001,project.duration)*getWidth());}
    Item* item(const String& id){for(auto& track:project.tracks)for(auto& clip:track.items)if(clip.id==id)return &clip;return nullptr;}
    void setPosition(double at){playhead=at;int px=roundToInt(x(at));if(head.getX()!=px-8||head.getHeight()!=getHeight())head.setBounds(px-8,0,18,getHeight());}
    void resized()override{setPosition(playhead);}
    void preparePeaks(){
        cancelled=true;if(reader.joinable())reader.join();cancelled=false;auto copy=project;auto safe=Component::SafePointer<TrackCanvas>(this);
        reader=std::thread([this,safe,copy]{std::map<String,std::vector<float>> result;AudioFormatManager formats;registerZLPlayFormats(formats);for(auto& track:copy.tracks)for(auto& clip:track.items){if(cancelled)return;auto name=clip.file.getFullPathName();if(result.count(name))continue;std::unique_ptr<AudioFormatReader> input(formats.createReaderFor(clip.file));if(!input)continue;auto& values=result[name];values.assign(2048,0);AudioBuffer<float> block(2,16384);for(int64 at=0;at<input->lengthInSamples;at+=block.getNumSamples()){if(cancelled)return;int count=int(std::min<int64>(block.getNumSamples(),input->lengthInSamples-at));input->read(&block,0,count,at,true,true);for(int i=0;i<count;i+=4){auto bin=std::min(size_t(2047),size_t(double(at+i)/input->lengthInSamples*2048));values[bin]=std::max(values[bin],std::max(std::abs(block.getSample(0,i)),std::abs(block.getSample(1,i))));}}}MessageManager::callAsync([safe,result=std::move(result)]()mutable{if(safe){safe->peaks=std::move(result);safe->repaint();if(safe->onPeaks)safe->onPeaks();}});});
    }
    void paint(Graphics& g)override{
        g.fillAll(ui::canvas);auto visible=g.getClipBounds();float lastLabel=-100;auto points=project.tempoPoints();auto lines=beatGrid(points,project.barBeats(),time(float(visible.getX())),time(float(visible.getRight())),4*project.duration/std::max(1,getWidth()));
        for(auto& line:lines){int px=roundToInt(x(line.time));g.setColour(line.major?Colour(0xff35445b):Colour(0xff253248));if(filterRole!="guide")g.drawVerticalLine(px,rulerHeight,float(getHeight()));if(line.major&&px-lastLabel>=42){g.setFont(FontOptions(11.f));g.setColour(Colour(0xffa6b6cb));g.drawText(String(line.bar),px+4,3,48,20,Justification::left);lastLabel=float(px);}}
        auto visibleRows=visibleTracks();for(size_t row=0;row<visibleRows.size();++row){int top=rulerHeight+int(row)*rowHeight;if(top>visible.getBottom()||top+rowHeight<visible.getY())continue;g.setColour(Colour(0xff243248));if(filterRole!="guide")g.drawHorizontalLine(top,0,float(getWidth()));auto& track=project.tracks[visibleRows[row]];
            for(auto& clip:track.items){float left=x(clip.position),width=std::max(2.f,x(clip.length));juce::Rectangle<float> box(left,float(top+6),width,float(rowHeight-12));if(!box.intersects(visible.toFloat()))continue;bool active=selected.count(clip.id)>0;auto colour=track.special=="guide"?Colour(0xff643f99):track.special=="click"?Colour(0xff245e88):Colour(0xff20425e);if(clip.missing)colour=Colour(0xff834a58);if(clip.muted)colour=colour.darker(.6f);g.setColour(colour.withAlpha(.65f));g.fillRoundedRectangle(box,5);g.setColour(active?Colour(0xffc2a0ff):colour.brighter(.4f));g.drawRoundedRectangle(box,5,active?2.f:1.f);
                Graphics::ScopedSaveState clipped(g);if(filterRole=="guide"){Path shape;shape.addRoundedRectangle(box.reduced(1),4);g.reduceClipRegion(shape);for(auto& line:lines){g.setColour(line.major?Colour(0xff35445b):Colour(0xff253248));g.drawVerticalLine(roundToInt(x(line.time)),box.getY(),box.getBottom());}}
                auto found=peaks.find(clip.file.getFullPathName());if(found!=peaks.end()&&clip.sourceDuration>0){g.setColour(ui::wave.withAlpha(clip.muted?.3f:.92f));int begin=std::max(visible.getX(),roundToInt(left)+2),end=std::min(visible.getRight(),roundToInt(left+width)-2);for(int px=begin;px<end;px+=2){double source=clip.offset+(time(float(px))-clip.position)*clip.rate;int bin=jlimit(0,2047,int(source/clip.sourceDuration*2048));float height=std::sqrt(found->second[size_t(bin)])*(rowHeight-26)*.45f;g.fillRect(float(px),top+rowHeight*.5f-height,1.f,height*2);}}
                if(active){g.setColour(Colour(0xffd5b9ff));g.fillRoundedRectangle(left+1,top+rowHeight*.5f-12,5,24,2);g.fillRoundedRectangle(left+width-6,top+rowHeight*.5f-12,5,24,2);}
            if(filterRole=="guide"&&recognitionThrough>=0){float right=x(recognitionThrough);g.setColour(Colour(0xff46dbe2).withAlpha(.18f));g.fillRect(0.f,float(top+1),right,float(rowHeight-2));g.setColour(Colour(0xff72e6eb));g.drawVerticalLine(roundToInt(right),float(top+1),float(top+rowHeight-1));}
            }

        }
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel)override{if(onWheel)onWheel(e.position.x,std::abs(wheel.deltaX)>std::abs(wheel.deltaY)?wheel.deltaX:wheel.deltaY,e.mods.isShiftDown());else Component::mouseWheelMove(e,wheel);}
    bool overClipEdge(Point<float> point)const{if(point.y<rulerHeight)return false;auto rows=visibleTracks();int row=int((point.y-rulerHeight)/rowHeight);if(!isPositiveAndBelow(row,int(rows.size())))return false;for(auto it=project.tracks[rows[size_t(row)]].items.rbegin();it!=project.tracks[rows[size_t(row)]].items.rend();++it){if(it->missing)continue;if(std::abs(point.x-x(it->position))<9||std::abs(point.x-x(it->position+it->length))<9)return true;}return false;}
    void mouseMove(const MouseEvent& e)override{setMouseCursor(overClipEdge(e.position)?MouseCursor::LeftRightResizeCursor:MouseCursor::NormalCursor);}
    void mouseExit(const MouseEvent&)override{setMouseCursor(MouseCursor::NormalCursor);}
    void clearSelection(){if(selected.empty())return;selected.clear();selectionAnchor.clear();repaint();if(onSelection)onSelection();}
    void mouseDown(const MouseEvent& e)override{
        if(!primaryPointer(e))return;grabKeyboardFocus();origin=e.position;started=false;scrubbing=false;gesture=idle;dragId.clear();dragPositions.clear();
        if(e.position.y>=0&&e.position.y<rulerHeight){gesture=cursor;scrubbing=true;if(onSeek)onSeek(snapTime(project,time(e.position.x),magnetic));return;}
        int row=int((e.position.y-rulerHeight)/rowHeight);auto visibleRows=visibleTracks();
        if(isPositiveAndBelow(row,int(visibleRows.size()))){auto& clips=project.tracks[visibleRows[size_t(row)]].items;for(auto it=clips.rbegin();it!=clips.rend();++it)if(e.position.x>=x(it->position)&&e.position.x<=x(it->position+it->length)){
            bool edge=std::abs(e.position.x-x(it->position))<9||std::abs(e.position.x-x(it->position+it->length))<9;
            if(e.mods.isShiftDown()&&!edge&&selectionAnchor.isNotEmpty()){StringArray order;for(auto index:visibleRows){std::vector<const Item*> sorted;for(auto& clip:project.tracks[index].items)sorted.push_back(&clip);std::stable_sort(sorted.begin(),sorted.end(),[](auto* a,auto* b){return a->position<b->position;});for(auto* clip:sorted)order.add(clip->id);}int first=order.indexOf(selectionAnchor),last=order.indexOf(it->id);if(first>=0&&last>=0){selected.clear();for(int i=std::min(first,last);i<=std::max(first,last);++i)selected.insert(order[i]);}}
            else{if(!e.mods.isCommandDown()&&!selected.count(it->id))selected.clear();if(e.mods.isCommandDown()&&selected.count(it->id))selected.erase(it->id);else selected.insert(it->id);selectionAnchor=it->id;}
            if(selected.count(it->id)){dragId=it->id;dragItem=*it;gesture=move;if(e.mods.isShiftDown()&&std::abs(e.position.x-x(it->position))<9)gesture=trimStart;else if(e.mods.isShiftDown()&&std::abs(e.position.x-x(it->position+it->length))<9)gesture=trimEnd;for(auto& t:project.tracks)for(auto& clip:t.items)if(selected.count(clip.id))dragPositions[clip.id]=clip.position;}
            if(onSelection)onSelection();repaint();return;
        }}
        clearSelection();
    }
    void mouseDrag(const MouseEvent& e)override{
        if(!primaryPointer(e))return;if(gesture==cursor){if(onSeek)onSeek(snapTime(project,time(e.position.x),magnetic));return;}if(gesture==idle||dragId.isEmpty()||e.position.getDistanceFrom(origin)<3)return;auto* clip=item(dragId);if(!clip||clip->missing)return;if(!started){if(onBegin)onBegin();started=true;}
        if(gesture==move){double raw=double(e.position.x-origin.x)/std::max(1,getWidth())*project.duration;double delta=snapTime(project,dragItem.position+raw,magnetic)-dragItem.position;for(auto& entry:dragPositions)delta=std::max(delta,-entry.second);for(auto& track:project.tracks)for(auto& selectedItem:track.items){auto found=dragPositions.find(selectedItem.id);if(found!=dragPositions.end())selectedItem.position=found->second+delta;}}
        else if(e.mods.isShiftDown())trimItem(*clip,dragItem,gesture==trimStart,snapTime(project,double(e.position.x)/std::max(1,getWidth())*project.duration,magnetic,false));repaint();
    }
    void mouseUp(const MouseEvent& e)override{if(secondaryPointer(e))return;scrubbing=false;if(started&&onEnd)onEnd();else if(gesture==cursor&&onSeekEnd)onSeekEnd();gesture=idle;started=false;dragPositions.clear();}

};
class TrackPitchControl final:public Component {
    TextButton down{"-"},up{"+"};Label value;double pitch=0;bool available=true;
public:
    std::function<void(double)> onChange;
    TrackPitchControl(){setComponentID("track-pitch");for(auto* c:std::vector<Component*>{&down,&value,&up})addAndMakeVisible(c);down.setComponentID("track-pitch-down");up.setComponentID("track-pitch-up");value.setComponentID("track-pitch-value");value.setJustificationType(Justification::centred);value.setFont(FontOptions(11.5f,Font::bold));value.setInterceptsMouseClicks(false,false);for(auto* b:{&down,&up})b->getProperties().set("inlinePitchButton",true);down.setTooltip(tr("Diminuir um semitom nesta track","Lower this track by one semitone","Bajar esta pista un semitono"));up.setTooltip(tr("Aumentar um semitom nesta track","Raise this track by one semitone","Subir esta pista un semitono"));down.onClick=[this]{if(available&&pitch>-24&&onChange)onChange(std::max(-24.,pitch-1));};up.onClick=[this]{if(available&&pitch<24&&onChange)onChange(std::min(24.,pitch+1));};}
    void sync(double next,bool enabled){pitch=next;available=enabled;auto amount=String(pitch,std::abs(pitch-std::round(pitch))<.00001?0:1);value.setText((pitch>0?String("+"):String())+amount+" ST",dontSendNotification);value.setColour(Label::textColourId,available?(std::abs(pitch)>.00001?ui::purple:ui::muted):ui::muted.withAlpha(.4f));down.setEnabled(available&&pitch>-24);up.setEnabled(available&&pitch<24);repaint();}
    void paint(Graphics& g)override{auto box=getLocalBounds().toFloat().reduced(.5f);g.setColour(ui::canvas);g.fillRoundedRectangle(box,5);g.setColour(available&&std::abs(pitch)>.00001?ui::purple:ui::edge);g.drawRoundedRectangle(box,5,1);g.setColour(ui::edge);g.drawVerticalLine(28,1,float(getHeight()-1));g.drawVerticalLine(getWidth()-28,1,float(getHeight()-1));}
    void resized()override{down.setBounds(1,1,27,getHeight()-2);up.setBounds(getWidth()-28,1,27,getHeight()-2);value.setBounds(28,0,getWidth()-56,getHeight());}
};
class TrackRow final:public Component {
    Label name;Slider volume;TextButton mute{"M"},solo{"S"},menu{"..."};TrackPitchControl pitch;
public:
    std::function<void(double,bool,bool)> onChange;
    std::function<void(double)> onPitchChange;
    std::function<void()> onMenu;std::function<void(float)> onWheel;
    void sync(const TrackState& state){name.setText(state.name,dontSendNotification);name.setTooltip(state.name);volume.setValue(Decibels::gainToDecibels(state.volume,-60.),dontSendNotification);mute.setToggleState(state.mute,dontSendNotification);solo.setToggleState(state.solo,dontSendNotification);pitch.sync(state.localPitch,state.special.isEmpty());}
    explicit TrackRow(const TrackState& state){for(auto* c:std::vector<Component*>{&name,&volume,&mute,&solo,&menu,&pitch})addAndMakeVisible(c);name.setComponentID("track-name");mute.setComponentID("track-mute");solo.setComponentID("track-solo");menu.setComponentID("track-menu");menu.onClick=[this]{if(onMenu)onMenu();};pitch.onChange=[this](double value){if(onPitchChange)onPitchChange(value);};name.setFont(FontOptions(13.f,Font::bold));volume.setRange(-60,Decibels::gainToDecibels(4.),.1);volume.setSliderStyle(Slider::LinearHorizontal);volume.setTextBoxStyle(Slider::TextBoxRight,true,50,23);volume.setScrollWheelEnabled(false);volume.setDoubleClickReturnValue(true,0);volume.setTextValueSuffix(" dB");mute.setClickingTogglesState(true);solo.setClickingTogglesState(true);sync(state);volume.onValueChange=mute.onClick=solo.onClick=[this]{if(onChange)onChange(Decibels::decibelsToGain(volume.getValue(),-60.),mute.getToggleState(),solo.getToggleState());};}
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel)override{if(onWheel)onWheel(wheel.deltaY);else Component::mouseWheelMove(e,wheel);}
    void paint(Graphics& g)override{g.fillAll(ui::trackHeader);g.setColour(ui::edge);g.drawHorizontalLine(getHeight()-1,0,float(getWidth()));}
    void resized()override{int right=getWidth()-118;name.setBounds(9,6,std::max(1,right-14),24);menu.setBounds(getWidth()-40,6,32,24);mute.setBounds(right,6,32,24);solo.setBounds(right+39,6,32,24);pitch.setBounds(right,34,110,23);volume.setBounds(7,60,getWidth()-14,25);}
};
class TrackEditor final:public AudioEditPanel,public FileDragAndDropTarget,private Timer {
    Project initial,working;
    EditHistory history;
    TrackCanvas canvas;
    class Scroller:public Viewport {public:std::function<void(int)> onScroll;void visibleAreaChanged(const juce::Rectangle<int>& area)override{if(onScroll)onScroll(area.getY());}};
    Scroller timeline;
    Scroller names;Component headers;OwnedArray<TrackRow> rows;
    Label title,hint,clock;
    TextButton play,stop,start,split,duplicate,erase,silence,eq,undo,redo,align,selectAll,zoomIn{"+"},zoomOut{"-"},accept,cancel;
    MagnetButton snap;
    ComboBox clickSource;
    TextButton addTracks;std::unique_ptr<FileChooser> chooser;
    Component::SafePointer<EditorWindow> eqWindow;
    bool dirty=false;double zoom=1;
    double position=0,rate=48000;
    double lastControlEdit=0;
public:
    std::function<void(const Project&)> onPreview,onAccept;
    std::function<void()> onDiscard,onPlay,onStop;
    std::function<void(double)> onSeek;
    std::function<double()> getPosition;
    std::function<var(const File&,double,double)> onEnvelope;
    TrackEditor(const Project& source,double sampleRate=48000):initial(editSnapshot(source)),working(editSnapshot(source)),canvas(working),rate(sampleRate),play("Play / Pause"),stop("Stop"),start(tr("Início","Start","Inicio")),split(tr("Dividir · S","Split · S","Dividir · S")),duplicate(tr("Duplicar","Duplicate","Duplicar")),erase(tr("Excluir","Delete","Eliminar")),silence(tr("Silenciar","Mute clip","Silenciar")),eq("EQ / Gain"),undo(tr("Desfazer","Undo","Deshacer")),redo(tr("Refazer","Redo","Rehacer")),align(tr("Alinhar pelo click","Align to click","Alinear con clic")),selectAll(tr("Selecionar todas","Select all","Seleccionar todas")),snap(tr("Ímã","Snap","Imán")),accept(tr("Aplicar alterações","Apply changes","Aplicar cambios")),cancel(tr("Cancelar","Cancel","Cancelar")){
        addMouseListener(this,true);addTracks.setButtonText(tr("Adicionar faixas","Add tracks","Añadir pistas"));addTracks.onClick=[this]{importTracks();};
        for(auto* c:std::vector<Component*>{&addTracks,&title,&hint,&clock,&timeline,&names,&play,&stop,&start,&split,&duplicate,&erase,&silence,&eq,&undo,&redo,&zoomIn,&zoomOut,&snap,&align,&selectAll,&clickSource,&accept,&cancel})addAndMakeVisible(c);
        title.setText(tr("Editor de faixas","Track editor","Editor de pistas"),dontSendNotification);title.setFont(FontOptions(22.f,Font::bold));hint.setText(tr("Arraste para mover. Shift + borda para aparar. Ctrl + clique seleciona vários trechos.","Drag to move. Shift + edge to trim. Ctrl + click selects multiple clips.","Arrastra para mover. Mayús + borde para recortar. Ctrl + clic selecciona varios clips."),dontSendNotification);
        timeline.setViewedComponent(&canvas,false);names.setViewedComponent(&headers,false);names.setScrollBarsShown(false,false);timeline.setScrollBarsShown(true,true);timeline.onScroll=[this](int y){if(names.getViewPositionY()!=y)names.setViewPosition(0,y);};names.onScroll=[this](int y){if(timeline.getViewPositionY()!=y)timeline.setViewPosition(timeline.getViewPositionX(),y);};
        canvas.onWheel=[this](float x,float delta,bool shift){if(shift)changeZoom(zoom+(delta>0?.5:-.5),x-timeline.getViewPositionX());else timeline.setViewPosition(timeline.getViewPositionX()-roundToInt(delta*250),timeline.getViewPositionY());};timeline.setScrollOnDragMode(Viewport::ScrollOnDragMode::never);canvas.onSeek=[this](double at){position=at;canvas.setPosition(at);};canvas.onSeekEnd=[this]{if(onSeek)onSeek(position);};canvas.onBegin=[this]{lastControlEdit=0;history.push(working);};canvas.onEnd=[this]{changed();};canvas.onSelection=[this]{refreshButtons();};
        clickSource.addItem("Click ZLPlay",1);clickSource.addItem(tr("Click do projeto","Project click","Clic del proyecto"),2);clickSource.setSelectedId(working.nativeClick?1:2,dontSendNotification);clickSource.onChange=[this]{edit([&]{working.nativeClick=clickSource.getSelectedId()==1;return true;});};selectAll.onClick=[this]{canvas.selectionAnchor.clear();canvas.selected.clear();for(auto& track:working.tracks)for(auto& clip:track.items){canvas.selected.insert(clip.id);if(canvas.selectionAnchor.isEmpty())canvas.selectionAnchor=clip.id;}canvas.repaint();refreshButtons();};align.onClick=[this]{alignToClick();};play.onClick=[this]{if(onPlay)onPlay();};stop.onClick=[this]{if(onStop)onStop();};start.onClick=[this]{if(onSeek)onSeek(0);};split.onClick=[this]{edit([&]{return splitItems(working,canvas.selected,position);});};duplicate.onClick=[this]{edit([&]{return duplicateItems(working,canvas.selected);});};erase.onClick=[this]{confirmErase();};silence.onClick=[this]{edit([&]{bool changed=false;for(auto& track:working.tracks)for(auto& clip:track.items)if(canvas.selected.count(clip.id)){clip.muted=!clip.muted;changed=true;}return changed;});};eq.onClick=[this]{openEq();};undo.onClick=[this]{if(history.undo(working)){canvas.selected.clear();changed();buildHeaders();}};redo.onClick=[this]{if(history.redo(working)){canvas.selected.clear();changed();buildHeaders();}};
        snap.setClickingTogglesState(true);snap.setToggleState(true,dontSendNotification);snap.onClick=[this]{canvas.magnetic=snap.getToggleState();};zoomIn.onClick=[this]{changeZoom(zoom+.5);};zoomOut.onClick=[this]{changeZoom(zoom-.5);};primaryButton(accept);accept.onClick=[this]{request(true);};cancel.onClick=[this]{request(false);};getProperties().set("minWidth",1040);getProperties().set("minHeight",640);buildHeaders();setSize(1120,730);refreshButtons();canvas.preparePeaks();startTimerHz(30);
    }
    ~TrackEditor()override{removeMouseListener(this);stopTimer();if(eqWindow){eqWindow->abandon();if(eqWindow)delete eqWindow.getComponent();}}
    void mouseDown(const MouseEvent& e)override{if(!primaryPointer(e))return;auto* c=e.originalComponent;if(c==&canvas||canvas.isParentOf(c))return;for(auto* p=c;p&&p!=this;p=p->getParentComponent())if(dynamic_cast<Button*>(p)||dynamic_cast<TextEditor*>(p)||dynamic_cast<ComboBox*>(p)||dynamic_cast<Slider*>(p))return;canvas.clearSelection();}
    void changeZoom(double value,double anchor=-1){value=jlimit(1.,20.,value);if(value==zoom)return;if(anchor<0)anchor=timeline.getWidth()*.5;double ratio=(timeline.getViewPositionX()+anchor)/std::max(1,canvas.getWidth());zoom=value;resized();timeline.setViewPosition(roundToInt(ratio*canvas.getWidth()-anchor),timeline.getViewPositionY());}
    void toggleSnap()override{snap.triggerClick();}
    const Project& previewState()const override{return working;}
    bool controlGain(const String& id,double value)override{
        bool found=id=="vs"||id=="click";for(auto& track:working.tracks)found=found||id=="track:"+track.name;for(auto& group:working.groups)found=found||id=="group:"+group.first;if(!found)return false;
        auto now=Time::getMillisecondCounterHiRes();if(now-lastControlEdit>400)history.push(working);lastControlEdit=now;
        if(id=="vs")working.vsVolume=value;else if(id=="click")working.clickVolume=value;else if(id.startsWith("group:"))working.groups[id.substring(6)].volume=value;else for(auto& track:working.tracks)if(id=="track:"+track.name)track.volume=value;
        for(int i=0;i<rows.size();++i)rows[i]->sync(working.tracks[size_t(i)]);changed();return true;
    }
    void alignToClick(){if(!onEnvelope)return;try{auto points=working.tempoPoints();for(auto& point:*points.getArray())if(std::abs(number(point,"bpm")-working.bpm)>.01)throw std::runtime_error(tr("Alinhamento automático requer BPM constante.","Automatic alignment requires constant BPM.","La alineación automática requiere BPM constante.").toStdString());const Item* click=nullptr;for(auto& track:working.tracks)if(track.special=="click")for(auto& clip:track.items)if(!clip.muted&&!clip.missing){click=&clip;break;}if(!click)throw std::runtime_error(tr("Não há áudio de click disponível.","No click audio is available.","No hay audio de clic disponible.").toStdString());double length=std::min(40.,click->length);auto result=detectClickAlignment(onEnvelope(click->file,click->offset,click->offset+length*click->rate),click->position,length,working.bpm);edit([&]{applyClickAlignment(working,result);return true;});if(onSeek)onSeek(0);hint.setText(tr("Faixas alinhadas. Confira a grade e salve o projeto.","Tracks aligned. Check the grid and save the project.","Pistas alineadas. Revisa la rejilla y guarda el proyecto."),dontSendNotification);}catch(const std::exception& e){hint.setText(String::fromUTF8(e.what()),dontSendNotification);}}
    void buildHeaders(){rows.clear();for(size_t i=0;i<working.tracks.size();++i){auto* row=rows.add(new TrackRow(working.tracks[i]));headers.addAndMakeVisible(row);row->onWheel=[this](float delta){timeline.setViewPosition(timeline.getViewPositionX(),timeline.getViewPositionY()-roundToInt(delta*250));};row->onMenu=[this,i]{trackMenu(i);};row->onPitchChange=[this,i](double value){setTrackSemitones(i,value);};row->onChange=[this,i](double volume,bool mute,bool solo){history.push(working);auto& track=working.tracks[i];track.volume=volume;track.mute=mute;track.solo=solo;changed();};}resized();}
    void importTracks(){
        chooser=std::make_unique<FileChooser>(tr("Adicionar faixas de áudio","Add audio tracks","Añadir pistas de audio"),working.mediaRoot,"*.wav;*.mp3;*.flac;*.ogg;*.aif;*.aiff");
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles|FileBrowserComponent::canSelectMultipleItems,[safe=Component::SafePointer<TrackEditor>(this)](const FileChooser& selection){
            if(!safe||selection.getResults().isEmpty())return;
            safe->importAudioFiles(selection.getResults());
        });
    }
    bool isInterestedInFileDrag(const StringArray& files)override{return !files.isEmpty()&&std::all_of(files.begin(),files.end(),[](const String& f){return File(f).hasFileExtension("wav;mp3;flac;ogg;aif;aiff");});}
    void filesDropped(const StringArray& files,int,int)override{Array<File> values;for(auto& f:files)values.add(File(f));importAudioFiles(values);}
    void importAudioFiles(const Array<File>& files){try{auto draft=editSnapshot(working);AudioFormatManager formats;registerZLPlayFormats(formats);for(auto& file:files){if(draft.tracks.size()>=256)throw std::runtime_error("TRACK_LIMIT");draft.tracks.push_back(importedTrack(draft,file,formats));}edit([&]{working=std::move(draft);return true;});buildHeaders();canvas.preparePeaks();}catch(const std::exception& e){hint.setText(String::fromUTF8(e.what()),dontSendNotification);}}
    bool setTrackSemitones(size_t index,double value){if(index>=working.tracks.size()||!working.tracks[index].special.isEmpty()||!std::isfinite(value)||value<-24||value>24||working.tracks[index].localPitch==value)return false;edit([&]{working.tracks[index].localPitch=value;return true;});return true;}
    void trackMenu(size_t index){
        if(index>=working.tracks.size())return;
        PopupMenu menu;menu.setLookAndFeel(&getLookAndFeel());menu.addSectionHeader(working.tracks[index].name);menu.addItem(1,tr("Renomear faixa","Rename track","Renombrar pista"));
        menu.addItem(2,tr("Aplicar mudança de tom","Apply transposition","Aplicar transposición"),working.tracks[index].special.isEmpty(),working.tracks[index].pitchEnabled);
        menu.addSeparator();menu.addItem(3,tr("Excluir faixa","Delete track","Eliminar pista"));
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(rows[int(index)]),[safe=Component::SafePointer<TrackEditor>(this),index](int id){
            if(!safe||index>=safe->working.tracks.size())return;
            if(id==2)safe->edit([&]{auto& track=safe->working.tracks[index];track.pitchEnabled=!track.pitchEnabled;return true;});
            if(id==3)confirmAction(*safe,tr("Excluir esta faixa da edição? O áudio original será preservado.","Delete this track from the edit? The original audio will be preserved.","¿Eliminar esta pista de la edición? Se conservará el audio original."),tr("Excluir faixa","Delete track","Eliminar pista"),[safe,index]{if(!safe||index>=safe->working.tracks.size())return;safe->edit([&]{safe->working.tracks.erase(safe->working.tracks.begin()+index);safe->canvas.selected.clear();return true;});safe->buildHeaders();});
            if(id==1){auto* dialog=new AlertWindow(tr("Renomear faixa","Rename track","Renombrar pista"),tr("Nome da faixa","Track name","Nombre de pista"),MessageBoxIconType::NoIcon,safe.getComponent());dialog->addTextEditor("name",safe->working.tracks[index].name);dialog->addButton(tr("Aplicar","Apply","Aplicar"),1);dialog->addButton(tr("Cancelar","Cancel","Cancelar"),0,KeyPress(KeyPress::escapeKey));confirmSingleLineEditors(*dialog);dialog->enterModalState(true,ModalCallbackFunction::create([safe,index,dialog](int result){if(!safe||result!=1||index>=safe->working.tracks.size())return;auto name=dialog->getTextEditorContents("name").trim();if(name.isEmpty())return;for(size_t i=0;i<safe->working.tracks.size();++i)if(i!=index&&safe->working.tracks[i].name==name){safe->hint.setText(tr("Já existe uma faixa com este nome.","A track with this name already exists.","Ya existe una pista con este nombre."),dontSendNotification);return;}safe->edit([&]{auto& track=safe->working.tracks[index];auto old=track.name;track.name=name;if(safe->working.effects.isObject()&&safe->working.effects.hasProperty(Identifier("track:"+old))){auto fx=safe->working.effects[Identifier("track:"+old)].clone();safe->working.effects.getDynamicObject()->removeProperty(Identifier("track:"+old));safe->working.effects.getDynamicObject()->setProperty(Identifier("track:"+name),fx);}return true;});safe->buildHeaders();}),true);}
        });
    }
    void changed(){for(int i=0;i<rows.size()&&i<int(working.tracks.size());++i)rows[i]->sync(working.tracks[size_t(i)]);dirty=true;extendEditedDuration(working,initial.duration);canvas.repaint();refreshButtons();if(onPreview)onPreview(working);}
    void edit(std::function<bool()> action){lastControlEdit=0;auto before=editSnapshot(working);if(action()){history.push(before);changed();}}
    void refreshButtons(){clickSource.setSelectedId(working.nativeClick?1:2,dontSendNotification);bool selected=!canvas.selected.empty();duplicate.setEnabled(selected);erase.setEnabled(selected);silence.setEnabled(selected);eq.setEnabled(canvas.selected.size()==1);undo.setEnabled(!history.past.empty());redo.setEnabled(!history.future.empty());}
    void confirmErase(){if(canvas.selected.empty())return;auto safe=Component::SafePointer<TrackEditor>(this);auto selection=canvas.selected;AlertWindow::showAsync(MessageBoxOptions().withTitle("ZLPlay").withAssociatedComponent(this).withMessage(tr("Excluir os trechos selecionados? Os arquivos originais serão preservados.","Delete selected clips? Original files will be preserved.","¿Eliminar los clips seleccionados? Se conservarán los archivos originales.")).withButton(tr("Excluir","Delete","Eliminar"),1).withButton(tr("Cancelar","Cancel","Cancelar"),0),[safe,selection](int answer){if(safe&&answer==1)safe->edit([&]{bool changed=eraseItems(safe->working,selection);safe->canvas.selected.clear();return changed;});});}
    void openEq(){if(canvas.selected.size()!=1)return;if(eqWindow){eqWindow->toFront(true);return;}auto id=*canvas.selected.begin();auto* clip=canvas.item(id);if(!clip)return;auto content=std::make_unique<EqView>(tr("Trecho","Clip","Clip"),clip->effects,rate);content->setSpectrumAvailable(false);content->onPreview=[this,id](var state){auto draft=editSnapshot(working);for(auto& t:draft.tracks)for(auto& item:t.items)if(item.id==id)item.effects=state.clone();if(onPreview)onPreview(draft);};content->onDiscard=[this]{if(onPreview)onPreview(working);};content->onAccept=[this,id](var state){edit([&]{if(auto* item=canvas.item(id)){item->effects=state.clone();return true;}return false;});};eqWindow=new EditorWindow("ZLPlay",std::move(content),*this);}
    bool keyPressed(const KeyPress& key)override{if(key.getKeyCode()==KeyPress::escapeKey){canvas.clearSelection();return true;}if(dynamic_cast<TextEditor*>(Component::getCurrentlyFocusedComponent()))return false;if(key.getKeyCode()==KeyPress::deleteKey||key.getKeyCode()==KeyPress::backspaceKey){confirmErase();return true;}if(CharacterFunctions::toLowerCase(key.getTextCharacter())=='s'&&!key.getModifiers().isCommandDown()){split.triggerClick();return true;}if(key.getKeyCode()==KeyPress::spaceKey){play.triggerClick();return true;}if(key.getModifiers().isCommandDown()&&key.getKeyCode()=='Z'){(key.getModifiers().isShiftDown()?redo:undo).triggerClick();return true;}return EditPanel::keyPressed(key);}
    void timerCallback()override{if(transportStatus)transportFeedback(play,transportStatus());if(getPosition&&!canvas.scrubbing)position=getPosition();canvas.setPosition(position);auto text=String(int(position)/60)+":"+String(int(position)%60).paddedLeft('0',2);if(clock.getText()!=text)clock.setText(text,dontSendNotification);}
    bool modified()const override{if(!dirty)return false;auto target=working.mediaRoot.getChildFile("state.zlplay");return JSON::toString(working.payload(target),true)!=JSON::toString(initial.payload(target),true);}
    void apply()override{if(onAccept)onAccept(working);}
    void discard()override{if(onDiscard)onDiscard();}
    void paint(Graphics& g)override{g.fillAll(ui::background);}
    void resized()override{int w=getWidth(),h=getHeight();title.setBounds(22,10,w-385,34);cancel.setBounds(w-342,10,145,34);accept.setBounds(w-185,10,163,34);int tools=22;auto place=[&](Component& button,int width){button.setBounds(tools,61,width,34);tools+=width+8;};place(align,158);place(selectAll,150);place(undo,90);place(redo,90);place(snap,48);place(zoomOut,35);place(zoomIn,35);clickSource.setBounds(tools,61,183,34);int x=22;for(auto* button:{&split,&duplicate,&silence,&eq,&erase}){button->setBounds(x,103,124,34);x+=134;}addTracks.setBounds(x,103,160,34);hint.setBounds(22,143,w-44,24);names.setBounds(22,179,256,h-268);timeline.setBounds(279,179,w-301,h-268);int height=std::max(names.getHeight(),TrackCanvas::rulerHeight+int(working.tracks.size())*TrackCanvas::rowHeight);headers.setSize(256,height);for(int i=0;i<rows.size();++i)rows[i]->setBounds(0,TrackCanvas::rulerHeight+i*TrackCanvas::rowHeight,256,TrackCanvas::rowHeight);canvas.setSize(roundToInt(std::max(1,timeline.getWidth()-14)*zoom),height);int y=h-63;start.setBounds(22,y,80,38);play.setBounds(111,y,135,38);stop.setBounds(255,y,80,38);clock.setBounds(345,y,150,38);}

};
}

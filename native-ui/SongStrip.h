#pragma once
#include "PointerInput.h"
#include "UiPalette.h"
#include "PerformanceUi.h"
namespace nativeui {
struct SongCardInfo {
    String title,artist,key,summary;
    int song=-1;
    bool operator==(const SongCardInfo& other)const{return title==other.title&&artist==other.artist&&key==other.key&&summary==other.summary&&song==other.song;}
};
// Only visible text cards are rasterized. Browsing never opens a project or audio.
class SongStrip final:public Component,public SettableTooltipClient,private ScrollBar::Listener {
    std::vector<SongCardInfo> songs;
    ScrollBar bar{false};
    TextButton left{String::fromUTF8("◂")},right{String::fromUTF8("▸")};
    Image cache;
    int playbackState=0;double progress=0;
    int selected=-1,upcoming=-1,offset=0,pressed=-1,dragStart=0,hovered=-1;
    bool dragged=false,overflow=false;
    static constexpr int cardWidth=190,gap=8,step=cardWidth+gap,cardHeight=62;
    int contentWidth()const{return std::max(0,int(songs.size())*step-gap);}
    int maxOffset()const{return std::max(0,contentWidth()-getWidth());}
    void scrollBarMoved(ScrollBar*,double start)override{setOffset(roundToInt(start));}
    void rebuild(){
        if(getWidth()<1||getHeight()<1)return;
        cache=Image(Image::RGB,getWidth(),cardHeight,true);Graphics g(cache);g.fillAll(ui::panel);
        int first=offset/step,last=std::min(int(songs.size()),(offset+getWidth())/step+1);
        for(int i=first;i<last;++i){auto& song=songs[size_t(i)];int x=i*step-offset;auto box=juce::Rectangle<float>(float(x)+.5f,.5f,float(cardWidth-1),float(cardHeight-1));bool active=i==selected,next=i==upcoming;
            g.setColour((active?Colour(0xff30204d):ui::button));g.fillRoundedRectangle(box,6);
            g.setColour((active?ui::purple:next?Colour(0xff405568):ui::edge));g.drawRoundedRectangle(box,6,active?1.5f:1.f);
            g.setColour(Colours::white);g.setFont(FontOptions(13.5f,Font::bold));if(active){if(playbackState==2){g.fillRect(float(x+10),10.f,3.f,10.f);g.fillRect(float(x+16),10.f,3.f,10.f);}else{Path icon;icon.addTriangle(float(x+10),10.f,float(x+10),20.f,float(x+19),15.f);g.fillPath(icon);}}g.drawText(song.title,x+(active?25:9),5,cardWidth-(active?34:18),19,Justification::centredLeft,true);
            g.setColour(Colour(0xffb0bed2));g.setFont(FontOptions(11.5f));g.drawText(song.artist,x+9,24,cardWidth-18,17,Justification::centredLeft,true);
            String detail=active?currentStatus()+String::fromUTF8(" · ")+song.summary:((next?tr("Próxima · ","Next · ","Próxima · "):String())+tr("Tom: ","Key: ","Tono: ")+(song.key.isEmpty()?String::fromUTF8("—"):song.key));
            g.setColour(Colour(next?0xff46d2db:active?0xffdfd1fa:0xff93a4bc));g.setFont(FontOptions(active||next?11.5f:10.5f,active||next?Font::bold:Font::plain));g.drawText(detail,x+9,42,cardWidth-18,15,Justification::centredLeft,true);
        }
        ++cacheBuilds;repaint();
    }
    void setOffset(int wanted){int next=jlimit(0,maxOffset(),wanted);if(next==offset)return;offset=next;bar.setCurrentRange(offset,getWidth(),dontSendNotification);left.setEnabled(offset>0);right.setEnabled(offset<maxOffset());rebuild();if(onScroll)onScroll();}
public:
    String currentStatus()const{return playbackState==1?tr("Tocando","Playing","Tocando"):playbackState==2?tr("Pausada","Paused","En pausa"):tr("Atual","Current","Actual");}
    void setProgress(double value){value=jlimit(0.,1.,value);if(roundToInt(progress*cardWidth)==roundToInt(value*cardWidth))return;progress=value;if(selected>=0)repaint(selected*step-offset,visibleCardTop(),cardWidth,cardHeight);}
    void setPlaybackState(int state){if(playbackState==state)return;playbackState=state;rebuild();}
    int cacheBuilds=0;
    std::function<void(int)> onOpen;
    std::function<void()> onScroll;
    SongStrip(){setWantsKeyboardFocus(true);setMouseCursor(MouseCursor::NormalCursor);for(auto* c:std::vector<Component*>{&bar,&left,&right})addAndMakeVisible(c);bar.setAutoHide(false);bar.setColour(ScrollBar::thumbColourId,Colour(0xff8695b3));left.getProperties().set("songNavigation",-1);right.getProperties().set("songNavigation",1);bar.addListener(this);bar.setSingleStepSize(step);left.setRepeatSpeed(350,90);right.setRepeatSpeed(350,90);left.setTooltip(tr("Rolar músicas para a esquerda","Scroll songs left","Desplazar canciones a la izquierda"));right.setTooltip(tr("Rolar músicas para a direita","Scroll songs right","Desplazar canciones a la derecha"));left.onClick=[this]{browse(-1);};right.onClick=[this]{browse(1);};}
    ~SongStrip()override{bar.removeListener(this);}
    Component& scrollLeftControl(){return left;}
    Component& scrollRightControl(){return right;}
    bool hasOverflow()const{return overflow;}
    int scrollOffset()const{return offset;}
    int activeIndex()const{return selected;}
    int visibleCardTop()const{return std::max(0,(getHeight()-(overflow?16:0)-cardHeight)/2);}
    int visibleCardCount()const{return std::min(int(songs.size()),getWidth()/step+2);}
    void setSongs(std::vector<SongCardInfo> values,int active,int next){if(songs==values&&selected==active&&upcoming==next)return;bool changedSelection=selected!=active;hovered=-1;setMouseCursor(MouseCursor::NormalCursor);setTooltip({});songs=std::move(values);selected=active;upcoming=next;resized();if(changedSelection)revealActive();}
    void revealActive(){if(!isPositiveAndBelow(selected,int(songs.size())))return;int x=selected*step;if(x<offset)setOffset(x);else if(x+cardWidth>offset+getWidth())setOffset(x+cardWidth-getWidth());}
    void browse(int direction){setOffset(offset+(direction<0?-step:step));}
    int cardAt(Point<int> point)const{if(point.y<visibleCardTop()||point.y>=visibleCardTop()+cardHeight||point.x<0||point.x>=getWidth())return -1;int x=point.x+offset,i=x/step;return x%step<cardWidth&&isPositiveAndBelow(i,int(songs.size()))?i:-1;}
    void resized()override{overflow=contentWidth()>getWidth();offset=jlimit(0,maxOffset(),offset);for(auto* c:std::vector<Component*>{&bar,&left,&right})c->setVisible(overflow);bar.setRangeLimits(0,std::max(getWidth(),contentWidth()),dontSendNotification);bar.setCurrentRange(offset,getWidth(),dontSendNotification);int y=getHeight()-12;left.setBounds(0,y,16,12);right.setBounds(getWidth()-16,y,16,12);bar.setBounds(19,y,std::max(1,getWidth()-38),12);left.setEnabled(offset>0);right.setEnabled(offset<maxOffset());rebuild();revealActive();}
    void paint(Graphics& g)override{if(cache.isValid()){g.drawImageAt(cache,0,visibleCardTop());if(selected>=0){Graphics::ScopedSaveState save(g);auto box=juce::Rectangle<int>(selected*step-offset,visibleCardTop(),cardWidth,cardHeight).reduced(2);g.reduceClipRegion(box);g.setColour(ui::purple.withAlpha(.15f));g.fillRect(box.withWidth(roundToInt(box.getWidth()*progress)));g.setColour(ui::purple);g.fillRect(box.getX()+3,box.getBottom()-4,std::max(0,roundToInt((box.getWidth()-6)*progress)),2);}if(hovered>=0){auto box=juce::Rectangle<float>(float(hovered*step-offset)+2,float(visibleCardTop()+2),float(cardWidth-4),float(cardHeight-4));g.setColour(Colours::white.withAlpha(.07f));g.fillRoundedRectangle(box,5);g.setColour(Colours::white.withAlpha(.45f));g.drawRoundedRectangle(box,5,1);}}if(songs.empty()){g.setColour(Colour(0xff93a4bc));g.setFont(FontOptions(14.f));g.drawText(tr("Abra uma música ou repertório.","Open a song or setlist.","Abre una canción o repertorio."),getLocalBounds(),Justification::centredLeft);}}
    void activateAt(Point<int> point){int index=cardAt(point);if(index!=selected&&isPositiveAndBelow(index,int(songs.size()))&&onOpen)onOpen(songs[size_t(index)].song);}
    void mouseDown(const MouseEvent& e)override{if(!primaryPointer(e)){pressed=-1;return;}pressed=cardAt(e.position.toInt());dragStart=offset;dragged=false;}
    void mouseDrag(const MouseEvent& e)override{if(!primaryPointer(e)||pressed<0)return;if(e.getDistanceFromDragStart()>5){dragged=true;setOffset(dragStart-e.getDistanceFromDragStartX());}}
    void mouseUp(const MouseEvent& e)override{if(secondaryPointer(e))return;int index=cardAt(e.position.toInt());if(!dragged&&index==pressed)activateAt(e.position.toInt());pressed=-1;}
    void mouseMove(const MouseEvent& e)override{int index=cardAt(e.position.toInt());if(index==hovered)return;int old=hovered;hovered=index;setMouseCursor(index>=0?MouseCursor::PointingHandCursor:MouseCursor::NormalCursor);for(int i:{old,index})if(i>=0)repaint(i*step-offset,visibleCardTop(),cardWidth,cardHeight);setTooltip(index<0?String():songs[size_t(index)].title+"\n"+songs[size_t(index)].artist+"\n"+(index==selected?songs[size_t(index)].summary:songs[size_t(index)].key));}
    void mouseExit(const MouseEvent&)override{int old=hovered;hovered=-1;setMouseCursor(MouseCursor::NormalCursor);setTooltip({});if(old>=0)repaint(old*step-offset,visibleCardTop(),cardWidth,cardHeight);}
    void mouseWheelMove(const MouseEvent&,const MouseWheelDetails& wheel)override{float delta=std::abs(wheel.deltaX)>std::abs(wheel.deltaY)?wheel.deltaX:wheel.deltaY;setOffset(offset-roundToInt(delta*350));}
};
}

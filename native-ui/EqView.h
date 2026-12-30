#pragma once
#include "PointerInput.h"
#include "EditorShell.h"
#include <complex>
namespace nativeui {
inline var neutralEq(){Array<var> bands;for(int i=0;i<4;++i)bands.add(record({{"freq",i==0?120:i==1?500:i==2?2500:8000},{"gain",0},{"q",.707},{"type",i==0?"low":i==3?"high":"peak"}}));return record({{"enabled",false},{"trim",0},{"highpass",0},{"lowpass",0},{"bands",bands}});}
inline var normalizedEq(const var& value){auto result=neutralEq();if(auto* obj=value.getDynamicObject())for(auto& p:obj->getProperties())result.getDynamicObject()->setProperty(p.name,p.value.clone());auto defaults=neutralEq();Array<var> bands;for(int i=0;i<4;++i)bands.add(value["bands"].isArray()&&i<value["bands"].size()&&value["bands"][i].isObject()?value["bands"][i].clone():defaults["bands"][i].clone());property(result,"bands",bands);return result;}
inline double eqResponse(const ChannelDsp& processor,double trim,double hz,double rate){double gain=trim,w=2*MathConstants<double>::pi*hz/rate;for(auto& filter:processor.filters){auto* c=filter.target;auto re=c[0]+c[1]*std::cos(w)+c[2]*std::cos(2*w),im=-c[1]*std::sin(w)-c[2]*std::sin(2*w),dr=1+c[3]*std::cos(w)+c[4]*std::cos(2*w),di=-c[3]*std::sin(w)-c[4]*std::sin(2*w);gain+=10*std::log10(std::max(1e-15,(re*re+im*im)/(dr*dr+di*di)));}return gain;}
class EqGraph final:public Component{
    var value;double rate=48000;int selected=-1;std::vector<double> before,after;
    const Colour colours[4]{Colour(0xff40cfd5),Colour(0xffffc25c),Colour(0xffce89f3),Colour(0xff79d5a6)};
public:
    std::function<void(int,double,double)> onMove;
    void update(var settings,double sampleRate){value=settings;rate=sampleRate;repaint();}
    void spectrum(std::vector<double> a,std::vector<double> b){before=std::move(a);after=std::move(b);repaint();}
    float x(double freq)const{return float(std::log(std::max(20.,freq)/20.)/std::log(1000.)*getWidth());}
    float y(double db)const{return float(getHeight()*.5-db/42.*getHeight());}
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff091420));g.setFont(FontOptions(10.f));for(double f:{20.,100.,1000.,10000.,20000.}){g.setColour(Colour(0xff2b3a50));g.drawVerticalLine(roundToInt(x(f)),0,float(getHeight()));g.setColour(Colour(0xff93a4bc));g.drawText(f>=1000?String(f/1000,0)+"k":String(f,0),roundToInt(x(f))+4,getHeight()-18,50,16,Justification::left);}for(int db:{-18,-12,-6,0,6,12,18}){g.setColour(Colour(0xff2b3a50));g.drawHorizontalLine(roundToInt(y(db)),0,float(getWidth()));}
        auto drawSpectrum=[&](const std::vector<double>& values,Colour colour){if(values.empty())return;Path path;for(int i=0;i<getWidth();i+=2){double f=20*std::pow(1000.,double(i)/getWidth());int bin=jlimit(0,int(values.size())-1,int(f/rate*16384));float height=float(jlimit(0.,1.,(values[size_t(bin)]+90)/90.));float at=getHeight()*(1-height);if(i==0)path.startNewSubPath(float(i),at);else path.lineTo(float(i),at);}g.setColour(colour);g.strokePath(path,PathStrokeType(1));};drawSpectrum(before,Colour(0xff627b96));drawSpectrum(after,Colour(0xff49b4be));
        auto processor=std::make_unique<ChannelDsp>();processor->configure(value,rate);
        Path response;for(int i=0;i<getWidth();++i){auto db=eqResponse(*processor,number(value,"trim"),20*std::pow(1000.,double(i)/getWidth()),rate);if(i==0)response.startNewSubPath(float(i),y(db));else response.lineTo(float(i),y(db));}g.setColour(bool(value["enabled"])?Colour(0xffb38af0):Colour(0xff6a6378));g.strokePath(response,PathStrokeType(2));
        for(int i=0;i<4;++i){auto band=value["bands"][i];g.setColour(colours[i]);g.fillEllipse(x(number(band,"freq",120))-5,y(number(band,"gain"))-5,10,10);}
    }
    void mouseDown(const MouseEvent& e)override{if(!primaryPointer(e))return;float best=400;selected=-1;for(int i=0;i<4;++i){auto b=value["bands"][i];auto d=e.position.getDistanceSquaredFrom({x(number(b,"freq",120)),y(number(b,"gain"))});if(d<best){selected=i;best=d;}}}
    void mouseDrag(const MouseEvent& e)override{if(primaryPointer(e)&&selected>=0&&onMove)onMove(selected,20*std::pow(1000.,jlimit(0.,1.,double(e.position.x)/std::max(1,getWidth()))),jlimit(-18.,18.,(getHeight()*.5-e.position.y)*42/getHeight()));}
};
class EqView final:public EditPanel,private Timer{
    var initial,value;double rate;
    Label title,trimLabel,hpLabel,lpLabel;
    PreciseToggleButton enabled,analyser;
    Slider trim,hp,lp;
    struct Band{Label title,freqLabel,gainLabel,qLabel;ComboBox type;Slider frequency,gain,q;};
    std::array<Band,4> bands;
    EqGraph graph;
    TextButton reset,accept,cancel;
public:
    std::function<void(var)> onPreview,onAccept;
    std::function<void()> onDiscard;
    std::function<var(bool)> onSpectrum;
    EqView(String name,const var& state,double sampleRate):initial(normalizedEq(state)),value(initial.clone()),rate(sampleRate),enabled(tr("Ativar equalização","Enable EQ","Activar ecualización")),analyser(tr("Analisador","Analyser","Analizador")),reset(tr("Zerar ajustes","Reset","Restablecer")),accept(tr("Aplicar alterações","Apply changes","Aplicar cambios")),cancel(tr("Cancelar","Cancel","Cancelar")){
        for(auto* c:std::vector<Component*>{&title,&trimLabel,&hpLabel,&lpLabel,&enabled,&analyser,&trim,&hp,&lp,&graph,&reset,&accept,&cancel})addAndMakeVisible(c);title.setFont(FontOptions(22.f,Font::bold));title.setText(name+tr(" · Ganho e EQ"," · Gain and EQ"," · Ganancia y EQ"),dontSendNotification);
        trimLabel.setText(tr("Ganho antes do fader","Gain before fader","Ganancia antes del fader"),dontSendNotification);hpLabel.setText(tr("Corte de graves","Low cut","Corte de graves"),dontSendNotification);lpLabel.setText(tr("Corte de agudos","High cut","Corte de agudos"),dontSendNotification);
        setupSlider(trim,-24,24,.1);trim.setTextValueSuffix(" dB");setupSlider(hp,0,400,5);hp.textFromValueFunction=[](double v){return v==0?tr("Desligado","Off","Desactivado"):String(v,0)+" Hz";};setupSlider(lp,0,1001,1);lp.getProperties().set("eqHighCut",true);lp.setNormalisableRange(NormalisableRange<double>(0,1001,[](double a,double b,double p){return b-p*(b-a);},[](double a,double b,double v){return (b-v)/(b-a);},[](double a,double b,double v){return jlimit(a,b,std::round(v));}));lp.textFromValueFunction=[](double v){return v<=0?tr("Desligado","Off","Desactivado"):String(20000*std::pow(.001,(v-1)/1000),0)+" Hz";};
        lp.valueFromTextFunction=[](const String& text){double hz=text.getDoubleValue();if(text.containsIgnoreCase("k"))hz*=1000;if(hz<=0)return 0.;return jlimit(1.,1001.,1+std::log(jlimit(20.,20000.,hz)/20000)/std::log(.001)*1000);};
        for(int i=0;i<4;++i){auto& b=bands[size_t(i)];for(auto* c:std::vector<Component*>{&b.title,&b.freqLabel,&b.gainLabel,&b.qLabel,&b.type,&b.frequency,&b.gain,&b.q})addAndMakeVisible(c);b.title.setText(tr("Banda ","Band ","Banda ")+String(i+1),dontSendNotification);b.title.setFont(FontOptions(15.f,Font::bold));b.type.addItem("Peak / Bell",1);b.type.addItem(tr("Shelf de graves","Low shelf","Shelf de graves"),2);b.type.addItem(tr("Shelf de agudos","High shelf","Shelf de agudos"),3);b.freqLabel.setText(tr("Frequência","Frequency","Frecuencia"),dontSendNotification);b.gainLabel.setText(tr("Ganho","Gain","Ganancia"),dontSendNotification);b.qLabel.setText("Q",dontSendNotification);setupSlider(b.frequency,20,20000,1);b.frequency.setSkewFactorFromMidPoint(1000);b.frequency.setTextValueSuffix(" Hz");setupSlider(b.gain,-18,18,.1);b.gain.setTextValueSuffix(" dB");setupSlider(b.q,.1,10,.001);b.q.setSkewFactorFromMidPoint(1);auto defaults=neutralEq()["bands"][i];b.frequency.setDoubleClickReturnValue(true,number(defaults,"freq"));b.gain.setDoubleClickReturnValue(true,0);b.q.setDoubleClickReturnValue(true,number(defaults,"q"));
            b.type.onChange=[this,i]{auto& b=bands[size_t(i)];property(value["bands"].getArray()->getReference(i),"type",b.type.getSelectedId()==2?"low":b.type.getSelectedId()==3?"high":"peak");changed();};
            b.frequency.onValueChange=[this,i]{property(value["bands"].getArray()->getReference(i),"freq",bands[size_t(i)].frequency.getValue());changed();};b.gain.onValueChange=[this,i]{property(value["bands"].getArray()->getReference(i),"gain",bands[size_t(i)].gain.getValue());changed();};b.q.onValueChange=[this,i]{property(value["bands"].getArray()->getReference(i),"q",bands[size_t(i)].q.getValue());changed();};}
        trim.onValueChange=[this]{property(value,"trim",trim.getValue());changed();};hp.onValueChange=[this]{property(value,"highpass",hp.getValue());changed();};lp.onValueChange=[this]{property(value,"lowpass",lp.getValue()<=0?0:20000*std::pow(.001,(lp.getValue()-1)/1000));changed();};enabled.onClick=[this]{property(value,"enabled",enabled.getToggleState());changed();};
        analyser.onClick=[this]{if(analyser.getToggleState())startTimer(200);else{stopTimer();if(onSpectrum)onSpectrum(false);graph.spectrum({},{});}};
        graph.onMove=[this](int i,double f,double g){property(value["bands"].getArray()->getReference(i),"freq",f);property(value["bands"].getArray()->getReference(i),"gain",g);sync();changed();};
        reset.onClick=[this]{value=neutralEq();sync();changed();};primaryButton(accept);accept.onClick=[this]{request(true);};cancel.onClick=[this]{request(false);};sync();getProperties().set("minHeight",650);setSize(960,650);
    }
    ~EqView()override{stopTimer();if(onSpectrum)onSpectrum(false);}
    void setSpectrumAvailable(bool available){analyser.setEnabled(available);}
    static void setupSlider(Slider& s,double min,double max,double step){s.setRange(min,max,step);s.setDoubleClickReturnValue(true,0);s.setSliderStyle(Slider::LinearHorizontal);s.setTextBoxStyle(Slider::TextBoxRight,false,76,23);}
    void changed(){graph.update(value,rate);if(onPreview)onPreview(value.clone());}
    void sync(){enabled.setToggleState(bool(value["enabled"]),dontSendNotification);trim.setValue(number(value,"trim"),dontSendNotification);hp.setValue(number(value,"highpass"),dontSendNotification);auto cutoff=number(value,"lowpass");lp.setValue(cutoff<=0?0:1+std::log(cutoff/20000)/std::log(.001)*1000,dontSendNotification);for(int i=0;i<4;++i){auto b=value["bands"][i];auto& controls=bands[size_t(i)];controls.type.setSelectedId(b["type"].toString()=="low"?2:b["type"].toString()=="high"?3:1,dontSendNotification);controls.frequency.setValue(number(b,"freq",120),dontSendNotification);controls.gain.setValue(number(b,"gain"),dontSendNotification);controls.q.setValue(number(b,"q",.707),dontSendNotification);}hp.updateText();lp.updateText();graph.update(value,rate);}
    bool modified()const override{return JSON::toString(value)!=JSON::toString(initial);}
    void apply()override{if(onAccept)onAccept(value.clone());}
    void discard()override{if(onDiscard)onDiscard();else if(onPreview)onPreview(initial.clone());}
    static std::vector<double> spectrumBins(const var& samples){const size_t n=16384;std::vector<std::complex<double>> fft(n);for(size_t i=0;i<n;++i)fft[i]=(samples.isArray()&&int(i)<samples.size()?double(samples[int(i)]):0.)*(.5-.5*std::cos(2*MathConstants<double>::pi*i/(n-1)));for(size_t i=1,j=0;i<n;++i){size_t bit=n>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j)std::swap(fft[i],fft[j]);}for(size_t length=2;length<=n;length<<=1){auto rotation=std::polar(1.,-2*MathConstants<double>::pi/length);for(size_t start=0;start<n;start+=length){std::complex<double>w(1);for(size_t k=0;k<length/2;++k){auto a=fft[start+k],b=fft[start+k+length/2]*w;fft[start+k]=a+b;fft[start+k+length/2]=a-b;w*=rotation;}}}std::vector<double> result(n/2);for(size_t i=0;i<result.size();++i)result[i]=20*std::log10(std::max(1e-9,std::abs(fft[i])*4/n));return result;}
    void timerCallback()override{if(onSpectrum){auto data=onSpectrum(true);graph.spectrum(spectrumBins(data["before"]),spectrumBins(data["after"]));}}
    void resized()override{int w=getWidth();title.setBounds(22,12,w-44,32);enabled.setBounds(22,47,250,26);analyser.setBounds(w-180,47,158,26);graph.setBounds(22,82,w-44,145);int part=(w-64)/3;trimLabel.setBounds(22,239,part,20);hpLabel.setBounds(32+part,239,part,20);lpLabel.setBounds(42+part*2,239,part,20);trim.setBounds(22,260,part,34);hp.setBounds(32+part,260,part,34);lp.setBounds(42+part*2,260,part,34);int width=(w-74)/4;for(int i=0;i<4;++i){int x=22+i*(width+10);auto& b=bands[size_t(i)];b.title.setBounds(x,311,width,22);b.type.setBounds(x,339,width,31);b.freqLabel.setBounds(x,378,width,19);b.frequency.setBounds(x,398,width,31);b.gainLabel.setBounds(x,435,width,19);b.gain.setBounds(x,455,width,31);b.qLabel.setBounds(x,492,width,19);b.q.setBounds(x,512,width,31);}reset.setBounds(22,getHeight()-67,160,38);cancel.setBounds(w-342,getHeight()-67,145,38);accept.setBounds(w-185,getHeight()-67,163,38);}
};
}

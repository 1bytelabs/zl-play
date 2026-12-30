#pragma once
#include "EditorShell.h"
namespace nativeui {
// Tela cheia como ícone: quatro cantos com o atalho escrito no meio.
struct FullScreenButton final : juce::TextButton {
    using juce::TextButton::TextButton;
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        getLookAndFeel().drawButtonBackground(g,*this,findColour(getToggleState()?buttonOnColourId:buttonColourId),over,down);
        auto box=getLocalBounds().toFloat().withSizeKeepingCentre(36.f,26.f);
        const float arm=7.f;
        juce::Path corners;
        for(int i=0;i<4;++i){
            const float x=(i&1)?box.getRight():box.getX(),y=(i&2)?box.getBottom():box.getY();
            const float dx=(i&1)?-arm:arm,dy=(i&2)?-arm:arm;
            corners.startNewSubPath(x+dx,y);corners.lineTo(x,y);corners.lineTo(x,y+dy);
        }
        g.setColour(juce::Colours::white.withAlpha(isEnabled()?.95f:.4f));
        g.strokePath(corners,juce::PathStrokeType(1.8f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.setFont(juce::FontOptions(11.f,juce::Font::bold));
        g.drawText("F11",getLocalBounds(),juce::Justification::centred);
    }
};
// Botão "Apoiar o projeto" com coração.
struct SupportButton final : juce::TextButton {
    using juce::TextButton::TextButton;
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        const auto accent=juce::Colour(0xff9d63ff);
        auto r=getLocalBounds().toFloat().reduced(.5f);
        g.setColour(accent.withAlpha(down?.34f:over?.26f:.16f));g.fillRoundedRectangle(r,6.f);
        g.setColour(accent);g.drawRoundedRectangle(r,6.f,1.f);
        g.setFont(juce::FontOptions(13.f,juce::Font::bold));
        const int textWidth=juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(),getButtonText());
        const float x=(getWidth()-textWidth-22)*.5f,cy=getHeight()*.5f;
        juce::Path heart;
        heart.startNewSubPath(x+7,cy+6);
        heart.cubicTo(x-4,cy-1,x+2,cy-9,x+7,cy-3);
        heart.cubicTo(x+12,cy-9,x+18,cy-1,x+7,cy+6);
        heart.closeSubPath();
        g.setColour(juce::Colour(0xffff6f91));g.fillPath(heart);
        g.setColour(juce::Colours::white);
        g.drawText(getButtonText(),juce::Rectangle<int>(int(x)+22,0,textWidth+4,getHeight()),juce::Justification::centredLeft);
    }
};
// Aba "Tutoriais" das Configurações. Por enquanto só abre o canal; um vídeo incorporado pode entrar depois.
class TutorialsView final : public juce::Component {
    juce::Label title,help;
    juce::TextButton open{tr("Abrir o canal no YouTube","Open the YouTube channel","Abrir el canal en YouTube")};
public:
    TutorialsView(){
        for(auto* c:std::vector<juce::Component*>{&title,&help,&open})addAndMakeVisible(c);
        title.setText(tr("Tutoriais","Tutorials","Tutoriales"),juce::dontSendNotification);title.setFont(juce::FontOptions(22.f,juce::Font::bold));
        help.setText(tr("Os vídeos ficam no canal da 1Byte Labs no YouTube.","The videos are on the 1Byte Labs YouTube channel.","Los videos están en el canal de 1Byte Labs en YouTube."),juce::dontSendNotification);
        open.onClick=[]{juce::URL("https://www.youtube.com/@1bytelabs").launchInDefaultBrowser();};
    }
    void paint(juce::Graphics& g) override {g.fillAll(juce::Colour(0xff0c1520));}
    void resized() override {title.setBounds(24,20,getWidth()-48,32);help.setBounds(24,60,getWidth()-48,28);open.setBounds(24,104,240,38);}
};
}

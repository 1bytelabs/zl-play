#pragma once
#include "PointerInput.h"
#include "Project.h"
#include <juce_gui_basics/juce_gui_basics.h>
namespace nativeui {
// A checkbox's visible square and caption form its target, not the unused row.
class PreciseToggleButton:public ToggleButton {
public:
    using ToggleButton::ToggleButton;
    bool hitTest(int x,int y)override{auto font=Font(FontOptions(std::min(15.f,getHeight()*.75f)));int width=std::min(getWidth(),roundToInt(GlyphArrangement::getStringWidth(font,getButtonText()))+getHeight()+8);return x>=0&&x<width&&y>=0&&y<getHeight();}
};
inline void confirmAction(Component& owner,String message,String accept,std::function<void()> action,std::function<void()> cancelled={}){AlertWindow::showAsync(MessageBoxOptions().withTitle("ZLPlay").withAssociatedComponent(&owner).withMessage(message).withButton(accept,1).withButton(tr("Cancelar","Cancel","Cancelar"),0),[safe=Component::SafePointer<Component>(&owner),action=std::move(action),cancelled=std::move(cancelled)](int answer){if(safe&&answer!=1&&cancelled)cancelled();if(safe&&answer==1)MessageManager::callAsync([safe,action]{if(safe)action();});});}
// Value commits are independent of submitting or closing a dialog.
inline void commitTextOnBlur(TextEditor& editor,std::function<bool(String)> accept){auto previous=std::make_shared<String>(editor.getText());auto commit=[safe=Component::SafePointer<TextEditor>(&editor),previous,accept]{if(!safe||safe->getText()==*previous)return;if(accept(safe->getText())){if(safe)*previous=safe->getText();}else if(safe)safe->setText(*previous,false);};editor.onFocusLost=commit;editor.onReturnKey=[safe=Component::SafePointer<TextEditor>(&editor),commit]{commit();if(safe)safe->giveAwayKeyboardFocus();};}
// The listener belongs to the dialog root and is destroyed with it.
class OutsideTextCommitter final:private MouseListener,private ComponentListener {
    Component& root;
public:
    explicit OutsideTextCommitter(Component& owner):root(owner){root.addMouseListener(this,true);root.addComponentListener(this);}
    ~OutsideTextCommitter()override{root.removeMouseListener(this);root.removeComponentListener(this);}
    void mouseDown(const MouseEvent& event)override{if(!primaryPointer(event))return;auto* field=dynamic_cast<TextEditor*>(Component::getCurrentlyFocusedComponent());if(field&&!field->isMultiLine()&&!field->isReadOnly()&&event.originalComponent!=field&&!field->isParentOf(event.originalComponent))field->giveAwayKeyboardFocus();}
    void componentBeingDeleted(Component&)override{delete this;}
};
inline void confirmSingleLineEditors(Component& root,bool installOutside=true){if(installOutside&&!bool(root.getProperties()["outsideTextCommit"])){root.getProperties().set("outsideTextCommit",true);new OutsideTextCommitter(root);}if(auto* editor=dynamic_cast<TextEditor*>(&root);editor&&!editor->isMultiLine()&&!bool(editor->getProperties()["enterConfirms"])){editor->getProperties().set("enterConfirms",true);auto original=editor->onReturnKey;editor->onReturnKey=[safe=Component::SafePointer<TextEditor>(editor),original]{if(original)original();if(safe)safe->giveAwayKeyboardFocus();};}for(auto* child:root.getChildren())confirmSingleLineEditors(*child,false);}
inline void transportFeedback(TextButton& button,int state){button.setColour(TextButton::buttonOnColourId,state==2?Colour(0xff8b6428):Colour(0xff7544d7));button.setToggleState(state!=0,dontSendNotification);}
inline void primaryButton(TextButton& button){button.setColour(TextButton::buttonColourId,Colour(0xff7544d7));button.setColour(TextButton::textColourOffId,Colours::white);}
class EditPanel:public Component{
public:
    EditPanel(){setWantsKeyboardFocus(true);}
    std::function<void(bool)> finished;
    virtual bool modified()const=0;
    virtual void apply()=0;
    virtual void discard()=0;
    bool keyPressed(const KeyPress& key)override{if(key.getKeyCode()==KeyPress::escapeKey)return true;return false;}
    void request(bool accepted){if(!accepted&&modified()){AlertWindow::showAsync(MessageBoxOptions().withTitle("ZLPlay").withAssociatedComponent(this).withMessage(tr("Descartar as alterações desta edição?","Discard changes from this editor?","¿Descartar los cambios de esta edición?")).withButton(tr("Descartar alterações","Discard changes","Descartar cambios"),1).withButton(tr("Continuar editando","Continue editing","Seguir editando"),0),[safe=Component::SafePointer<EditPanel>(this)](int answer){if(safe&&answer==1&&safe->finished)safe->finished(false);});}else if(finished)finished(accepted);}
};
class AudioEditPanel:public EditPanel {
public:
    std::function<int()> transportStatus;
    virtual const Project& previewState()const=0;
    virtual bool controlGain(const String& id,double value)=0;
    virtual void toggleSnap(){}
};
class MagnetButton final:public TextButton {
public:
    explicit MagnetButton(String description){setTooltip(description);setName(description);setClickingTogglesState(true);}
    void paintButton(Graphics& g,bool over,bool down)override{getLookAndFeel().drawButtonBackground(g,*this,findColour(getToggleState()?buttonOnColourId:buttonColourId),over,down);float cx=getWidth()*.5f,cy=getHeight()*.5f-2;Path magnet;magnet.startNewSubPath(cx-7,cy-7);magnet.lineTo(cx-7,cy+2);magnet.quadraticTo(cx-7,cy+9,cx,cy+9);magnet.quadraticTo(cx+7,cy+9,cx+7,cy+2);magnet.lineTo(cx+7,cy-7);g.setColour(getToggleState()?Colours::white:Colour(0xffa6b7cf));g.strokePath(magnet,PathStrokeType(3,PathStrokeType::curved,PathStrokeType::rounded));g.setColour(Colour(0xff50d4dc));g.fillRect(cx-9,cy-9,4.f,5.f);g.fillRect(cx+5,cy-9,4.f,5.f);}
};
inline void enableDialogMaximise(DialogWindow* window){if(!window)return;window->setResizable(true,false);window->setTitleBarHeight(32);window->setTitleBarButtonsRequired(DocumentWindow::maximiseButton|DocumentWindow::closeButton,false);}
inline DialogWindow* launchCompactDialog(DialogWindow::LaunchOptions& options,LookAndFeel& theme){options.resizable=false;auto* window=options.create();window->setLookAndFeel(&theme);window->setResizable(false,false);window->setTitleBarHeight(32);window->setTitleBarButtonsRequired(DocumentWindow::closeButton,false);confirmSingleLineEditors(*window);window->enterModalState(true,nullptr,true);return window;}
inline DialogWindow* launchResizableDialog(DialogWindow::LaunchOptions& options,LookAndFeel& theme){options.resizable=true;auto* window=options.create();window->setLookAndFeel(&theme);enableDialogMaximise(window);confirmSingleLineEditors(*window);window->enterModalState(true,nullptr,true);return window;}
class EditorWindow final:public DialogWindow{
    EditPanel* panel=nullptr;
    bool ended=false;
    std::function<void()> afterClose;
public:
    EditorWindow(String title,std::unique_ptr<EditPanel> content,Component& parent,bool maximise=true):DialogWindow(title,Colour(0xff111b29),false){
        setUsingNativeTitleBar(false);enableDialogMaximise(this);setLookAndFeel(&parent.getLookAndFeel());panel=content.get();int w=content->getWidth(),h=content->getHeight(),minW=int(content->getProperties().getWithDefault("minWidth",780)),minH=int(content->getProperties().getWithDefault("minHeight",600));setContentOwned(content.release(),true);setResizable(true,false);auto* display=Desktop::getInstance().getDisplays().getDisplayForRect(parent.getScreenBounds());auto area=display?display->userArea:juce::Rectangle<int>(0,0,1280,800);int maxW=std::max(600,area.getWidth()-32),maxH=std::max(480,area.getHeight()-32);setResizeLimits(std::min(minW,maxW),std::min(minH,maxH),std::max(maxW,2000),std::max(maxH,1400));centreAroundComponent(&parent,std::min(w,maxW),std::min(h,maxH));
        if(!maximise){setResizable(false,false);setTitleBarButtonsRequired(DocumentWindow::closeButton,false);}
        confirmSingleLineEditors(*panel);panel->finished=[safe=Component::SafePointer<EditorWindow>(this)](bool accept){if(!safe||safe->ended)return;safe->ended=true;if(accept)safe->panel->apply();else safe->panel->discard();safe->exitModalState(accept?1:0);};enterModalState(true,nullptr,true);
    }
    ~EditorWindow()override{if(afterClose)MessageManager::callAsync(std::move(afterClose));}
    void whenClosed(std::function<void()> callback){afterClose=std::move(callback);}
    bool keyPressed(const KeyPress& key)override{if(key.getKeyCode()==KeyPress::escapeKey){if(panel)panel->keyPressed(key);return true;}return DialogWindow::keyPressed(key);}
    void closeButtonPressed()override{if(panel)panel->request(false);}
    void abandon(){if(!ended&&panel){ended=true;panel->discard();}exitModalState(0);}
};
}

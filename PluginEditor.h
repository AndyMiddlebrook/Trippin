#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

static const juce::Colour kCBg     { 0xff0a140a };
static const juce::Colour kCGreen  { 0xff39ff14 };
static const juce::Colour kCYellow { 0xfff5c842 };
static const juce::Colour kCDim    { 0xff1a3a1a };
static const juce::Colour kCBorder { 0xff1a3a1a };
static const juce::Colour kCSteel  { 0xff7acc8a };
static const juce::Colour kCGreenDim { 0xff0a280a };

class ClassicKnobLAF : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float sliderPos,float startAngle,float endAngle,juce::Slider&) override
    {
        auto bounds=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(4.0f);
        auto centre=bounds.getCentre(); auto radius=bounds.getWidth()*0.5f;
        g.setColour(kCDim); g.fillEllipse(bounds);
        g.setColour(kCGreen); g.drawEllipse(bounds,2.0f);
        float angle=startAngle+sliderPos*(endAngle-startAngle);
        float dotX=centre.x+std::sin(angle)*radius*0.65f;
        float dotY=centre.y-std::cos(angle)*radius*0.65f;
        g.setColour(kCGreen); g.fillEllipse(dotX-3.5f,dotY-3.5f,7.0f,7.0f);
    }
};
class ClassicButtonLAF : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool,bool) override
    {
        auto bounds=b.getLocalBounds().toFloat().reduced(2.0f); bool on=b.getToggleState();
        g.setColour(on?kCGreen:kCDim); g.fillRoundedRectangle(bounds,8.0f);
        g.setColour(kCGreen); g.drawRoundedRectangle(bounds,8.0f,2.5f);
        if(on){g.setColour(kCGreen.withAlpha(0.18f));g.fillRoundedRectangle(bounds.expanded(5.0f),12.0f);}
    }
    void drawButtonText(juce::Graphics& g,juce::TextButton& b,bool,bool) override
    {
        g.setColour(b.getToggleState()?kCBg:kCGreen);
        g.setFont(juce::Font(juce::FontOptions().withHeight(12.0f).withStyle("Bold")));
        g.drawText(b.getButtonText(),b.getLocalBounds(),juce::Justification::centred);
    }
};

class CScopeComponent : public juce::Component, public juce::Timer
{
public:
    CScopeComponent(){startTimerHz(30);}
    ~CScopeComponent() override{stopTimer();}
    void setProcessor(ClassicPhaseAudioProcessor* p){processor=p;}
    void paint(juce::Graphics& g) override
    {
        auto b=getLocalBounds();
        g.setColour(juce::Colours::black);g.fillRect(b);
        g.setColour(kCGreen);g.drawRect(b.toFloat(),1.5f);
        if(!processor)return;
        int w=b.getWidth(),h=b.getHeight(); float midY=(float)h*0.5f;
        constexpr int sz=ClassicPhaseAudioProcessor::scopeSize;
        int readPos=processor->scopeWritePos.load(std::memory_order_acquire);
        float snap[sz]; for(int i=0;i<sz;++i) snap[i]=processor->scopeData[(readPos+i)%sz];
        float peak=0.0f; for(int i=0;i<sz;++i) peak=std::max(peak,std::fabs(snap[i]));
        float scale=(peak>0.001f)?((float)h*0.4f/peak):((float)h*0.4f);
        juce::Path wave;
        for(int px=0;px<w;++px){float y=juce::jlimit(0.0f,(float)h,midY-snap[(px*sz/w)%sz]*scale);if(px==0)wave.startNewSubPath((float)px,y);else wave.lineTo((float)px,y);}
        g.setColour(kCGreen);g.strokePath(wave,juce::PathStrokeType(1.5f));
    }
    void timerCallback() override{repaint();}
private:
    ClassicPhaseAudioProcessor* processor=nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CScopeComponent)
};

class ClassicPhaseAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         public juce::Timer
{
public:
    ClassicPhaseAudioProcessorEditor(ClassicPhaseAudioProcessor&);
    ~ClassicPhaseAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override
    {
        circuitPulsePhase = std::fmod(circuitPulsePhase + 0.004f, 1.0f);
        repaint();
    }
private:
    ClassicPhaseAudioProcessor& audioProcessor;
    CScopeComponent scope;
    juce::Label emojiLabel,titleLabel,subtitleLabel;
    juce::Slider rateSlider,depthSlider,resonanceSlider,mixSlider;
    juce::Label  rateLabel,depthLabel,resonanceLabel,mixLabel;
    juce::Label  rateValue,depthValue,resonanceValue,mixValue;
    juce::TextButton bypassButton{"BYPASS"};
    juce::Label      bypassLabel;
    juce::ComboBox   presetBox;
    juce::Label      presetLabel;
    juce::Label footerLabel;
    ClassicKnobLAF   knobLAF;
    ClassicButtonLAF buttonLAF;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAtt,depthAtt,resonanceAtt,mixAtt;
    void drawLightningBranch(juce::Graphics&,float,float,float,float,float,int);
    void drawLightning(juce::Graphics&);
    void drawElectronicsBackground(juce::Graphics&);
    float circuitPulsePhase = 0.0f;
    juce::Random rng{22222LL};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClassicPhaseAudioProcessorEditor)
};

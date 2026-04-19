#include "PluginProcessor.h"
#include "PluginEditor.h"

void ClassicPhaseAudioProcessorEditor::drawLightningBranch(juce::Graphics& g,float x1,float y1,float angleDeg,float length,float thickness,int depth)
{
    if(depth<=0||length<4.0f)return;
    float rad=angleDeg*(juce::MathConstants<float>::pi/180.0f);
    float x2=x1+std::sin(rad)*length, y2=y1+std::cos(rad)*length;
    juce::Path seg; seg.startNewSubPath(x1,y1); seg.lineTo(x2,y2);
    g.setColour(kCYellow);
    g.strokePath(seg,juce::PathStrokeType(std::max(thickness,0.3f)));
    float spread=15.0f+rng.nextFloat()*20.0f;
    float childLen=length*(0.55f+rng.nextFloat()*0.15f);
    drawLightningBranch(g,x2,y2,angleDeg+spread,childLen,thickness-0.4f,depth-1);
    drawLightningBranch(g,x2,y2,angleDeg-spread,childLen,thickness-0.4f,depth-1);
}

void ClassicPhaseAudioProcessorEditor::drawLightning(juce::Graphics& g)
{
    rng.setSeed(22222LL);
    float w=(float)getWidth();
    g.beginTransparencyLayer(0.50f);  // medium presence — classic
    int numBolts=7+rng.nextInt(4);
    for(int i=0;i<numBolts;++i)
    {
        float startX=20.0f+rng.nextFloat()*(w-40.0f);
        drawLightningBranch(g,startX,-10.0f+rng.nextFloat()*15.0f,-15.0f+rng.nextFloat()*30.0f,65.0f+rng.nextFloat()*65.0f,1.8f,6);
    }
    g.endTransparencyLayer();
}

ClassicPhaseAudioProcessorEditor::ClassicPhaseAudioProcessorEditor(ClassicPhaseAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    scope.setProcessor(&audioProcessor);
    addAndMakeVisible(scope);

    // 🌀 spinning — adds feedback character
    emojiLabel.setText(juce::CharPointer_UTF8("\xf0\x9f\x8c\x80"),juce::dontSendNotification);
    emojiLabel.setFont(juce::Font(juce::FontOptions().withHeight(28.0f)));
    emojiLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(emojiLabel);

    titleLabel.setText("TRIPPIN",juce::dontSendNotification);
    titleLabel.setFont(juce::Font(juce::FontOptions().withHeight(22.0f).withStyle("Bold")));
    titleLabel.setColour(juce::Label::textColourId,kCGreen);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText(juce::CharPointer_UTF8("Trippin \xc2\xb7 The Physics of Sound"),juce::dontSendNotification);
    subtitleLabel.setFont(juce::Font(juce::FontOptions().withHeight(12.0f)));
    subtitleLabel.setColour(juce::Label::textColourId,kCSteel);
    subtitleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(subtitleLabel);

    auto setupKnob=[&](juce::Slider& s){s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);s.setLookAndFeel(&knobLAF);addAndMakeVisible(s);};
    setupKnob(rateSlider);setupKnob(depthSlider);setupKnob(resonanceSlider);setupKnob(mixSlider);

    auto setupLabel=[&](juce::Label& l,const juce::String& t){l.setText(t,juce::dontSendNotification);l.setFont(juce::Font(juce::FontOptions().withHeight(11.0f)));l.setColour(juce::Label::textColourId,kCSteel);l.setJustificationType(juce::Justification::centred);addAndMakeVisible(l);};
    setupLabel(rateLabel,"RATE");setupLabel(depthLabel,"DEPTH");setupLabel(resonanceLabel,"RESONANCE");setupLabel(mixLabel,"MIX");

    auto setupValue=[&](juce::Label& l){l.setText("0",juce::dontSendNotification);l.setFont(juce::Font(juce::FontOptions().withHeight(11.0f)));l.setColour(juce::Label::textColourId,kCGreen);l.setJustificationType(juce::Justification::centred);addAndMakeVisible(l);};
    setupValue(rateValue);setupValue(depthValue);setupValue(resonanceValue);setupValue(mixValue);

    rateSlider.onValueChange=[this]{rateValue.setText(juce::String(rateSlider.getValue(),2),juce::dontSendNotification);};
    depthSlider.onValueChange=[this]{depthValue.setText(juce::String((int)depthSlider.getValue()),juce::dontSendNotification);};
    resonanceSlider.onValueChange=[this]{resonanceValue.setText(juce::String((int)resonanceSlider.getValue()),juce::dontSendNotification);};
    mixSlider.onValueChange=[this]{mixValue.setText(juce::String((int)mixSlider.getValue()),juce::dontSendNotification);};

    bypassButton.setClickingTogglesState(true);bypassButton.setLookAndFeel(&buttonLAF);
    bypassButton.onClick=[this]{audioProcessor.bypassed.store(bypassButton.getToggleState());bypassLabel.setText(bypassButton.getToggleState()?"ON":"OFF",juce::dontSendNotification);repaint();};
    addAndMakeVisible(bypassButton);

    bypassLabel.setText("OFF",juce::dontSendNotification);
    bypassLabel.setFont(juce::Font(juce::FontOptions().withHeight(11.0f)));
    bypassLabel.setColour(juce::Label::textColourId,kCSteel);
    bypassLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(bypassLabel);

    footerLabel.setText("The Physics of Sound",juce::dontSendNotification);
    footerLabel.setFont(juce::Font(juce::FontOptions().withHeight(10.0f)));
    footerLabel.setColour(juce::Label::textColourId,juce::Colour(0xff336633));
    footerLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(footerLabel);

    // Preset selector
    presetLabel.setText("PRESET",juce::dontSendNotification);
    presetLabel.setFont(juce::Font(juce::FontOptions().withHeight(10.0f)));
    presetLabel.setColour(juce::Label::textColourId,kCSteel);
    presetLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(presetLabel);

    presetBox.addItem("-- Select Preset --",  1);
    presetBox.addItem("Slow Vintage Sweep",    2);
    presetBox.addItem("Funk Classic",          3);
    presetBox.addItem("Wide Pad Motion",       4);
    presetBox.addItem("Resonant Swirl",        5);
    presetBox.addItem("Deep Feedback",         6);
    presetBox.addItem("Vocal Vowel",           7);
    presetBox.addItem("Fast Flutter",          8);
    presetBox.addItem("Slow Ambient",          9);
    presetBox.addItem("Mid Chorus Hybrid",    10);
    presetBox.addItem("Synth Sweep",          11);
    presetBox.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff050e05));
    presetBox.setColour(juce::ComboBox::textColourId,      kCGreen);
    presetBox.setColour(juce::ComboBox::outlineColourId,   kCBorder);
    presetBox.setColour(juce::ComboBox::arrowColourId,     kCGreen);
    presetBox.setSelectedId(1,juce::dontSendNotification);
    presetBox.onChange=[this]
    {
        struct P { float rate, depth, resonance, mix; };
        const P presets[] = {
            { 0,    0,   0,  0   },  // placeholder
            { 0.3f, 80, 20, 60  },  // Slow Vintage Sweep
            { 1.8f, 70, 40, 55  },  // Funk Classic
            { 0.6f, 75, 55, 65  },  // Wide Pad Motion
            { 1.2f, 85, 70, 60  },  // Resonant Swirl
            { 0.5f, 90, 85, 65  },  // Deep Feedback
            { 1.0f, 80, 65, 55  },  // Vocal Vowel
            { 6.0f, 60, 40, 50  },  // Fast Flutter
            { 0.2f, 85, 30, 70  },  // Slow Ambient
            { 1.5f, 75, 60, 60  },  // Mid Chorus Hybrid
            { 3.5f, 80, 50, 55  },  // Synth Sweep
        };
        int id=presetBox.getSelectedId();
        if(id<2||id>11)return;
        const auto& p=presets[id-1];
        rateSlider     .setValue(p.rate,      juce::sendNotification);
        depthSlider    .setValue(p.depth,     juce::sendNotification);
        resonanceSlider.setValue(p.resonance, juce::sendNotification);
        mixSlider      .setValue(p.mix,       juce::sendNotification);
        presetBox.setSelectedId(1,juce::dontSendNotification);
    };
    addAndMakeVisible(presetBox);

    rateAtt=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,"rate",rateSlider);
    depthAtt=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,"depth",depthSlider);
    resonanceAtt=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,"resonance",resonanceSlider);
    mixAtt=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,"mix",mixSlider);

    rateValue.setText(juce::String(rateSlider.getValue(),2),juce::dontSendNotification);
    depthValue.setText(juce::String((int)depthSlider.getValue()),juce::dontSendNotification);
    resonanceValue.setText(juce::String((int)resonanceSlider.getValue()),juce::dontSendNotification);
    mixValue.setText(juce::String((int)mixSlider.getValue()),juce::dontSendNotification);

    setSize(500,500);
}

ClassicPhaseAudioProcessorEditor::~ClassicPhaseAudioProcessorEditor()
{
    rateSlider.setLookAndFeel(nullptr);depthSlider.setLookAndFeel(nullptr);
    resonanceSlider.setLookAndFeel(nullptr);mixSlider.setLookAndFeel(nullptr);
    bypassButton.setLookAndFeel(nullptr);
}

void ClassicPhaseAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(kCBg);
    drawLightning(g);
    juce::Rectangle<float> ec(10.0f,12.0f,48.0f,48.0f);
    g.setColour(kCDim);g.fillEllipse(ec);g.setColour(kCGreen);g.drawEllipse(ec,2.0f);
    bool active=!bypassButton.getToggleState();
    juce::Rectangle<float> led(476.0f,28.0f,14.0f,14.0f);
    g.setColour(active?kCGreen:kCBorder);g.fillEllipse(led);
    if(active){g.setColour(kCGreen.withAlpha(0.3f));g.fillEllipse(led.expanded(4.0f));}
    g.setColour(kCGreen);g.drawEllipse(led,1.0f);
}

void ClassicPhaseAudioProcessorEditor::resized()
{
    emojiLabel.setBounds(10,12,48,48);titleLabel.setBounds(68,8,400,34);subtitleLabel.setBounds(68,44,400,20);
    scope.setBounds(10,74,480,80);
    const int knobW=80,knobY=164,labelY=knobY+knobW+4,valueY=labelY+18;
    int cols[]={62,187,312,437};
    rateSlider.setBounds(cols[0]-knobW/2,knobY,knobW,knobW);depthSlider.setBounds(cols[1]-knobW/2,knobY,knobW,knobW);
    resonanceSlider.setBounds(cols[2]-knobW/2,knobY,knobW,knobW);mixSlider.setBounds(cols[3]-knobW/2,knobY,knobW,knobW);
    rateLabel.setBounds(cols[0]-knobW/2,labelY,knobW,18);depthLabel.setBounds(cols[1]-knobW/2,labelY,knobW,18);
    resonanceLabel.setBounds(cols[2]-knobW/2,labelY,knobW,18);mixLabel.setBounds(cols[3]-knobW/2,labelY,knobW,18);
    rateValue.setBounds(cols[0]-knobW/2,valueY,knobW,16);depthValue.setBounds(cols[1]-knobW/2,valueY,knobW,16);
    resonanceValue.setBounds(cols[2]-knobW/2,valueY,knobW,16);mixValue.setBounds(cols[3]-knobW/2,valueY,knobW,16);
    const int bypassY=valueY+16+30;
    bypassButton.setBounds(420,bypassY,60,40);bypassLabel.setBounds(420,bypassY+42,60,16);
    presetLabel.setBounds(10,getHeight()-52,60,14);
    presetBox  .setBounds(10,getHeight()-36,300,28);
    footerLabel.setBounds(0,getHeight()-16,500,16);
}

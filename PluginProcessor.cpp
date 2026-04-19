#include "PluginProcessor.h"
#include "PluginEditor.h"

ClassicPhaseAudioProcessor::ClassicPhaseAudioProcessor()
    : AudioProcessor (BusesProperties()
                     .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    std::mt19937 rng(22222);
    std::uniform_real_distribution<float> dist(-0.05f,0.05f);
    for (auto& d : stageDrift) d = 1.0f + dist(rng);
}
ClassicPhaseAudioProcessor::~ClassicPhaseAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout ClassicPhaseAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>("rate","Rate",juce::NormalisableRange<float>(0.05f,12.0f,0.01f,0.4f),0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("depth","Depth",0.0f,100.0f,80.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("resonance","Resonance",0.0f,95.0f,40.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mix","Mix",0.0f,100.0f,100.0f));
    return layout;
}

const juce::String ClassicPhaseAudioProcessor::getName() const { return JucePlugin_Name; }
bool ClassicPhaseAudioProcessor::acceptsMidi()  const { return false; }
bool ClassicPhaseAudioProcessor::producesMidi() const { return false; }
bool ClassicPhaseAudioProcessor::isMidiEffect() const { return false; }
double ClassicPhaseAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int  ClassicPhaseAudioProcessor::getNumPrograms()    { return 1; }
int  ClassicPhaseAudioProcessor::getCurrentProgram() { return 0; }
void ClassicPhaseAudioProcessor::setCurrentProgram(int) {}
const juce::String ClassicPhaseAudioProcessor::getProgramName(int) { return {}; }
void ClassicPhaseAudioProcessor::changeProgramName(int,const juce::String&) {}

float ClassicPhaseAudioProcessor::freqToCoeff(float freq) const noexcept
{
    float wc = 2.0f*juce::MathConstants<float>::pi*freq/(float)currentSampleRate;
    float t = std::tan(wc*0.5f);
    return (1.0f-t)/(1.0f+t);
}

void ClassicPhaseAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate=sampleRate; lfoPhaseL=0.0f; feedbackL=feedbackR=0.0f;
    for(auto& s:stagesL) s.reset(); for(auto& s:stagesR) s.reset();
}
void ClassicPhaseAudioProcessor::releaseResources() {}

bool ClassicPhaseAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if(layouts.getMainOutputChannelSet()!=juce::AudioChannelSet::mono()
    && layouts.getMainOutputChannelSet()!=juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainOutputChannelSet()==layouts.getMainInputChannelSet();
}

void ClassicPhaseAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    int numSamples=buffer.getNumSamples(), numChannels=buffer.getNumChannels();
    if(bypassed.load())
    {
        if(numChannels>0){auto* d=buffer.getReadPointer(0);int pos=scopeWritePos.load(std::memory_order_relaxed);for(int i=0;i<numSamples;++i){scopeData[pos]=d[i];pos=(pos+1)%scopeSize;}scopeWritePos.store(pos,std::memory_order_relaxed);}
        return;
    }
    float rate=*apvts.getRawParameterValue("rate");
    float depth=*apvts.getRawParameterValue("depth")/100.0f;
    float resonance=*apvts.getRawParameterValue("resonance")/100.0f;
    float mix=*apvts.getRawParameterValue("mix")/100.0f;
    float lfoInc=rate/(float)currentSampleRate;
    const float minFreq=300.0f, maxFreq=2500.0f;
    auto* dataL=buffer.getWritePointer(0);
    auto* dataR=(numChannels>1)?buffer.getWritePointer(1):nullptr;
    for(int i=0;i<numSamples;++i)
    {
        lfoPhaseL+=lfoInc; if(lfoPhaseL>=1.0f) lfoPhaseL-=1.0f;
        float lfo=std::fabs(lfoPhaseL*2.0f-1.0f);
        float mod=minFreq+lfo*depth*(maxFreq-minFreq);
        float xL=dataL[i];
        float inL=std::tanh(xL+feedbackL*resonance);
        for(int s=0;s<numStages;++s){float f=juce::jlimit(50.0f,18000.0f,mod*stageDrift[s]);stagesL[s].setCoefficient(freqToCoeff(f));inL=stagesL[s].process(inL);}
        feedbackL=std::tanh(inL); dataL[i]=xL*(1.0f-mix)+inL*mix;
        if(dataR){float xR=dataR[i];float inR=std::tanh(xR+feedbackR*resonance);for(int s=0;s<numStages;++s){float f=juce::jlimit(50.0f,18000.0f,mod*stageDrift[s]);stagesR[s].setCoefficient(freqToCoeff(f));inR=stagesR[s].process(inR);}feedbackR=std::tanh(inR);dataR[i]=xR*(1.0f-mix)+inR*mix;}
    }
    if(numChannels>0){auto* d=buffer.getReadPointer(0);int pos=scopeWritePos.load(std::memory_order_relaxed);for(int i=0;i<numSamples;++i){scopeData[pos]=d[i];pos=(pos+1)%scopeSize;}scopeWritePos.store(pos,std::memory_order_relaxed);}
}

bool ClassicPhaseAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* ClassicPhaseAudioProcessor::createEditor() { return new ClassicPhaseAudioProcessorEditor(*this); }
void ClassicPhaseAudioProcessor::getStateInformation(juce::MemoryBlock& destData){auto state=apvts.copyState();std::unique_ptr<juce::XmlElement> xml(state.createXml());copyXmlToBinary(*xml,destData);}
void ClassicPhaseAudioProcessor::setStateInformation(const void* data,int sizeInBytes){std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data,sizeInBytes));if(xmlState&&xmlState->hasTagName(apvts.state.getType()))apvts.replaceState(juce::ValueTree::fromXml(*xmlState));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ClassicPhaseAudioProcessor(); }

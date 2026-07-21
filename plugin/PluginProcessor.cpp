#include "PluginProcessor.h"

CreatureProcessor::CreatureProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state_(*this, nullptr, "PARAMETERS", makeLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout CreatureProcessor::makeLayout() {
    using P = juce::AudioParameterFloat;
    using I = juce::AudioParameterInt;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<P>("mix", "Creature", juce::NormalisableRange<float>(0, 1), 1));
    l.add(std::make_unique<P>("transpose", "Descent", juce::NormalisableRange<float>(-48, 24, 1), -24));
    l.add(std::make_unique<P>("formant", "Formant", juce::NormalisableRange<float>(-12, 12), -2));
    l.add(std::make_unique<I>("bands", "Bands", 8, 64, 32));
    l.add(std::make_unique<P>("attack", "Attack", juce::NormalisableRange<float>(0.1f, 50, 0.01f, 0.35f), 2));
    l.add(std::make_unique<P>("release", "Release", juce::NormalisableRange<float>(2, 500, 0.1f, 0.35f), 35));
    l.add(std::make_unique<P>("air", "Air", juce::NormalisableRange<float>(0, 1), .18f));
    l.add(std::make_unique<P>("glass", "Glass", juce::NormalisableRange<float>(0, 1), .12f));
    l.add(std::make_unique<P>("stereo", "Stereo", juce::NormalisableRange<float>(0, 1), .35f));
    l.add(std::make_unique<P>("output", "Output", juce::NormalisableRange<float>(-24, 6), -6));
    return l;
}

void CreatureProcessor::prepareToPlay(double sr, int block) {
    dsp_.prepare(sr, block, juce::jmax(1, getTotalNumOutputChannels()));
}

bool CreatureProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    return l.getMainInputChannelSet() == l.getMainOutputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
         || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo());
}

void CreatureProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;

    // Some hosts and validators briefly call processBlock while buses are being
    // reconfigured. Do not dereference channel 0 until a real audio bus exists.
    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    for (int channel = inputChannels; channel < outputChannels; ++channel)
        b.clear(channel, 0, b.getNumSamples());
    if (b.getNumChannels() == 0 || outputChannels == 0)
        return;

    creature::Parameters p;
    p.mix = state_.getRawParameterValue("mix")->load();
    p.carrierTranspose = state_.getRawParameterValue("transpose")->load();
    p.formantShift = state_.getRawParameterValue("formant")->load();
    p.bands = static_cast<int>(state_.getRawParameterValue("bands")->load());
    p.attackMs = state_.getRawParameterValue("attack")->load();
    p.releaseMs = state_.getRawParameterValue("release")->load();
    p.air = state_.getRawParameterValue("air")->load();
    p.glass = state_.getRawParameterValue("glass")->load();
    p.stereo = state_.getRawParameterValue("stereo")->load();
    p.outputDb = state_.getRawParameterValue("output")->load();
    dsp_.setParameters(p);
    const auto channelsToProcess = juce::jmin(2, b.getNumChannels(), outputChannels);
    std::array<float*, 2> ptrs{b.getWritePointer(0), channelsToProcess > 1 ? b.getWritePointer(1) : nullptr};
    dsp_.process(ptrs.data(), channelsToProcess, b.getNumSamples());
}

juce::AudioProcessorEditor* CreatureProcessor::createEditor() { return new juce::GenericAudioProcessorEditor(*this); }
void CreatureProcessor::getStateInformation(juce::MemoryBlock& data) {
    if (auto xml = state_.copyState().createXml()) copyXmlToBinary(*xml, data);
}
void CreatureProcessor::setStateInformation(const void* data, int bytes) {
    if (auto xml = getXmlFromBinary(data, bytes)) state_.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CreatureProcessor(); }

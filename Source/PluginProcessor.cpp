#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout CrimsonGlitchProcessor::createLayout()
{
    using APF = juce::AudioParameterFloat;
    using API = juce::AudioParameterInt;
    using APC = juce::AudioParameterChoice;
    using NR = juce::NormalisableRange<float>;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<APF>(juce::ParameterID { "chance", 1 }, "Chance", NR(0.0f, 1.0f, 0.001f), 0.35f));
    p.push_back(std::make_unique<APC>(juce::ParameterID { "rate", 1 }, "Rate",
        juce::StringArray { "1/4", "1/8", "1/16", "1/32" }, 2));
    p.push_back(std::make_unique<APC>(juce::ParameterID { "slice", 1 }, "Slice Size",
        juce::StringArray { "1/16", "1/32", "1/64", "1/128" }, 1));
    p.push_back(std::make_unique<API>(juce::ParameterID { "repeats", 1 }, "Repeats", 1, 8, 4));
    p.push_back(std::make_unique<APF>(juce::ParameterID { "cutouts", 1 }, "Cut-outs", NR(0.0f, 1.0f, 0.001f), 0.25f));
    p.push_back(std::make_unique<APF>(juce::ParameterID { "reverse", 1 }, "Reverse", NR(0.0f, 1.0f, 0.001f), 0.2f));
    p.push_back(std::make_unique<APF>(juce::ParameterID { "variation", 1 }, "Variation", NR(0.0f, 1.0f, 0.001f), 0.3f));
    p.push_back(std::make_unique<APF>(juce::ParameterID { "crush", 1 }, "Crush", NR(0.0f, 1.0f, 0.001f), 0.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID { "mix", 1 }, "Mix", NR(0.0f, 1.0f, 0.001f), 1.0f));

    return { p.begin(), p.end() };
}

CrimsonGlitchProcessor::CrimsonGlitchProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
    chanceParam    = apvts.getRawParameterValue("chance");
    rateParam      = apvts.getRawParameterValue("rate");
    sliceParam     = apvts.getRawParameterValue("slice");
    repeatsParam   = apvts.getRawParameterValue("repeats");
    cutoutsParam   = apvts.getRawParameterValue("cutouts");
    reverseParam   = apvts.getRawParameterValue("reverse");
    variationParam = apvts.getRawParameterValue("variation");
    crushParam     = apvts.getRawParameterValue("crush");
    mixParam       = apvts.getRawParameterValue("mix");
}

bool CrimsonGlitchProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void CrimsonGlitchProcessor::prepareToPlay(double sampleRate, int)
{
    engine.prepare(sampleRate);
    freeCounter = 0.0;
    freeStep = 0;
}

void CrimsonGlitchProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin(2, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();
    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear(ch, 0, numSamples);
    if (numCh == 0) return;

    static const int rates[4] = { 4, 8, 16, 32 };
    static const int slices[4] = { 16, 32, 64, 128 };

    GlitchParams p;
    p.chance    = chanceParam->load();
    p.rateDiv   = rates[juce::jlimit(0, 3, (int) rateParam->load())];
    p.sliceDiv  = slices[juce::jlimit(0, 3, (int) sliceParam->load())];
    p.repeats   = juce::jlimit(1, 8, (int) std::round(repeatsParam->load()));
    p.cutouts   = cutoutsParam->load();
    p.reverse   = reverseParam->load();
    p.variation = variationParam->load();
    p.crush     = crushParam->load();
    p.mix       = mixParam->load();

    // Tempo and position from the host (FL Studio provides both while playing)
    double bpm = 140.0, ppq = 0.0;
    bool synced = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (pos->getIsPlaying())
                if (auto q = pos->getPpqPosition()) { ppq = *q; synced = true; }
        }
    }
    bpm = juce::jlimit(40.0, 300.0, bpm);

    const double sr = getSampleRate();
    const double ppqPerSample = bpm / (60.0 * sr);
    const double stepSamples = sr * 60.0 / bpm * 4.0 / (double) p.rateDiv;

    for (int i = 0; i < numSamples; ++i)
    {
        long long stepIndex;
        if (synced)
        {
            stepIndex = (long long) std::floor((ppq + (double) i * ppqPerSample) * (double) p.rateDiv / 4.0);
        }
        else
        {
            // Transport stopped: free-run on the host tempo so it still glitches
            freeCounter += 1.0;
            if (freeCounter >= stepSamples) { freeCounter -= stepSamples; ++freeStep; }
            stepIndex = (1LL << 40) + freeStep;
        }

        float l = buffer.getSample(0, i);
        float r = numCh > 1 ? buffer.getSample(1, i) : l;
        engine.process(l, r, stepIndex, bpm, p);
        buffer.setSample(0, i, l);
        if (numCh > 1) buffer.setSample(1, i, r);
    }
}

juce::AudioProcessorEditor* CrimsonGlitchProcessor::createEditor()
{
    return new CrimsonGlitchEditor(*this);
}

void CrimsonGlitchProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void CrimsonGlitchProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CrimsonGlitchProcessor();
}

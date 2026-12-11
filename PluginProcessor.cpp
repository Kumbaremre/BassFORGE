#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Parametreler
juce::AudioProcessorValueTreeState::ParameterLayout BassForgeAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto hz = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz"
                                                      : String (roundToInt (v)) + " Hz"; };
    auto db = [] (float v, int) { return (v > 0.0f ? "+" : "") + String (v, 1) + " dB"; };
    auto pct = [] (float v, int) { return String (roundToInt (v)) + "%"; };

    NormalisableRange<float> xoverRange (40.0f, 300.0f, 1.0f);
    xoverRange.setSkewForCentre (110.0f);
    NormalisableRange<float> toneRange (500.0f, 20000.0f, 1.0f);
    toneRange.setSkewForCentre (4000.0f);

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "xover", 1 }, "Crossover", xoverRange, 110.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction (hz)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "sub", 1 }, "Sub",
                                                        NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
                                                        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode",
                                                         StringArray { "Warm", "Tape", "Grit", "Fold" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "harm", 1 }, "Harmonics",
                                                        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 60.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "tone", 1 }, "Tone", toneRange, 6000.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction (hz)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width",
                                                        NormalisableRange<float> (0.0f, 200.0f, 0.1f), 100.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                                                        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "clip", 1 }, "Clipper", true));

    return { p.begin(), p.end() };
}

//==============================================================================
// Saturasyon eğrileri
float BassForgeAudioProcessor::shape (int mode, float x) noexcept
{
    switch (mode)
    {
        case Warm: // simetrik tanh -> tek harmonikler, yumuşak ve dolgun
            return std::tanh (x);

        case Tape: // asimetrik -> çift harmonikler (2., 4.), sıcak bant hissi
        {
            constexpr float bias = 0.35f;
            return std::tanh (x + bias) - std::tanh (bias);
        }

        case Grit: // sert dizli clip -> agresif, trap 808'leri
        {
            const float a = std::abs (x);
            return x / std::pow (1.0f + a * a * a * a * a * a, 1.0f / 6.0f);
        }

        case Fold: // wavefolder -> metalik, reese/growl karakteri
            return std::sin (x);

        default:
            return x;
    }
}

float BassForgeAudioProcessor::driveToGain (int mode, float d) noexcept
{
    if (mode == Fold)
        return 1.0f + d * 5.0f;                              // 1x .. 6x (yaklaşık 2 katlama)
    return juce::Decibels::decibelsToGain (d * 36.0f);      // 0 .. +36 dB
}

float BassForgeAudioProcessor::driveToMakeup (int mode, float d) noexcept
{
    if (mode == Fold)
        return 0.8f;
    return juce::Decibels::decibelsToGain (-d * 10.0f);
}

float BassForgeAudioProcessor::softClip (float x) noexcept
{
    // -3 dB'ye kadar tamamen temiz, sonra yumuşakça 0 dBFS'e yaklaşır
    constexpr float knee = 0.7f, room = 1.0f - knee;
    const float a = std::abs (x);
    if (a <= knee)
        return x;
    return std::copysign (knee + room * std::tanh ((a - knee) / room), x);
}

//==============================================================================
BassForgeAudioProcessor::BassForgeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    pXover  = apvts.getRawParameterValue ("xover");
    pSub    = apvts.getRawParameterValue ("sub");
    pDrive  = apvts.getRawParameterValue ("drive");
    pMode   = apvts.getRawParameterValue ("mode");
    pHarm   = apvts.getRawParameterValue ("harm");
    pTone   = apvts.getRawParameterValue ("tone");
    pWidth  = apvts.getRawParameterValue ("width");
    pOutput = apvts.getRawParameterValue ("output");
    pClip   = apvts.getRawParameterValue ("clip");
}

bool BassForgeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void BassForgeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        2, osFactorLog2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling->initProcessing ((size_t) samplesPerBlock);
    setLatencySamples ((int) std::round (oversampling->getLatencyInSamples()));

    const double osRate = sampleRate * (1 << osFactorLog2);
    juce::dsp::ProcessSpec spec { osRate, (juce::uint32) (samplesPerBlock << osFactorLog2), 2 };

    splitter.prepare (spec);
    harmHP.prepare (spec);
    harmHP.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    toneLP.prepare (spec);
    toneLP.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    toneLP.setResonance (0.6f);

    for (auto* s : { &subGain, &driveGain, &makeup, &harmAmt, &width, &outGain })
        s->reset (osRate, 0.03);

    const int mode = (int) pMode->load();
    const float d = pDrive->load() / 100.0f;
    subGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pSub->load()));
    driveGain.setCurrentAndTargetValue (driveToGain (mode, d));
    makeup.setCurrentAndTargetValue (driveToMakeup (mode, d));
    harmAmt.setCurrentAndTargetValue (pHarm->load() / 100.0f);
    width.setCurrentAndTargetValue (pWidth->load() / 100.0f);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
}

void BassForgeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const int numCh = juce::jmin (numIn, numOut, 2);
    if (numCh == 0 || buffer.getNumSamples() == 0)
        return;

    // giriş metresi
    {
        float pk = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
            pk = juce::jmax (pk, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
        inputPeak.store (pk);
    }

    // parametreleri oku
    const int   mode = juce::jlimit (0, (int) NumModes - 1, (int) pMode->load());
    const float d    = pDrive->load() / 100.0f;
    const bool  clip = pClip->load() > 0.5f;

    splitter.setCutoffFrequency (pXover->load());
    harmHP.setCutoffFrequency (pXover->load());
    toneLP.setCutoffFrequency (pTone->load());

    subGain.setTargetValue (juce::Decibels::decibelsToGain (pSub->load()));
    driveGain.setTargetValue (driveToGain (mode, d));
    makeup.setTargetValue (driveToMakeup (mode, d));
    harmAmt.setTargetValue (pHarm->load() / 100.0f);
    width.setTargetValue (pWidth->load() / 100.0f);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    juce::dsp::AudioBlock<float> block (buffer);
    auto ioBlock = block.getSubsetChannelBlock (0, (size_t) numCh);
    auto up = oversampling->processSamplesUp (ioBlock);

    float* L = up.getChannelPointer (0);
    float* R = numCh > 1 ? up.getChannelPointer (1) : nullptr;
    const int n = (int) up.getNumSamples();

    float hPk = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float xl = L[i];
        const float xr = R != nullptr ? R[i] : xl;

        // 1) bantlara ayır
        float lowL, highL, lowR, highR;
        splitter.processSample (0, xl, lowL, highL);
        splitter.processSample (1, xr, lowR, highR);

        // 2) sub: mono ve temiz
        const float sub = 0.5f * (lowL + lowR) * subGain.getNextValue();

        // 3) harmonik üretici (tam bant sinyali sür -> sub'dan harmonik çıkar)
        const float g  = driveGain.getNextValue();
        const float mk = makeup.getNextValue();
        float hl = shape (mode, xl * g) * mk;
        float hr = shape (mode, xr * g) * mk;

        hl = harmHP.processSample (0, hl);   // sub'a çamur bulaştırmasın
        hr = harmHP.processSample (1, hr);
        hl = toneLP.processSample (0, hl);
        hr = toneLP.processSample (1, hr);

        const float amt = harmAmt.getNextValue();
        hl *= amt;
        hr *= amt;
        hPk = juce::jmax (hPk, std::abs (hl), std::abs (hr));

        // 4) üst bant = temiz üst + harmonikler, sonra stereo genişlik
        float tl = highL + hl;
        float tr = highR + hr;
        const float w = width.getNextValue();
        const float mid  = 0.5f * (tl + tr);
        const float side = 0.5f * (tl - tr) * w;
        tl = mid + side;
        tr = mid - side;

        // 5) topla, çıkış, clipper
        const float og = outGain.getNextValue();
        float ol = (sub + tl) * og;
        float orr = (sub + tr) * og;
        if (clip)
        {
            ol = softClip (ol);
            orr = softClip (orr);
        }

        if (R != nullptr)
        {
            L[i] = ol;
            R[i] = orr;
        }
        else
        {
            L[i] = 0.5f * (ol + orr);
        }
    }

    oversampling->processSamplesDown (ioBlock);

    harmPeak.store (hPk);
    {
        float pk = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
            pk = juce::jmax (pk, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
        outputPeak.store (pk);
    }
}

//==============================================================================
void BassForgeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BassForgeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* BassForgeAudioProcessor::createEditor()
{
    return new BassForgeAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BassForgeAudioProcessor();
}

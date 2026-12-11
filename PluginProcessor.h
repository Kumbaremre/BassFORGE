#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

/*
    BassForge - 808 / synth bass / reese için bas güçlendirici

    Sinyal akışı (4x oversampling içinde):

        giriş ──┬── LR4 crossover ──► LOW  ──► mono yap ──► SUB seviyesi ─────────────┐
                │                └─► HIGH (temiz üst bant) ───────────────┐            │
                │                                                         + ─► WIDTH ─┤
                └── DRIVE ─► saturasyon ─► HP (crossover) ─► TONE ─► HARMONICS ┘       + ─► OUTPUT ─► CLIP ─► çıkış

    Fikir: sub bölgesi temiz ve mono kalır (sistemde sağlam durur), saturasyonun
    ürettiği üst harmonikler ise telefon / laptop hoparlöründe bile 808'i duyulur yapar.
*/
class BassForgeAudioProcessor : public juce::AudioProcessor
{
public:
    enum Mode { Warm = 0, Tape, Grit, Fold, NumModes };

    BassForgeAudioProcessor();
    ~BassForgeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Arayüzdeki eğri çizimi de aynı fonksiyonları kullanır
    static float shape (int mode, float x) noexcept;
    static float driveToGain (int mode, float drive01) noexcept;
    static float driveToMakeup (int mode, float drive01) noexcept;
    static float softClip (float x) noexcept;

    juce::AudioProcessorValueTreeState apvts;

    // Arayüz metreleri için (audio thread yazar, GUI okur)
    std::atomic<float> inputPeak  { 0.0f };
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<float> harmPeak   { 0.0f };

private:
    static constexpr int osFactorLog2 = 2; // 2^2 = 4x oversampling

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    juce::dsp::LinkwitzRileyFilter<float> splitter;   // low/high ayırıcı
    juce::dsp::LinkwitzRileyFilter<float> harmHP;     // harmoniklerdeki sub'ı temizler
    juce::dsp::StateVariableTPTFilter<float> toneLP;  // harmoniklerin parlaklığı

    juce::SmoothedValue<float> subGain, driveGain, makeup, harmAmt, width, outGain;

    std::atomic<float>* pXover  = nullptr;
    std::atomic<float>* pSub    = nullptr;
    std::atomic<float>* pDrive  = nullptr;
    std::atomic<float>* pMode   = nullptr;
    std::atomic<float>* pHarm   = nullptr;
    std::atomic<float>* pTone   = nullptr;
    std::atomic<float>* pWidth  = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pClip   = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BassForgeAudioProcessor)
};

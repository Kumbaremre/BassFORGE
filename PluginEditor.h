#pragma once

#include "PluginProcessor.h"

//==============================================================================
namespace Theme
{
    const juce::Colour bg        { 0xff0d0e12 };
    const juce::Colour panel     { 0xff15171e };
    const juce::Colour panelEdge { 0xff252833 };
    const juce::Colour track     { 0xff2a2d38 };
    const juce::Colour text      { 0xffe8eaf0 };
    const juce::Colour dim       { 0xff7b8090 };
    const juce::Colour accentA   { 0xffff4d2e };   // kızgın demir
    const juce::Colour accentB   { 0xffffb020 };   // kıvılcım
}

class ForgeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ForgeLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
};

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label);
    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider slider;

private:
    juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class CurveDisplay : public juce::Component
{
public:
    void setState (int mode, float drive01, float glow);
    void paint (juce::Graphics&) override;

private:
    int mode = 0;
    float drive = 0.4f, glow = 0.0f;
};

//==============================================================================
class Meter : public juce::Component
{
public:
    void setLevel (float linear);
    void paint (juce::Graphics&) override;

private:
    float level = 0.0f, peakHold = 0.0f;
    int holdCounter = 0;
};

//==============================================================================
class BassForgeAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BassForgeAudioProcessorEditor (BassForgeAudioProcessor&);
    ~BassForgeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title);

    BassForgeAudioProcessor& proc;
    ForgeLookAndFeel lnf;

    Knob xover, sub, drive, harm, tone, width, output;
    juce::TextButton modeButtons[BassForgeAudioProcessor::NumModes];
    juce::TextButton clipButton { "CLIP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clipAttachment;

    CurveDisplay curve;
    Meter inMeter, outMeter;

    juce::Rectangle<int> subPanel, charPanel, finishPanel;
    float glowSmoothed = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BassForgeAudioProcessorEditor)
};

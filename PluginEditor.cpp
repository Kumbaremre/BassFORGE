#include "PluginEditor.h"

using namespace juce;

//==============================================================================
// LookAndFeel
ForgeLookAndFeel::ForgeLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, Theme::text);
    setColour (TextButton::textColourOffId, Theme::dim);
    setColour (TextButton::textColourOnId, Theme::bg);
}

void ForgeLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    const float size   = (float) jmin (w, h) - 8.0f;
    const float cx     = (float) x + (float) w * 0.5f;
    const float cy     = (float) y + (float) h * 0.5f;
    const float radius = size * 0.5f;
    const float lineW  = jmax (3.0f, radius * 0.085f);
    const float arcR   = radius - lineW;
    const float angle  = startAngle + pos * (endAngle - startAngle);
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);

    // arka iz
    Path track;
    track.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (Theme::track);
    g.strokePath (track, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    // değer yayı
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.001f)
    {
        Path val;
        val.addCentredArc (cx, cy, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);

        ColourGradient grad (Theme::accentA, cx - radius, cy + radius,
                             Theme::accentB, cx + radius, cy - radius, false);

        // glow
        g.setGradientFill (grad);
        g.setOpacity (0.18f);
        g.strokePath (val, PathStrokeType (lineW * 2.6f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setOpacity (1.0f);
        g.setGradientFill (grad);
        g.strokePath (val, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // gövde
    const float bodyR = arcR - lineW * 1.7f;
    g.setGradientFill (ColourGradient (Colour (0xff2a2e3a), cx, cy - bodyR,
                                       Colour (0xff121419), cx, cy + bodyR, false));
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (Theme::panelEdge.brighter (0.2f));
    g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // gösterge noktası
    const float dotR = jmax (2.0f, bodyR * 0.07f);
    const float pr   = bodyR - dotR * 2.6f;
    const float px   = cx + pr * std::sin (angle);
    const float py   = cy - pr * std::cos (angle);
    g.setColour (Theme::accentB);
    g.fillEllipse (px - dotR, py - dotR, dotR * 2.0f, dotR * 2.0f);

    // değer yazısı
    g.setColour (s.isMouseOverOrDragging() ? Theme::text : Theme::text.withAlpha (0.85f));
    g.setFont (Font (FontOptions (jmax (10.0f, bodyR * 0.28f))).boldened());
    g.drawFittedText (s.getTextFromValue (s.getValue()),
                      Rectangle<float> (cx - bodyR * 0.8f, cy - bodyR * 0.3f, bodyR * 1.6f, bodyR * 0.6f).toNearestInt(),
                      Justification::centred, 1);
}

void ForgeLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const float corner = 6.0f;

    if (b.getToggleState())
    {
        g.setGradientFill (ColourGradient (Theme::accentA, r.getX(), r.getBottom(),
                                           Theme::accentB, r.getRight(), r.getY(), false));
        g.fillRoundedRectangle (r, corner);
        if (down)
        {
            g.setColour (Colours::black.withAlpha (0.15f));
            g.fillRoundedRectangle (r, corner);
        }
    }
    else
    {
        g.setColour (highlighted ? Theme::track : Theme::bg);
        g.fillRoundedRectangle (r, corner);
        g.setColour (highlighted ? Theme::accentA.withAlpha (0.6f) : Theme::panelEdge);
        g.drawRoundedRectangle (r, corner, 1.0f);
    }
}

void ForgeLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool highlighted, bool)
{
    g.setFont (Font (FontOptions (13.0f)).boldened());
    g.setColour (b.getToggleState() ? Theme::bg : (highlighted ? Theme::text : Theme::dim));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

//==============================================================================
// Knob
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramId, const String& text)
    : label (text)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (220);
    slider.setVelocityBasedMode (false);
    addAndMakeVisible (slider);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (22);
    const int s = jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (s, s));
}

void Knob::paint (Graphics& g)
{
    g.setColour (Theme::dim);
    g.setFont (Font (FontOptions (12.0f)).boldened());
    g.drawText (label, getLocalBounds().removeFromBottom (22), Justification::centred);
}

//==============================================================================
// Transfer eğrisi
void CurveDisplay::setState (int m, float d, float gl)
{
    if (m != mode || std::abs (d - drive) > 1.0e-4f || std::abs (gl - glow) > 0.01f)
    {
        mode = m; drive = d; glow = gl;
        repaint();
    }
}

void CurveDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::bg);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Theme::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    auto plot = r.reduced (14.0f, 12.0f);

    // ızgara
    g.setColour (Theme::track.withAlpha (0.6f));
    g.drawHorizontalLine ((int) plot.getCentreY(), plot.getX(), plot.getRight());
    g.drawVerticalLine ((int) plot.getCentreX(), plot.getY(), plot.getBottom());

    // lineer referans
    {
        Path ref;
        ref.startNewSubPath (plot.getX(), plot.getBottom());
        ref.lineTo (plot.getRight(), plot.getY());
        Path dashed;
        const float dashes[] = { 4.0f, 4.0f };
        PathStrokeType (1.0f).createDashedStroke (dashed, ref, dashes, 2);
        g.setColour (Theme::dim.withAlpha (0.35f));
        g.fillPath (dashed);
    }

    // eğri
    const float gain = BassForgeAudioProcessor::driveToGain (mode, drive);
    const int steps = 200;
    std::vector<float> ys ((size_t) steps + 1);
    float maxAbs = 1.0e-6f;
    for (int i = 0; i <= steps; ++i)
    {
        const float xin = -1.0f + 2.0f * (float) i / (float) steps;
        ys[(size_t) i] = BassForgeAudioProcessor::shape (mode, xin * gain);
        maxAbs = jmax (maxAbs, std::abs (ys[(size_t) i]));
    }

    Path curve;
    for (int i = 0; i <= steps; ++i)
    {
        const float px = plot.getX() + plot.getWidth() * (float) i / (float) steps;
        const float py = plot.getCentreY() - (ys[(size_t) i] / maxAbs) * plot.getHeight() * 0.5f;
        if (i == 0) curve.startNewSubPath (px, py);
        else        curve.lineTo (px, py);
    }

    ColourGradient grad (Theme::accentA, plot.getX(), plot.getBottom(),
                         Theme::accentB, plot.getRight(), plot.getY(), false);
    g.setGradientFill (grad);
    g.setOpacity (0.12f + 0.35f * glow);
    g.strokePath (curve, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setOpacity (1.0f);
    g.setGradientFill (grad);
    g.strokePath (curve, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));

    static const char* names[] = { "WARM", "TAPE", "GRIT", "FOLD" };
    g.setColour (Theme::dim);
    g.setFont (Font (FontOptions (11.0f)).boldened());
    g.drawText (String ("SHAPE  /  ") + names[jlimit (0, 3, mode)], r.reduced (10.0f, 6.0f).toNearestInt(),
                Justification::topLeft);
}

//==============================================================================
// Metre
void Meter::setLevel (float lin)
{
    const float db  = Decibels::gainToDecibels (lin, -60.0f);
    const float pos = jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    level = jmax (pos, level * 0.88f);

    if (pos >= peakHold) { peakHold = pos; holdCounter = 30; }
    else if (--holdCounter < 0) peakHold = jmax (0.0f, peakHold - 0.02f);

    repaint();
}

void Meter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::bg);
    g.fillRoundedRectangle (r, 3.0f);

    auto fill = r.reduced (2.0f);
    auto lit  = fill.withTop (fill.getBottom() - fill.getHeight() * level);
    g.setGradientFill (ColourGradient (Theme::accentA, 0.0f, fill.getBottom(),
                                       Theme::accentB, 0.0f, fill.getY(), false));
    g.fillRoundedRectangle (lit, 2.0f);

    if (peakHold > 0.01f)
    {
        const float py = fill.getBottom() - fill.getHeight() * peakHold;
        g.setColour (Theme::text.withAlpha (0.8f));
        g.fillRect (fill.getX(), py - 1.0f, fill.getWidth(), 2.0f);
    }
}

//==============================================================================
// Editor
BassForgeAudioProcessorEditor::BassForgeAudioProcessorEditor (BassForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      xover  (p.apvts, "xover",  "CROSSOVER"),
      sub    (p.apvts, "sub",    "SUB"),
      drive  (p.apvts, "drive",  "DRIVE"),
      harm   (p.apvts, "harm",   "HARMONICS"),
      tone   (p.apvts, "tone",   "TONE"),
      width  (p.apvts, "width",  "WIDTH"),
      output (p.apvts, "output", "OUTPUT")
{
    setLookAndFeel (&lnf);

    sub.slider.getProperties().set ("bipolar", true);
    output.slider.getProperties().set ("bipolar", true);

    for (auto* k : { &xover, &sub, &drive, &harm, &tone, &width, &output })
        addAndMakeVisible (k);

    static const char* names[] = { "WARM", "TAPE", "GRIT", "FOLD" };
    for (int i = 0; i < BassForgeAudioProcessor::NumModes; ++i)
    {
        auto& b = modeButtons[i];
        b.setButtonText (names[i]);
        b.setClickingTogglesState (false);
        b.onClick = [this, i]
        {
            if (auto* param = proc.apvts.getParameter ("mode"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
                param->endChangeGesture();
            }
        };
        addAndMakeVisible (b);
    }

    clipButton.setClickingTogglesState (true);
    clipButton.setTooltip ("Çıkıştaki yumuşak clipper");
    addAndMakeVisible (clipButton);
    clipAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "clip", clipButton);

    addAndMakeVisible (curve);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    setSize (840, 480);
    timerCallback();
    startTimerHz (30);
}

BassForgeAudioProcessorEditor::~BassForgeAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BassForgeAudioProcessorEditor::timerCallback()
{
    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();
    for (int i = 0; i < BassForgeAudioProcessor::NumModes; ++i)
        modeButtons[i].setToggleState (i == mode, dontSendNotification);

    const float h = jlimit (0.0f, 1.0f, proc.harmPeak.load() * 3.0f);
    glowSmoothed = jmax (h, glowSmoothed * 0.9f);

    curve.setState (mode, proc.apvts.getRawParameterValue ("drive")->load() / 100.0f, glowSmoothed);
    inMeter.setLevel (proc.inputPeak.load());
    outMeter.setLevel (proc.outputPeak.load());
}

void BassForgeAudioProcessorEditor::drawPanel (Graphics& g, Rectangle<int> r, const String& title)
{
    auto rf = r.toFloat();
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (rf, 12.0f);
    g.setColour (Theme::panelEdge);
    g.drawRoundedRectangle (rf.reduced (0.5f), 12.0f, 1.0f);

    auto head = r.reduced (16, 0).removeFromTop (34);
    g.setGradientFill (ColourGradient (Theme::accentA, (float) head.getX(), 0.0f,
                                       Theme::accentB, (float) head.getX() + 6.0f, 0.0f, false));
    g.fillRoundedRectangle ((float) head.getX(), (float) head.getCentreY() - 5.0f, 3.0f, 10.0f, 1.5f);
    g.setColour (Theme::text.withAlpha (0.9f));
    g.setFont (Font (FontOptions (12.0f)).boldened());
    g.drawText (title, head.withTrimmedLeft (10), Justification::centredLeft);
}

void BassForgeAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (Theme::bg);

    // karakter panelinin arkasında sıcak bir parıltı
    {
        auto c = charPanel.toFloat().getCentre();
        ColourGradient glow (Theme::accentA.withAlpha (0.10f + 0.10f * glowSmoothed), c.x, c.y + 60.0f,
                             Theme::bg.withAlpha (0.0f), c.x + 360.0f, c.y + 60.0f, true);
        g.setGradientFill (glow);
        g.fillRect (getLocalBounds());
    }

    // başlık
    auto header = getLocalBounds().removeFromTop (64).reduced (24, 0);
    g.setFont (Font (FontOptions (26.0f)).boldened());
    g.setColour (Theme::text);
    const String a ("BASS");
    const int aw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), a);
    g.drawText (a, header.withWidth (aw + 2), Justification::centredLeft);
    g.setGradientFill (ColourGradient (Theme::accentA, (float) header.getX() + (float) aw, 0.0f,
                                       Theme::accentB, (float) header.getX() + (float) aw + 100.0f, 0.0f, false));
    g.drawText ("FORGE", header.withTrimmedLeft (aw + 2), Justification::centredLeft);

    g.setColour (Theme::dim);
    g.setFont (Font (FontOptions (11.0f)).boldened());
    g.drawText ("808  /  REESE  /  SUB ENHANCER", header.withTrimmedLeft (aw + 112), Justification::centredLeft);

    drawPanel (g, subPanel, "LOW END");
    drawPanel (g, charPanel, "CHARACTER");
    drawPanel (g, finishPanel, "FINISH");

    // metre etiketleri
    g.setColour (Theme::dim);
    g.setFont (Font (FontOptions (10.0f)).boldened());
    g.drawText ("IN",  inMeter.getBounds().translated (0, inMeter.getHeight() + 2).withHeight (14), Justification::centred);
    g.drawText ("OUT", outMeter.getBounds().translated (-4, outMeter.getHeight() + 2).withHeight (14).withWidth (outMeter.getWidth() + 8), Justification::centred);
}

void BassForgeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop (64);
    clipButton.setBounds (header.removeFromRight (24 + 76).removeFromLeft (76).withSizeKeepingCentre (76, 30));

    area = area.reduced (16, 0).withTrimmedBottom (16);
    subPanel    = area.removeFromLeft (190);
    area.removeFromLeft (12);
    finishPanel = area.removeFromRight (254);
    area.removeFromRight (12);
    charPanel   = area;

    // LOW END
    {
        auto r = subPanel.reduced (14).withTrimmedTop (28);
        auto meter = r.removeFromRight (12);
        inMeter.setBounds (meter.withTrimmedTop (8).withTrimmedBottom (24));
        r.removeFromRight (6);
        xover.setBounds (r.removeFromTop (r.getHeight() / 2));
        sub.setBounds (r);
    }

    // CHARACTER
    {
        auto r = charPanel.reduced (16).withTrimmedTop (24);
        curve.setBounds (r.removeFromTop (112));
        r.removeFromTop (12);
        auto row = r.removeFromTop (30);
        const int gap = 8;
        const int bw = (row.getWidth() - gap * 3) / 4;
        for (auto& b : modeButtons)
        {
            b.setBounds (row.removeFromLeft (bw));
            row.removeFromLeft (gap);
        }
        r.removeFromTop (6);
        drive.setBounds (r.withSizeKeepingCentre (jmin (r.getWidth(), r.getHeight() - 0), r.getHeight()));
    }

    // FINISH
    {
        auto r = finishPanel.reduced (14).withTrimmedTop (28);
        auto meter = r.removeFromRight (12);
        outMeter.setBounds (meter.withTrimmedTop (8).withTrimmedBottom (24));
        r.removeFromRight (6);
        auto top = r.removeFromTop (r.getHeight() / 2);
        harm.setBounds (top.removeFromLeft (top.getWidth() / 2));
        tone.setBounds (top);
        width.setBounds (r.removeFromLeft (r.getWidth() / 2));
        output.setBounds (r);
    }
}

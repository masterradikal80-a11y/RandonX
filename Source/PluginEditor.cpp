#include "PluginEditor.h"

namespace
{
    constexpr int W = 1500, H = 1048;
    const char* const names[5] { "Backverb", "StutterVox", "ThrowVox", "Demon", "Octave Up" };
    const juce::uint32 colours[5] { 0xffa64dff, 0xff17c8ff, 0xffff2f9e, 0xffff8a1f, 0xff28e070 };
    const char* const knobNames[5][6] {
        { "Length", "Size", "Tone", "Tremolo", "Level", "Mix" },
        { "Repeats", "Rate", "Fade In", "Pan", "Reverb", "Mix" },
        { "Time", "Feedback", "Filter", "Reverb", "Pan", "Ducking" },
        { "Drive", "Distortion", "Saturation", "Pitch", "Formant", "Tone" },
        { "Pitch", "Formant", "Fine Tune", "Detune", "Blend", "Level" } };
}

void RanVoXLook::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                       const juce::Colour&, bool over, bool down)
{
    const auto c = b.findColour (juce::TextButton::buttonColourId);
    const auto r = b.getLocalBounds().toFloat().reduced (5.0f);
    const bool on = b.getToggleState();
    const float alpha = b.isEnabled() ? 1.0f : 0.35f;

    g.setColour (c.withAlpha ((on ? 0.45f : down ? 0.35f : over ? 0.25f : 0.14f) * alpha));
    g.fillRoundedRectangle (r, 20.0f);
    g.setColour (c.withAlpha (0.2f * alpha));
    g.drawRoundedRectangle (r, 20.0f, 9.0f);
    g.setColour (c.withAlpha (alpha));
    g.drawRoundedRectangle (r, 20.0f, on ? 4.0f : 2.0f);
}

void RanVoXLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                   float pos, float start, float end, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (10.0f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto centre = area.getCentre();
    const float angle = start + pos * (end - start);
    const float alpha = s.isEnabled() ? 1.0f : 0.3f;
    const auto c = s.findColour (juce::Slider::rotarySliderFillColourId).withAlpha (alpha);

    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, start, end, true);
    value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, start, angle, true);
    g.setColour (juce::Colour (0xff2a2144));
    g.strokePath (track, juce::PathStrokeType (8.0f));
    g.setColour (c);
    g.strokePath (value, juce::PathStrokeType (8.0f));
    g.setColour (juce::Colour (0xff1a1230));
    g.fillEllipse (area.withSizeKeepingCentre (radius * 1.5f, radius * 1.5f));
    g.setColour (c);
    g.drawLine ({ centre.getPointOnCircumference (radius * 0.35f, angle),
                  centre.getPointOnCircumference (radius * 0.68f, angle) }, 5.0f);
}

RanVoXEditor::RanVoXEditor (RanVoXProcessor& p)
    : AudioProcessorEditor (p), processor (p), attachment (p.params, "level", level)
{
    setLookAndFeel (&look);

    auto add = [this] (juce::Button& b, juce::uint32 colour)
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (colour));
        addAndMakeVisible (b);
    };

    for (int i = 0; i < 5; ++i)
    {
        tabs[i].setButtonText (names[i]);
        tabs[i].onClick = [this, i] { selectModule (i); };
        add (tabs[i], colours[i]);
    }

    using Mode = RanVoXProcessor::Mode;
    rec.onClick  = [this] { processor.request (Mode::recording); };
    stop.onClick = [this] { processor.request (Mode::stopped); };
    play.onClick = [this] { processor.request (Mode::playing); };
    add (rec, 0xffff3b6b);
    add (stop, 0xff9d8cff);
    add (play, 0xff28e070);

    for (auto* b : { &undo, &redo, &clear, &drag })   // etapas posteriores
    {
        add (*b, 0xff9a5cff);
        b->setEnabled (false);
    }

    for (auto& k : knobs)
    {
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        k.setRange (0.0, 1.0);
        k.setValue (0.5);
        k.setEnabled (false);   // sin DSP todavia
        addAndMakeVisible (k);
    }

    level.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    level.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    level.setColour (juce::Slider::rotarySliderFillColourId, juce::Colours::white);
    addAndMakeVisible (level);

    selectModule (0);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setResizeLimits (750, 524, W, H);
    setSize (900, 629);
    startTimerHz (30);
}

RanVoXEditor::~RanVoXEditor() { setLookAndFeel (nullptr); }

void RanVoXEditor::selectModule (int index)
{
    module = index;
    for (int i = 0; i < 5; ++i)
        tabs[i].setToggleState (i == index, juce::dontSendNotification);
    for (auto& k : knobs)
        k.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (colours[index]));
    repaint();
}

void RanVoXEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (getWidth() / (float) W));
    g.fillAll (juce::Colour (0xff0b0716));

    auto text = [&g] (const juce::String& t, int x, int y, int w, int h, float size,
                      juce::Colour c, juce::Justification j = juce::Justification::centred)
    {
        g.setColour (c);
        g.setFont (juce::FontOptions (size, juce::Font::bold));
        g.drawText (t, x, y, w, h, j);
    };
    auto panel = [&g] (int y, int h, juce::Colour edge)
    {
        juce::Rectangle<float> r (24.0f, (float) y, 1452.0f, (float) h);
        g.setColour (juce::Colour (0xff140d26));
        g.fillRoundedRectangle (r, 26.0f);
        g.setColour (edge);
        g.drawRoundedRectangle (r, 26.0f, 2.0f);
    };

    const juce::Colour accent (colours[module]), white = juce::Colours::white,
                       soft (0xffb9a6e0);

    text ("RanVoX", 60, 24, 460, 82, 82.0f, white, juce::Justification::centredLeft);
    text ("VOCAL CREATIVE STUDIO", 64, 104, 460, 26, 20.0f, soft, juce::Justification::centredLeft);
    text (juce::String (processor.getBpm(), 2) + " BPM", 740, 50, 250, 60, 34.0f, white);

    panel (268, 340, juce::Colour (0xff3a2a66));
    g.setColour (accent.withAlpha (0.4f));
    g.drawHorizontalLine (430, 60.0f, 1440.0f);
    text (juce::String (processor.getPosition(), 1) + " s / "
              + juce::String (processor.getSeconds(), 1) + " s",
          60, 290, 400, 40, 28.0f, white, juce::Justification::centredLeft);
    text ("La forma de onda y las regiones llegan en la etapa 4", 60, 450, 1380, 40, 26.0f, soft);

    panel (740, 250, accent);
    text (names[module], 60, 800, 280, 50, 40.0f, white, juce::Justification::centredLeft);
    text ("Efecto en etapa 5", 60, 856, 280, 30, 22.0f, soft, juce::Justification::centredLeft);

    for (int i = 0; i < 6; ++i)
        text (knobNames[module][i], 350 + i * 155, 920, 150, 34, 24.0f, soft);

    text ("Salida " + juce::String (level.getValue(), 1) + " dB", 1290, 920, 170, 34, 22.0f, white);
    text ("RanVoX  -  VST3", 24, 1000, 1452, 36, 22.0f, soft);
}

void RanVoXEditor::place (juce::Component& c, int x, int y, int w, int h)
{
    c.setTransform (juce::AffineTransform::scale (getWidth() / (float) W));
    c.setBounds (x, y, w, h);
}

void RanVoXEditor::resized()
{
    place (undo, 1100, 44, 160, 74);
    place (redo, 1275, 44, 160, 74);
    for (int i = 0; i < 5; ++i)
        place (tabs[i], 36 + i * 288, 152, 276, 100);
    place (rec, 40, 626, 200, 96);
    place (stop, 260, 626, 200, 96);
    place (play, 480, 626, 200, 96);
    place (clear, 750, 626, 270, 96);
    place (drag, 1080, 618, 390, 112);
    for (int i = 0; i < 6; ++i)
        place (knobs[i], 355 + i * 155, 775, 140, 140);
    place (level, 1305, 775, 140, 140);
}

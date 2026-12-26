#include "PluginEditor.h"
using R = juce::Rectangle<float>;

RandonCanvas::RandonCanvas (APVTS& s)
{
    setLookAndFeel (&look);
    auto add = [this] (juce::Component& c, int x, int y, int w, int h) { addAndMakeVisible (c); c.setBounds (x, y, w, h); };
    add (mode, 378, 188, 682, 82);
    add (capture, 60, 668, 318, 104);
    add (play, 420, 668, 302, 104);
    add (reset, 764, 668, 276, 104);
    add (rate, 1094, 346, 194, 194);
    add (depth, 1296, 346, 194, 194);
    add (division, 1086, 584, 214, 70);
    add (sync, 1172, 672, 246, 90);
    for (int i = 0; i < 4; ++i)
    {
        slots[i].setButtonText ("+");
        add (slots[i], 62 + i * 361, 836, 334, 100);
    }
    for (auto* k : { &rate, &depth })
    {
        k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    }
    depth.onValueChange = [this] { repaint(); };
    sync.setClickingTogglesState (true);
    division.addItemList (s.getParameter ("division")->getAllValueStrings(), 1);
    modeA = std::make_unique<APVTS::ButtonAttachment> (s, "stutter", mode);
    syncA = std::make_unique<APVTS::ButtonAttachment> (s, "sync", sync);
    rateA = std::make_unique<APVTS::SliderAttachment> (s, "rate", rate);
    depthA = std::make_unique<APVTS::SliderAttachment> (s, "depth", depth);
    divisionA = std::make_unique<APVTS::ComboBoxAttachment> (s, "division", division);

    // Sin función hasta las etapas 3 y 4
    for (auto* b : { &capture, &play, &reset, &slots[0], &slots[1], &slots[2], &slots[3] })
        b->setEnabled (false);
}

void RandonCanvas::paint (juce::Graphics& g)
{
    auto text = [&g] (const juce::String& t, R r, float size, juce::Colour c)
    {
        g.setColour (c);  g.setFont (rx::font (size));
        g.drawText (t, r, juce::Justification::centred);
    };
    g.fillAll (juce::Colours::black);

    // Carcasa
    rx::panel (g, { 10, 12, 1516, 970 }, 60, rx::black, juce::Colour (0xff5a4a20), 6);
    g.setGradientFill ({ rx::light, 300, 0, rx::orange, 1500, 1000, false });
    g.fillRoundedRectangle ({ 18, 20, 1500, 950 }, 52);
    g.setGradientFill ({ rx::light, 0, 190, rx::yellow, 0, 780, false });
    g.fillRoundedRectangle ({ 24, 182, 1486, 615 }, 40);

    // Esquinas superiores y ecualizador
    rx::panel (g, { 30, 34, 360, 128 }, 45, rx::black, rx::orange);
    const int bars[] = { 2, 4, 3, 5, 6, 4, 3 };
    for (int i = 0; i < 7; ++i)
        for (int j = 0; j < bars[i]; ++j)
        {
            g.setColour (rx::orange.interpolatedWith (rx::yellow, j / 5.0f));
            g.fillRect (R (66 + i * 32.0f, 132 - j * 14.0f, 25, 10));
        }
    rx::panel (g, { 1190, 42, 318, 96 }, 36, rx::black, rx::orange);
    const juce::String icons[] = { juce::String::charToString (0x2699), "-", juce::String::charToString (0x00d7) };
    for (int i = 0; i < 3; ++i)   // decorativos: la ventana la controla el DAW
    {
        R c (1258 + i * 86.0f, 56, 66, 66);
        rx::panel (g, c, 33, rx::black, juce::Colour (0xff6b5a20));
        text (icons[i], c, 46, rx::yellow);
    }

    // Logotipo
    g.setFont (rx::font (138.0f).italicised());
    g.setColour (rx::black);
    g.drawText ("Randon", R (400, 30, 580, 140), juce::Justification::centredRight);
    g.setFont (rx::font (178.0f).italicised());
    g.setColour (rx::orange);
    g.drawText ("X", R (975, 22, 160, 160), juce::Justification::centredLeft);

    // Visor (vacío hasta que exista captura real)
    rx::panel (g, { 44, 274, 1006, 383 }, 26, rx::black, rx::orange, 4);
    rx::panel (g, { 66, 316, 964, 255 }, 8, juce::Colours::black, juce::Colour (0xff3a3a3a));
    g.setColour (rx::orange);  g.fillRect (R (70, 452, 956, 2));
    text ("SIN AUDIO CAPTURADO", { 66, 330, 964, 60 }, 28, rx::yellow.withAlpha (0.6f));
    rx::panel (g, { 72, 588, 954, 55 }, 24, rx::black, rx::orange);
    text ("DRAG TO DAW", { 72, 588, 954, 55 }, 32, rx::yellow);

    // Tremolo
    rx::panel (g, { 1088, 266, 400, 66 }, 30, rx::black, juce::Colour (0xff6b5a20));
    text ("TREMOLO", { 1088, 266, 400, 66 }, 44, rx::yellow);
    text ("RATE", { 1094, 536, 194, 40 }, 32, rx::black);
    text ("DEPTH", { 1296, 536, 194, 40 }, 32, rx::black);
    rx::panel (g, { 1320, 586, 168, 66 }, 14, rx::black, juce::Colour (0xff6b5a20));
    text (juce::String (juce::roundToInt (depth.getValue())) + "%", { 1320, 586, 168, 66 }, 32, rx::yellow);
}

RandonXEditor::RandonXEditor (RandonXProcessor& p) : AudioProcessorEditor (p), canvas (p.state)
{
    addAndMakeVisible (canvas);
    canvas.setBounds (0, 0, 1536, 1024);
    setResizable (true, true);
    setResizeLimits (768, 512, 1536, 1024);
    getConstrainer()->setFixedAspectRatio (1.5);
    setSize (960, 640);
}

void RandonXEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / 1536.0f));
}

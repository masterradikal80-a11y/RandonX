#include "PluginEditor.h"
using R = juce::Rectangle<float>;

RandonCanvas::RandonCanvas (RandonXProcessor& p) : processor (p), engine (p.engine)
{
    auto& s = p.state;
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
        slots[i].setComponentID ("slot");
        slots[i].onClick = [this, i] { slotClicked (i); };
        addChildComponent (power[i]);
        power[i].setComponentID ("slot");
        power[i].setBounds (62 + i * 361, 836, 108, 100);
        power[i].onClick = [this, i]
        {
            const auto id = "slot" + juce::String (i + 1) + "on";
            setParameter (id, processor.state.getRawParameterValue (id)->load() > 0.5f ? 0.0f : 1.0f);
        };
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

    capture.onClick = [this] { engine.capture = ! engine.capture.load(); };
    play.onClick = [this]
    {
        if (engine.length.load() > 64 && ! engine.capture.load())
            engine.play = ! engine.play.load();
    };
    reset.onClick = [this]
    {
        engine.play = false;
        engine.selStart = 0.0f;
        engine.selEnd = 1.0f;
    };
    refreshSlots();
    startTimerHz (30);
}

void RandonCanvas::timerCallback()
{
    const bool capturing = engine.capture.load(), playing = engine.play.load();
    capture.setButtonText (capturing ? "STOP" : "CAPTURE");
    play.setButtonText (playing ? "STOP" : "PLAY");
    capture.setToggleState (capturing, juce::dontSendNotification);
    play.setToggleState (playing, juce::dontSendNotification);
    refreshSlots();
    repaint();
}

void RandonCanvas::setParameter (const juce::String& id, float value)
{
    if (auto* p = processor.state.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

RandonCanvas::~RandonCanvas()
{
    processor.rack.closeWindows();
    setLookAndFeel (nullptr);
}

void RandonCanvas::refreshSlots()
{
    for (int i = 0; i < 4; ++i)
    {
        auto& slot = processor.rack.slots[(size_t) i];
        const bool used = slot.plugin != nullptr;
        const bool on = processor.activeSlots()[(size_t) i];
        const int x = 62 + i * 361;
        slots[i].setButtonText (used ? slot.plugin->getName() : juce::String ("+"));
        slots[i].setBounds (used ? x + 108 : x, 836, used ? 226 : 334, 100);
        power[i].setVisible (used);
        power[i].setButtonText (on ? "ON" : "OFF");
        power[i].setToggleState (on, juce::dontSendNotification);
    }
    processor.updateLatency();
}

void RandonCanvas::loadPlugin (int i, const juce::String& path)
{
    const auto error = processor.rack.load (i, path);
    if (error.isNotEmpty())
        juce::NativeMessageBox::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "RandonX", error);
    else
        processor.rack.open (i);
    refreshSlots();
}

// Slot vacío: lista de VST3 instalados. Slot ocupado: abrir o quitar.
void RandonCanvas::slotClicked (int i)
{
    const juce::Component::SafePointer<RandonCanvas> safe (this);
    const bool used = processor.rack.slots[(size_t) i].plugin != nullptr;
    juce::StringArray files;
    juce::PopupMenu menu;
    menu.setLookAndFeel (&look);

    if (used)
    {
        menu.addItem (1, "Abrir plugin");
        menu.addItem (2, "Quitar");
    }
    else
    {
        auto& format = processor.rack.format;
        files = format.searchPathsForPlugins (format.getDefaultLocationsToSearch(), true, false);
        files.sortNatural();
        for (int f = 0; f < files.size(); ++f)
            menu.addItem (f + 1, juce::File (files[f]).getFileNameWithoutExtension());
        if (files.isEmpty())
            menu.addItem (-1, "No se encontraron plugins VST3", false);
    }

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (slots[i]).withMaximumNumColumns (4),
        [safe, i, used, files] (int result)
        {
            auto* canvas = safe.getComponent();
            if (canvas == nullptr || result <= 0) return;
            if (! used) canvas->loadPlugin (i, files[result - 1]);
            else if (result == 1) canvas->processor.rack.open (i);
            else { canvas->processor.rack.unload (i); canvas->refreshSlots(); }
        });
}

void RandonCanvas::mouseDown (const juce::MouseEvent& e)
{
    selecting = R (66, 316, 964, 255).contains (e.position)
                && engine.length.load() > 0 && ! engine.capture.load();
    anchor = fractionAt (e.position.x);
    exportArmed = R (72, 588, 954, 55).contains (e.position)
                  && engine.length.load() > 0 && ! engine.capture.load();
}

void RandonCanvas::mouseDrag (const juce::MouseEvent& e)
{
    if (exportArmed && e.getDistanceFromDragStart() > 8)
    {
        exportArmed = false;
        // Carpeta permanente: el DAW puede seguir usando el archivo después.
        const auto file = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                              .getChildFile ("RandonX")
                              .getChildFile ("RandonX_" + juce::String (juce::Time::currentTimeMillis()) + ".wav");
        if (processor.writeWav (file))
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
        return;
    }
    if (! selecting) return;
    const float x = fractionAt (e.position.x);
    engine.selStart = juce::jmin (anchor, x);
    engine.selEnd = juce::jmax (anchor, x);
}

// Un clic sin arrastrar abre "Guardar como".
void RandonCanvas::mouseUp (const juce::MouseEvent&)
{
    if (! exportArmed) return;
    exportArmed = false;
    chooser = std::make_unique<juce::FileChooser> ("Exportar WAV",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("RandonX.wav"), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file != juce::File() && ! processor.writeWav (file.withFileExtension ("wav")))
                juce::NativeMessageBox::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                             "RandonX", "No se pudo guardar el WAV.");
        });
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
        text (icons[i], c, 34, rx::yellow);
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
    const int len = engine.length.load(), cap = engine.capacity();
    if (len > 0 && cap > 0)
    {
        const int used = juce::jlimit (1, Engine::bins, (int) ((juce::int64) len * Engine::bins / cap));
        for (int x = 0; x < 956; x += 3)
        {
            const float h = juce::jmax (1.0f, juce::jmin (1.0f, engine.peaks[(size_t) (x * used / 956)].load()) * 118.0f);
            g.setColour (rx::orange.interpolatedWith (rx::yellow, juce::jmin (1.0f, h / 70.0f)));
            g.fillRect (R (70.0f + (float) x, 443.0f - h, 2.0f, h * 2.0f));
        }
        const float x1 = 70.0f + engine.selStart.load() * 956.0f, x2 = 70.0f + engine.selEnd.load() * 956.0f;
        g.setColour (rx::yellow.withAlpha (0.25f));  g.fillRect (R (x1, 318, x2 - x1, 251));
        g.setColour (rx::yellow);
        for (float x : { x1, x2 })
        {
            g.fillRect (R (x - 2, 318, 4, 251));
            juce::Path marker;
            marker.addTriangle (x - 12, 296, x + 12, 296, x, 320);
            g.fillPath (marker);
        }
    }
    else
        text ("SIN AUDIO CAPTURADO", { 66, 413, 964, 60 }, 28, rx::yellow.withAlpha (0.6f));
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

RandonXEditor::RandonXEditor (RandonXProcessor& p) : AudioProcessorEditor (p), canvas (p)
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

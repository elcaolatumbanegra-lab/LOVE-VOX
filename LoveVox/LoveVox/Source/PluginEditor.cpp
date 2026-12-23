#include "PluginEditor.h"

using namespace juce;
using lv::utf8;

namespace
{
const Colour blue { 0xff1590ff }, cyan { 0xff55d4ff }, dark { 0xff050a14 }, panelCol { 0xff0a1426 };

Font font (float size, bool bold = true) { return Font (FontOptions (size, bold ? Font::bold : Font::plain)); }

void glowBox (Graphics& g, Rectangle<float> r, float corner = 12.0f)
{
    g.setGradientFill (ColourGradient (panelCol.brighter (0.08f), r.getX(), r.getY(), dark, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);
    for (int i = 4; i > 0; --i)
    {
        g.setColour (blue.withAlpha (0.07f));
        g.drawRoundedRectangle (r, corner, (float) i * 2.5f);
    }
    g.setColour (blue);
    g.drawRoundedRectangle (r, corner, 1.6f);
}

void label (Graphics& g, const String& t, Rectangle<int> r, float size, Colour c = Colours::white,
            Justification j = Justification::centred)
{
    g.setColour (c); g.setFont (font (size)); g.drawFittedText (t, r, j, 1);
}
}

LoveLook::LoveLook()
{
    setColour (ComboBox::backgroundColourId, dark);
    setColour (ComboBox::outlineColourId, blue);
    setColour (PopupMenu::backgroundColourId, panelCol);
    setColour (PopupMenu::highlightedBackgroundColourId, blue);
    setColour (TextEditor::backgroundColourId, dark);
    setColour (TextEditor::outlineColourId, blue);
    setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    setColour (ScrollBar::thumbColourId, blue);
    setColour (AlertWindow::backgroundColourId, panelCol);
    setColour (AlertWindow::outlineColourId, blue);
}

void LoveLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const auto area = Rectangle<int> (x, y, w, h).toFloat().reduced (3);
    const float r = jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = a0 + pos * (a1 - a0);
    const bool big = r > 100;
    const Colour led = s.isEnabled() ? blue : Colours::grey;

    if (big)   // anillo de LEDs segmentado
    {
        const int segs = 24;
        for (int i = 0; i < segs; ++i)
        {
            const float s0 = a0 + (a1 - a0) * (float) i / segs, s1 = a0 + (a1 - a0) * (float) (i + 1) / segs - 0.035f;
            Path p; p.addCentredArc (c.x, c.y, r - 13, r - 13, 0, s0, s1, true);
            const bool lit = (float) i / segs < pos;
            if (lit) { g.setColour (led.withAlpha (0.25f)); g.strokePath (p, PathStrokeType (32)); }
            g.setColour (lit ? led.brighter (0.2f) : Colour (0xff12233f));
            g.strokePath (p, PathStrokeType (24));
        }
    }
    else
    {
        Path back, value;
        back.addCentredArc (c.x, c.y, r - 4, r - 4, 0, a0, a1, true);
        value.addCentredArc (c.x, c.y, r - 4, r - 4, 0, a0, angle, true);
        g.setColour (Colour (0xff12233f)); g.strokePath (back, PathStrokeType (6));
        g.setColour (led.withAlpha (0.3f)); g.strokePath (value, PathStrokeType (11));
        g.setColour (led.brighter (0.3f)); g.strokePath (value, PathStrokeType (5));
    }

    const float kr = big ? r - 48 : r - 11;
    g.setColour (Colours::black); g.fillEllipse (c.x - kr - 5, c.y - kr - 2, (kr + 5) * 2, (kr + 5) * 2);
    // cromado: franjas cónicas
    for (int i = 0; i < 96; ++i)
    {
        const float t0 = MathConstants<float>::twoPi * (float) i / 96.0f;
        const float shade = 0.22f + 0.55f * std::pow (std::abs (std::cos (t0 - 0.8f)), 3.0f);
        Path p; p.addPieSegment (c.x - kr, c.y - kr, kr * 2, kr * 2, t0, t0 + 0.075f, 0.0f);
        g.setColour (Colour::fromFloatRGBA (shade * 0.93f, shade * 0.97f, shade, 1.0f)); g.fillPath (p);
    }
    g.setColour (Colours::black.withAlpha (0.55f)); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, big ? 8.0f : 3.0f);
    g.setColour (Colours::white.withAlpha (0.25f)); g.drawEllipse (c.x - kr * 0.86f, c.y - kr * 0.86f, kr * 1.72f, kr * 1.72f, 1.2f);
    const auto p0 = c.getPointOnCircumference (kr * 0.25f, angle), p1 = c.getPointOnCircumference (kr * 0.9f, angle);
    g.setColour (led.withAlpha (0.4f)); g.drawLine ({ p0, p1 }, big ? 13.0f : 6.0f);
    g.setColour (cyan); g.drawLine ({ p0, p1 }, big ? 7.0f : 3.0f);
}

void LoveLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (2);
    const bool lit = b.getToggleState() || down;
    if (b.getName() == "power")
    {
        const Colour c = lit ? cyan : Colour (0xff47607f);
        const float d = jmin (r.getWidth(), r.getHeight());
        const auto q = r.withSizeKeepingCentre (d, d);
        g.setColour (dark); g.fillEllipse (q);
        g.setColour (c.withAlpha (0.3f)); g.drawEllipse (q.reduced (2), 5);
        g.setColour (c); g.drawEllipse (q.reduced (3), 2);
        Path p;
        p.addCentredArc (q.getCentreX(), q.getCentreY(), d * 0.22f, d * 0.22f, 0, 0.6f, MathConstants<float>::twoPi - 0.6f, true);
        p.startNewSubPath (q.getCentreX(), q.getCentreY() - d * 0.28f);
        p.lineTo (q.getCentreX(), q.getCentreY() - d * 0.04f);
        g.strokePath (p, PathStrokeType (jmax (2.0f, d * 0.08f)));
        return;
    }
    g.setGradientFill (ColourGradient (lit ? Colour (0xff1e9bff) : Colour (over ? 0xff18335c : 0xff101f3a), 0, r.getY(),
                                       lit ? Colour (0xff0a4fc4) : dark, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 9);
    g.setColour (blue.withAlpha (lit || over ? 0.45f : 0.2f)); g.drawRoundedRectangle (r, 9, 4);
    g.setColour (lit ? cyan : blue); g.drawRoundedRectangle (r, 9, 1.3f);
}

void LoveLook::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.isEnabled() ? Colours::white : Colours::grey);
    g.setFont (font (jmin (20.0f, (float) b.getHeight() * 0.46f)));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 2), Justification::centred, 1);
}

// =====================================================================

class LoveVoxPanel : public Component, private ListBoxModel, private Timer
{
public:
    LoveVoxPanel (LoveVoxProcessor& pr, LoveVoxEditor& ed) : proc (pr), editor (ed)
    {
        setSize (1536, 1024);

        // barra superior
        power.setName ("power"); addToggle (power, "power", { 726, 8, 72, 66 });
        addButton (presetName, "", { 232, 26, 234, 40 }, [this] { showPresetMenu(); });
        addButton (settings, utf8 ("Ajustes"), { 1270, 26, 110, 40 }, [this] { showSettings(); });
        addButton (prev, "<", { 18, 170, 52, 44 }, [this] { step (-1); });
        addButton (next, ">", { 78, 170, 52, 44 }, [this] { step (1); });
        addAndMakeVisible (search);
        search.setBounds (142, 171, 294, 42);
        search.setFont (font (19, false));
        search.setJustification (Justification::centredLeft);
        search.setTextToShowWhenEmpty ("Buscar Presets...", Colours::grey);
        search.onTextChange = [this] { refreshList(); };
        addButton (fav, "Favorito", { 1002, 170, 132, 44 }, [this] { proc.toggleFavourite(); refreshList(); });
        addButton (save, "Guardar", { 1142, 170, 112, 44 }, [this] { askName(); });
        addButton (del, "Eliminar", { 1262, 170, 100, 44 }, [this] { confirmDelete(); });
        addButton (imp, "Importar", { 1368, 170, 76, 44 }, [this] { chooseImport(); });
        addButton (exp, "Exportar", { 1448, 170, 76, 44 }, [this] { chooseExport(); });

        // categorías / presets
        addButton (back, utf8 ("Categorías de Presets"), { 22, 232, 348, 34 }, [this] { openCategory = {}; search.clear(); refreshList(); });
        list.setModel (this);
        list.setRowHeight (28);
        list.setBounds (22, 270, 348, 576);
        addAndMakeVisible (list);

        // centro
        vocalPower.setName ("power"); addToggle (vocalPower, "vocalOn", { 940, 230, 48, 46 });
        addKnob ("amount", { 613, 278, 316, 316 });

        // módulos
        const char* ids[] { "vx", "rf", "ts", "dm" };
        for (int i = 0; i < 4; ++i)
        {
            const int x = 394 + i * 190;
            auto& b = modPower[i]; b.setName ("power"); addToggle (b, String (ids[i]) + "On", { x + 141, 670, 36, 36 });
            addKnob (String (ids[i]) + "Int", { x + 14, 748, 74, 74 });
            addKnob (String (ids[i]) + "Mix", { x + 96, 748, 74, 74 });
        }

        // ambiente
        ambPower.setName ("power"); addToggle (ambPower, "ambOn", { 1464, 234, 46, 44 });
        // 1er clic: ver sus controles. Clic en la pestaña ya visible: activar / desactivar.
        addButton (reverbTab, "REVERB", { 1174, 284, 166, 44 }, [this] { tabClicked (false); });
        addButton (delayTab, "DELAY", { 1348, 284, 166, 44 }, [this] { tabClicked (true); });
        revAmt = addKnob ("revAmt", { 1208, 364, 100, 100 });
        revDecay = addKnob ("revDecay", { 1380, 364, 100, 100 });
        dlyAmt = addKnob ("dlyAmt", { 1208, 364, 100, 100 });
        dlyFb = addKnob ("dlyFb", { 1380, 364, 100, 100 });
        addCombo (duck, "duck", lv::duckModes, { 1176, 506, 334, 38 });
        addCombo (div, "dlyDiv", lv::delayDivs, { 1176, 458, 334, 40 });

        const char* mods[] { "ECUALIZADOR", "COMPRESOR VOCAL", "SATURACIÓN", "PRESENCIA", "BRILLO", "CUERPO VOCAL" };
        for (int i = 0; i < 6; ++i)
            addButton (detail[i], utf8 (mods[i]), { 1176, 550 + i * 42, 334, 40 }, [this, i] { openDetail (i); });

        // barra inferior
        addKnob ("inGain", { 48, 900, 78, 78 });
        addKnob ("mix", { 252, 900, 78, 78 });
        addKnob ("outGain", { 1340, 900, 78, 78 });
        addToggle (bypass, "bypass", { 1154, 888, 140, 46 }); bypass.setButtonText ("BYPASS");
        addButton (reset, "RESET", { 1154, 946, 140, 46 }, [this] { proc.resetCurrent(); });

        syncAmbience();
        refreshList();
        startTimerHz (30);
    }

    ~LoveVoxPanel() override { list.setModel (nullptr); }

    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff02040a));
        glowBox (g, { 8, 8, 1520, 1008 }, 18);
        glowBox (g, { 12, 12, 1512, 146 }, 14);

        // logo
        for (int i = 0; i < 9; ++i)
        {
            const float h = 10.0f + 24.0f * std::abs (std::sin ((float) i * 0.9f + 0.6f));
            g.setColour (cyan); g.fillRoundedRectangle (30.0f + (float) i * 6.5f, 46 - h / 2, 3.5f, h, 1.5f);
        }
        label (g, "LOVE VOX", { 96, 26, 130, 40 }, 25);
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < 24; ++i)
            {
                const float h = 4.0f + 46.0f * std::abs (std::sin ((float) i * 1.7f)) * std::sin (MathConstants<float>::pi * (float) (i + 1) / 25.0f);
                g.setColour (blue); g.fillRect ((float) (side == 0 ? 272 : 1122) + (float) i * 6, 118 - h / 2, 3.0f, h);
            }
        g.setFont (Font (FontOptions (98.0f, Font::bold | Font::italic)));
        g.setColour (blue.withAlpha (0.35f));
        for (int d = -3; d <= 3; d += 6) g.drawText ("LOVE VOX", Rectangle<int> (418 + d, 62, 700, 100), Justification::centred);
        {
            GlyphArrangement ga; ga.addFittedText (g.getCurrentFont(), "LOVE VOX", 418, 62, 700, 100, Justification::centred, 1);
            Path p; ga.createPath (p);
            const auto b = p.getBounds();
            Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (p);
            g.setGradientFill (ColourGradient (Colours::white, 0, b.getY(), Colour (0xff8fa3bd), 0, b.getBottom(), false));
            g.fillRect (b.withRight (b.getX() + b.getWidth() * 0.57f));
            g.setGradientFill (ColourGradient (cyan, 0, b.getY(), Colour (0xff0a48d0), 0, b.getBottom(), false));
            g.fillRect (b.withLeft (b.getX() + b.getWidth() * 0.57f));
        }
        label (g, "PROFESSIONAL VOCAL PROCESSOR", { 460, 162, 530, 48 }, 24);
        label (g, "Windows Only", { 1392, 26, 120, 40 }, 18);

        // categorías
        glowBox (g, { 14, 226, 366, 628 });

        // centro
        glowBox (g, { 390, 226, 762, 424 });
        label (g, "PROCESAMIENTO VOCAL", { 560, 232, 370, 40 }, 29);
        label (g, String (value ("amount"), 1) + " %", { 671, 596, 200, 46 }, 36);
        meter (g, { 420, 290, 102, 310 }, "IN", inDb);
        meter (g, { 1016, 290, 102, 310 }, "OUT", outDb);

        const char* names[] { "VORTEX", "RÁFAGA", "777", "DEMON" };
        const char* ids[] { "vx", "rf", "ts", "dm" };
        for (int i = 0; i < 4; ++i)
        {
            const int x = 394 + i * 190;
            glowBox (g, { (float) x, 662, 184, 192 });
            g.setFont (Font (FontOptions (28.0f, Font::bold | Font::italic)));
            g.setColour (i == 3 ? Colour (0xffff6a86) : cyan);
            g.drawText (utf8 (names[i]), x + 8, 674, 134, 36, Justification::centred);
            label (g, "INTENSIDAD", { x + 6, 722, 90, 22 }, 14);
            label (g, "MEZCLA", { x + 90, 722, 86, 22 }, 14);
            label (g, String (roundToInt (value (String (ids[i]) + "Int"))) + " %", { x + 8, 820, 86, 24 }, 17);
            label (g, String (roundToInt (value (String (ids[i]) + "Mix"))) + " %", { x + 90, 820, 86, 24 }, 17);
        }

        // ambiente
        glowBox (g, { 1162, 226, 362, 628 });
        label (g, "AMBIENTE", { 1228, 238, 210, 36 }, 26);
        label (g, "CANTIDAD", { 1178, 336, 160, 26 }, 20);
        label (g, showDelay ? "REPETICIONES" : "DECAY", { 1350, 336, 160, 26 }, 20);
        label (g, String (value (showDelay ? "dlyAmt" : "revAmt"), 1) + " %", { 1188, 468, 140, 30 }, 20);
        label (g, showDelay ? String (value ("dlyFb"), 1) + " %" : String (value ("revDecay"), 1) + " s", { 1360, 468, 140, 30 }, 20);

        // inferior
        glowBox (g, { 14, 862, 194, 148 });
        glowBox (g, { 214, 862, 170, 148 });
        glowBox (g, { 390, 862, 920, 148 });
        glowBox (g, { 1316, 862, 208, 148 });
        label (g, "ENTRADA", { 20, 870, 134, 28 }, 19);
        label (g, "MIX", { 224, 870, 134, 28 }, 19);
        label (g, "SALIDA", { 1322, 870, 114, 28 }, 19);
        label (g, String (value ("inGain"), 1) + " dB", { 30, 978, 114, 26 }, 17);
        label (g, String (value ("mix"), 1) + " %", { 234, 978, 114, 26 }, 17);
        label (g, String (value ("outGain"), 1) + " dB", { 1322, 978, 114, 26 }, 17);
        vmeter (g, { 164, 874, 30, 126 }, inDb);
        vmeter (g, { 1464, 874, 30, 126 }, outDb);

        for (int i = 0; i < numBars; ++i)
        {
            const float h = 4.0f + bars[i] * 112.0f, x = 404.0f + (float) i * 12.3f;
            g.setGradientFill (ColourGradient (cyan, 0, 995 - h, Colour (0xff0a3fa8), 0, 995, false));
            g.fillRect (x, 995 - h, 8.0f, h);
        }
    }

private:
    static constexpr int numBars = 60;

    float value (const String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }

    void meter (Graphics& g, Rectangle<int> r, const String& title, float db)
    {
        glowBox (g, r.toFloat());
        label (g, title, r.removeFromTop (48), 24);
        auto foot = r.removeFromBottom (42);
        label (g, db <= -99 ? String ("-inf") : String (db, 1) + " dB", foot, 21);
        leds (g, r.reduced (28, 4), db, 14);
    }
    void vmeter (Graphics& g, Rectangle<int> r, float db) { leds (g, r, db, 18); }
    static void leds (Graphics& g, Rectangle<int> r, float db, int n)
    {
        const float h = (float) r.getHeight() / (float) n, lit = jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f) * (float) n;
        for (int i = 0; i < n; ++i)
        {
            const bool on = (float) i < lit;
            g.setColour (! on ? Colour (0xff101c33) : i >= n - 1 ? Colour (0xffff4060) : cyan.interpolatedWith (blue, 0.4f));
            g.fillRect ((float) r.getX(), (float) r.getBottom() - (float) (i + 1) * h + 2, (float) r.getWidth(), h - 4);
        }
    }

    void timerCallback() override
    {
        const auto fall = [] (float& shown, std::atomic<float>& peak)
        {
            const float db = Decibels::gainToDecibels (peak.exchange (0.0f), -100.0f);
            shown = jmax (db, shown - 2.0f);
        };
        fall (inDb, proc.inPeak);
        fall (outDb, proc.outPeak);

        std::array<float, LoveVoxProcessor::scopeSize * 2> data {};
        const int w = proc.scopePos.load();
        for (int i = 0; i < LoveVoxProcessor::scopeSize; ++i)
            data[(size_t) i] = proc.scope[(size_t) ((w + i) % LoveVoxProcessor::scopeSize)].load (std::memory_order_relaxed);
        window.multiplyWithWindowingTable (data.data(), LoveVoxProcessor::scopeSize);
        fft.performFrequencyOnlyForwardTransform (data.data());
        const bool silent = outDb < -80;
        for (int i = 0; i < numBars; ++i)
        {
            const int bin = jlimit (1, 500, (int) std::pow (500.0, (double) (i + 1) / numBars));
            const float db = Decibels::gainToDecibels (data[(size_t) bin] / 256.0f, -100.0f);
            bars[i] = jmax (silent ? 0.0f : jlimit (0.0f, 1.0f, (db + 70.0f) / 70.0f), bars[i] * 0.85f);
        }

        presetName.setButtonText (proc.currentName);
        reverbTab.setButtonText (utf8 (value ("revOn") > 0.5f ? "REVERB  \xe2\x97\x8f" : "REVERB  \xe2\x97\x8b"));
        delayTab.setButtonText (utf8 (value ("dlyOn") > 0.5f ? "DELAY  \xe2\x97\x8f" : "DELAY  \xe2\x97\x8b"));
        fav.setToggleState (proc.favourites.contains (proc.currentName), dontSendNotification);
        del.setEnabled (proc.currentPreset >= 0 && ! proc.presets[(size_t) proc.currentPreset].factory);
        const bool d = value ("dlyOn") > 0.5f, r = value ("revOn") > 0.5f;
        if (d && ! r && ! showDelay) { showDelay = true; syncAmbience(); }
        repaint();
    }

    // ---- controles ----
    Slider* addKnob (const String& id, Rectangle<int> r, Component* parent = nullptr)
    {
        auto* s = sliders.add (new Slider (Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox));
        s->setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        s->setBounds (r);
        (parent != nullptr ? parent : this)->addAndMakeVisible (s);
        sliderLinks.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s));
        s->setDoubleClickReturnValue (true, proc.apvts.getParameter (id)->convertFrom0to1 (proc.apvts.getParameter (id)->getDefaultValue()));
        s->setPopupDisplayEnabled (true, false, this);
        s->setTitle (proc.apvts.getParameter (id)->getName (64));
        return s;
    }
    void addButton (TextButton& b, const String& text, Rectangle<int> r, std::function<void()> fn)
    {
        b.setButtonText (text); b.setBounds (r); b.onClick = std::move (fn); addAndMakeVisible (b);
    }
    void addToggle (TextButton& b, const String& id, Rectangle<int> r)
    {
        b.setClickingTogglesState (true); b.setBounds (r); addAndMakeVisible (b);
        buttonLinks.add (new AudioProcessorValueTreeState::ButtonAttachment (proc.apvts, id, b));
    }
    void addCombo (ComboBox& c, const String& id, const StringArray& items, Rectangle<int> r)
    {
        c.addItemList (items, 1); c.setBounds (r); c.setJustificationType (Justification::centred); addAndMakeVisible (c);
        comboLinks.add (new AudioProcessorValueTreeState::ComboBoxAttachment (proc.apvts, id, c));
    }
    void tabClicked (bool isDelay)
    {
        if (showDelay == isDelay)
        {
            auto* p = proc.apvts.getParameter (isDelay ? "dlyOn" : "revOn");
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
            p->endChangeGesture();
        }
        showDelay = isDelay;
        syncAmbience();
    }
    void syncAmbience()
    {
        reverbTab.setToggleState (! showDelay, dontSendNotification);
        delayTab.setToggleState (showDelay, dontSendNotification);
        revAmt->setVisible (! showDelay); revDecay->setVisible (! showDelay);
        dlyAmt->setVisible (showDelay);   dlyFb->setVisible (showDelay);
        div.setVisible (showDelay);
        repaint();
    }

    // ---- panel de detalle de cada módulo ----
    struct Detail : Component
    {
        String title; StringArray names, ids; OwnedArray<Slider>* all = nullptr; AudioProcessorValueTreeState* state = nullptr;
        TextButton enable, close;
        std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> link;
        void paint (Graphics& g) override
        {
            glowBox (g, getLocalBounds().toFloat().reduced (4));
            label (g, title, { 0, 24, getWidth(), 40 }, 30);
            const int n = ids.size(), cell = (getWidth() - 40) / jmax (1, n);
            for (int i = 0; i < n; ++i)
            {
                label (g, names[i], { 20 + i * cell, 100, cell, 26 }, 17);
                auto* p = state->getParameter (ids[i]);
                label (g, p->getCurrentValueAsText() + " " + p->getLabel(), { 20 + i * cell, 252, cell, 28 }, 18, cyan);
            }
        }
    };

    void openDetail (int which)
    {
        closeDetail();
        const char* titles[] { "ECUALIZADOR", "COMPRESOR VOCAL", "SATURACIÓN", "PRESENCIA", "BRILLO", "CUERPO VOCAL" };
        const char* ids[]    { "hpf eqLow eqMid eqMidFreq eqHigh", "compThr compRatio compAtk compRel compGain deess", "satDrive", "presence", "bright", "body" };
        const char* names[]  { "Corte,Graves,Medios,Frec. media,Agudos", "Umbral,Ratio,Ataque,Release,Ganancia,De-esser", "Cantidad", "Presencia", "Brillo", "Cuerpo" };
        const char* toggles[] { "eqOn", "compOn", "satOn", "presOn", "briOn", "bodyOn" };

        popup = std::make_unique<Detail>();
        popup->title = utf8 (titles[which]);
        popup->ids = StringArray::fromTokens (ids[which], " ", "");
        popup->names = StringArray::fromTokens (utf8 (names[which]), ",", "");
        popup->state = &proc.apvts;
        popup->setBounds (390, 226, 762, 424);
        addAndMakeVisible (*popup);
        const int n = popup->ids.size(), cell = 722 / n;
        popupStart = sliders.size();
        for (int i = 0; i < n; ++i)
        {
            const int d = jmin (cell - 8, 120);
            addKnob (popup->ids[i], { 20 + i * cell + (cell - d) / 2, 130, d, d }, popup.get());
        }
        popup->enable.setButtonText ("ACTIVADO");
        popup->enable.setClickingTogglesState (true);
        popup->enable.setBounds (230, 340, 150, 46);
        popup->link = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, toggles[which], popup->enable);
        popup->close.setButtonText ("CERRAR");
        popup->close.setBounds (400, 340, 150, 46);
        popup->close.onClick = [this] { MessageManager::callAsync ([safe = SafePointer<LoveVoxPanel> (this)] { if (safe != nullptr) safe->closeDetail(); }); };
        popup->addAndMakeVisible (popup->enable);
        popup->addAndMakeVisible (popup->close);
    }
    void closeDetail()
    {
        if (popup == nullptr) return;
        while (sliders.size() > popupStart) { sliderLinks.removeLast(); sliders.removeLast(); }
        popup.reset();
    }

    // ---- lista: categorías -> presets; el buscador busca en todos ----
    void refreshList()
    {
        rows.clear(); matches.clear();
        const auto q = search.getText().trim();
        if (q.isEmpty() && openCategory.isEmpty())
        {
            rows.add (utf8 ("★ Favoritos"));
            for (auto& c : lv::categories) rows.add (utf8 (c.name));
            rows.add ("Mis Presets");
        }
        else
        {
            for (int i = 0; i < (int) proc.presets.size(); ++i)
            {
                const auto& p = proc.presets[(size_t) i];
                const bool hit = q.isNotEmpty() ? (p.name.containsIgnoreCase (q) || p.category.containsIgnoreCase (q))
                               : openCategory == utf8 ("★ Favoritos") ? proc.favourites.contains (p.name)
                               : p.category == openCategory;
                if (hit) { rows.add (p.name); matches.push_back (i); }
            }
        }
        back.setButtonText (q.isNotEmpty() ? "Resultados (" + String ((int) matches.size()) + ")"
                            : openCategory.isEmpty() ? utf8 ("Categorías de Presets") : "<  " + openCategory);
        list.updateContent();
        list.repaint();
    }
    int getNumRows() override { return rows.size(); }
    void paintListBoxItem (int row, Graphics& g, int w, int h, bool) override
    {
        if (! isPositiveAndBelow (row, rows.size())) return;
        const bool sel = row < (int) matches.size() && matches[(size_t) row] == proc.currentPreset;
        if (sel) { g.setColour (blue.withAlpha (0.75f)); g.fillRoundedRectangle (2, 1, (float) w - 4, (float) h - 2, 6); }
        g.setColour (cyan); g.fillEllipse (14, (float) h / 2 - 4, 8, 8);
        label (g, rows[row], { 36, 0, w - 40, h }, 18, Colours::white, Justification::centredLeft);
    }
    void listBoxItemClicked (int row, const MouseEvent&) override
    {
        if (! isPositiveAndBelow (row, rows.size())) return;
        if (matches.empty() && search.isEmpty() && openCategory.isEmpty()) { openCategory = rows[row]; refreshList(); list.scrollToEnsureRowIsOnscreen (0); }
        else if (row < (int) matches.size()) { proc.loadPreset (matches[(size_t) row]); list.repaint(); }
    }

    void step (int dir)
    {
        const int n = (int) proc.presets.size();
        proc.loadPreset (proc.currentPreset < 0 ? (dir > 0 ? 0 : n - 1) : (proc.currentPreset + dir + n) % n);
        list.repaint();
    }
    void showPresetMenu()
    {
        PopupMenu menu;
        StringArray cats;
        for (auto& p : proc.presets) cats.addIfNotAlreadyThere (p.category);
        for (auto& c : cats)
        {
            PopupMenu sub;
            for (int i = 0; i < (int) proc.presets.size(); ++i)
                if (proc.presets[(size_t) i].category == c)
                    sub.addItem (i + 1, proc.presets[(size_t) i].name, true, i == proc.currentPreset);
            menu.addSubMenu (c, sub);
        }
        menu.showMenuAsync (PopupMenu::Options().withTargetComponent (presetName),
                            [safe = SafePointer<LoveVoxPanel> (this)] (int r) { if (safe != nullptr && r > 0) safe->proc.loadPreset (r - 1); });
    }
    void showSettings()
    {
        PopupMenu menu;
        const float scales[] { 0.5f, 0.66f, 0.8f, 1.0f, 1.25f };
        for (int i = 0; i < 5; ++i)
            menu.addItem (i + 1, utf8 ("Tamaño ") + String (roundToInt (scales[i] * 100)) + " %", true,
                          std::abs (proc.uiScale.load() - scales[i]) < 0.01f);
        menu.showMenuAsync (PopupMenu::Options().withTargetComponent (settings),
                            [safe = SafePointer<LoveVoxPanel> (this)] (int r)
                            {
                                const float s[] { 0.5f, 0.66f, 0.8f, 1.0f, 1.25f };
                                if (safe != nullptr && r > 0) safe->editor.applyScale (s[r - 1]);
                            });
    }
    void message (const String& text)
    {
        AlertWindow::showAsync (MessageBoxOptions().withTitle ("LOVE VOX").withMessage (text).withButton ("OK")
                                    .withAssociatedComponent (this), nullptr);
    }
    void askName()
    {
        dialog = std::make_unique<AlertWindow> ("Guardar preset", "Nombre del preset:", MessageBoxIconType::NoIcon, this);
        dialog->addTextEditor ("n", proc.currentPreset >= 0 && ! proc.presets[(size_t) proc.currentPreset].factory ? proc.currentName : String ("Mi Preset"));
        dialog->addButton ("Guardar", 1, KeyPress (KeyPress::returnKey));
        dialog->addButton ("Cancelar", 0, KeyPress (KeyPress::escapeKey));
        addAndMakeVisible (*dialog);
        dialog->setCentrePosition (768, 450);
        dialog->enterModalState (true, ModalCallbackFunction::create ([safe = SafePointer<LoveVoxPanel> (this)] (int r)
        {
            if (safe == nullptr || safe->dialog == nullptr) return;
            const auto name = safe->dialog->getTextEditorContents ("n");
            safe->dialog->setVisible (false);
            if (r != 1) return;
            if (! safe->proc.saveUserPreset (name)) safe->message (utf8 ("No se pudo guardar. Usa un nombre distinto al de un preset de fábrica."));
            safe->refreshList();
        }), false);
    }
    void confirmDelete()
    {
        const int index = proc.currentPreset;
        if (index < 0) return;
        AlertWindow::showAsync (MessageBoxOptions().withTitle ("Eliminar preset").withMessage (utf8 ("¿Eliminar \"") + proc.currentName + "\"?")
                                    .withButton ("Eliminar").withButton ("Cancelar").withAssociatedComponent (this),
                                [safe = SafePointer<LoveVoxPanel> (this), index] (int r)
                                {
                                    if (safe != nullptr && r == 1) { safe->proc.deleteUserPreset (index); safe->refreshList(); }
                                });
    }
    void chooseImport()
    {
        chooser = std::make_unique<FileChooser> ("Importar preset", File(), "*.lovevox");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                              [safe = SafePointer<LoveVoxPanel> (this)] (const FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (safe == nullptr || f == File()) return;
            if (! safe->proc.importPreset (f)) safe->message (utf8 ("Ese archivo no es un preset de LOVE VOX."));
            safe->refreshList();
        });
    }
    void chooseExport()
    {
        chooser = std::make_unique<FileChooser> ("Exportar preset",
                      File::getSpecialLocation (File::userDocumentsDirectory).getChildFile (File::createLegalFileName (proc.currentName) + ".lovevox"), "*.lovevox");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting,
                              [safe = SafePointer<LoveVoxPanel> (this)] (const FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (safe != nullptr && f != File() && ! safe->proc.exportPreset (f.withFileExtension ("lovevox")))
                safe->message ("No se pudo exportar.");
        });
    }

    LoveVoxProcessor& proc;
    LoveVoxEditor& editor;

    TextButton power, presetName, settings, prev, next, fav, save, del, imp, exp, back;
    TextButton vocalPower, modPower[4], ambPower, reverbTab, delayTab, detail[6], bypass, reset;
    TextEditor search;
    ListBox list;
    ComboBox duck, div;
    OwnedArray<Slider> sliders;
    Slider *revAmt {}, *revDecay {}, *dlyAmt {}, *dlyFb {};
    StringArray rows;
    std::vector<int> matches;
    String openCategory;
    bool showDelay = false;
    std::unique_ptr<Detail> popup;
    int popupStart = 0;
    std::unique_ptr<AlertWindow> dialog;
    std::unique_ptr<FileChooser> chooser;
    float inDb = -100, outDb = -100, bars[numBars] {};
    dsp::FFT fft { 10 };
    dsp::WindowingFunction<float> window { LoveVoxProcessor::scopeSize, dsp::WindowingFunction<float>::hann };

    // los enlaces se destruyen antes que sus controles
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sliderLinks;
    OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> buttonLinks;
    OwnedArray<AudioProcessorValueTreeState::ComboBoxAttachment> comboLinks;
};

// =====================================================================

LoveVoxEditor::LoveVoxEditor (LoveVoxProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    const float scale = proc.uiScale.load();
    panel = std::make_unique<LoveVoxPanel> (proc, *this);
    addAndMakeVisible (*panel);
    setResizable (true, true);
    setResizeLimits (768, 512, 1920, 1280);
    getConstrainer()->setFixedAspectRatio (1.5);
    applyScale (scale);
}

LoveVoxEditor::~LoveVoxEditor() { panel.reset(); setLookAndFeel (nullptr); }

void LoveVoxEditor::applyScale (float s) { setSize (roundToInt (1536 * s), roundToInt (1024 * s)); }

void LoveVoxEditor::resized()
{
    if (panel == nullptr) return;
    const float s = (float) getWidth() / 1536.0f;
    proc.uiScale = s;
    panel->setTransform (AffineTransform::scale (s));
}

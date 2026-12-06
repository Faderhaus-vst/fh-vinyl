#include "PbPlugin.h"
#include "VinylDsp.h"
#include "VinylSkin.h"
#include "ClassicPresetBar.h"

using namespace juce;

/** Auswahl Warp-Modell (Schlüssel; Reihenfolge = gespeicherter Index, nie ändern). */
static const StringArray warpModelChoices { "choice.warpModel.bowl", "choice.warpModel.saddle", "choice.warpModel.wave" };

/** FH Vinyl: lässt ein Signal nach Schallplatte klingen (kompakte Fassung, Plattenspieler-Optik). */
class VinylProcessor : public pb::Processor
{
public:
    VinylProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout layout;
        layout.add (pb::choiceParam ("decade", "param.decade", { "1930", "1950", "1960", "1970", "1980", "2000" }, 3));
        layout.add (pb::percentParam ("mechanical", "param.mechanical", 0.2f));
        layout.add (pb::percentParam ("electrical", "param.electrical", 0.0f));
        layout.add (pb::choiceParam ("hum", "param.hum", { "50 Hz", "60 Hz" }, 0));
        layout.add (pb::percentParam ("dust", "param.dust", 0.3f));
        layout.add (pb::percentParam ("scratch", "param.scratch", 0.0f));
        layout.add (pb::percentParam ("warp", "param.warp", 0.1f));
        layout.add (pb::choiceParam ("warpModel", "param.warpModel", warpModelChoices, 0));
        layout.add (pb::choiceParam ("rpm", "param.rpm", { "33", "45", "78" }, 0));
        layout.add (pb::boolParam ("spindown", "param.spindown", false));
        layout.add (pb::floatParam ("spinTime", "param.spinTime", 0.1f, VinylDsp::maxStopSeconds, 1.5f, "s", 1.5f, 2));
        layout.add (pb::percentParam ("lofi", "param.lofi", 0.0f));
        layout.add (pb::percentParam ("wear", "param.wear", 0.2f));
        layout.add (pb::dbParam ("input", "param.input", -24.0f, 24.0f, 0.0f));
        layout.add (pb::dbParam ("output", "param.output", -24.0f, 24.0f, 0.0f));
        return layout;
    }

    StringArray getEditorParameters() const override
    {
        return { "decade", "mechanical", "electrical", "dust", "scratch", "warp", "rpm", "spindown", "lofi", "wear", "input", "output" };
    }

    Point<int> getEditorSize() const override { return { 960, 600 }; }
    AudioProcessorEditor* createEditor() override;

    /** Werks-Presets: von der neuen Pressung bis zur Schellackplatte. Jahrzehnt als Index
        (0 = 1930 ... 5 = 2000), RPM 0/1/2 = 33/45/78. Slow-Down-Stopp bleibt aus (sonst stünde die Platte). */
    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "Dezent", "Hauch von Platte",      { { "decade", 5 }, { "mechanical", 8 }, { "dust", 12 }, { "warp", 3 }, { "wear", 5 } } },
            { "Dezent", "Neue Pressung",         { { "decade", 4 }, { "mechanical", 15 }, { "dust", 20 }, { "warp", 5 }, { "wear", 10 } } },
            { "Dezent", "Nur Knistern",          { { "mechanical", 0 }, { "dust", 55 }, { "warp", 0 }, { "wear", 0 } } },

            { "Jahrzehnte", "Siebziger Soul",    { { "mechanical", 25 }, { "electrical", 5 }, { "dust", 35 }, { "warp", 10 }, { "wear", 25 } } },
            { "Jahrzehnte", "Sechziger Jazz",    { { "decade", 2 }, { "mechanical", 30 }, { "electrical", 8 }, { "dust", 45 }, { "warp", 12 }, { "wear", 35 } } },
            { "Jahrzehnte", "Fünfziger Mono", { { "decade", 1 }, { "mechanical", 40 }, { "electrical", 10 }, { "dust", 55 }, { "warp", 15 }, { "wear", 50 } } },
            { "Jahrzehnte", "Schellack 78",      { { "decade", 0 }, { "rpm", 2 }, { "mechanical", 55 }, { "electrical", 15 }, { "dust", 70 }, { "scratch", 20 }, { "warp", 20 }, { "wear", 70 } } },
            { "Jahrzehnte", "Grammophon",        { { "decade", 0 }, { "rpm", 2 }, { "mechanical", 60 }, { "dust", 80 }, { "scratch", 30 }, { "warp", 20 }, { "lofi", 50 }, { "wear", 85 } } },

            { "Lo-Fi", "Lo-Fi Beat",             { { "mechanical", 30 }, { "dust", 50 }, { "warp", 25 }, { "warpModel", 2 }, { "lofi", 35 }, { "wear", 40 } } },
            { "Lo-Fi", "Flohmarkt-Fund",         { { "decade", 2 }, { "mechanical", 35 }, { "dust", 75 }, { "scratch", 45 }, { "warp", 35 }, { "warpModel", 1 }, { "wear", 60 } } },
            { "Lo-Fi", "Verbogene Platte",       { { "dust", 25 }, { "warp", 70 }, { "warpModel", 2 }, { "wear", 30 } } },

            { "Effekt", "Brummender Verstärker", { { "electrical", 40 }, { "hum", 1 }, { "dust", 20 } } },
            { "Effekt", "Kaputter Tonarm",       { { "scratch", 80 }, { "dust", 90 }, { "mechanical", 50 }, { "wear", 90 }, { "lofi", 30 } } },
        };
    }

    void prepareDsp (double rate, int maxBlockSize, int numChannels) override { dsp.prepare (rate, maxBlockSize, numChannels); }
    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override
    {
        VinylDsp::Settings s;
        s.decade = roundToInt (param ("decade"));
        s.mechanical = param ("mechanical");
        s.electrical = param ("electrical");
        s.humHz = roundToInt (param ("hum"));
        const float dust = param ("dust");
        s.crackle = dust;
        s.density = 0.25f + 0.75f * dust;
        s.clicks = 0.6f * dust;
        s.scratch = param ("scratch");
        s.warp = param ("warp");
        s.warpModel = roundToInt (param ("warpModel"));
        s.rpm = roundToInt (param ("rpm"));
        s.stop = param ("spindown") > 0.5f;
        s.stopSeconds = param ("spinTime");
        s.lofi = param ("lofi");
        s.wear = param ("wear");
        s.inputDb = param ("input");
        s.outputDb = param ("output");
        dsp.process (buffer, s);
    }

    VinylDsp dsp;
};

//==============================================================================
/** Editor: helles Studio-Pult (960 × 600) nach dem Design-Handoff, Bauteile wie FH Vinyl 2.
    Koordinaten relativ zur Frontplatte (+8 px). */
class VinylEditor : public AudioProcessorEditor, private Timer, private pb::i18n::Listener
{
public:
    explicit VinylEditor (VinylProcessor& p)
        : AudioProcessorEditor (p), proc (p),
          bypass (par ("bypass"), "Bypass", Tint::red),
          status (vskin::styles::engSmall().withColour (Colour (0xff4a4740)), Justification::right),
          input (par ("input"), "Input", Unit::db), output (par ("output"), "Output", Unit::db),
          decade (par ("decade"), { "1930", "1950", "1960", "1970", "1980", "2000" }),
          mechanical (par ("mechanical"), "Mechanical", Unit::percent), electrical (par ("electrical"), "Electrical", Unit::percent),
          hum (par ("hum"), { "50 Hz", "60 Hz" }),
          dust (par ("dust"), "Dust", Unit::percent), scratch (par ("scratch"), "Scratch", Unit::percent), warp (par ("warp"), "Warp", Unit::percent),
          warpModel (par ("warpModel"), warpModelChoices, Tint::amber, true),
          rpm (par ("rpm"), { "33", "45", "78" }),
          wear (par ("wear"), "Wear", Unit::percent), lofi (par ("lofi"), "Lo-Fi", Unit::percent),
          spindown (par ("spindown"), { "Stop" }, vskin::PbMetalButton::Kind::stop),
          spinTime (par ("spinTime"), "label.time", Unit::seconds, Scale::log)
    {
        setLookAndFeel (&lookAndFeel);
        for (Component* c : std::initializer_list<Component*> { &turntable, &meter, &status, &presetBar })
            addAndMakeVisible (c);
        for (auto* c : controls())
            addAndMakeVisible (c);

        bypass.setMinWidth (86.0f);
        for (auto* b : decade.buttons) b->setMinWidth (58.0f);
        for (auto* b : hum.buttons)    b->setMinWidth (66.0f);
        meter.setCaption ("OUT");
        pb::setTooltipKey (spindown, "tip.spindown");

        setSize (960, 600);
        lastTick = Time::getMillisecondCounterHiRes();
        updateState (true);
        startTimerHz (60);
    }

    ~VinylEditor() override
    {
        stopTimer();
        setLookAndFeel (nullptr);
    }

    void paint (Graphics& g) override
    {
        const float s = jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (! background.isValid() || std::abs (s - backgroundScale) > 0.01f)
            renderBackground (s);
        g.drawImageTransformed (background, AffineTransform::scale (1.0f / s));
    }

    void resized() override
    {
        const Point<float> o (8.0f, 8.0f);   // Frontplatte
        auto at = [o] (float x, float y, float w, float h) { return Rectangle<float> (x, y, w, h) + o; };
        auto place = [&] (vskin::PultControl& c, float x, float y) { const auto sz = c.preferredSize(); c.setFace (at (x, y, sz.x, sz.y)); };
        const auto eng = vskin::styles::eng();

        // Kopfzeile
        {
            const auto sz = bypass.preferredSize();
            const float bx = 944.0f - 30.0f - sz.x;
            bypass.setFace (at (bx, 12.0f, sz.x, 36.0f));
            const float gx = bx - 10.0f - 36.0f;   // Statuszeile endet wie bisher (Platz des früheren Zahnrads bleibt frei)
            status.setBounds (at (gx - 14.0f - 400.0f, 25.0f, 400.0f, 10.0f).getSmallestIntegerContainer());
            presetBar.setBounds (at (290.0f, 15.0f, 250.0f, (float) vinyl::ClassicPresetBar::arrowSize + 4.0f).toNearestInt());
        }

        turntable.setBounds (at (14.0f, 72.0f, 400.0f, 262.0f).toNearestInt());

        // Pegel: Input, VU, Output gleichmäßig verteilt (space-around), senkrecht zentriert
        {
            const float m = (400.0f - 72.0f - 180.0f - 72.0f) / 6.0f;
            const float knobTop = 384.0f + (140.0f - 89.5f) * 0.5f;
            place (input, 14.0f + m, knobTop);
            meter.setFace (at (14.0f + 3.0f * m + 72.0f, 384.0f, 180.0f, 140.0f));
            place (output, 14.0f + 5.0f * m + 252.0f, knobTop);
        }

        // Jahrzehnt
        {
            float total = 0.0f;
            for (auto* b : decade.buttons) total += b->preferredSize().x;
            total += 10.0f * (float) (decade.buttons.size() - 1);
            float x = 432.0f + (498.0f - total) * 0.5f;
            for (auto* b : decade.buttons)
            {
                const auto sz = b->preferredSize();
                b->setFace (at (x, 92.0f, sz.x, sz.y));
                x += sz.x + 10.0f;
            }
        }

        // Reihe mit space-around: Regler (72) und eine Spalte mit Leuchttasten
        auto spaceAround = [] (std::vector<float> widths, float x0, float total)
        {
            float sum = 0.0f;
            for (auto w : widths) sum += w;
            const float m = (total - sum) / (2.0f * (float) widths.size());
            std::vector<float> xs;
            float x = x0;
            for (auto w : widths) { xs.push_back (x + m); x += w + 2.0f * m; }
            return xs;
        };

        // Rauschen
        {
            humWidth = jmax (66.0f, vskin::textWidth (pb::tr ("label.hum"), eng));
            const auto xs = spaceAround ({ 72.0f, 72.0f, humWidth }, 432.0f, 498.0f);
            place (mechanical, xs[0], 172.0f);
            place (electrical, xs[1], 172.0f);
            humX = xs[2];
            float y = 172.0f + 11.0f + 12.0f;
            for (auto* b : hum.buttons)
            {
                b->setFace (at (humX + (humWidth - 66.0f) * 0.5f, y, 66.0f, 36.0f));
                y += 36.0f + 12.0f;
            }
        }

        // Knistern & Verformung
        {
            warpWidth = jmax (78.0f, vskin::textWidth (pb::tr ("label.warpModel"), eng));
            const auto xs = spaceAround ({ 72.0f, 72.0f, 72.0f, warpWidth }, 432.0f, 498.0f);
            place (dust, xs[0], 318.0f);
            place (scratch, xs[1], 318.0f);
            place (warp, xs[2], 318.0f);
            warpX = xs[3];
            float y = 318.0f + 11.0f + 10.0f;
            for (auto* b : warpModel.buttons)
            {
                b->setFace (at (warpX + (warpWidth - 78.0f) * 0.5f, y, 78.0f, 26.0f));
                y += 26.0f + 10.0f;
            }
        }

        // Laufwerk: RPM, Wear, Lo-Fi, Stop, Zeit (space-between, senkrecht zentriert)
        {
            float lampsW = 0.0f;
            for (auto* b : rpm.buttons) lampsW += b->preferredSize().x;
            lampsW += 8.0f * (float) (rpm.buttons.size() - 1);
            rpmWidth = jmax (lampsW, vskin::textWidth ("RPM", eng));
            const float widths[] = { rpmWidth, 72.0f, 72.0f, 78.0f, 72.0f };
            float sum = 0.0f;
            for (auto w : widths) sum += w;
            const float gap = (486.0f - sum) / 4.0f;
            const float mid = 476.0f + 89.5f * 0.5f;
            float x = 438.0f;
            rpmX = x;
            rpmTop = mid - (11.0f + 12.0f + 36.0f) * 0.5f;
            float bx = x + (rpmWidth - lampsW) * 0.5f;
            for (auto* b : rpm.buttons)
            {
                const auto sz = b->preferredSize();
                b->setFace (at (bx, rpmTop + 23.0f, sz.x, sz.y));
                bx += sz.x + 8.0f;
            }
            x += rpmWidth + gap;
            place (wear, x, 476.0f);
            x += 72.0f + gap;
            place (lofi, x, 476.0f);
            x += 72.0f + gap;
            spindown.setFace (at (x, mid - 28.0f + 6.0f, 78.0f, 50.0f));
            x += 78.0f + gap;
            place (spinTime, x, 476.0f);
        }
        background = {};
    }

private:
    /** Sprache umgeschaltet (in Faderhaus): Beschriftungen, Layout und Hintergrund neu. */
    void languageChanged() override
    {
        pb::applyLanguage (*this);
        resized();
        updateState (true);
        repaint();
    }

    using Tint = vskin::PbLampButton::Tint;
    using Unit = vskin::PbKnob::Unit;
    using Scale = vskin::PbKnob::Scale;

    RangedAudioParameter& par (const String& id) { return *proc.params.getParameter (id); }

    std::vector<vskin::PultControl*> controls()
    {
        std::vector<vskin::PultControl*> v { &bypass, &input, &output, &mechanical, &electrical, &dust, &scratch, &warp,
                                             &wear, &lofi, &spindown, &spinTime };
        for (auto* group : { &decade, &hum, &warpModel, &rpm })
            for (auto* b : group->buttons)
                v.push_back (b);
        return v;
    }

    void renderBackground (float s)
    {
        background = Image (Image::ARGB, (int) std::ceil ((float) getWidth() * s), (int) std::ceil ((float) getHeight() * s), true);
        backgroundScale = s;
        Graphics g (background);
        g.addTransform (AffineTransform::scale (s));
        const auto full = getLocalBounds().toFloat();
        vskin::drawHousing (g, full);
        const Point<float> o (8.0f, 8.0f);
        vskin::drawHeader (g, full.reduced (8.0f), "VINYL", "Record Simulator");
        const auto eng = vskin::styles::eng();

        vskin::drawHSep (g, o.x + 12.0f, o.y + 60.0f, 920.0f);
        vskin::drawTurntableFrame (g, Rectangle<float> (14.0f, 72.0f, 400.0f, 262.0f) + o);
        vskin::drawBracket (g, o.x + 14.0f, o.y + 346.0f, 400.0f, pb::tr ("label.levels"));
        vskin::drawVSep (g, o.x + 421.0f, o.y + 72.0f, 498.0f);

        vskin::drawBracket (g, o.x + 432.0f, o.y + 70.0f, 498.0f, pb::tr ("label.decade"));
        vskin::drawHSep (g, o.x + 432.0f, o.y + 140.0f, 498.0f);
        vskin::drawBracket (g, o.x + 432.0f, o.y + 148.0f, 498.0f, pb::tr ("label.noise"));
        vskin::drawText (g, pb::tr ("label.hum"), eng, Rectangle<float> (humX - 10.0f, 172.0f, humWidth + 20.0f, 11.0f) + o);
        vskin::drawHSep (g, o.x + 432.0f, o.y + 286.0f, 498.0f);
        vskin::drawBracket (g, o.x + 432.0f, o.y + 294.0f, 498.0f, pb::tr ("label.crackleWarp"));
        vskin::drawText (g, pb::tr ("label.warpModel"), eng, Rectangle<float> (warpX - 10.0f, 318.0f, warpWidth + 20.0f, 11.0f) + o);
        vskin::drawHSep (g, o.x + 432.0f, o.y + 444.0f, 498.0f);
        vskin::drawBracket (g, o.x + 432.0f, o.y + 452.0f, 498.0f, pb::tr ("label.transport"));
        vskin::drawText (g, "RPM", eng, Rectangle<float> (rpmX, rpmTop, rpmWidth, 11.0f) + o);
    }

    void timerCallback() override
    {
        const double now = Time::getMillisecondCounterHiRes();
        const float dt = (float) jlimit (0.001, 0.1, (now - lastTick) * 0.001);
        lastTick = now;
        updateState (false);
        meter.setLevel (0.5f * (proc.dsp.vuOut[0].load() + proc.dsp.vuOut[1].load()), dt);
    }

    void updateState (bool force)
    {
        const bool bypassed = proc.param ("bypass") > 0.5f;
        const bool stopped = proc.param ("spindown") > 0.5f;
        if (force || bypassed != lastBypass)
        {
            lastBypass = bypassed;
            for (auto* c : controls())
                if (c != &bypass)
                    c->setLook (bypassed, false);
            meter.setLook (bypassed, false);
            turntableEffect.saturation = 0.35f;
            turntableEffect.brightness = 0.94f;
            turntable.setComponentEffect (bypassed ? &turntableEffect : nullptr);
        }

        status.setText (bypassed ? pb::tr ("status.bypass")
                                 : stopped ? pb::tr ("status.stopping") : pb::tr ("status.running"));

        const int rpmIndex = jlimit (0, 2, roundToInt (proc.param ("rpm")));
        const char* decades[] = { "1930", "1950", "1960", "1970", "1980", "2000" };
        vskin::PbTurntable::State s;
        s.turns = proc.dsp.platterTurns.load();
        s.rpm = rpmIndex;
        s.armDeg = 37.0f;   // FH Vinyl hat keinen Positions-Parameter
        s.title = "FH VINYL";
        s.line1 = decades[jlimit (0, 5, roundToInt (proc.param ("decade")))];
        s.line2 = (rpmIndex == 0 ? String (CharPointer_UTF8 ("33⅓")) : rpmIndex == 1 ? String ("45") : String ("78")) + " " + pb::tr ("label.rpmUnit");
        turntable.setState (s, false);
    }

    vskin::PbLookAndFeel lookAndFeel;   // zuerst: hält Schriften und Texturen
    VinylProcessor& proc;
    TooltipWindow tooltips { this, 600 };

    vskin::PbLampToggle bypass;
    vskin::PbText status;
    vskin::PbTurntable turntable;
    vskin::StateEffect turntableEffect;
    vskin::PbVuMeter meter;
    vskin::PbKnob input, output;
    vskin::PbChoiceLamps decade;
    vskin::PbKnob mechanical, electrical;
    vskin::PbChoiceLamps hum;
    vskin::PbKnob dust, scratch, warp;
    vskin::PbChoiceLamps warpModel, rpm;
    vskin::PbKnob wear, lofi;
    vskin::PbMetalButton spindown;
    vskin::PbKnob spinTime;
    vinyl::ClassicPresetBar presetBar { proc.presets() };   // im Kopf zwischen Titel und Statuszeile (bisheriger Look, nicht Kit §6.9)

    float humX = 0.0f, humWidth = 66.0f, warpX = 0.0f, warpWidth = 78.0f, rpmX = 0.0f, rpmTop = 0.0f, rpmWidth = 0.0f;
    Image background;
    float backgroundScale = 0.0f;
    double lastTick = 0.0;
    bool lastBypass = false;
};

AudioProcessorEditor* VinylProcessor::createEditor() { return new VinylEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VinylProcessor(); }

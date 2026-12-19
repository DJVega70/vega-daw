#pragma once
#include "ProLists.h"

// =====================================================================
//  Pro Tools style Mix window: channel strips with inserts A-E, sends A-E,
//  I/O, automation, pan, R I S M, fader with segmented meters, readouts,
//  name plate and comments. Shown instead of the Vega console when the
//  "Pro Tools 3D" theme is on.
// =====================================================================
namespace promix
{
constexpr float topDb = 6.0f;                                   // the engine's volume tops out at +6 dB
inline float normFromDb (float db) { return protheme::dbToPos (db) / protheme::dbToPos (topDb); }
inline float dbFromNorm (float n) { return protheme::posToDb (n * protheme::dbToPos (topDb)); }

/** Stereo segmented meter with peak hold and a clip light (click it to clear) */
class Meter : public juce::Component
{
public:
    void setLevels (float l, float r)
    {
        for (int c = 0; c < 2; ++c)
        {
            const float db = c == 0 ? l : r;
            level[c] = db > level[c] ? db : std::max (db, level[c] - 1.2f);
            if (db >= hold[c]) { hold[c] = db; holdTicks[c] = 30; } else if (--holdTicks[c] < 0) hold[c] = std::max (-100.0f, hold[c] - 0.6f);
            if (db > 0.0f) clipped = true;
            peak = std::max (peak, db);
        }
        repaint();
    }
    float peak = -100.0f; bool clipped = false;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto light = r.removeFromTop (6.0f); r.removeFromTop (3.0f);
        g.setColour (juce::Colours::black); g.fillRect (light);
        g.setGradientFill (clipped ? juce::ColourGradient (juce::Colour (0xffff7a70), 0, light.getY(), juce::Colour (0xffd01e18), 0, light.getBottom(), false)
                                   : juce::ColourGradient (juce::Colour (0xff4a1a18), 0, light.getY(), juce::Colour (0xff2a0c0b), 0, light.getBottom(), false));
        g.fillRect (light.reduced (1.0f));
        g.setColour (juce::Colour (0xff3a3a3a)); g.drawRect (r.expanded (1.0f), 1.0f);
        const float w = (r.getWidth() - 1.0f) / 2.0f;
        protheme::meterColumn (g, r.withWidth (w), level[0], hold[0]);
        protheme::meterColumn (g, r.withTrimmedLeft (w + 1.0f), level[1], hold[1]);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (e.y < 10) { clipped = false; peak = -100.0f; repaint(); } }
private:
    float level[2] { -100.0f, -100.0f }, hold[2] { -100.0f, -100.0f }; int holdTicks[2] {};
};

/** Fader drawn by the theme, with the Pro Tools dB scale beside it */
class Fader : public juce::Slider
{
public:
    Fader() : juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox)
    {
        setRange (0.0, 1.0, 0.0); setDoubleClickReturnValue (true, normFromDb (0.0f));
        setVelocityBasedMode (false);
        setMouseDragSensitivity (240);
    }
};

/** dB scale painted next to a fader */
class Scale : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        g.setFont (protheme::ui (9.0f));
        for (float d : { 6.0f, 0.0f, -5.0f, -10.0f, -20.0f, -30.0f, -40.0f, -60.0f })
        {
            const float y = capHalf + (1.0f - normFromDb (d)) * ((float) getHeight() - capHalf * 2);
            g.setColour (juce::Colour (0xff7a7a7a)); g.fillRect ((float) getWidth() - 3, y, 3.0f, 1.0f);
            g.setColour (d == 0.0f ? protheme::col::ink : juce::Colour (0xff9a9a9a));
            g.drawText ((d > 0 ? "+" : "") + juce::String ((int) d), 0, (int) y - 6, getWidth() - 5, 12, juce::Justification::centredRight);
        }
    }
    float capHalf = 13.0f;
};
}

//==============================================================================
class ProMixer : public juce::Component, private juce::Timer
{
public:
    explicit ProMixer (ViewState& v) : vs (v)
    {
        viewport.setViewedComponent (&content, false);
        viewport.setScrollBarsShown (true, true);
        addAndMakeVisible (viewport);
        startTimerHz (30);
    }
    ~ProMixer() override { clearAll(); }
    void clearAll() { strips.clear(); lastLayout.clear(); }
    void rebuild()
    {
        strips.clear();
        for (auto* t : vs.session.getTracks (true)) if (shown (*t)) strips.add (new Strip (*this, t));
        strips.add (new Strip (*this, nullptr));
        for (auto* s : strips) content.addAndMakeVisible (s);
        resized();
    }
    void resized() override
    {
        viewport.setBounds (getLocalBounds());
        const int h = std::max (viewport.getMaximumVisibleHeight(), Strip::minH);
        int x = 0;
        for (auto* s : strips)
        {
            if (s->isMaster()) x += 10;
            s->setBounds (x, 0, s->isMaster() ? Strip::W + 10 : Strip::W, h);
            x += s->getWidth();
        }
        content.setSize (std::max (x, viewport.getMaximumVisibleWidth()), h);
    }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff151515)); }

private:
    //==========================================================================
    class Strip : public juce::Component
    {
    public:
        static constexpr int W = 100, minH = 660;
        Strip (ProMixer& o, te::AudioTrack* t) : owner (o), vs (o.vs), track (t)
        {
            for (int i = 0; i < 5; ++i)
            {
                auto* b = inserts.add (new Slot (false));
                b->onClick = [this, i] { insertClicked (i); };
                addAndMakeVisible (b);
                auto* s = sends.add (new Slot (true));
                s->onClick = [this, i] { sendClicked (i); };
                s->setEnabled (track != nullptr);
                addAndMakeVisible (s);
            }
            if (track != nullptr)
            {
                input.onClick = [this] { inputMenu(); }; input.setTooltip ("Input");
                output.onChange = [this] { const int i = output.getSelectedItemIndex(); vs.session.routeToBus (*track, i <= 0 ? nullptr : outBuses[i - 1]); };
                output.setTooltip ("Output");
                addAndMakeVisible (input); addAndMakeVisible (output);
                rec.onClick = [this] { dawui::toggleArm (*track); };
                mon.onClick = [this] { toggleMonitor(); };
                solo.onClick = [this] { progroups::setSolo (*track, ! track->isSolo (false)); };
                mute.onClick = [this] { progroups::setMute (*track, ! track->isMuted (false)); };
                rec.setTooltip ("Record enable"); mon.setTooltip ("Input monitoring"); solo.setTooltip ("Solo"); mute.setTooltip ("Mute");
                for (auto* b : { &rec, &mon, &solo, &mute }) { b->fontH = 10.5f; addAndMakeVisible (b); }
                const bool bus = DawSession::kindOf (*track) == DawSession::TrackKind::bus;
                rec.setVisible (! bus); mon.setVisible (! bus);
                pan.setSliderStyle (juce::Slider::RotaryVerticalDrag); pan.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                pan.setRange (-1.0, 1.0, 0.01); pan.setDoubleClickReturnValue (true, 0.0);
                pan.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
                pan.onValueChange = [this] { if (auto vp = volume()) vp->setPan ((float) pan.getValue()); repaint (panText); };
                pan.onDragStart = [this] { if (auto vp = volume()) dawui::gesture (vp->panParam.get(), true); };
                pan.onDragEnd = [this] { if (auto vp = volume()) dawui::gesture (vp->panParam.get(), false); };
                pan.setTooltip ("Pan (double-click to centre)");
                addAndMakeVisible (pan);
                comments.setMultiLine (true); comments.setReturnKeyStartsNewLine (true);
                comments.setFont (protheme::ui (10.5f));
                comments.setTextToShowWhenEmpty ("Comments", protheme::col::dim);
                comments.setText (track->state.getProperty ("vegaComment").toString(), juce::dontSendNotification);
                comments.onTextChange = [this] { if (track != nullptr) track->state.setProperty ("vegaComment", comments.getText(), nullptr); };
                addAndMakeVisible (comments);
                if (auto* lm = track->getLevelMeterPlugin()) { lm->measurer.addClient (client); measurer = &lm->measurer; }
            }
            autoBox.addItemList ({ "read", "write", "off" }, 1);
            autoBox.onChange = [this]
            {
                auto& a = vs.edit().getAutomationRecordManager();
                const int i = autoBox.getSelectedItemIndex();
                a.setReadingAutomation (i != 2); a.setWritingAutomation (i == 1);
            };
            autoBox.setTooltip ("Automation mode: read plays it back, write records your moves while playing (applies to the whole session)");
            addAndMakeVisible (autoBox);
            fader.onValueChange = [this]
            {
                auto vp = volume();
                if (vp == nullptr) return;
                const float db = promix::dbFromNorm ((float) fader.getValue());
                vp->setVolumeDb (db);
                // grouped tracks follow by the same amount
                if (track != nullptr && (fader.isMouseButtonDown() || groupStart.empty()))
                {
                    if (groupStart.empty()) groupStartDb = db;
                    for (auto& [t, startDb] : groupStart)
                        if (t != nullptr) if (auto ovp = t->getVolumePlugin(); ovp != nullptr && startDb > -89.0f) ovp->setVolumeDb (juce::jlimit (-90.0f, promix::topDb, startDb + (db - groupStartDb)));
                }
                repaint (readouts);
            };
            fader.onDragStart = [this]
            {
                if (track != nullptr) vs.selectTrack (track.get());
                if (auto vp = volume()) { dawui::gesture (vp->volParam.get(), true); groupStartDb = vp->getVolumeDb(); }
                groupStart.clear();
                if (track != nullptr) for (auto* o : progroups::linked (vs.edit(), *track)) if (auto ovp = o->getVolumePlugin()) groupStart.push_back ({ te::AudioTrack::Ptr (o), ovp->getVolumeDb() });
            };
            fader.onDragEnd = [this] { if (auto vp = volume()) dawui::gesture (vp->volParam.get(), false); groupStart.clear(); };
            fader.setTooltip ("Volume (double-click for 0 dB)");
            addAndMakeVisible (fader); addAndMakeVisible (scale); addAndMakeVisible (meter);
            rebuildSlots();
            refresh();
        }
        ~Strip() override { forgetMeter(); if (masterCtx != nullptr) masterCtx->masterLevels.removeClient (client); }
        void forgetMeter() { if (measurer != nullptr) measurer->removeClient (client); measurer = nullptr; }
        bool isMaster() const { return track == nullptr; }
        te::VolumeAndPanPlugin* volume() { return track != nullptr ? track->getVolumePlugin() : vs.edit().getMasterVolumePlugin().get(); }
        juce::Colour colour() const { return track != nullptr ? DawSession::trackColour (*track) : juce::Colour (0xff9a9a9a); }

        juce::Array<te::Plugin*> insertPlugins()
        {
            if (track != nullptr) return vs.session.getInsertPlugins (*track);
            juce::Array<te::Plugin*> r;
            for (auto* p : vs.edit().getMasterPluginList().getPlugins())
                if (dynamic_cast<te::VolumeAndPanPlugin*> (p) == nullptr && dynamic_cast<te::LevelMeterPlugin*> (p) == nullptr) r.add (p);
            return r;
        }
        juce::Array<te::AudioTrack*> sendBuses()
        {
            juce::Array<te::AudioTrack*> r;
            if (track == nullptr) return r;
            for (auto* bus : vs.session.getBuses()) if (bus != track.get() && vs.session.findSend (*track, *bus) != nullptr) r.add (bus);
            return r;
        }
        void rebuildSlots()
        {
            auto plugs = insertPlugins();
            for (int i = 0; i < 5; ++i)
            {
                auto* p = i < plugs.size() ? plugs[i] : nullptr;
                inserts[i]->label = p != nullptr ? p->getName() : juce::String();
                inserts[i]->bypassed = p != nullptr && ! p->isEnabled();
                inserts[i]->setTooltip (p != nullptr ? p->getName() + " - click to open, right-click for options" : juce::String ("Insert ") + "ABCDE"[i] + ": click to add a plug-in");
                inserts[i]->repaint();
            }
            auto buses = sendBuses();
            for (int i = 0; i < 5; ++i)
            {
                auto* b = i < buses.size() ? buses[i] : nullptr;
                juce::String lab;
                if (b != nullptr) if (auto* s = vs.session.findSend (*track, *b)) lab = b->getName() + "  " + juce::String (s->getGainDb(), 0);
                sends[i]->label = lab;
                sends[i]->setTooltip (b != nullptr ? "Send to " + b->getName() + " - click for level and options" : juce::String ("Send ") + "ABCDE"[i] + ": click to send to a bus");
                sends[i]->repaint();
            }
            if (track != nullptr)
            {
                outBuses.clear(); output.clear (juce::dontSendNotification);
                output.addItem ("Main 1-2", 1);
                for (auto* b : vs.session.getBuses()) if (b != track.get()) { outBuses.add (b); output.addItem (b->getName(), outBuses.size() + 1); }
                auto* cur = vs.session.getOutputBus (*track);
                output.setSelectedItemIndex (cur == nullptr ? 0 : outBuses.indexOf (cur) + 1, juce::dontSendNotification);
            }
            layoutSig = signature();
        }
        juce::String signature()
        {
            juce::String k;
            for (auto* p : insertPlugins()) k << p->getName() << (int) p->isEnabled() << ",";
            if (track != nullptr)
            {
                k << track->getName();
                for (auto* b : sendBuses()) if (auto* s = vs.session.findSend (*track, *b)) k << b->getName() << juce::roundToInt (s->getGainDb());
                if (auto* o = vs.session.getOutputBus (*track)) k << ">" << o->getName();
                k << vs.session.getBuses().size();
            }
            return k;
        }
        void refresh()
        {
            if (signature() != layoutSig) rebuildSlots();
            if (auto vp = volume())
            {
                const float n = promix::normFromDb (vp->getVolumeDb());
                if (! fader.isMouseButtonDown() && std::abs ((float) fader.getValue() - n) > 0.0005f) fader.setValue (n, juce::dontSendNotification);
                if (track != nullptr && ! pan.isMouseButtonDown() && std::abs (pan.getValue() - vp->getPan()) > 0.001) pan.setValue (vp->getPan(), juce::dontSendNotification);
            }
            auto& a = vs.edit().getAutomationRecordManager();
            autoBox.setSelectedItemIndex (a.isWritingAutomation() ? 1 : a.isReadingAutomation() ? 0 : 2, juce::dontSendNotification);
            if (track != nullptr)
            {
                const auto gt = progroups::lettersFor (vs.edit(), *track);
                if (gt != groupText) { groupText = gt; repaint (groupBox); }
                rec.setToggleState (dawui::isArmed (*track), juce::dontSendNotification);
                mon.setToggleState (monitoring(), juce::dontSendNotification);
                solo.setToggleState (track->isSolo (false), juce::dontSendNotification);
                mute.setToggleState (track->isMuted (false), juce::dontSendNotification);
                bool anySolo = false;
                for (auto* x : vs.session.getTracks()) if (x->isSolo (false)) anySolo = true;
                implicitMute = anySolo && ! track->isSolo (false) && ! track->isMuted (false);
                const auto in = currentInput();
                if (input.text != in) { input.text = in; input.repaint(); }
                if (! comments.hasKeyboardFocus (true) && comments.getText() != track->state.getProperty ("vegaComment").toString())
                    comments.setText (track->state.getProperty ("vegaComment").toString(), juce::dontSendNotification);
            }
            // levels
            te::LevelMeasurer::Client* c = &client;
            if (track == nullptr)
            {
                if (auto* ctx = vs.edit().getCurrentPlaybackContext())
                {
                    if (masterCtx != ctx) { if (masterCtx != nullptr) masterCtx->masterLevels.removeClient (client); ctx->masterLevels.addClient (client); masterCtx = ctx; }
                }
                else c = nullptr;
            }
            else if (measurer == nullptr) c = nullptr;
            if (c != nullptr) meter.setLevels (c->getAndClearAudioLevel (0).dB, c->getAndClearAudioLevel (1).dB);
            else meter.setLevels (-100.0f, -100.0f);
            if (std::abs (meter.peak - shownPeak) > 0.05f) { shownPeak = meter.peak; repaint (readouts); }
            const bool sel = track != nullptr && vs.selectedTrack == track->itemID;
            if (sel != wasSel) { wasSel = sel; repaint(); }
            if (implicitMute != wasImplicit) { wasImplicit = implicitMute; mute.text = implicitMute ? "m" : "M"; mute.repaint(); }
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setGradientFill (juce::ColourGradient (isMaster() ? juce::Colour (0xff3a3a3a) : juce::Colour (0xff333333), 0, 0,
                                                     isMaster() ? juce::Colour (0xff2a2a2a) : juce::Colour (0xff262626), r.getWidth(), 0, false));
            g.fillRect (r);
            g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRect (0.0f, 0.0f, 1.0f, r.getHeight());
            g.setColour (juce::Colours::black); g.fillRect (r.getRight() - 1, 0.0f, 1.0f, r.getHeight());
            // colour cap
            const auto c = colour();
            g.setGradientFill (juce::ColourGradient (c.brighter (0.2f), 0, 0, c.darker (0.6f), 0, 6, false));
            g.fillRect (0.0f, 0.0f, r.getWidth(), 6.0f);
            if (wasSel) { g.setColour (protheme::col::blue.withAlpha (0.08f)); g.fillRect (r.withTrimmedTop (6)); }
            g.setFont (protheme::ui (9.5f, true)); g.setColour (protheme::col::dim);
            for (auto& [rect, text] : titles) g.drawText (text, rect, juce::Justification::bottomLeft);
            // group
            if (! isMaster())
            {
                g.setFont (protheme::ui (9.5f, true)); g.setColour (protheme::col::dim);
                g.drawText ("Group", groupBox.withWidth (40), juce::Justification::centredLeft);
                auto gb = groupBox.withTrimmedLeft (groupBox.getWidth() - 34).toFloat();
                protheme::lcd (g, gb); protheme::lcdText (g, groupText, gb, 10.5f, juce::Justification::centred);
            }
            // pan readout
            if (track != nullptr) { protheme::lcd (g, panText.toFloat()); protheme::lcdText (g, protheme::panText ((float) pan.getValue()), panText.toFloat(), 10.5f, juce::Justification::centred); }
            // volume / peak readouts
            auto ro = readouts.toFloat();
            auto volR = ro.removeFromLeft (ro.getWidth() / 2 - 1); ro.removeFromLeft (2);
            protheme::lcd (g, volR); protheme::lcd (g, ro);
            float db = -100.0f; if (auto vp = const_cast<Strip*> (this)->volume()) db = vp->getVolumeDb();
            protheme::lcdText (g, protheme::dbText (db), volR, 10.5f, juce::Justification::centred);
            protheme::lcdText (g, meter.peak <= -99.0f ? juce::String ("-inf") : juce::String (meter.peak, 1), ro, 10.5f, juce::Justification::centred,
                               meter.peak > 0.0f ? juce::Colour (0xffff6a60) : protheme::col::lcd);
            // name plate
            auto np = namePlate.toFloat();
            g.setColour (juce::Colours::black); g.fillRect (np);
            g.setGradientFill (juce::ColourGradient (c.interpolatedWith (juce::Colours::white, 0.3f), 0, np.getY(), c.interpolatedWith (juce::Colours::black, 0.3f), 0, np.getBottom(), false));
            g.fillRect (np.reduced (0, 1));
            g.setColour (juce::Colours::white.withAlpha (0.4f)); g.fillRect (np.reduced (0, 1).withHeight (1.0f));
            g.setColour (c.getPerceivedBrightness() > 0.55f ? juce::Colour (0xff111111) : juce::Colours::white);
            g.setFont (protheme::ui (12.0f, true));
            g.drawFittedText (track != nullptr ? track->getName() : juce::String ("Master"), namePlate.reduced (3, 0), juce::Justification::centred, 1, 0.7f);
        }
        void resized() override
        {
            titles.clear();
            const int w = getWidth(), pad = 4, iw = w - pad * 2;
            int y = 8;
            auto title = [&] (const juce::String& t) { titles.push_back ({ juce::Rectangle<int> (pad, y, iw, 13), t }); y += 15; };
            title ("Inserts A-E");
            for (auto* s : inserts) { s->setBounds (pad, y, iw, 18); y += 19; }
            y += 2; title ("Sends A-E");
            for (auto* s : sends) { s->setBounds (pad, y, iw, 18); y += 19; }
            y += 2; title ("I/O");
            input.setBounds (pad, y, iw, 18); y += 20;
            output.setBounds (pad, y, iw, 18); y += 20;
            if (isMaster()) { input.setVisible (false); output.setVisible (false); }
            title ("Automation");
            autoBox.setBounds (pad, y, iw, 18); y += 22;
            groupBox = { pad, y, iw, 16 }; y += 20;
            pan.setBounds (pad, y, 38, 38); panText = { pad + 42, y + 10, iw - 42, 18 };
            pan.setVisible (! isMaster()); y += 42;
            const int bw = (iw - 6) / 4;
            int x = pad;
            for (auto* b : { &rec, &mon, &solo, &mute }) { b->setBounds (x, y, bw, 20); x += bw + 2; }
            y += 28;
            const int bottom = getHeight() - 8;
            const int commentsH = 38, nameH = 24, roH = 18;          // the master keeps the space so every fader lines up
            int faderBottom = bottom - commentsH - nameH - roH - 10;
            readouts = { pad, faderBottom + 4, iw, roH };
            namePlate = { 0, readouts.getBottom() + 4, w, nameH };
            comments.setBounds (pad, namePlate.getBottom() + 4, iw, commentsH - 4);
            comments.setVisible (! isMaster());
            const int fh = std::max (120, faderBottom - y);
            scale.setBounds (pad, y, 26, fh);
            fader.setBounds (pad + 28, y, 30, fh);
            meter.setBounds (pad + 62, y - 9, std::min (18, w - pad - 64), fh + 9);
        }
        void mouseDown (const juce::MouseEvent&) override { if (track != nullptr) vs.selectTrack (track.get()); }

    private:
        /** An insert or send slot */
        struct Slot : public juce::Button
        {
            explicit Slot (bool isSend) : juce::Button ({}), send (isSend) {}
            juce::String label; bool send, bypassed = false;
            void paintButton (juce::Graphics& g, bool over, bool down) override
            {
                auto r = getLocalBounds().toFloat();
                if (label.isEmpty())
                {
                    protheme::inset (g, r, juce::Colour (over && isEnabled() ? 0xff1f1f1f : 0xff161616));
                    return;
                }
                const auto c = send ? juce::Colour (0xff45602f) : juce::Colour (0xff2f4a6c);
                g.setColour (juce::Colours::black); g.fillRect (r);
                g.setGradientFill (juce::ColourGradient (c.brighter (over ? 0.35f : 0.2f), 0, r.getY(), c.darker (down ? 0.6f : 0.4f), 0, r.getBottom(), false));
                g.fillRect (r.reduced (1.0f));
                g.setColour (juce::Colours::white.withAlpha (0.2f)); g.fillRect (r.reduced (1.0f).withHeight (1.0f));
                g.setColour (bypassed ? juce::Colour (0xff8a8a8a) : juce::Colour (send ? 0xffebf7d8 : 0xffe2eeff));
                g.setFont (protheme::ui (10.5f, ! bypassed));
                g.drawFittedText (label, getLocalBounds().reduced (4, 0), juce::Justification::centredLeft, 1, 0.75f);
            }
        };
        void insertClicked (int i)
        {
            auto plugs = insertPlugins();
            if (i < plugs.size())
            {
                te::Plugin::Ptr p (plugs[i]);
                if (! juce::ModifierKeys::currentModifiers.isPopupMenu()) { dawui::openPlugin (p.get()); return; }
                juce::PopupMenu m;
                m.addItem (1, "Open editor"); m.addItem (2, p->isEnabled() ? "Bypass" : "Enable"); m.addSeparator(); m.addItem (9, "Remove");
                m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (inserts[i]), [this, p] (int r)
                {
                    if (r == 1) dawui::openPlugin (p.get());
                    else if (r == 2) p->setEnabled (! p->isEnabled());
                    else if (r == 9) { vs.edit().getUndoManager().beginNewTransaction ("Remove plug-in"); p->deleteFromParent(); }
                    rebuildSlots();
                });
                return;
            }
            const bool inst = track != nullptr && DawSession::kindOf (*track) == DawSession::TrackKind::midi && plugs.isEmpty();
            dawui::choosePlugin (vs.edit().engine, inst, inserts[i], [this, inst] (juce::String type, std::optional<juce::PluginDescription> d)
            {
                te::Plugin::Ptr p;
                if (track != nullptr)
                    p = inst ? (d ? vs.session.setInstrument (*track, {}, &*d) : vs.session.setInstrument (*track, type))
                             : (d ? vs.session.addPlugin (*track, {}, &*d) : vs.session.addPlugin (*track, type));
                else
                {   // master bus insert, before the master volume
                    auto& list = vs.edit().getMasterPluginList();
                    p = d ? vs.edit().getPluginCache().createNewPlugin (te::ExternalPlugin::xmlTypeName, *d) : vs.edit().getPluginCache().createNewPlugin (type, {});
                    if (p != nullptr) list.insertPlugin (p, 0, nullptr);
                }
                rebuildSlots();
                dawui::openPlugin (p.get());
            });
        }
        void sendClicked (int i)
        {
            if (track == nullptr) return;
            auto buses = sendBuses();
            if (i < buses.size())
            {
                te::AudioTrack::Ptr bus (buses[i]);
                juce::PopupMenu m, lv;
                auto* s = vs.session.findSend (*track, *bus);
                const float cur = s != nullptr ? s->getGainDb() : 0.0f;
                for (float db : { 6.0f, 3.0f, 0.0f, -3.0f, -6.0f, -10.0f, -15.0f, -20.0f, -30.0f })
                    m.addItem (100 + (int) (db + 50), "Level " + protheme::dbText (db) + " dB", true, std::abs (cur - db) < 0.5f);
                m.addSeparator(); m.addItem (1, "Remove send to " + bus->getName());
                m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sends[i]), [this, bus] (int r)
                {
                    if (r == 1) { if (auto* sp = vs.session.findSend (*track, *bus)) sp->deleteFromParent(); }
                    else if (r >= 100) vs.session.setSend (*track, *bus, (float) (r - 150));
                    rebuildSlots();
                });
                return;
            }
            juce::PopupMenu m; auto all = vs.session.getBuses();
            for (int b = 0; b < all.size(); ++b) if (all[b] != track.get()) m.addItem (1 + b, all[b]->getName(), vs.session.findSend (*track, *all[b]) == nullptr);
            m.addSeparator(); m.addItem (999, "New bus...");
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sends[i]), [this, all] (int r)
            {
                if (r == 999) { if (auto* b = vs.session.addTrack (DawSession::TrackKind::bus)) vs.session.setSend (*track, *b, -6.0f); }
                else if (r > 0) vs.session.setSend (*track, *all[r - 1], -6.0f);
                rebuildSlots();
            });
        }
        juce::String currentInput()
        {
            juce::StringArray names;
            for (auto* in : track->edit.getAllInputDevices()) if (te::isOnTargetTrack (*in, *track, 0)) names.add (in->getInputDevice().getName());
            if (names.isEmpty()) return "No input";
            return names.size() == 1 ? names[0] : names[0] + " +" + juce::String (names.size() - 1);
        }
        void inputMenu()
        {
            juce::PopupMenu m;
            int id = 1; std::vector<te::InputDeviceInstance*> list;
            for (auto* in : track->edit.getAllInputDevices())
            {
                const auto type = in->getInputDevice().getDeviceType();
                if (type != te::InputDevice::waveDevice && type != te::InputDevice::physicalMidiDevice) continue;
                m.addItem (id++, (type == te::InputDevice::waveDevice ? "Audio: " : "MIDI: ") + in->getInputDevice().getName(), true, te::isOnTargetTrack (*in, *track, 0));
                list.push_back (in);
            }
            if (list.empty()) m.addItem (-1, "No inputs enabled - Options > Audio / MIDI settings", false);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&input), [this, list] (int r)
            {
                if (r < 1 || r > (int) list.size()) return;
                auto* in = list[(size_t) r - 1];
                if (te::isOnTargetTrack (*in, *track, 0)) [[maybe_unused]] auto res = in->removeTarget (track->itemID, &track->edit.getUndoManager());
                else [[maybe_unused]] auto res = in->setTarget (track->itemID, in->getInputDevice().getDeviceType() == te::InputDevice::waveDevice, &track->edit.getUndoManager(), 0);
            });
        }
        bool monitoring()
        {
            for (auto* in : track->edit.getAllInputDevices())
                if (te::isOnTargetTrack (*in, *track, 0) && in->getInputDevice().getMonitorMode() == te::InputDevice::MonitorMode::on) return true;
            return false;
        }
        void toggleMonitor()
        {
            const bool on = ! monitoring();
            bool has = false;
            for (auto* in : track->edit.getAllInputDevices()) if (te::isOnTargetTrack (*in, *track, 0)) has = true;
            if (! has) { dawui::toggleArm (*track); dawui::toggleArm (*track); }      // gives the track its default input
            for (auto* in : track->edit.getAllInputDevices())
                if (te::isOnTargetTrack (*in, *track, 0))
                    in->getInputDevice().setMonitorMode (on ? te::InputDevice::MonitorMode::on : te::InputDevice::MonitorMode::automatic);
        }

        ProMixer& owner; ViewState& vs; te::AudioTrack::Ptr track;
        juce::OwnedArray<Slot> inserts, sends;
        ProButton input { "No input" }; juce::ComboBox output, autoBox;
        juce::Slider pan;
        ProButton rec { "R", protheme::col::rec }, mon { "I", protheme::col::input }, solo { "S", protheme::col::solo }, mute { "M", protheme::col::mute };
        promix::Fader fader; promix::Scale scale; promix::Meter meter;
        juce::TextEditor comments;
        juce::Array<te::AudioTrack*> outBuses;
        std::vector<std::pair<juce::Rectangle<int>, juce::String>> titles;
        juce::Rectangle<int> panText, readouts, namePlate;
        te::LevelMeasurer::Client client; te::LevelMeasurer* measurer = nullptr; te::EditPlaybackContext* masterCtx = nullptr;
        juce::String layoutSig;
        float shownPeak = -100.0f; bool wasSel = false, implicitMute = false, wasImplicit = false;
        std::vector<std::pair<te::AudioTrack::Ptr, float>> groupStart; float groupStartDb = 0.0f;
        juce::Rectangle<int> groupBox; juce::String groupText;
    };

    void timerCallback() override
    {
        if (! isVisible()) return;
        juce::String layout;
        for (auto* t : vs.session.getTracks (true)) if (shown (*t)) layout << t->itemID.toString() << ",";
        if (layout != lastLayout || strips.isEmpty()) { lastLayout = layout; rebuild(); }
        for (auto* s : strips) s->refresh();
    }
    bool shown (te::AudioTrack& t) { return ! vs.session.isHiddenByFolder (t) && ! (bool) t.state.getProperty ("vegaHidden", false); }
    ViewState& vs;
    juce::Viewport viewport; juce::Component content;
    juce::OwnedArray<Strip> strips;
    juce::String lastLayout;
};

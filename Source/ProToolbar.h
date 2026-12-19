#pragma once
#include "ProTheme.h"

// =====================================================================
//  Pro Tools workflow: edit window toolbar, floating Transport window, clip list
// =====================================================================
namespace protransport
{
struct State
{
    bool preRoll = false, countOff = false;
    double preRollBeats = 4.0;                 // 1 bar in 4/4
    te::TimePosition insertion;                // where playback started (Stop returns here)
};
inline State& state() { static State s; return s; }

inline void stop (ViewState& vs)
{
    auto& tr = vs.edit().getTransport();
    if (! tr.isPlaying() && ! tr.isRecording()) return;
    tr.stop (false, false);
    tr.setPosition (state().insertion);           // Pro Tools: playback returns to the insertion point
}
inline void play (ViewState& vs)
{
    auto& tr = vs.edit().getTransport();
    if (tr.isPlaying()) { stop (vs); return; }
    vs.edit().setCountInMode (te::Edit::CountIn::none);
    state().insertion = tr.getPosition();
    if (state().preRoll)
        tr.setPosition (vs.beatsToTime (std::max (0.0, vs.timeToBeats (tr.getPosition()) - state().preRollBeats)));
    tr.play (false);
}
inline void record (ViewState& vs)
{
    auto& tr = vs.edit().getTransport();
    if (tr.isRecording()) { stop (vs); return; }
    state().insertion = tr.getPosition();
    vs.edit().setCountInMode (state().countOff ? te::Edit::CountIn::twoBar : te::Edit::CountIn::none);
    tr.record (false);
}
inline void returnToZero (ViewState& vs) { vs.edit().getTransport().setPosition (0s); vs.scrollBeats = 0; }
inline void goToEnd (ViewState& vs) { vs.edit().getTransport().setPosition (vs.session.contentRange().getEnd()); }
inline void barStep (ViewState& vs, int dir)
{
    auto& tr = vs.edit().getTransport();
    auto bb = vs.tempo().toBarsAndBeats (tr.getPosition());
    int bar = bb.bars + (dir > 0 ? 1 : (bb.beats.inBeats() > 1.0e-3 ? 0 : -1));
    bar = std::max (0, bar);
    tr.setPosition (vs.tempo().toTime (tracktion::tempo::BarsAndBeats { bar, {} }));
}
inline void toggleLoop (ViewState& vs)
{
    auto& tr = vs.edit().getTransport();
    if (vs.hasTimeSelection()) tr.setLoopRange ({ vs.beatsToTime (vs.selStart), vs.beatsToTime (vs.selEnd) });
    tr.looping = ! tr.looping.get();
    if (tr.looping && tr.getLoopRange().getLength() <= 0s) tr.setLoopRange ({ 0s, vs.session.barLength() * 4 });
}

/** "  5| 3| 240" */
inline juce::String barsBeats (ViewState& vs, te::TimePosition t)
{
    const auto bb = vs.tempo().toBarsAndBeats (t);
    const double beats = bb.beats.inBeats();
    const int beat = (int) std::floor (beats + 1.0e-9), ticks = juce::jlimit (0, 959, (int) std::floor ((beats - beat) * 960.0 + 1.0e-6));
    return juce::String (bb.bars + 1).paddedLeft (' ', 3) + "| " + juce::String (beat + 1) + "| " + juce::String (ticks).paddedLeft ('0', 3);
}
inline juce::String barsBeatsShort (ViewState& vs, double beatPos)
{
    return barsBeats (vs, vs.beatsToTime (std::max (0.0, beatPos))).removeCharacters (" ");
}
inline juce::String lengthText (ViewState& vs, double startBeat, double endBeat)
{
    const int bpb = std::max (1, vs.beatsPerBarAt (startBeat));
    const double l = std::max (0.0, endBeat - startBeat);
    const int bars = (int) std::floor (l / bpb + 1.0e-9), beats = (int) std::floor (std::fmod (l, (double) bpb) + 1.0e-9);
    const int ticks = juce::jlimit (0, 959, (int) std::floor ((l - std::floor (l)) * 960.0 + 1.0e-6));
    return juce::String (bars) + "|" + juce::String (beats) + "|" + juce::String (ticks).paddedLeft ('0', 3);
}
/** "00:01:23:12" at 30 fps */
inline juce::String timecode (te::TimePosition t)
{
    const double s = std::max (0.0, t.inSeconds());
    const int fr = (int) (std::fmod (s, 1.0) * 30.0);
    return juce::String::formatted ("%02d:%02d:%02d:%02d", (int) s / 3600, ((int) s / 60) % 60, (int) s % 60, fr);
}
} // namespace protransport

//==============================================================================
/** Beveled 3D button with a text label or an icon, lit in its own colour */
class ProButton : public juce::Button
{
public:
    ProButton (const juce::String& label = {}, juce::Colour litColour = protheme::col::blue) : juce::Button (label), text (label), lit (litColour) {}
    juce::String text; juce::Path icon; juce::Colour lit; bool iconFilled = true; float fontH = 11.5f;
    std::function<bool()> isOn;
    bool blink = false;           // blinks while on (record armed)
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        bool on = isOn ? isOn() : getToggleState();
        if (on && blink && (juce::Time::getMillisecondCounter() / 450) % 2 == 0) on = false;
        auto r = getLocalBounds().toFloat();
        protheme::bevel (g, r, down, over, lit, on);
        const auto ink = on ? (lit.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff111111) : juce::Colours::white)
                            : (isEnabled() ? protheme::col::ink : protheme::col::dim);
        if (! icon.isEmpty())
        {
            auto ir = r.reduced (r.getHeight() * 0.27f);
            auto p = icon; p.applyTransform (p.getTransformToScaleToFit (ir, true));
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            if (iconFilled) g.fillPath (p, juce::AffineTransform::translation (0, 1)); else g.strokePath (p, juce::PathStrokeType (1.6f), juce::AffineTransform::translation (0, 1));
            g.setColour (! on && iconTint.isOpaque() ? iconTint : ink);
            if (iconFilled) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.6f));
            return;
        }
        g.setFont (protheme::ui (fontH, true));
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawFittedText (text, getLocalBounds().reduced (2, 0).translated (0, -1), juce::Justification::centred, 1, 0.7f);
        g.setColour (ink); g.drawFittedText (text, getLocalBounds().reduced (2, 0), juce::Justification::centred, 1, 0.7f);
    }
    juce::Colour iconTint;
};

namespace proicons
{
inline juce::Path rtz()   { juce::Path p; p.addRectangle (2, 3, 2, 10); p.addTriangle (14, 3, 14, 13, 5, 8); return p; }
inline juce::Path rw()    { juce::Path p; p.addTriangle (8, 3, 8, 13, 1, 8); p.addTriangle (15, 3, 15, 13, 8, 8); return p; }
inline juce::Path ff()    { juce::Path p; p.addTriangle (1, 3, 8, 8, 1, 13); p.addTriangle (8, 3, 15, 8, 8, 13); return p; }
inline juce::Path end()   { juce::Path p; p.addTriangle (2, 3, 11, 8, 2, 13); p.addRectangle (12, 3, 2, 10); return p; }
inline juce::Path stop()  { juce::Path p; p.addRectangle (3, 3, 10, 10); return p; }
inline juce::Path play()  { juce::Path p; p.addTriangle (4, 2, 14, 8, 4, 14); return p; }
inline juce::Path rec()   { juce::Path p; p.addEllipse (3, 3, 10, 10); return p; }
inline juce::Path loop()
{
    juce::Path p;
    p.startNewSubPath (2, 9); p.lineTo (2, 6); p.lineTo (11, 6); p.lineTo (11, 3.5f); p.lineTo (15, 7); p.lineTo (11, 10.5f); p.lineTo (11, 8); p.lineTo (4, 8); p.lineTo (4, 9); p.closeSubPath();
    p.startNewSubPath (14, 7); p.lineTo (14, 10); p.lineTo (5, 10); p.lineTo (5, 12.5f); p.lineTo (1, 9); p.lineTo (5, 5.5f); p.lineTo (5, 8); p.lineTo (12, 8); p.lineTo (12, 7); p.closeSubPath();
    return p;
}
// outline tool icons (stroked)
inline juce::Path zoomer()  { juce::Path p; p.addEllipse (1.5f, 1.5f, 9, 9); p.startNewSubPath (9.5f, 9.5f); p.lineTo (14.5f, 14.5f); p.startNewSubPath (3.5f, 6); p.lineTo (8.5f, 6); p.startNewSubPath (6, 3.5f); p.lineTo (6, 8.5f); return p; }
inline juce::Path trimmer() { juce::Path p; p.startNewSubPath (6, 2); p.lineTo (3, 2); p.lineTo (3, 14); p.lineTo (6, 14); p.startNewSubPath (10, 2); p.lineTo (13, 2); p.lineTo (13, 14); p.lineTo (10, 14); return p; }
inline juce::Path selector(){ juce::Path p; p.startNewSubPath (5, 2); p.lineTo (11, 2); p.startNewSubPath (5, 14); p.lineTo (11, 14); p.startNewSubPath (8, 2); p.lineTo (8, 14); return p; }
inline juce::Path grabber()
{
    juce::Path p;
    p.startNewSubPath (4, 9); p.lineTo (4, 5); p.startNewSubPath (6.5f, 8); p.lineTo (6.5f, 3.5f); p.startNewSubPath (9, 8); p.lineTo (9, 4);
    p.startNewSubPath (11.5f, 8); p.lineTo (11.5f, 5.5f);
    p.startNewSubPath (4, 9); p.quadraticTo (4, 14.5f, 8.5f, 14.5f); p.quadraticTo (11.5f, 14.5f, 11.5f, 11); p.lineTo (11.5f, 8);
    return p;
}
inline juce::Path scrubber()
{
    juce::Path p; p.startNewSubPath (2, 6); p.lineTo (5, 6); p.lineTo (9, 3); p.lineTo (9, 13); p.lineTo (5, 10); p.lineTo (2, 10); p.closeSubPath();
    p.startNewSubPath (11.5f, 5.5f); p.quadraticTo (13.5f, 8, 11.5f, 10.5f);
    p.startNewSubPath (13.5f, 3.5f); p.quadraticTo (16.5f, 8, 13.5f, 12.5f);
    return p;
}
}

//==============================================================================
/** The Edit window toolbar */
class ProToolbar : public juce::Component, private juce::Timer
{
public:
    explicit ProToolbar (ViewState& v) : vs (v)
    {
        auto add = [this] (ProButton& b) { addAndMakeVisible (b); };
        // zoom
        zoomOut.text = juce::String::fromUTF8 ("\xe2\x88\x92"); zoomIn.text = "+";
        zoomOut.setTooltip ("Zoom out (R)"); zoomIn.setTooltip ("Zoom in (T)");
        zoomOut.onClick = [this] { if (onZoom) onZoom (1.0 / 1.5); }; zoomIn.onClick = [this] { if (onZoom) onZoom (1.5); };
        add (zoomOut); add (zoomIn);
        for (int i = 0; i < 5; ++i)
        {
            auto* b = presets.add (new ProButton (juce::String (i + 1))); b->fontH = 9.0f;
            b->setTooltip ("Zoom preset " + juce::String (i + 1));
            b->onClick = [this, i] { static const double ppb[] { 4.0, 10.0, 28.0, 60.0, 140.0 }; if (onSetZoom) onSetZoom (ppb[i]); };
            add (*b);
        }
        // edit modes
        using EM = ViewState::EditMode;
        const std::pair<EM, const char*> modes[] { { EM::shuffle, "Shuffle" }, { EM::spot, "Spot" }, { EM::slip, "Slip" }, { EM::grid, "Grid" } };
        const juce::Colour mc[] { protheme::col::shuffle, protheme::col::spot, protheme::col::slip, protheme::col::grid };
        const char* modeTips[] { "Shuffle (F1): clips butt up against each other, trims ripple the track",
                                 "Spot (F3): click a clip with the Grabber to type its exact start",
                                 "Slip (F2): move and trim freely",
                                 "Grid (F4): snap to the grid value" };
        for (int i = 0; i < 4; ++i)
        {
            auto* b = modeBtns.add (new ProButton (modes[i].second, mc[i]));
            const auto m = modes[i].first;
            b->isOn = [this, m] { return vs.editMode == m; };
            b->onClick = [this, m] { vs.setEditMode (m); repaint(); };
            b->setTooltip (modeTips[i]);
            add (*b);
        }
        // tools
        using T = ViewState::Tool;
        const std::tuple<T, juce::Path, const char*> tools[] {
            { T::zoom, proicons::zoomer(), "Zoomer (F5): click to zoom in, Alt-click to zoom out" },
            { T::trim, proicons::trimmer(), "Trimmer: drag a clip's start or end" },
            { T::select, proicons::selector(), "Selector (F7): click to place the cursor, drag to select a time range" },
            { T::grab, proicons::grabber(), "Grabber (F8): move clips" },
            { T::scrub, proicons::scrubber(), "Scrubber: drag to scrub the playhead" } };
        for (auto& [t, icon, tip] : tools)
        {
            auto* b = toolBtns.add (new ProButton());
            b->icon = icon; b->iconFilled = false; b->setTooltip (tip);
            const auto tool = t;
            b->isOn = [this, tool] { return vs.tool == tool || (vs.tool == ViewState::Tool::smart && (tool == ViewState::Tool::trim || tool == ViewState::Tool::select || tool == ViewState::Tool::grab)); };
            b->onClick = [this, tool] { vs.setTool (tool); repaint(); };
            add (*b);
        }
        smart.isOn = [this] { return vs.tool == ViewState::Tool::smart; };
        smart.onClick = [this] { vs.setTool (ViewState::Tool::smart); repaint(); };
        smart.setTooltip ("Smart tool (F6): top half of a clip selects, bottom half grabs, edges trim");
        add (smart);
        // grid / nudge
        grid.addItemList ({ "1 bar", "1/4 note", "1/8 note", "1/16 note" }, 1);
        grid.setSelectedItemIndex (1, juce::dontSendNotification);
        grid.onChange = [this]
        {
            using Snap = ViewState::Snap;
            const Snap s[] { Snap::bar, Snap::beat, Snap::eighth, Snap::sixteenth };
            const int i = grid.getSelectedItemIndex();
            if (i >= 0) { vs.snapMode = s[i]; vs.setEditMode (ViewState::EditMode::grid); }
        };
        grid.setTooltip ("Grid value (choosing one switches to Grid mode)");
        nudge.addItemList ({ "1 bar", "1/4 note", "1/8 note", "1/16 note", "1/64 note" }, 1);
        nudge.setSelectedItemIndex (3, juce::dontSendNotification);
        nudge.onChange = [this] { const double b[] { 4.0, 1.0, 0.5, 0.25, 0.0625 }; const int i = nudge.getSelectedItemIndex(); if (i >= 0) vs.nudgeBeats = b[i]; };
        nudge.setTooltip ("Nudge value: + and - move the selected clip by this much");
        addAndMakeVisible (grid); addAndMakeVisible (nudge);
        // mini transport
        setupTransport (rtzB, proicons::rtz(), "Return to zero (Home)", [this] { protransport::returnToZero (vs); });
        setupTransport (rwB, proicons::rw(), "Back one bar", [this] { protransport::barStep (vs, -1); });
        setupTransport (ffB, proicons::ff(), "Forward one bar", [this] { protransport::barStep (vs, 1); });
        setupTransport (endB, proicons::end(), "Go to end", [this] { protransport::goToEnd (vs); });
        setupTransport (stopB, proicons::stop(), "Stop (Space)", [this] { protransport::stop (vs); });
        setupTransport (playB, proicons::play(), "Play (Space)", [this] { protransport::play (vs); });
        setupTransport (recB, proicons::rec(), "Record (R or 3)", [this] { protransport::record (vs); });
        setupTransport (loopB, proicons::loop(), "Loop playback (L) - loops the time selection", [this] { protransport::toggleLoop (vs); });
        playB.lit = juce::Colour (0xff3ddc84); playB.isOn = [this] { return vs.edit().getTransport().isPlaying(); };
        recB.lit = protheme::col::rec; recB.iconTint = juce::Colour (0xffe06060); recB.isOn = [this] { return vs.edit().getTransport().isRecording(); };
        loopB.isOn = [this] { return vs.edit().getTransport().looping.get(); };
        // window buttons
        for (auto* b : { &mixB, &tpB, &clipsB, &plugB, &sessB, &audB, &instB, &busB }) { b->fontH = 10.5f; add (*b); }
        mixB.setTooltip ("Mix window / Edit window (Tab or =)"); tpB.setTooltip ("Show the floating Transport window");
        clipsB.setTooltip ("Show the clip list"); plugB.setTooltip ("Plug-in browser (B)"); sessB.setTooltip ("Clip launcher (Shift+Tab)");
        mixB.onClick = [this] { if (onToggleMix) onToggleMix(); };
        tpB.onClick = [this] { if (onToggleTransport) onToggleTransport(); };
        clipsB.onClick = [this] { if (onToggleClips) onToggleClips(); };
        plugB.onClick = [this] { if (onToggleBrowser) onToggleBrowser(); };
        sessB.onClick = [this] { if (onToggleSession) onToggleSession(); };
        audB.onClick = [this] { vs.selectTrack (vs.session.addTrack (DawSession::TrackKind::audio)); };
        instB.onClick = [this] { vs.selectTrack (vs.session.addTrack (DawSession::TrackKind::midi)); };
        busB.onClick = [this] { vs.selectTrack (vs.session.addTrack (DawSession::TrackKind::bus)); };
        setInterceptsMouseClicks (true, true);
        startTimerHz (20);
    }
    std::function<void (double)> onZoom, onSetZoom;
    std::function<void()> onToggleMix, onToggleTransport, onToggleClips, onToggleBrowser, onToggleSession;
    std::function<bool()> mixShown, transportShown, clipsShown, browserShown, sessionShown;
    /** The Vega snap modes "Line" and "Off" have no Pro Tools grid value: use 1/4 note */
    void syncGrid()
    {
        using Snap = ViewState::Snap;
        const int i = vs.snapMode == Snap::bar ? 0 : vs.snapMode == Snap::eighth ? 2 : vs.snapMode == Snap::sixteenth ? 3 : 1;
        if (vs.snapMode == Snap::line || vs.snapMode == Snap::off) vs.snapMode = Snap::beat;
        grid.setSelectedItemIndex (i, juce::dontSendNotification);
    }

    void paint (juce::Graphics& g) override
    {
        protheme::band (g, getLocalBounds().toFloat());
        for (auto& sep : seps)
        {
            g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillRect (sep, 6, 1, getHeight() - 12);
            g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRect (sep + 1, 6, 1, getHeight() - 12);
        }
        g.setColour (protheme::col::dim); g.setFont (protheme::ui (9.5f, true));
        g.drawText ("Zoom", zoomLabel, juce::Justification::centredLeft);
        g.drawText ("Grid", gridLabel, juce::Justification::centredLeft); g.drawText ("Nudge", nudgeLabel, juce::Justification::centredLeft);
        // main / sub counter
        auto& tr = vs.edit().getTransport();
        const auto pos = tr.getPosition();
        protheme::lcd (g, counter.toFloat());
        auto c = counter.toFloat().reduced (10, 4);
        g.setFont (protheme::ui (9.0f, true)); g.setColour (juce::Colour (0xff6f8a7e));
        auto labels = c.removeFromTop (11);
        g.drawText (bbtMain ? "Bars|Beats" : "Timecode", labels.removeFromLeft (c.getWidth() * 0.6f).toNearestInt(), juce::Justification::centredLeft);
        g.drawText (bbtMain ? "Timecode" : "Bars|Beats", labels.toNearestInt(), juce::Justification::centredLeft);
        const auto bbt = protransport::barsBeats (vs, pos), tc = protransport::timecode (pos);
        auto mainR = c.removeFromLeft (c.getWidth() * 0.6f);
        protheme::lcdText (g, bbtMain ? bbt : tc, mainR.withTrimmedRight (6), bbtMain ? 21.0f : 18.0f);
        protheme::lcdText (g, bbtMain ? tc : bbt.removeCharacters (" "), c, 13.0f, juce::Justification::centredLeft, juce::Colour (0xffa9c9bb));
        // start / end / length
        protheme::lcd (g, selBox.toFloat());
        double a = vs.timeToBeats (pos), b = a;
        if (auto* clip = vs.getSelectedClip()) { a = vs.timeToBeats (clip->getPosition().getStart()); b = vs.timeToBeats (clip->getPosition().getEnd()); }
        else if (vs.hasTimeSelection()) { a = vs.selStart; b = vs.selEnd; }
        auto s = selBox.toFloat().reduced (8, 4);
        const float rowH = s.getHeight() / 3.0f;
        const juce::String names[] { "Start", "End", "Length" };
        const juce::String vals[] { protransport::barsBeatsShort (vs, a), protransport::barsBeatsShort (vs, b), protransport::lengthText (vs, a, b) };
        for (int i = 0; i < 3; ++i)
        {
            auto row = s.removeFromTop (rowH);
            g.setFont (protheme::ui (9.0f, true)); g.setColour (juce::Colour (0xff6f8a7e));
            g.drawText (names[i], row.removeFromLeft (40).toNearestInt(), juce::Justification::centredLeft);
            protheme::lcdText (g, vals[i], row, 12.5f);
        }
    }
    void resized() override
    {
        seps.clear();
        const int h = getHeight();
        int x = 8;
        auto sep = [&] { x += 6; seps.push_back (x); x += 8; };
        // zoom
        zoomLabel = { x, 6, 60, 12 };
        zoomOut.setBounds (x, 20, 26, 20); zoomIn.setBounds (x + 28, 20, 26, 20);
        for (int i = 0; i < 5; ++i) presets[i]->setBounds (x + i * 12, 43, 11, 14);
        x += 60; sep();
        // modes 2 x 2
        for (int i = 0; i < 4; ++i) modeBtns[i]->setBounds (x + (i % 2) * 62, 8 + (i / 2) * (h - 16) / 2, 60, (h - 16) / 2 - 2);
        x += 124; sep();
        // tools: smart bracket over trim / select / grab
        const int tw = 32, ty = 18;
        smart.setBounds (x + tw, 7, tw * 3 - 2, 9);
        for (int i = 0; i < toolBtns.size(); ++i) toolBtns[i]->setBounds (x + i * tw, ty, tw - 2, h - ty - 8);
        x += tw * toolBtns.size(); sep();
        counter = { x, 6, 300, h - 12 }; x += 304; sep();
        selBox = { x, 6, 118, h - 12 }; x += 122; sep();
        gridLabel = { x, 9, 40, 18 }; nudgeLabel = { x, 34, 40, 18 };
        grid.setBounds (x + 40, 9, 92, 20); nudge.setBounds (x + 40, 34, 92, 20);
        x += 134; sep();
        const int bw = 30, bh = 28, by = (h - bh) / 2;
        for (auto* b : { &rtzB, &rwB, &ffB, &endB, &stopB, &playB, &recB, &loopB }) { b->setBounds (x, by, bw, bh); x += bw + 2; }
        // window buttons, right aligned (two rows)
        int rx = getWidth() - 8;
        auto place = [&] (ProButton& b, int w, int row) { b.setBounds (rx - w, row == 0 ? 7 : h / 2 + 2, w, h / 2 - 9); };
        place (mixB, 70, 0); place (tpB, 70, 1); rx -= 74;
        place (clipsB, 56, 0); place (plugB, 56, 1); rx -= 60;
        place (sessB, 62, 0); place (busB, 62, 1); rx -= 66;
        place (audB, 62, 0); place (instB, 62, 1); rx -= 66;
        const bool fits = rx > x + 6;
        for (auto* b : { &sessB, &busB, &audB, &instB }) b->setVisible (fits);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (counter.contains (e.getPosition())) { bbtMain = ! bbtMain; repaint(); }
    }
private:
    void setupTransport (ProButton& b, juce::Path icon, const juce::String& tip, std::function<void()> fn)
    {
        b.icon = icon; b.setTooltip (tip); b.onClick = fn; addAndMakeVisible (b);
    }
    void timerCallback() override
    {
        mixB.text = mixShown && mixShown() ? "Edit" : "Mix";
        tpB.setToggleState (transportShown && transportShown(), juce::dontSendNotification);
        clipsB.setToggleState (clipsShown && clipsShown(), juce::dontSendNotification);
        plugB.setToggleState (browserShown && browserShown(), juce::dontSendNotification);
        sessB.setToggleState (sessionShown && sessionShown(), juce::dontSendNotification);
        // keep the grid box in step with the snap (it can change elsewhere)
        repaint();
    }
    ViewState& vs;
    ProButton zoomOut, zoomIn, smart;
    juce::OwnedArray<ProButton> presets, modeBtns, toolBtns;
    juce::ComboBox grid, nudge;
    ProButton rtzB, rwB, ffB, endB, stopB, playB, recB, loopB;
    ProButton mixB { "Mix" }, tpB { "Transport" }, clipsB { "Clips" }, plugB { "Plug-ins" }, sessB { "Session" }, audB { "+ Audio" }, instB { "+ Inst" }, busB { "+ Bus" };
    juce::Rectangle<int> counter, selBox, zoomLabel, gridLabel, nudgeLabel;
    std::vector<int> seps;
    bool bbtMain = true;
};

//==============================================================================
/** Floating Transport window (drag it by its title bar) */
class ProTransportWindow : public juce::Component, private juce::Timer
{
public:
    explicit ProTransportWindow (ViewState& v) : vs (v)
    {
        auto tog = [this] (ProButton& b, const juce::String& tip) { b.fontH = 10.5f; b.setTooltip (tip); addAndMakeVisible (b); };
        tog (pre, "Pre-roll: playback starts this far before the cursor");
        tog (cnt, "Count off: two bars of click before recording starts");
        tog (clk, "Click (metronome)");
        tog (lp, "Loop playback (loops the time selection)");
        pre.isOn = [] { return protransport::state().preRoll; };
        cnt.isOn = [] { return protransport::state().countOff; };
        clk.isOn = [this] { return vs.edit().clickTrackEnabled.get(); };
        lp.isOn = [this] { return vs.edit().getTransport().looping.get(); };
        pre.onClick = [] { protransport::state().preRoll = ! protransport::state().preRoll; };
        cnt.onClick = [] { protransport::state().countOff = ! protransport::state().countOff; };
        clk.onClick = [this] { vs.edit().clickTrackEnabled = ! vs.edit().clickTrackEnabled.get(); };
        lp.onClick = [this] { protransport::toggleLoop (vs); };
        preLen.addItemList ({ "1 bar", "2 bars", "2 beats" }, 1);
        preLen.setSelectedItemIndex (0, juce::dontSendNotification);
        preLen.onChange = [this] { const double b[] { 4.0, 8.0, 2.0 }; const int i = preLen.getSelectedItemIndex(); if (i >= 0) protransport::state().preRollBeats = b[i]; };
        addAndMakeVisible (preLen);
        auto big = [this] (ProButton& b, juce::Path icon, std::function<void()> fn) { b.icon = icon; b.onClick = fn; addAndMakeVisible (b); };
        big (rtz, proicons::rtz(), [this] { protransport::returnToZero (vs); });
        big (rw, proicons::rw(), [this] { protransport::barStep (vs, -1); });
        big (ff, proicons::ff(), [this] { protransport::barStep (vs, 1); });
        big (end, proicons::end(), [this] { protransport::goToEnd (vs); });
        big (stop, proicons::stop(), [this] { protransport::stop (vs); });
        big (play, proicons::play(), [this] { protransport::play (vs); });
        big (rec, proicons::rec(), [this] { protransport::record (vs); });
        play.lit = juce::Colour (0xff3ddc84); play.isOn = [this] { return vs.edit().getTransport().isPlaying(); };
        rec.lit = protheme::col::rec; rec.iconTint = juce::Colour (0xffe06060); rec.isOn = [this] { return vs.edit().getTransport().isRecording(); };
        close.text = juce::String::fromUTF8 ("\xc3\x97"); close.onClick = [this] { setVisible (false); if (onClosed) onClosed(); };
        addAndMakeVisible (close);
        tempo.setSliderStyle (juce::Slider::LinearBar); tempo.setRange (40.0, 240.0, 0.01);
        tempo.setColour (juce::Slider::trackColourId, juce::Colour (0xff1d3d33));
        tempo.setColour (juce::Slider::textBoxTextColourId, protheme::col::lcd);
        tempo.setTooltip ("Tempo (drag or double-click to type)");
        tempo.onValueChange = [this] { vs.session.setTempo (tempo.getValue()); };
        addAndMakeVisible (tempo);
        meter.addItemList ({ "4/4", "3/4", "6/8", "7/8", "5/4" }, 1);
        meter.onChange = [this] { const int n[] { 4, 3, 6, 7, 5 }, d[] { 4, 4, 8, 8, 4 }; const int i = meter.getSelectedItemIndex(); if (i >= 0) vs.session.setTimeSig (n[i], d[i]); };
        addAndMakeVisible (meter);
        setSize (420, 158);
        startTimerHz (15);
    }
    std::function<void()> onClosed;
    void refreshFromEdit()
    {
        tempo.setValue (vs.session.getTempo(), juce::dontSendNotification);
        auto* ts = vs.edit().tempoSequence.getTimeSig (0);
        const juce::String s = juce::String (ts->numerator.get()) + "/" + juce::String (ts->denominator.get());
        for (int i = 0; i < meter.getNumItems(); ++i) if (meter.getItemText (i) == s) meter.setSelectedItemIndex (i, juce::dontSendNotification);
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::black); g.fillRect (r);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3a), 0, 0, juce::Colour (0xff2a2a2a), 0, r.getBottom(), false));
        g.fillRect (r.reduced (1.0f));
        protheme::band (g, titleBar.toFloat(), true);
        g.setColour (protheme::col::ink); g.setFont (protheme::ui (11.5f, true));
        g.drawText ("Transport", titleBar.withTrimmedLeft (8), juce::Justification::centredLeft);
        protheme::lcd (g, counterBox.toFloat());
        auto c = counterBox.toFloat().reduced (8, 3);
        g.setFont (protheme::ui (9.0f, true)); g.setColour (juce::Colour (0xff6f8a7e));
        g.drawText ("Main counter", c.removeFromTop (11).toNearestInt(), juce::Justification::centredLeft);
        const auto& tr = vs.edit().getTransport();
        const bool countingIn = tr.isRecording() && vs.edit().getCountInMode() != te::Edit::CountIn::none && tr.getPosition() < tr.getTimeWhenStarted();
        protheme::lcdText (g, countingIn ? juce::String ("  count off") : protransport::barsBeats (vs, tr.getPosition()), c, 20.0f);
        g.setFont (protheme::ui (9.0f, true)); g.setColour (juce::Colour (0xff6f8a7e));
        g.drawText ("Tempo", tempo.getBounds().translated (0, -12).withHeight (11), juce::Justification::centredLeft);
        g.drawText ("Meter", meter.getBounds().translated (0, -12).withHeight (11), juce::Justification::centredLeft);
    }
    void resized() override
    {
        titleBar = { 1, 1, getWidth() - 2, 20 };
        close.setBounds (getWidth() - 20, 4, 15, 14);
        int x = 8, y = 28;
        pre.setBounds (x, y, 58, 20); preLen.setBounds (x + 60, y, 70, 20); cnt.setBounds (x + 136, y, 72, 20); clk.setBounds (x + 212, y, 52, 20); lp.setBounds (x + 268, y, 50, 20);
        y += 28;
        for (auto* b : { &rtz, &rw, &ff, &end, &stop, &play, &rec }) { b->setBounds (x, y, 52, 34); x += 54; }
        y += 44;
        counterBox = { 8, y, 200, getHeight() - y - 8 };
        tempo.setBounds (216, y + 14, 110, 22); meter.setBounds (332, y + 14, 80, 22);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (titleBar.contains (e.getPosition())) dragger.startDraggingComponent (this, e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! titleBar.contains (e.getMouseDownPosition())) return;
        dragger.dragComponent (this, e, nullptr);
        if (auto* p = getParentComponent()) setTopLeftPosition (getX() < 0 ? 0 : std::min (getX(), p->getWidth() - 60), juce::jlimit (0, p->getHeight() - 24, getY()));
        moved = true;
    }
    bool moved = false;
private:
    void timerCallback() override
    {
        if (! tempo.isMouseButtonDown() && ! tempo.hasKeyboardFocus (true)) tempo.setValue (vs.session.getTempo(), juce::dontSendNotification);
        repaint();
    }
    ViewState& vs;
    ProButton pre { "Pre-roll" }, cnt { "Count off" }, clk { "Click" }, lp { "Loop" }, close;
    ProButton rtz, rw, ff, end, stop, play, rec;
    juce::ComboBox preLen, meter; juce::Slider tempo;
    juce::Rectangle<int> titleBar, counterBox;
    juce::ComponentDragger dragger;
};

//==============================================================================
/** Clip list (right side of the Edit window): every clip in the arrangement; click to select and jump to it */
class ProClipList : public juce::Component, private juce::Timer
{
public:
    explicit ProClipList (ViewState& v) : vs (v) { startTimerHz (3); }
    std::function<void (te::Clip&)> onClipChosen;
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff232323));
        protheme::band (g, juce::Rectangle<float> (0, 0, (float) getWidth(), (float) headH), true);
        g.setColour (protheme::col::ink); g.setFont (protheme::ui (11.5f, true));
        g.drawText ("Clips", 8, 0, 60, headH, juce::Justification::centredLeft);
        g.setColour (protheme::col::dim); g.setFont (protheme::ui (10.0f));
        g.drawText (juce::String (rows.size()), 50, 0, 50, headH, juce::Justification::centredLeft);
        g.setColour (juce::Colours::black); g.drawVerticalLine (0, 0, (float) getHeight());
        g.reduceClipRegion (0, headH, getWidth(), getHeight() - headH);
        int y = headH - scroll;
        for (auto& r : rows)
        {
            if (y + rowH > headH && y < getHeight())
            {
                const bool sel = vs.selectedClip == r.id;
                if (sel) { g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a5578), 0, (float) y, juce::Colour (0xff2a3f5c), 0, (float) (y + rowH), false)); g.fillRect (1, y, getWidth() - 1, rowH); }
                g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawHorizontalLine (y + rowH - 1, 1.0f, (float) getWidth());
                g.setColour (juce::Colours::white.withAlpha (0.03f)); g.drawHorizontalLine (y, 1.0f, (float) getWidth());
                g.setColour (r.colour); g.fillRect (7, y + rowH / 2 - 4, 8, 8);
                g.setColour (sel ? juce::Colours::white : protheme::col::ink); g.setFont (protheme::ui (11.5f));
                g.drawText (r.name, 20, y, getWidth() - 86, rowH, juce::Justification::centredLeft, true);
                g.setColour (protheme::col::dim); g.setFont (protheme::mono (10.0f, false));
                g.drawText (r.start, getWidth() - 66, y, 60, rowH, juce::Justification::centredRight);
            }
            y += rowH;
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = (e.y - headH + scroll) / rowH;
        if (e.y < headH || ! juce::isPositiveAndBelow (i, (int) rows.size())) return;
        for (auto* t : te::getAudioTracks (vs.edit()))
            for (auto* c : t->getClips())
                if (c->itemID == rows[(size_t) i].id) { if (onClipChosen) onClipChosen (*c); repaint(); return; }
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        scroll = juce::jlimit (0, std::max (0, (int) rows.size() * rowH - (getHeight() - headH)), scroll - (int) (w.deltaY * 200));
        repaint();
    }
private:
    struct Row { te::EditItemID id; juce::String name, start; juce::Colour colour; };
    void timerCallback() override
    {
        std::vector<Row> fresh;
        juce::String sig;
        for (auto* t : vs.session.getTracks (true))
            for (auto* c : t->getClips())
            {
                const auto st = vs.timeToBeats (c->getPosition().getStart());
                fresh.push_back ({ c->itemID, c->getName(), protransport::barsBeatsShort (vs, st), DawSession::trackColour (*t) });
                sig << c->itemID.toString() << c->getName() << st << ";";
            }
        sig << vs.selectedClip.toString();
        if (sig == lastSig) return;
        lastSig = sig; rows = std::move (fresh); repaint();
    }
    ViewState& vs;
    std::vector<Row> rows; juce::String lastSig;
    int scroll = 0;
    static constexpr int headH = 22, rowH = 20;
};

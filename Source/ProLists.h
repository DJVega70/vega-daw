#pragma once
#include "ProToolbar.h"

// =====================================================================
//  Pro Tools theme: mix groups, the Tracks / Groups lists, the status bar
// =====================================================================
namespace progroups
{
static const juce::Identifier rootId ("VEGAGROUPS"), groupId ("GROUP"), idProp ("letter"), nameProp ("name"), onProp ("active"), membersProp ("members");

struct Group { juce::String id, name; bool on = true; juce::StringArray members; };

inline juce::ValueTree root (te::Edit& e, bool create)
{
    auto r = e.state.getChildWithName (rootId);
    if (! r.isValid() && create) { r = juce::ValueTree (rootId); e.state.appendChild (r, nullptr); }
    return r;
}
inline std::vector<Group> all (te::Edit& e)
{
    std::vector<Group> v;
    auto r = root (e, false);
    for (auto c : r)
        if (c.hasType (groupId))
            v.push_back ({ c[idProp].toString(), c[nameProp].toString(), (bool) c.getProperty (onProp, true),
                           juce::StringArray::fromTokens (c[membersProp].toString(), ",", {}) });
    for (auto& g : v) g.members.removeEmptyStrings();
    return v;
}
inline void save (te::Edit& e, const std::vector<Group>& v)
{
    auto r = root (e, true);
    r.removeAllChildren (nullptr);
    for (auto& g : v)
    {
        juce::ValueTree c (groupId);
        c.setProperty (idProp, g.id, nullptr); c.setProperty (nameProp, g.name, nullptr);
        c.setProperty (onProp, g.on, nullptr); c.setProperty (membersProp, g.members.joinIntoString (","), nullptr);
        r.appendChild (c, nullptr);
    }
}
inline juce::String nextId (const std::vector<Group>& v)
{
    for (char c = 'a'; c <= 'z'; ++c)
    {
        const juce::String s = juce::String::charToString (c);
        if (std::none_of (v.begin(), v.end(), [&] (auto& g) { return g.id == s; })) return s;
    }
    return "z" + juce::String ((int) v.size());
}
/** Letters of the groups a track belongs to ("a b"), or a dash */
inline juce::String lettersFor (te::Edit& e, const te::Track& t)
{
    juce::StringArray l;
    for (auto& g : all (e)) if (g.members.contains (t.itemID.toString())) l.add (g.id);
    return l.isEmpty() ? juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94")) : l.joinIntoString (" ");
}
/** The other tracks in this track's active groups (solo, mute and faders move together) */
inline juce::Array<te::AudioTrack*> linked (te::Edit& e, const te::AudioTrack& t)
{
    juce::StringArray ids;
    for (auto& g : all (e)) if (g.on && g.members.contains (t.itemID.toString())) ids.addArray (g.members);
    juce::Array<te::AudioTrack*> r;
    for (auto* o : te::getAudioTracks (e)) if (o != &t && ids.contains (o->itemID.toString())) r.addIfNotAlreadyThere (o);
    return r;
}
inline void setSolo (te::AudioTrack& t, bool on) { t.setSolo (on); for (auto* o : linked (t.edit, t)) o->setSolo (on); }
inline void setMute (te::AudioTrack& t, bool on) { t.setMute (on); for (auto* o : linked (t.edit, t)) o->setMute (on); }
}

//==============================================================================
/** Left column in the Pro Tools theme: the Tracks list (tick to show / hide) and the Groups list */
class ProSideLists : public juce::Component, private juce::Timer
{
public:
    explicit ProSideLists (ViewState& v) : vs (v)
    {
        newGroup.text = "+"; newGroup.fontH = 13.0f;
        newGroup.setTooltip ("New group with the selected track (right-click a group to add or remove tracks)");
        newGroup.onClick = [this] { createGroup(); };
        addAndMakeVisible (newGroup);
        startTimerHz (4);
    }
    std::function<void()> onTracksShownChanged;
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff232323));
        g.setColour (juce::Colours::black); g.drawVerticalLine (getWidth() - 1, 0, (float) getHeight());
        header (g, tracksHead, "Tracks", (int) tracks.size(), tracksOpen);
        if (tracksOpen)
        {
            g.saveState(); g.reduceClipRegion (tracksArea);
            int y = tracksArea.getY();
            for (auto& r : tracks)
            {
                row (g, y);
                auto box = juce::Rectangle<float> (7.0f, y + 4.0f, 12.0f, 12.0f);
                protheme::bevel (g, box, false, false, protheme::col::blue, r.shown);
                if (r.shown) { g.setColour (juce::Colours::white); juce::Path tick; tick.startNewSubPath (box.getX() + 3, box.getCentreY()); tick.lineTo (box.getX() + 5.5f, box.getBottom() - 3); tick.lineTo (box.getRight() - 2.5f, box.getY() + 3); g.strokePath (tick, juce::PathStrokeType (1.6f)); }
                g.setColour (r.colour); g.fillRect (24, y + 6, 8, 8);
                g.setColour (r.selected ? juce::Colours::white : protheme::col::ink); g.setFont (protheme::ui (12.0f, r.selected));
                g.drawText (r.name, 38, y, getWidth() - 86, rowH, juce::Justification::centredLeft, true);
                g.setColour (protheme::col::dim); g.setFont (protheme::mono (10.0f, false));
                g.drawText (r.kind, getWidth() - 46, y, 40, rowH, juce::Justification::centredRight);
                y += rowH;
            }
            g.restoreState();
        }
        header (g, groupsHead, "Groups", (int) groups.size(), groupsOpen);
        if (groupsOpen)
        {
            g.saveState(); g.reduceClipRegion (groupsArea);
            int y = groupsArea.getY();
            for (auto& gr : groups)
            {
                row (g, y);
                auto badge = juce::Rectangle<float> (7.0f, y + 3.0f, 16.0f, 14.0f);
                if (gr.on)
                {
                    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffd85a), 0, badge.getY(), juce::Colour (0xffc9a32a), 0, badge.getBottom(), false)); g.fillRect (badge);
                    g.setColour (juce::Colour (0xff111111));
                }
                else { protheme::inset (g, badge); g.setColour (juce::Colour (0xff777777)); }
                g.setFont (protheme::ui (10.0f, true)); g.drawText (gr.id, badge.toNearestInt(), juce::Justification::centred);
                g.setColour (protheme::col::ink); g.setFont (protheme::ui (12.0f));
                g.drawText (gr.name, 30, y, getWidth() - 92, rowH, juce::Justification::centredLeft, true);
                g.setColour (protheme::col::dim); g.setFont (protheme::mono (10.0f, false));
                g.drawText (juce::String (gr.members.size()) + (gr.members.size() == 1 ? " track" : " tracks"), getWidth() - 66, y, 60, rowH, juce::Justification::centredRight);
                y += rowH;
            }
            if (groups.empty())
            {
                g.setColour (protheme::col::dim); g.setFont (protheme::ui (10.5f));
                g.drawFittedText ("Select a track and press + to make a group. Grouped tracks share solo, mute and fader moves.", groupsArea.reduced (8, 4).withHeight (52), juce::Justification::topLeft, 4);
            }
            g.restoreState();
        }
    }
    void resized() override
    {
        const int groupsH = groupsOpen ? juce::jlimit (90, getHeight() / 2, headH + std::max (3, (int) groups.size()) * rowH + 8) : headH;
        auto r = getLocalBounds().withTrimmedRight (1);
        auto gArea = r.removeFromBottom (groupsH);
        tracksHead = r.removeFromTop (headH); tracksArea = r;
        groupsHead = gArea.removeFromTop (headH); groupsArea = gArea;
        newGroup.setBounds (groupsHead.getRight() - 46, groupsHead.getY() + 3, 20, headH - 6);
        newGroup.setVisible (groupsOpen);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition();
        if (tracksHead.contains (p)) { tracksOpen = ! tracksOpen; resized(); repaint(); return; }
        if (groupsHead.contains (p)) { groupsOpen = ! groupsOpen; resized(); repaint(); return; }
        if (tracksOpen && tracksArea.contains (p))
        {
            const int i = (p.y - tracksArea.getY()) / rowH;
            if (! juce::isPositiveAndBelow (i, (int) tracks.size())) return;
            auto* t = findTrack (tracks[(size_t) i].id);
            if (t == nullptr) return;
            if (p.x < 22 || e.mods.isPopupMenu())
            {
                t->state.setProperty ("vegaHidden", ! (bool) t->state.getProperty ("vegaHidden", false), nullptr);
                if (onTracksShownChanged) onTracksShownChanged();
            }
            else vs.selectTrack (t);
            refreshNow();
            return;
        }
        if (groupsOpen && groupsArea.contains (p))
        {
            const int i = (p.y - groupsArea.getY()) / rowH;
            if (! juce::isPositiveAndBelow (i, (int) groups.size())) return;
            if (e.mods.isPopupMenu()) groupMenu (i);
            else { auto v = progroups::all (vs.edit()); v[(size_t) i].on = ! v[(size_t) i].on; progroups::save (vs.edit(), v); }
            refreshNow();
        }
    }
    void refreshNow() { lastSig.clear(); timerCallback(); }

private:
    struct TrackRow { te::EditItemID id; juce::String name, kind; juce::Colour colour; bool shown = true, selected = false; };
    void header (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, int n, bool open)
    {
        protheme::band (g, r.toFloat(), true);
        g.setColour (protheme::col::ink); g.setFont (protheme::ui (12.0f, true));
        g.drawText (title, r.withTrimmedLeft (7), juce::Justification::centredLeft);
        g.setColour (protheme::col::dim); g.setFont (protheme::ui (10.5f));
        g.drawText (juce::String (n), r.withTrimmedLeft (60), juce::Justification::centredLeft);
        g.drawText (juce::String::fromUTF8 (open ? "\xe2\x96\xbe" : "\xe2\x96\xb8"), r.withTrimmedRight (8), juce::Justification::centredRight);
    }
    void row (juce::Graphics& g, int y)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawHorizontalLine (y + rowH - 1, 0, (float) getWidth() - 1);
        g.setColour (juce::Colours::white.withAlpha (0.03f)); g.drawHorizontalLine (y, 0, (float) getWidth() - 1);
    }
    te::AudioTrack* findTrack (te::EditItemID id) { for (auto* t : te::getAudioTracks (vs.edit())) if (t->itemID == id) return t; return nullptr; }
    void createGroup()
    {
        auto* t = vs.getSelectedTrack();
        auto v = progroups::all (vs.edit());
        const auto id = progroups::nextId (v);
        auto* w = new juce::AlertWindow ("New group", t != nullptr ? "Group " + id + " starts with " + t->getName() + ". Add more tracks by right-clicking the group."
                                                                    : "Select a track first to put it in the group.", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", "Group " + id.toUpperCase(), "Name");
        w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w, id, tid = t != nullptr ? t->itemID : te::EditItemID()] (int r)
        {
            if (r != 1) return;
            auto all = progroups::all (vs.edit());
            progroups::Group g { id, w->getTextEditorContents ("name").trim(), true, {} };
            if (g.name.isEmpty()) g.name = "Group " + id.toUpperCase();
            if (tid.isValid()) g.members.add (tid.toString());
            all.push_back (g);
            progroups::save (vs.edit(), all);
            resized(); refreshNow();
        }), true);
    }
    void groupMenu (int i)
    {
        auto v = progroups::all (vs.edit());
        auto& g = v[(size_t) i];
        auto* sel = vs.getSelectedTrack();
        const bool in = sel != nullptr && g.members.contains (sel->itemID.toString());
        juce::PopupMenu m;
        m.addItem (1, sel != nullptr ? "Add " + sel->getName() : juce::String ("Add the selected track"), sel != nullptr && ! in);
        m.addItem (2, sel != nullptr ? "Remove " + sel->getName() : juce::String ("Remove the selected track"), in);
        m.addItem (3, g.on ? "Turn group off" : "Turn group on");
        m.addItem (4, "Rename...");
        m.addSeparator(); m.addItem (9, "Delete group");
        m.showMenuAsync ({}, [this, i, selId = sel != nullptr ? sel->itemID : te::EditItemID()] (int r)
        {
            auto all = progroups::all (vs.edit());
            if (! juce::isPositiveAndBelow (i, (int) all.size())) return;
            auto& gg = all[(size_t) i];
            if (r == 1 && selId.isValid()) gg.members.addIfNotAlreadyThere (selId.toString());
            else if (r == 2 && selId.isValid()) gg.members.removeString (selId.toString());
            else if (r == 3) gg.on = ! gg.on;
            else if (r == 9) all.erase (all.begin() + i);
            else if (r == 4)
            {
                auto* w = new juce::AlertWindow ("Rename group", {}, juce::MessageBoxIconType::NoIcon);
                w->addTextEditor ("name", gg.name);
                w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0);
                w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w, i] (int res)
                {
                    if (res != 1) return;
                    auto a = progroups::all (vs.edit());
                    if (juce::isPositiveAndBelow (i, (int) a.size())) { a[(size_t) i].name = w->getTextEditorContents ("name"); progroups::save (vs.edit(), a); }
                    refreshNow();
                }), true);
                return;
            }
            else return;
            progroups::save (vs.edit(), all);
            resized(); refreshNow();
        });
    }
    void timerCallback() override
    {
        std::vector<TrackRow> rows;
        juce::String sig;
        for (auto* t : vs.session.getTracks (true))
        {
            const auto kind = DawSession::isFolder (*t) ? "Fold" : DawSession::kindOf (*t) == DawSession::TrackKind::bus ? "Bus" : DawSession::kindOf (*t) == DawSession::TrackKind::midi ? "Inst" : "Mono";
            TrackRow r { t->itemID, t->getName(), kind, DawSession::trackColour (*t), ! (bool) t->state.getProperty ("vegaHidden", false), vs.selectedTrack == t->itemID };
            sig << r.name << (int) r.shown << (int) r.selected << r.colour.toString() << ";";
            rows.push_back (r);
        }
        auto gr = progroups::all (vs.edit());
        for (auto& g : gr) sig << g.id << g.name << (int) g.on << g.members.size() << "|";
        if (sig == lastSig) return;
        const bool groupCountChanged = gr.size() != groups.size();
        lastSig = sig; tracks = std::move (rows); groups = std::move (gr);
        if (groupCountChanged) resized();
        repaint();
    }
    ViewState& vs;
    ProButton newGroup;
    std::vector<TrackRow> tracks; std::vector<progroups::Group> groups;
    juce::Rectangle<int> tracksHead, tracksArea, groupsHead, groupsArea;
    bool tracksOpen = true, groupsOpen = true;
    juce::String lastSig;
    static constexpr int headH = 22, rowH = 20;
};

//==============================================================================
/** Bottom status line in the Pro Tools theme */
class ProStatusBar : public juce::Component, private juce::Timer
{
public:
    explicit ProStatusBar (ViewState& v) : vs (v) { startTimerHz (4); }
    std::function<juce::String()> sessionName;
    void flash (const juce::String& m) { message = m; messageUntil = juce::Time::getMillisecondCounter() + 3500; repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2e2e), 0, 0, juce::Colour (0xff222222), 0, r.getBottom(), false)); g.fillRect (r);
        g.setColour (juce::Colours::black); g.fillRect (r.withHeight (1.0f));
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (r.withY (1.0f).withHeight (1.0f));
        auto b = getLocalBounds().reduced (8, 0);
        using EM = ViewState::EditMode; using T = ViewState::Tool;
        const juce::String mode = vs.editMode == EM::shuffle ? "Shuffle" : vs.editMode == EM::slip ? "Slip" : vs.editMode == EM::spot ? "Spot" : "Grid";
        const juce::String tool = vs.tool == T::smart ? "Smart tool" : vs.tool == T::trim ? "Trimmer" : vs.tool == T::select ? "Selector" : vs.tool == T::grab ? "Grabber" : vs.tool == T::scrub ? "Scrubber" : "Zoomer";
        juce::String grid = vs.snapMode == ViewState::Snap::bar ? "1 bar" : vs.snapMode == ViewState::Snap::eighth ? "1/8 note" : vs.snapMode == ViewState::Snap::sixteenth ? "1/16 note" : "1/4 note";
        juce::String left = mode + juce::String::fromUTF8 ("  \xc2\xb7  ") + tool + (vs.editMode == EM::grid ? juce::String::fromUTF8 ("  \xc2\xb7  grid ") + grid : juce::String());
        g.setFont (protheme::ui (11.0f));
        g.setColour (protheme::col::dim); g.drawText (left, b.removeFromLeft (250), juce::Justification::centredLeft);
        if (message.isNotEmpty() && juce::Time::getMillisecondCounter() < messageUntil) { g.setColour (protheme::col::solo); g.drawText (message, b.removeFromLeft (360), juce::Justification::centredLeft); }
        const auto name = sessionName ? sessionName() : juce::String();
        g.setColour (protheme::col::dim);
        g.drawText (name, b.removeFromRight (std::min (220, b.getWidth() / 3)), juce::Justification::centredRight);
        g.drawText (juce::String::fromUTF8 ("Space play/stop \xc2\xb7 Return to zero \xc2\xb7 R or 3 record \xc2\xb7 L loop \xc2\xb7 = edit/mix \xc2\xb7 F1\xe2\x80\x93" "F4 modes \xc2\xb7 F5\xe2\x80\x93" "F8 tools \xc2\xb7 +/\xe2\x88\x92 nudge \xc2\xb7 Ctrl+wheel or T zoom \xc2\xb7 Alt-click resets"),
                    b.withTrimmedRight (16), juce::Justification::centredRight, true);
    }
private:
    void timerCallback() override { repaint(); }
    ViewState& vs; juce::String message; juce::uint32 messageUntil = 0;
};

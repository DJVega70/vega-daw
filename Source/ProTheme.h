#pragma once
#include "DawUI.h"

// =====================================================================
//  "Pro Tools 3D" theme: dark slate / charcoal with beveled, lit 3D controls.
//  Chosen in Options > Theme; the Vega look stays the default.
// =====================================================================
namespace protheme
{
inline bool& active() { static bool on = false; return on; }

namespace col
{
    const juce::Colour bg     { 0xff1e1e1e };
    const juce::Colour panel  { 0xff2b2b2b };
    const juce::Colour border { 0xff3a3a3a };
    const juce::Colour ink    { 0xffd8d8d8 };
    const juce::Colour dim    { 0xff8c8c8c };
    const juce::Colour blue   { 0xff4c9aff };
    const juce::Colour rec    { 0xffe5322d };
    const juce::Colour solo   { 0xffe9c53a };
    const juce::Colour mute   { 0xffe8873a };
    const juce::Colour input  { 0xff3dbe5c };
    const juce::Colour lcd    { 0xff7df9c2 };
    const juce::Colour shuffle { 0xffd06a2a }, slip { 0xff3f9a4a }, spot { 0xffb0952a }, grid { 0xff3a7ac8 };
}

inline juce::Font ui (float h, bool bold = false) { return VegaFonts::ui (h, bold); }
inline juce::Font mono (float h, bool bold = true)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, bold ? juce::Font::bold : juce::Font::plain));
}

/** Raised (or pressed / lit) bevel used by every button */
inline void bevel (juce::Graphics& g, juce::Rectangle<float> r, bool down, bool over, juce::Colour lit = {}, bool on = false)
{
    const bool isLit = on && ! lit.isTransparent();
    g.setColour (juce::Colours::black); g.fillRect (r);
    auto f = r.reduced (1.0f);
    if (isLit)
    {
        g.setGradientFill (juce::ColourGradient (lit.brighter (0.35f), 0, f.getY(), lit.darker (0.55f), 0, f.getBottom(), false));
        g.fillRect (f);
        g.setColour (juce::Colours::white.withAlpha (0.38f)); g.fillRect (f.withHeight (1.0f));
        // glow
        g.setColour (lit.withAlpha (0.25f)); g.drawRect (r.expanded (1.0f), 1.0f);
        return;
    }
    if (down || on)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1d1d), 0, f.getY(), juce::Colour (0xff2e2e2e), 0, f.getBottom(), false));
        g.fillRect (f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRect (f.withHeight (2.0f));
        return;
    }
    const auto top = over ? juce::Colour (0xff595959) : juce::Colour (0xff4d4d4d);
    const auto bot = over ? juce::Colour (0xff333333) : juce::Colour (0xff2b2b2b);
    juce::ColourGradient gr (top, 0, f.getY(), bot, 0, f.getBottom(), false);
    gr.addColour (0.55, over ? juce::Colour (0xff3d3d3d) : juce::Colour (0xff363636));
    g.setGradientFill (gr);
    g.fillRect (f);
    g.setColour (juce::Colours::white.withAlpha (0.17f)); g.fillRect (f.withHeight (1.0f));
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (f.withTop (f.getBottom() - 1.0f));
}

/** Recessed panel (inset) */
inline void inset (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill = juce::Colour (0xff141414))
{
    g.setColour (juce::Colours::black); g.fillRect (r);
    g.setGradientFill (juce::ColourGradient (fill.darker (0.4f), 0, r.getY(), fill.brighter (0.08f), 0, r.getBottom(), false));
    g.fillRect (r.reduced (1.0f));
    g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillRect (r.reduced (1.0f).withHeight (2.0f));
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRect (r.withTop (r.getBottom()).withHeight (1.0f));
}

/** Raised panel band (toolbars, title bars) */
inline void band (juce::Graphics& g, juce::Rectangle<float> r, bool title = false)
{
    g.setGradientFill (juce::ColourGradient (title ? juce::Colour (0xff555555) : juce::Colour (0xff3c3c3c), 0, r.getY(),
                                             title ? juce::Colour (0xff363636) : juce::Colour (0xff2a2a2a), 0, r.getBottom(), false));
    g.fillRect (r);
    g.setColour (juce::Colours::white.withAlpha (0.13f)); g.fillRect (r.withHeight (1.0f));
    g.setColour (juce::Colours::black); g.fillRect (r.withTop (r.getBottom() - 1.0f));
}

/** LCD counter background */
inline void lcd (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black); g.fillRect (r);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff050706), 0, r.getY(), juce::Colour (0xff0f1412), 0, r.getBottom(), false));
    g.fillRect (r.reduced (1.0f));
    g.setColour (juce::Colours::black); g.fillRect (r.reduced (1.0f).withHeight (3.0f));
    g.setColour (juce::Colours::white.withAlpha (0.09f)); g.fillRect (r.withTop (r.getBottom()).withHeight (1.0f));
}
/** Glowing LCD text */
inline void lcdText (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float h, juce::Justification j = juce::Justification::centredLeft,
                     juce::Colour c = col::lcd)
{
    g.setFont (mono (h));
    g.setColour (c.withAlpha (0.22f)); g.drawText (s, r.translated (0, 1).toNearestInt(), j, false);
    g.setColour (c); g.drawText (s, r.toNearestInt(), j, false);
}

/** Metal fader cap with a lit centre line */
inline void faderCap (juce::Graphics& g, juce::Rectangle<float> cap, bool hot)
{
    juce::Path sh; sh.addRectangle (cap.translated (0, 4));
    juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 8, {}).drawForPath (g, sh);
    g.setColour (juce::Colours::black); g.fillRect (cap);
    auto f = cap.reduced (1.0f);
    juce::ColourGradient gr (juce::Colour (0xff9c9c9c), 0, f.getY(), juce::Colour (0xff7a7a7a), 0, f.getBottom(), false);
    gr.addColour (0.18, juce::Colour (0xff626262)); gr.addColour (0.44, juce::Colour (0xff3c3c3c));
    gr.addColour (0.49, juce::Colour (0xff141414)); gr.addColour (0.54, juce::Colour (0xff3c3c3c)); gr.addColour (0.82, juce::Colour (0xff5a5a5a));
    g.setGradientFill (gr); g.fillRect (f);
    g.setColour (juce::Colours::white.withAlpha (0.5f)); g.fillRect (f.withHeight (1.0f));
    const float cy = f.getCentreY();
    g.setColour ((hot ? col::blue.brighter (0.4f) : juce::Colours::white).withAlpha (0.35f)); g.fillRect (f.getX() + 2, cy - 1.5f, f.getWidth() - 4, 3.0f);
    g.setColour (hot ? col::blue.brighter (0.6f) : juce::Colours::white); g.fillRect (f.getX() + 2, cy - 0.5f, f.getWidth() - 4, 1.0f);
}
/** Fader slot */
inline void faderSlot (juce::Graphics& g, juce::Rectangle<float> slot)
{
    g.setColour (juce::Colour (0xff3a3a3a)); g.fillRect (slot.expanded (1.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colours::black, slot.getX(), 0, juce::Colour (0xff1d1d1d), slot.getCentreX(), 0, true));
    g.fillRect (slot);
}

/** 3D knob: bezel, shaded cap, blue arc from centre, white pointer */
inline void knob (juce::Graphics& g, juce::Rectangle<float> r, float norm, bool bipolar)
{
    r = r.withSizeKeepingCentre (std::min (r.getWidth(), r.getHeight()), std::min (r.getWidth(), r.getHeight()));
    const auto c = r.getCentre(); const float rad = r.getWidth() * 0.5f;
    const float a0 = -2.35f, a1 = 2.35f, a = a0 + norm * (a1 - a0), from = bipolar ? 0.0f : a0;
    juce::Path arcBg; arcBg.addCentredArc (c.x, c.y, rad - 1.5f, rad - 1.5f, 0, a0, a1, true);
    g.setColour (juce::Colour (0xff111111)); g.strokePath (arcBg, juce::PathStrokeType (2.5f));
    if (std::abs (a - from) > 0.02f)
    {
        juce::Path arc; arc.addCentredArc (c.x, c.y, rad - 1.5f, rad - 1.5f, 0, std::min (from, a), std::max (from, a), true);
        g.setColour (col::blue.brighter (0.25f)); g.strokePath (arc, juce::PathStrokeType (2.5f));
    }
    auto bez = r.reduced (rad * 0.2f);
    juce::Path sh; sh.addEllipse (bez.translated (0, 2.5f));
    juce::DropShadow (juce::Colours::black.withAlpha (0.85f), 6, {}).drawForPath (g, sh);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff050505), 0, bez.getY(), juce::Colour (0xff5a5a5a), 0, bez.getBottom(), false));
    g.fillEllipse (bez);
    auto cap = bez.reduced (bez.getWidth() * 0.09f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffa8a8a8), cap.getX() + cap.getWidth() * 0.35f, cap.getY() + cap.getHeight() * 0.28f,
                                             juce::Colour (0xff171717), cap.getRight(), cap.getBottom(), true));
    g.fillEllipse (cap);
    const float p1 = cap.getWidth() * 0.12f, p2 = cap.getWidth() * 0.46f;
    g.setColour (juce::Colours::white);
    g.drawLine (c.x + p1 * std::sin (a), c.y - p1 * std::cos (a), c.x + p2 * std::sin (a), c.y - p2 * std::cos (a), 2.0f);
}

/** Segmented peak meter (one column) with a glass sheen */
inline float meterNorm (float db) { return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f); }
inline void meterColumn (juce::Graphics& g, juce::Rectangle<float> r, float db, float holdDb)
{
    g.setColour (juce::Colour (0xff070707)); g.fillRect (r);
    const int n = std::max (4, (int) (r.getHeight() / 3.0f));
    const float segH = r.getHeight() / n, f = meterNorm (db), hk = meterNorm (holdDb) * n;
    for (int k = 0; k < n; ++k)
    {
        const float fr = (k + 0.5f) / n, segDb = -60.0f + fr * 66.0f;
        const int band = segDb > 0 ? 0 : segDb > -6 ? 1 : 2;
        static const juce::Colour on[] { juce::Colour (0xffff3b30), juce::Colour (0xfff2c94c), juce::Colour (0xff3ddc84) };
        static const juce::Colour off[] { juce::Colour (0xff3a1513), juce::Colour (0xff2c2812), juce::Colour (0xff122a1b) };
        const bool lit = fr <= f || (holdDb > -59.0f && k == (int) hk);
        g.setColour (lit ? on[band] : off[band]);
        g.fillRect (r.getX() + 1, r.getBottom() - (k + 1) * segH + 1, r.getWidth() - 2, std::max (1.0f, segH - 1.0f));
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.13f), r.getX(), 0, juce::Colours::black.withAlpha (0.2f), r.getRight(), 0, false));
    g.fillRect (r);
}

/** dB <-> fader position, Pro Tools style scale (-inf at the bottom, +12 at the top) */
inline float dbToPos (float db)
{
    static const float p[] { 0.0f, 0.06f, 0.2f, 0.33f, 0.47f, 0.61f, 0.69f, 0.78f, 0.89f, 1.0f };
    static const float d[] { -90.0f, -60.0f, -40.0f, -30.0f, -20.0f, -10.0f, -5.0f, 0.0f, 6.0f, 12.0f };
    db = juce::jlimit (-90.0f, 12.0f, db);
    for (int i = 1; i < 10; ++i) if (db <= d[i]) return p[i - 1] + (p[i] - p[i - 1]) * (db - d[i - 1]) / (d[i] - d[i - 1]);
    return 1.0f;
}
inline float posToDb (float pos)
{
    static const float p[] { 0.0f, 0.06f, 0.2f, 0.33f, 0.47f, 0.61f, 0.69f, 0.78f, 0.89f, 1.0f };
    static const float d[] { -90.0f, -60.0f, -40.0f, -30.0f, -20.0f, -10.0f, -5.0f, 0.0f, 6.0f, 12.0f };
    pos = juce::jlimit (0.0f, 1.0f, pos);
    for (int i = 1; i < 10; ++i) if (pos <= p[i]) return d[i - 1] + (d[i] - d[i - 1]) * (pos - p[i - 1]) / (p[i] - p[i - 1]);
    return 12.0f;
}
inline juce::String dbText (float db) { return db <= -89.5f ? juce::String ("-inf") : (db > 0 ? "+" : "") + juce::String (db, 1); }
inline juce::String panText (float p) { const int v = juce::roundToInt (std::abs (p) * 100); return v == 0 ? juce::String (">0<") : p < 0 ? "<" + juce::String (v) : juce::String (v) + ">"; }

/** Pro Tools style clip: shaded body in the track colour, dark waveform, name bar along the bottom */
inline void clipBody (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool selected, bool muted)
{
    if (muted) c = juce::Colour (0xff6a6a6a);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRect (r.translated (2, 2));
    juce::ColourGradient gr (c.brighter (selected ? 0.45f : 0.15f), 0, r.getY(), c.darker (selected ? 0.25f : 0.5f), 0, r.getBottom(), false);
    gr.addColour (0.55, c.withMultipliedBrightness (selected ? 1.05f : 0.88f));
    g.setGradientFill (gr); g.fillRect (r);
    g.setColour (juce::Colours::white.withAlpha (0.4f)); g.fillRect (r.withHeight (1.0f));
}
inline void clipNameBar (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name)
{
    auto nb = r.removeFromBottom (13.0f);
    g.setColour (juce::Colours::black.withAlpha (0.42f)); g.fillRect (nb);
    g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRect (nb.withHeight (1.0f));
    g.setColour (juce::Colour (0xfff4f4f4)); g.setFont (ui (10.0f, true));
    g.drawText (name, nb.reduced (4, 0).toNearestInt(), juce::Justification::centredLeft, true);
}
inline void clipOutline (juce::Graphics& g, juce::Rectangle<float> r, bool selected)
{
    g.setColour (selected ? juce::Colours::white : juce::Colours::black.withAlpha (0.8f));
    g.drawRect (r, selected ? 1.5f : 1.0f);
}
} // namespace protheme

//==============================================================================
/** Look and feel for the Pro Tools 3D theme */
struct ProLookAndFeel : public DawLookAndFeel
{
    ProLookAndFeel()
    {
        using namespace protheme;
        setColour (juce::ResizableWindow::backgroundColourId, col::bg);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff2e2e2e));
        setColour (juce::PopupMenu::textColourId, col::ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff2f5a8c));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::ComboBox::textColourId, col::ink);
        setColour (juce::Label::textColourId, col::ink);
        setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff151515));
        setColour (juce::TextEditor::textColourId, col::ink);
        setColour (juce::TextEditor::outlineColourId, juce::Colours::black);
        setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff232323));
        setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xff4a4a4a));
        setColour (juce::Slider::textBoxTextColourId, col::lcd);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0b0d0c));
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::black);
        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff3a3a3a));
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff2b2b2b));
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        juce::Colour lit;
        if (b.isColourSpecified (juce::TextButton::buttonOnColourId)) lit = b.findColour (juce::TextButton::buttonOnColourId);
        if (lit == VegaColours::accentDim || lit == VegaColours::accent || lit.isTransparent()) lit = protheme::col::blue;
        protheme::bevel (g, b.getLocalBounds().toFloat(), down, over, lit, b.getToggleState());
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        const bool on = b.getToggleState();
        auto ink = b.isColourSpecified (juce::TextButton::textColourOffId) && ! on ? b.findColour (juce::TextButton::textColourOffId) : protheme::col::ink;
        if (on) ink = juce::Colours::white;
        if (! b.isEnabled()) ink = ink.withAlpha (0.4f);
        g.setFont (protheme::ui (juce::jmin (12.5f, b.getHeight() * 0.55f), true));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 1).translated (0, -1), juce::Justification::centred, 1, 0.7f);
        g.setColour (ink);
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 1), juce::Justification::centred, 1, 0.7f);
    }
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat();
        auto box = r.removeFromLeft (r.getHeight()).reduced (3.0f);
        protheme::bevel (g, box, down, over, protheme::col::blue, b.getToggleState());
        g.setColour (protheme::col::ink); g.setFont (protheme::ui (12.0f));
        g.drawText (b.getButtonText(), r.reduced (4, 0).toNearestInt(), juce::Justification::centredLeft);
    }
    void drawComboBox (juce::Graphics& g, int w, int h, bool down, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
        protheme::bevel (g, r, down, box.isMouseOver (true), {}, false);
        juce::Path tri; const float cx = (float) w - 9.0f, cy = h * 0.5f;
        tri.addTriangle (cx - 4, cy - 2, cx + 4, cy - 2, cx, cy + 3);
        g.setColour (protheme::col::dim); g.fillPath (tri);
    }
    juce::Font getComboBoxFont (juce::ComboBox& b) override { return protheme::ui (juce::jmin (12.5f, b.getHeight() * 0.6f)); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (2, 1, box.getWidth() - 18, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff353535), 0, 0, juce::Colour (0xff262626), 0, (float) h, false));
        g.fillAll();
        g.setColour (juce::Colours::black); g.drawRect (0, 0, w, h);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawHorizontalLine (1, 1.0f, (float) w - 1);
    }
    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool) override
    {
        g.setColour (juce::Colour (0xff171717)); g.fillRect (x, y, w, h);
        auto t = vertical ? juce::Rectangle<float> ((float) x + 2, (float) thumbStart, (float) w - 4, (float) thumbSize)
                          : juce::Rectangle<float> ((float) thumbStart, (float) y + 2, (float) thumbSize, (float) h - 4);
        g.setGradientFill (juce::ColourGradient (juce::Colour (over ? 0xff5a5a5a : 0xff4a4a4a), t.getX(), t.getY(),
                                                 juce::Colour (0xff2e2e2e), vertical ? t.getRight() : t.getX(), vertical ? t.getY() : t.getBottom(), false));
        g.fillRect (t);
        g.setColour (juce::Colours::black); g.drawRect (t, 1.0f);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s) override
    {
        protheme::knob (g, juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f), pos, s.getMinimum() < 0 && s.getMaximum() > 0);
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minP, float maxP,
                           juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        if (style == juce::Slider::LinearBar || style == juce::Slider::LinearBarVertical)
        {
            auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
            protheme::inset (g, r);
            const auto c = s.findColour (juce::Slider::trackColourId);
            auto fill = r.reduced (1.0f).withRight (pos);
            g.setGradientFill (juce::ColourGradient (c.brighter (0.3f), 0, fill.getY(), c.darker (0.4f), 0, fill.getBottom(), false));
            g.fillRect (fill);
            return;
        }
        if (style == juce::Slider::LinearVertical)
        {
            auto slot = juce::Rectangle<float> ((float) x + w * 0.5f - 3.0f, (float) y, 6.0f, (float) h);
            protheme::faderSlot (g, slot);
            auto cap = juce::Rectangle<float> ((float) x + 2, pos - 13.0f, (float) w - 4, 26.0f);
            protheme::faderCap (g, cap, s.isMouseOverOrDragging());
            return;
        }
        DawLookAndFeel::drawLinearSlider (g, x, y, w, h, pos, minP, maxP, style, s);
    }
    void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&) override { protheme::inset (g, { 0, 0, (float) w, (float) h }); }
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}
    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        protheme::band (g, { 0, 0, (float) w, (float) h });
        g.setColour (juce::Colours::black); g.drawRect (0, 0, w, h);
        g.setColour (protheme::col::ink); g.setFont (protheme::ui (12.0f));
        g.drawFittedText (text, juce::Rectangle<int> (w, h).reduced (6, 3), juce::Justification::centredLeft, 6);
    }
};

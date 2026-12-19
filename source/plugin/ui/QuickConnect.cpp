#include "QuickConnect.h"

#include "Theme.h"
#include "dsp/ModMatrix.h"

namespace ui
{
namespace
{
constexpr int kPanelW = 436, kPanelH = 186;
constexpr float kPlus = 18.0f;
constexpr float kSliderW = 28.0f, kSliderGap = 4.0f, kGroupGap = 14.0f;
constexpr float kTrackH = 88.0f;
constexpr float kPixelsPerUnit = 120.0f; // drag: 1.2 px per 1 % (Shift: 5x finer)

ModTarget* asTarget (juce::Component* c)
{
    auto* t = dynamic_cast<ModTarget*> (c);
    return t != nullptr && t->modDest() >= 0 ? t : nullptr;
}

juce::String percent (float a)
{
    const int p = juce::roundToInt (a * 100.0f);
    return (p > 0 ? "+" : p < 0 ? juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92")) : juce::String()) + juce::String (std::abs (p)) + " %";
}

const char* shortName (int src)
{
    switch (src)
    {
        case cs::SrcEnvAmp: return "Amp";
        case cs::SrcEnv2: return "Env 2";
        case cs::SrcEnv3: return "Env 3";
        case cs::SrcLfo1: return "LFO 1";
        case cs::SrcLfo2: return "LFO 2";
        case cs::SrcLfo3: return "LFO 3";
        case cs::SrcFunc1: return "Func 1";
        case cs::SrcFunc2: return "Func 2";
        case cs::SrcFunc3: return "Func 3";
        case cs::SrcRand1: return "Rnd 1";
        case cs::SrcRand2: return "Rnd 2";
        case cs::SrcRand3: return "Rnd 3";
        default: return "";
    }
}
} // namespace

int QuickConnect::sourceAt (int i)
{
    static const int s[kNumSources] = { cs::SrcEnvAmp, cs::SrcEnv2, cs::SrcEnv3, cs::SrcLfo1, cs::SrcLfo2, cs::SrcLfo3,
                                        cs::SrcFunc1, cs::SrcFunc2, cs::SrcFunc3, cs::SrcRand1, cs::SrcRand2, cs::SrcRand3 };
    return i >= 0 && i < kNumSources ? s[i] : -1;
}

QuickConnect::QuickConnect (UiContext& c) : ctx (c)
{
    setInterceptsMouseClicks (true, false);
    setAlwaysOnTop (true);
}

ModTarget* QuickConnect::modTarget() const
{
    return asTarget (target.getComponent());
}

bool QuickConnect::hitTest (int x, int y)
{
    if (target == nullptr)
        return false;
    const juce::Point<float> p ((float) x, (float) y);
    return plus.expanded (2.0f).contains (p) || (panelOpen && panel.contains (x, y));
}

void QuickConnect::showPlus (juce::Component& t)
{
    if (asTarget (&t) == nullptr)
        return;
    if (target.getComponent() == &t)
        return;
    repaint();
    target = &t;
    panelOpen = false;
    dragIndex = hoverIndex = -1;
    layout();
    repaint();
}

void QuickConnect::openPanel()
{
    if (target == nullptr)
        return;
    panelOpen = true;
    readAmounts();
    layout();
    repaint();
}

void QuickConnect::hide()
{
    if (target == nullptr)
        return;
    if (wheelIndex >= 0)
        finishEdit (wheelIndex);
    if (dragIndex >= 0 && dragMoved)
        finishEdit (dragIndex);
    repaint();
    target = nullptr;
    panelOpen = false;
    dragIndex = hoverIndex = wheelIndex = -1;
    plus = {};
    panel = {};
}

void QuickConnect::readAmounts()
{
    auto* t = modTarget();
    if (t == nullptr)
        return;
    juce::String key;
    for (int i = 0; i < kNumSources; ++i)
    {
        if (i == dragIndex || i == wheelIndex)
            continue; // being edited: keep what the mouse set
        connected[i] = ctx.hasRoute (sourceAt (i), t->modDest());
        amounts[i] = connected[i] ? ctx.routeAmount (sourceAt (i), t->modDest()) : 0.0f;
    }
    for (int i = 0; i < kNumSources; ++i)
        key << (connected[i] ? juce::String (amounts[i], 3) : "-") << ",";
    if (key != lastKey)
    {
        lastKey = key;
        repaint (panel);
    }
}

void QuickConnect::layout()
{
    auto* t = modTarget();
    if (t == nullptr)
        return;
    const auto dial = getLocalArea (target.getComponent(), t->modBounds());
    // The "+": just off the control's top-right corner.
    auto np = juce::Rectangle<float> (dial.getRight() - kPlus * 0.35f, dial.getY() - kPlus * 0.55f, kPlus, kPlus);
    np.setPosition (juce::jlimit (2.0f, (float) getWidth() - kPlus - 2.0f, np.getX()), juce::jlimit (2.0f, (float) getHeight() - kPlus - 2.0f, np.getY()));
    if (np != plus)
    {
        repaint (plus.getSmallestIntegerContainer().expanded (2));
        plus = np;
        repaint (plus.getSmallestIntegerContainer().expanded (2));
    }
    if (! panelOpen)
        return;
    // The panel: beside the control (right, else left), centred on it vertically.
    int x = juce::roundToInt (dial.getRight()) + 14;
    if (x + kPanelW > getWidth() - 4)
        x = juce::roundToInt (dial.getX()) - 14 - kPanelW;
    x = juce::jlimit (4, juce::jmax (4, getWidth() - kPanelW - 4), x);
    int y = juce::roundToInt (dial.getCentreY()) - kPanelH / 2;
    y = juce::jlimit (48, juce::jmax (48, getHeight() - kPanelH - 4), y); // below the top bar
    const juce::Rectangle<int> pr (x, y, kPanelW, kPanelH);
    if (pr != panel)
    {
        repaint (panel);
        panel = pr;
        repaint (panel);
    }
    closeBtn = { (float) panel.getRight() - 22.0f, (float) panel.getY() + 5.0f, 16.0f, 16.0f };
    const float rowW = 12.0f * kSliderW + 8.0f * kSliderGap + 3.0f * kGroupGap;
    float sx = (float) panel.getCentreX() - rowW * 0.5f;
    const float ty = (float) panel.getY() + 56.0f;
    for (int i = 0; i < kNumSources; ++i)
    {
        tracks[i] = { sx, ty, kSliderW, kTrackH };
        sx += kSliderW + ((i % 3 == 2) ? kGroupGap : kSliderGap);
    }
}

void QuickConnect::tick()
{
    if (target == nullptr)
        return;
    if (blocked && blocked())
    {
        hide();
        return;
    }
    if (auto* tc = target.getComponent(); tc == nullptr || ! tc->isVisible() || ! visibleInEditor (*tc))
    {
        hide();
        return;
    }
    if (wheelIndex >= 0 && juce::Time::getMillisecondCounter() - wheelAt > 400) // mouse-wheel nudges: one undo step
    {
        finishEdit (wheelIndex);
        wheelIndex = -1;
    }
    layout();
    if (panelOpen)
        readAmounts();
}

int QuickConnect::sliderAt (juce::Point<float> p) const
{
    if (! panelOpen)
        return -1;
    for (int i = 0; i < kNumSources; ++i)
        if (tracks[i].withTrimmedTop (-16.0f).withTrimmedBottom (-16.0f).contains (p))
            return i;
    return -1;
}

void QuickConnect::setAmount (int i, float a, bool record)
{
    auto* t = modTarget();
    if (t == nullptr || i < 0)
        return;
    a = juce::jlimit (-1.0f, 1.0f, a);
    amounts[i] = a;
    connected[i] = true;
    ctx.setRouteAmount (sourceAt (i), t->modDest(), a, record);
    if (target != nullptr)
        target->repaint();
    repaint (panel);
}

void QuickConnect::finishEdit (int i)
{
    auto* t = modTarget();
    if (t == nullptr || i < 0)
        return;
    const int src = sourceAt (i);
    if (std::abs (amounts[i]) < 0.005f)
    {
        if (ctx.hasRoute (src, t->modDest()))
            ctx.removeRoute (src, t->modDest());
        connected[i] = false;
        amounts[i] = 0.0f;
    }
    else
        ctx.setRouteAmount (src, t->modDest(), amounts[i], true); // one undo step for the whole edit
    if (target != nullptr)
        target->repaint();
    repaint (panel);
}

void QuickConnect::setAmountForTest (int src, float amount)
{
    for (int i = 0; i < kNumSources; ++i)
        if (sourceAt (i) == src)
        {
            dragIndex = i;
            setAmount (i, amount, false);
            dragIndex = -1;
            finishEdit (i);
            readAmounts();
        }
}

// ---------------------------------------------------------------------------
void QuickConnect::paint (juce::Graphics& g)
{
    auto* t = modTarget();
    if (t == nullptr)
        return;
    // The "+" (lit while the panel is open).
    {
        const bool lit = panelOpen || hoverPlus;
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (plus.translated (0.0f, 1.0f));
        g.setColour (lit ? col::accent : col::panelHi);
        g.fillEllipse (plus);
        g.setColour (lit ? col::bg : col::accent);
        g.drawEllipse (plus.reduced (0.5f), 1.2f);
        const auto c = plus.getCentre();
        const float arm = kPlus * 0.26f;
        g.drawLine (c.x - arm, c.y, c.x + arm, c.y, 2.0f);
        g.drawLine (c.x, c.y - arm, c.x, c.y + arm, 2.0f);
    }
    if (! panelOpen)
        return;

    const auto pr = panel.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (pr.translated (0.0f, 3.0f).expanded (2.0f), 8.0f);
    g.setColour (col::panelHi);
    g.fillRoundedRectangle (pr, 7.0f);
    g.setColour (col::accent.withAlpha (0.7f));
    g.drawRoundedRectangle (pr.reduced (0.5f), 7.0f, 1.2f);

    // Title: what it connects to.
    juce::String name = t->modParamId();
    if (auto* d = ctx.def (t->modParamId()))
        name = d->name;
    g.setColour (col::text);
    g.setFont (font (12.5f, true));
    g.drawText ("Connect to  " + name, juce::Rectangle<float> (pr.getX() + 12.0f, pr.getY() + 4.0f, pr.getWidth() - 44.0f, 18.0f),
                juce::Justification::centredLeft, true);
    g.setColour (hoverClose ? col::text : col::textDim);
    const auto cc = closeBtn.getCentre();
    g.drawLine (cc.x - 4.0f, cc.y - 4.0f, cc.x + 4.0f, cc.y + 4.0f, 1.5f);
    g.drawLine (cc.x - 4.0f, cc.y + 4.0f, cc.x + 4.0f, cc.y - 4.0f, 1.5f);

    // Group names over each set of three.
    const char* groups[] = { "ENVELOPES", "LFOS", "FUNCTIONS", "RANDOM" };
    for (int gi = 0; gi < 4; ++gi)
    {
        const auto a = tracks[gi * 3], b = tracks[gi * 3 + 2];
        const auto hr = juce::Rectangle<float> (a.getX() - 2.0f, pr.getY() + 24.0f, b.getRight() - a.getX() + 4.0f, 13.0f);
        const auto gc = sourceColour (sourceAt (gi * 3));
        g.setColour (gc);
        g.setFont (font (9.5f, true));
        g.drawText (groups[gi], hr, juce::Justification::centred);
        g.setColour (gc.withAlpha (0.35f));
        g.drawHorizontalLine ((int) hr.getBottom() + 1, hr.getX() + 2.0f, hr.getRight() - 2.0f);
    }

    for (int i = 0; i < kNumSources; ++i)
    {
        const auto tr = tracks[i];
        const int src = sourceAt (i);
        const auto sc = sourceColour (src);
        const bool hot = i == hoverIndex || i == dragIndex;
        const bool on = connected[i];
        // Value above.
        g.setFont (font (10.0f, on));
        g.setColour (on ? sc : col::textFaint);
        g.drawText (on ? percent (amounts[i]) : juce::String ("0"), juce::Rectangle<float> (tr.getX() - 6.0f, tr.getY() - 15.0f, tr.getWidth() + 12.0f, 13.0f),
                    juce::Justification::centred);
        // Track: a slot with a centre (0) line.
        const auto slot = tr.withSizeKeepingCentre (10.0f, tr.getHeight());
        g.setColour (col::panelLo);
        g.fillRoundedRectangle (slot, 4.0f);
        g.setColour (hot ? sc.withAlpha (0.8f) : col::border);
        g.drawRoundedRectangle (slot, 4.0f, 1.0f);
        const float mid = tr.getCentreY(), half = tr.getHeight() * 0.5f - 4.0f;
        g.setColour (col::textFaint);
        g.drawHorizontalLine ((int) mid, slot.getX() - 3.0f, slot.getRight() + 3.0f);
        const float y = mid - amounts[i] * half;
        if (on)
        {
            g.setColour (sc.withAlpha (0.85f));
            g.fillRect (juce::Rectangle<float> (slot.getX() + 2.0f, juce::jmin (y, mid), slot.getWidth() - 4.0f, std::abs (y - mid)));
        }
        // Thumb.
        const auto thumb = juce::Rectangle<float> (tr.getX() + 4.0f, y - 3.0f, tr.getWidth() - 8.0f, 6.0f);
        g.setColour (on ? sc : (hot ? col::textDim : col::knobTrack));
        g.fillRoundedRectangle (thumb, 2.5f);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawRoundedRectangle (thumb, 2.5f, 1.0f);
        // Name below.
        g.setFont (font (9.5f, on));
        g.setColour (on || hot ? col::text : col::textDim);
        g.drawText (shortName (src), juce::Rectangle<float> (tr.getX() - 6.0f, tr.getBottom() + 3.0f, tr.getWidth() + 12.0f, 12.0f), juce::Justification::centred);
    }
    g.setColour (col::textFaint);
    g.setFont (font (10.0f));
    g.drawText (juce::String::fromUTF8 ("Drag up / down to connect (Shift = fine)  \xc2\xb7  back to 0 or double-click removes"),
                juce::Rectangle<float> (pr.getX() + 8.0f, pr.getBottom() - 17.0f, pr.getWidth() - 16.0f, 13.0f), juce::Justification::centred);
}

void QuickConnect::mouseMove (const juce::MouseEvent& e)
{
    const bool hp = plus.expanded (2.0f).contains (e.position);
    const bool hc = panelOpen && closeBtn.expanded (3.0f).contains (e.position);
    const int hi = sliderAt (e.position);
    if (hp != hoverPlus || hc != hoverClose || hi != hoverIndex)
    {
        hoverPlus = hp;
        hoverClose = hc;
        hoverIndex = hi;
        repaint();
    }
    setMouseCursor (hp || hc ? juce::MouseCursor::PointingHandCursor : hi >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}

void QuickConnect::mouseExit (const juce::MouseEvent&)
{
    if (hoverPlus || hoverClose || hoverIndex >= 0)
    {
        hoverPlus = hoverClose = false;
        hoverIndex = -1;
        repaint();
    }
}

void QuickConnect::mouseDown (const juce::MouseEvent& e)
{
    if (plus.expanded (2.0f).contains (e.position))
    {
        if (panelOpen)
        {
            panelOpen = false;
            repaint();
        }
        else
            openPanel();
        return;
    }
    if (panelOpen && closeBtn.expanded (3.0f).contains (e.position))
    {
        panelOpen = false;
        repaint();
        return;
    }
    dragIndex = sliderAt (e.position);
    dragMoved = false;
    if (dragIndex >= 0)
        dragStart = amounts[dragIndex];
}

void QuickConnect::mouseDrag (const juce::MouseEvent& e)
{
    if (dragIndex < 0)
        return;
    const float scale = kPixelsPerUnit * (e.mods.isShiftDown() ? 5.0f : 1.0f);
    float a = juce::jlimit (-1.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / scale);
    if (std::abs (a) < 0.004f)
        a = 0.0f;
    if (! dragMoved && std::abs (e.getDistanceFromDragStartY()) < 2)
        return;
    if (std::abs (a - amounts[dragIndex]) > 1.0e-5f || ! connected[dragIndex])
    {
        setAmount (dragIndex, a, false);
        dragMoved = true;
    }
}

void QuickConnect::mouseUp (const juce::MouseEvent&)
{
    if (dragIndex >= 0 && dragMoved)
    {
        const int i = dragIndex;
        dragIndex = -1;
        finishEdit (i);
    }
    dragIndex = -1;
    dragMoved = false;
}

void QuickConnect::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = sliderAt (e.position);
    auto* t = modTarget();
    if (i < 0 || t == nullptr)
        return;
    if (ctx.hasRoute (sourceAt (i), t->modDest()))
        ctx.removeRoute (sourceAt (i), t->modDest());
    connected[i] = false;
    amounts[i] = 0.0f;
    dragIndex = -1;
    if (target != nullptr)
        target->repaint();
    repaint (panel);
}

void QuickConnect::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d)
{
    const int i = sliderAt (e.position);
    if (i < 0)
        return;
    if (wheelIndex >= 0 && wheelIndex != i)
        finishEdit (wheelIndex);
    const float delta = (d.isReversed ? -d.deltaY : d.deltaY) * (e.mods.isShiftDown() ? 0.025f : 0.1f);
    wheelIndex = i;
    wheelAt = juce::Time::getMillisecondCounter();
    setAmount (i, amounts[i] + delta, false);
}

} // namespace ui

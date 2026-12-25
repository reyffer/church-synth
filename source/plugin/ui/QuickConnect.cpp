#include "QuickConnect.h"

#include "Theme.h"
#include "dsp/ModMatrix.h"

namespace ui
{
namespace
{
constexpr float kPlus = 18.0f;
constexpr float kPixelsPerUnit = 100.0f; // drag: 1 px = 1 % (Shift: 5x finer)

ModTarget* asTarget (juce::Component* c)
{
    auto* t = dynamic_cast<ModTarget*> (c);
    return t != nullptr && t->modDest() >= 0 ? t : nullptr;
}

const juce::String kMinus = juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92"));

juce::String percent (float a)
{
    const int p = juce::roundToInt (a * 100.0f);
    return (p > 0 ? juce::String ("+") : p < 0 ? kMinus : juce::String()) + juce::String (std::abs (p)) + " %";
}
} // namespace

QuickConnect::QuickConnect (UiContext& c) : ctx (c)
{
    setInterceptsMouseClicks (true, false);
    setAlwaysOnTop (true);
}

ModTarget* QuickConnect::modTarget() const
{
    return asTarget (target.getComponent());
}

juce::String QuickConnect::targetName() const
{
    auto* t = modTarget();
    if (t == nullptr)
        return {};
    auto* d = ctx.def (t->modParamId());
    return d != nullptr ? juce::String (d->name) : t->modParamId();
}

bool QuickConnect::hitTest (int x, int y)
{
    if (target == nullptr)
        return false;
    return plus.expanded (2.0f).contains ((float) x, (float) y) || (connecting && strip.contains (x, y));
}

void QuickConnect::showPlus (juce::Component& t)
{
    if (asTarget (&t) == nullptr || target.getComponent() == &t)
        return;
    if (wheelIndex >= 0)
        finishEdit (wheelIndex);
    wheelIndex = dragIndex = hoverIndex = -1;
    target = &t; // while connecting, the strip now edits this control
    readAmounts();
    layout();
    repaint();
}

void QuickConnect::startConnecting()
{
    if (target == nullptr)
        return;
    connecting = true;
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
    connecting = false;
    dragIndex = hoverIndex = wheelIndex = -1;
    plus = {};
}

void QuickConnect::readAmounts()
{
    auto* t = modTarget();
    if (t == nullptr)
        return;
    juce::String key;
    for (int s = 0; s < kNum; ++s)
    {
        if (s != dragIndex && s != wheelIndex) // being edited: keep what the mouse set
        {
            connected[s] = ctx.hasRoute (s, t->modDest());
            amounts[s] = connected[s] ? ctx.routeAmount (s, t->modDest()) : 0.0f;
        }
        key << (connected[s] ? juce::String (amounts[s], 3) : juce::String ("-")) << ",";
    }
    if (key != lastKey)
    {
        lastKey = key;
        repaint (strip);
    }
}

void QuickConnect::layout()
{
    auto* t = modTarget();
    if (t == nullptr)
        return;
    const auto d = getLocalArea (target.getComponent(), t->modBounds());
    // The "+": just off the control's top-right corner.
    auto np = juce::Rectangle<float> (d.getRight() - kPlus * 0.35f, d.getY() - kPlus * 0.55f, kPlus, kPlus);
    np.setPosition (juce::jlimit (2.0f, (float) getWidth() - kPlus - 2.0f, np.getX()), juce::jlimit (2.0f, (float) getHeight() - kPlus - 2.0f, np.getY()));
    if (np != plus || d != dial)
    {
        repaint();
        plus = np;
        dial = d;
    }
    if (tileBounds)
    {
        strip = {};
        for (int s = 0; s < kNum; ++s)
        {
            tile[s] = tileBounds (s);
            strip = s == 0 ? tile[s] : strip.getUnion (tile[s]);
        }
        banner = juce::Rectangle<int> (0, 0, 440, 18).withCentre ({ strip.getCentreX(), strip.getY() - 11 });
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
    if (connecting)
        readAmounts();
}

int QuickConnect::tileAt (juce::Point<float> p) const
{
    if (connecting)
        for (int s = 0; s < kNum; ++s)
            if (tile[s].contains (p.toInt()))
                return s;
    return -1;
}

void QuickConnect::setAmount (int src, float a)
{
    auto* t = modTarget();
    if (t == nullptr || src < 0)
        return;
    amounts[src] = juce::jlimit (-1.0f, 1.0f, a);
    connected[src] = true;
    ctx.setRouteAmount (src, t->modDest(), amounts[src], false);
    target->repaint();
    repaint (strip);
}

void QuickConnect::finishEdit (int src)
{
    auto* t = modTarget();
    if (t == nullptr || src < 0)
        return;
    if (std::abs (amounts[src]) < 0.005f)
        remove (src);
    else
        ctx.setRouteAmount (src, t->modDest(), amounts[src], true); // one undo step for the whole edit
    target->repaint();
    repaint (strip);
}

void QuickConnect::remove (int src)
{
    auto* t = modTarget();
    if (t != nullptr && ctx.hasRoute (src, t->modDest()))
        ctx.removeRoute (src, t->modDest());
    connected[src] = false;
    amounts[src] = 0.0f;
    if (target != nullptr)
        target->repaint();
    repaint (strip);
}

void QuickConnect::setAmountForTest (int src, float amount)
{
    dragIndex = src;
    setAmount (src, amount);
    dragIndex = -1;
    finishEdit (src);
    readAmounts();
}

// ---------------------------------------------------------------------------
void QuickConnect::paint (juce::Graphics& g)
{
    if (modTarget() == nullptr)
        return;
    if (connecting)
    {
        // What is being connected.
        g.setColour (col::accent.withAlpha (0.9f));
        g.drawEllipse (dial.expanded (4.0f), 1.5f);

        g.setColour (col::accent);
        g.fillRoundedRectangle (banner.toFloat(), 9.0f);
        g.setColour (col::bg);
        g.setFont (font (11.5f, true));
        g.drawFittedText (juce::String::fromUTF8 ("Connect to ") + targetName()
                              + juce::String::fromUTF8 ("  \xc2\xb7  drag a source up (+) or down (\xe2\x88\x92)  \xc2\xb7  Esc to finish"),
                          banner.reduced (10, 0), juce::Justification::centred, 1, 0.8f);

        for (int s = 0; s < kNum; ++s)
        {
            const auto r = tile[s].toFloat().reduced (1.0f, 0.0f).withTrimmedTop ((float) kNameH);
            const auto sc = sourceColour (s);
            const bool hot = s == hoverIndex || s == dragIndex, on = connected[s];
            g.setColour (hot ? col::panelHi : col::panel);
            g.fillRect (r);
            // A bar from the middle (0): up = positive, down = negative.
            const auto slot = r.withTrimmedTop (3.0f).withTrimmedBottom (18.0f);
            const float mid = slot.getCentreY(), half = slot.getHeight() * 0.5f;
            const float y = mid - amounts[s] * half;
            const auto bar = slot.reduced (r.getWidth() * 0.22f, 0.0f);
            g.setColour (col::panelLo);
            g.fillRoundedRectangle (bar, 3.0f);
            if (on)
            {
                g.setColour (sc.withAlpha (0.85f));
                g.fillRect (bar.withTop (juce::jmin (y, mid)).withBottom (juce::jmax (y, mid)));
                g.fillRoundedRectangle (juce::Rectangle<float> (bar.getX() - 3.0f, y - 1.5f, bar.getWidth() + 6.0f, 3.0f), 1.5f);
            }
            g.setColour (hot ? sc : col::textFaint);
            g.drawHorizontalLine ((int) mid, bar.getX() - 4.0f, bar.getRight() + 4.0f);
            // + and - at the ends of a tile under the mouse.
            if (hot && ! on)
            {
                g.setFont (font (12.0f, true));
                g.drawText ("+", bar.withHeight (12.0f), juce::Justification::centred);
                g.drawText (kMinus, bar.withTop (bar.getBottom() - 12.0f), juce::Justification::centred);
            }
            g.setFont (font (10.5f, on));
            g.setColour (on ? sc : col::textFaint);
            g.drawText (on ? percent (amounts[s]) : juce::String ("0"), r.withTop (r.getBottom() - 16.0f), juce::Justification::centred);
            if (on || hot)
            {
                g.setColour (sc.withAlpha (on ? 0.9f : 0.5f));
                g.drawRect (tile[s].toFloat().reduced (1.0f, 0.0f), 1.0f);
            }
        }
    }
    // The "+" (lit while connecting).
    const bool lit = connecting || hoverPlus;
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

void QuickConnect::mouseMove (const juce::MouseEvent& e)
{
    const bool hp = plus.expanded (2.0f).contains (e.position);
    const int hi = hp ? -1 : tileAt (e.position);
    if (hp != hoverPlus || hi != hoverIndex)
    {
        hoverPlus = hp;
        hoverIndex = hi;
        repaint();
    }
    setMouseCursor (hp ? juce::MouseCursor::PointingHandCursor : hi >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}

void QuickConnect::mouseExit (const juce::MouseEvent&)
{
    if (hoverPlus || hoverIndex >= 0)
    {
        hoverPlus = false;
        hoverIndex = -1;
        repaint();
    }
}

void QuickConnect::mouseDown (const juce::MouseEvent& e)
{
    if (plus.expanded (2.0f).contains (e.position))
    {
        if (connecting)
        {
            connecting = false; // the "+" stays, ready to start again
            repaint();
        }
        else
            startConnecting();
        return;
    }
    dragIndex = tileAt (e.position);
    dragMoved = false;
    if (dragIndex >= 0)
        dragStart = amounts[dragIndex];
}

void QuickConnect::mouseDrag (const juce::MouseEvent& e)
{
    if (dragIndex < 0 || (! dragMoved && std::abs (e.getDistanceFromDragStartY()) < 3))
        return;
    dragMoved = true;
    const float scale = kPixelsPerUnit * (e.mods.isShiftDown() ? 5.0f : 1.0f);
    const float a = juce::jlimit (-1.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / scale);
    if (std::abs (a - amounts[dragIndex]) > 1.0e-5f || ! connected[dragIndex])
        setAmount (dragIndex, a);
}

void QuickConnect::mouseUp (const juce::MouseEvent&)
{
    const int s = dragIndex;
    dragIndex = -1;
    if (s >= 0 && dragMoved)
        finishEdit (s);
    else if (s >= 0 && onSourceClicked)
        onSourceClicked (s); // a click: show that source's own controls
    dragMoved = false;
}

void QuickConnect::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (const int s = tileAt (e.position); s >= 0)
        remove (s);
    dragIndex = -1;
}

void QuickConnect::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d)
{
    const int s = tileAt (e.position);
    if (s < 0)
        return;
    if (wheelIndex >= 0 && wheelIndex != s)
        finishEdit (wheelIndex);
    const float delta = (d.isReversed ? -d.deltaY : d.deltaY) * (e.mods.isShiftDown() ? 0.025f : 0.1f);
    wheelIndex = s;
    wheelAt = juce::Time::getMillisecondCounter();
    setAmount (s, amounts[s] + delta);
}

} // namespace ui

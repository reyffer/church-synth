#include "PluginEditor.h"
#include "ui/QuickConnect.h"
#include "ui/ModWheels.h"
#include "ui/Help.h"
#include "ui/GeneratorPanel.h"
#include "ui/UpdatePanel.h"
#include "PresetManager.h"

#include <functional>
#include <map>
#include <set>

namespace
{

// Combo item IDs are index + 1 (0 means "nothing selected" in JUCE).
void fillSources (juce::ComboBox& box, bool withNone)
{
    if (withNone)
        box.addItem ("None", 1);
    for (int s = 0; s < cs::NumModSources; ++s)
        box.addItem (cs::modSourceName (s), s + 2);
}

void fillDestinations (juce::ComboBox& box)
{
    const auto& dests = cs::modDestinations();
    juce::String lastGroup;
    for (size_t i = 0; i < dests.size(); ++i)
    {
        // Group by the first two words ("Engine 1", "Filter 2", "LFO 3" ...).
        const juce::String name (dests[i].name);
        const auto group = name.upToFirstOccurrenceOf (" ", false, false) + " "
                           + name.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" ", false, false);
        if (group != lastGroup)
        {
            box.addSectionHeading (group);
            lastGroup = group;
        }
        box.addItem (name, (int) i + 1);
    }
}
} // namespace

// ---------------------------------------------------------------------------
RouteRow::RouteRow (std::function<void()> onChange, std::function<void()> onRemove)
{
    fillSources (source, false);
    fillDestinations (dest);
    fillSources (sidechain, true);
    sidechain.setTooltip ("Sidechain: a second source that scales this route (e.g. Mod Wheel scales an LFO).");

    for (auto* s : { &amount, &scAmount })
    {
        s->setSliderStyle (juce::Slider::LinearBar);
        s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 50, 20);
        s->setNumDecimalPlacesToDisplay (2);
    }
    amount.setRange (-1.0, 1.0, 0.001);
    amount.setDoubleClickReturnValue (true, 0.0);
    amount.setTooltip ("Amount: fraction of the destination's full range (negative = inverted).");
    scAmount.setRange (0.0, 1.0, 0.001);
    scAmount.setValue (1.0, juce::dontSendNotification);
    scAmount.setTooltip ("How strongly the sidechain scales this route.");

    source.onChange = dest.onChange = sidechain.onChange = onChange;
    amount.onValueChange = scAmount.onValueChange = onChange;
    remove.onClick = std::move (onRemove);

    for (auto* c : std::initializer_list<juce::Component*> { &source, &dest, &amount, &sidechain, &scAmount, &remove })
        addAndMakeVisible (c);
}

void RouteRow::set (const cs::ModRoute& r)
{
    source.setSelectedId (r.source + 2, juce::dontSendNotification);
    dest.setSelectedId (r.dest + 1, juce::dontSendNotification);
    sidechain.setSelectedId (r.sidechain < 0 ? 1 : r.sidechain + 2, juce::dontSendNotification);
    amount.setValue (r.amount, juce::dontSendNotification);
    scAmount.setValue (r.scAmount, juce::dontSendNotification);
}

cs::ModRoute RouteRow::get() const
{
    cs::ModRoute r;
    r.source = source.getSelectedId() - 2;
    r.dest = dest.getSelectedId() - 1;
    r.sidechain = sidechain.getSelectedId() <= 1 ? -1 : sidechain.getSelectedId() - 2;
    r.amount = (float) amount.getValue();
    r.scAmount = (float) scAmount.getValue();
    return r;
}

void RouteRow::resized()
{
    auto b = getLocalBounds().reduced (2);
    remove.setBounds (b.removeFromRight (28));
    b.removeFromRight (4);
    const int w = b.getWidth();
    source.setBounds (b.removeFromLeft (w * 18 / 100));
    b.removeFromLeft (4);
    dest.setBounds (b.removeFromLeft (w * 30 / 100));
    b.removeFromLeft (4);
    amount.setBounds (b.removeFromLeft (w * 18 / 100));
    b.removeFromLeft (8);
    sidechain.setBounds (b.removeFromLeft (w * 16 / 100));
    b.removeFromLeft (4);
    scAmount.setBounds (b);
}

// ---------------------------------------------------------------------------
RoutePanel::RoutePanel (ChurchSynthProcessor& p) : proc (p)
{
    help.setText ("Source  ->  Destination   |   Amount   |   Sidechain   |   SC amount", juce::dontSendNotification);
    help.setColour (juce::Label::textColourId, juce::Colours::grey);
    add.onClick = [this] {
        if (rows.size() >= (size_t) cs::kMaxRoutes)
            return;
        auto r = proc.getRoutes();
        cs::ModRoute nr;
        nr.source = cs::SrcLfo1;
        nr.dest = cs::findModDest ("f1_cutoff");
        nr.amount = 0.2f;
        r.routes[r.count++] = nr;
        proc.setRoutes (r);
        reload();
    };
    addAndMakeVisible (add);
    addAndMakeVisible (help);
    viewport.setViewedComponent (&list, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);
    reload();
}

void RoutePanel::reload()
{
    rows.clear();
    const auto r = proc.getRoutes();
    for (int i = 0; i < r.count; ++i)
    {
        // The list is rebuilt after every removal, so the captured index stays valid.
        rows.push_back (std::make_unique<RouteRow> ([this] { push(); },
                                                     [this, i] {
                                                         juce::MessageManager::callAsync ([this, i] {
                                                             cs::ModRouting out;
                                                             for (size_t k = 0; k < rows.size(); ++k)
                                                                 if ((int) k != i)
                                                                     out.routes[out.count++] = rows[k]->get();
                                                             proc.setRoutes (out);
                                                             reload();
                                                         });
                                                     }));
        rows.back()->set (r.routes[i]);
        list.addAndMakeVisible (rows.back().get());
    }
    layoutRows();
    repaint();
}

void RoutePanel::push()
{
    cs::ModRouting out;
    for (auto& row : rows)
        if (out.count < cs::kMaxRoutes)
            out.routes[out.count++] = row->get();
    proc.setRoutes (out);
}

void RoutePanel::layoutRows()
{
    const int w = juce::jmax (100, viewport.getWidth() - viewport.getScrollBarThickness());
    list.setSize (w, (int) rows.size() * 30 + 4);
    for (size_t i = 0; i < rows.size(); ++i)
        rows[i]->setBounds (0, (int) i * 30, w, 30);
}

void RoutePanel::paint (juce::Graphics& g)
{
    if (rows.empty())
    {
        g.setColour (juce::Colours::grey);
        g.drawFittedText ("No modulation yet. Click \"+ Add route\" (default: LFO 1 -> Filter 1 Cutoff), then pick a source, "
                          "a destination and an amount. Up to 64 routes.",
                          getLocalBounds().reduced (24).withTrimmedTop (60), juce::Justification::centredTop, 4);
    }
}

void RoutePanel::resized()
{
    auto b = getLocalBounds().reduced (8);
    auto top = b.removeFromTop (28);
    add.setBounds (top.removeFromLeft (130));
    top.removeFromLeft (12);
    help.setBounds (top);
    b.removeFromTop (6);
    viewport.setBounds (b);
    layoutRows();
}

// ===========================================================================
// Editor: Pigments-style layout at 1280 x 800, scaled to the window.
// ===========================================================================
namespace
{
constexpr int kW = 1280, kH = 800;
int openEditors = 0; // message thread only

float loadScale()
{
    return (float) juce::jlimit (0.6, 2.0, ui::uiSetting ("uiScale", 1.0));
}

void saveScale (float s)
{
    ui::setUiSetting ("uiScale", s);
}

// Main menu > Appearance: background / text brightness and accent saturation, live.
// Shared by every Church Synth window and remembered.
class AppearancePanel final : public juce::Component
{
public:
    std::function<void (const ui::Appearance&)> onChange;
    std::function<void()> onClose;

    AppearancePanel()
    {
        const char* tips[3] = { "Background brightness: darker or lighter panels",
                                "Text brightness: dimmer or brighter labels and values",
                                "Accent saturation: calmer or more vivid colours (values, sources, highlights)" };
        for (int i = 0; i < 3; ++i)
        {
            auto& sl = sliders[i];
            sl.setSliderStyle (juce::Slider::LinearHorizontal);
            sl.setRange (-100.0, 100.0, 1.0);
            sl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 20);
            sl.setTextValueSuffix (" %");
            sl.setDoubleClickReturnValue (true, 0.0);
            sl.setTooltip (tips[i]);
            sl.onValueChange = [this] { if (! loading && onChange) onChange (value()); };
            sl.onDragEnd = [this] { ui::saveAppearance (value()); };
            addAndMakeVisible (sl);
        }
        reset.onClick = [this] {
            set ({});
            if (onChange)
                onChange ({});
            ui::saveAppearance ({});
        };
        done.onClick = [this] { close(); };
        addAndMakeVisible (reset);
        addAndMakeVisible (done);
    }

    void set (const ui::Appearance& a)
    {
        loading = true;
        sliders[0].setValue (std::round (a.background * 100.0f), juce::dontSendNotification);
        sliders[1].setValue (std::round (a.text * 100.0f), juce::dontSendNotification);
        sliders[2].setValue (std::round (a.accent * 100.0f), juce::dontSendNotification);
        loading = false;
    }

    ui::Appearance value() const
    {
        return { (float) sliders[0].getValue() / 100.0f, (float) sliders[1].getValue() / 100.0f, (float) sliders[2].getValue() / 100.0f };
    }

    void close()
    {
        ui::saveAppearance (value());
        setVisible (false);
        if (onClose)
            onClose();
    }

    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (420, 214); }

    void resized() override
    {
        auto b = box().reduced (18, 0);
        b.removeFromTop (44);
        for (auto& sl : sliders)
        {
            auto row = b.removeFromTop (38);
            row.removeFromLeft (150);
            sl.setBounds (row.reduced (0, 8));
        }
        auto bottom = box().reduced (18, 14).removeFromBottom (26);
        done.setBounds (bottom.removeFromRight (80));
        bottom.removeFromRight (8);
        reset.setBounds (bottom.removeFromRight (80));
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.45f));
        const auto b = box().toFloat();
        g.setColour (ui::col::panelHi);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (ui::col::border);
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);
        ui::drawSectionTitle (g, box().reduced (18, 0).removeFromTop (36), "Appearance", ui::col::gold);
        const char* names[3] = { "Background brightness", "Text brightness", "Accent saturation" };
        g.setFont (ui::font (12.0f));
        g.setColour (ui::col::text);
        auto rows = box().reduced (18, 0);
        rows.removeFromTop (44);
        for (auto* n : names)
            g.drawText (n, rows.removeFromTop (38).removeFromLeft (150), juce::Justification::centredLeft);
        g.setColour (ui::col::textFaint);
        g.setFont (ui::font (10.5f));
        g.drawText ("Double-click a slider for 0 %. Applies to every window.",
                    box().reduced (18, 14).removeFromBottom (26).withTrimmedRight (176), juce::Justification::centredLeft, true);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! box().contains (e.getPosition()))
            close();
    }

private:
    juce::Slider sliders[3];
    juce::TextButton reset { "Reset" }, done { "Done" };
    bool loading = false;
};
} // namespace

// Mod section helpers drawn over the whole editor (never takes the mouse): faded lines
// from the selected source's tile to every knob it modulates on screen, and "+n" badges
// on the tabs / pages that hide more of its targets.
struct ModLinks
{
    int src = -1;
    std::vector<std::pair<juce::Point<float>, juce::Rectangle<float>>> lines; // from, knob dial
    std::vector<std::pair<juce::Rectangle<float>, int>> badges;              // tab / button, count
    juce::String key; // changes when anything drawn changes
};

class ModLinksOverlay final : public juce::Component
{
public:
    ModLinksOverlay() { setInterceptsMouseClicks (false, false); }
    ModLinks links;
    void paint (juce::Graphics& g) override
    {
        if (links.src < 0)
            return;
        const auto c = ui::sourceColour (links.src);
        for (const auto& [from, dial] : links.lines)
        {
            const auto to = dial.getCentre();
            const float dy = (to.y - from.y) * 0.5f;
            juce::Path p;
            p.startNewSubPath (from);
            p.cubicTo (from.x, from.y + dy, to.x, to.y - dy, to.x, to.y);
            g.setColour (c.withAlpha (0.4f));
            g.strokePath (p, juce::PathStrokeType (1.6f));
            g.setColour (c.withAlpha (0.85f));
            g.drawEllipse (dial.expanded (2.0f), 1.6f);
        }
        for (const auto& [r, n] : links.badges)
        {
            const juce::String t = "+" + juce::String (n);
            const auto b = juce::Rectangle<float> (r.getRight() - 22.0f, r.getY() - 5.0f, 20.0f, 13.0f);
            g.setColour (c);
            g.fillRoundedRectangle (b, 6.0f);
            g.setColour (ui::col::bg);
            g.setFont (ui::font (10.0f, true));
            g.drawText (t, b, juce::Justification::centred);
        }
    }
};

class ChurchSynthEditor::Root final : public juce::Component
{
public:
    explicit Root (ui::UiContext& c)
        : ctx (c), top (c), synth (c), fx (c), seq (c), strip (c), tabs (c), footer (c), browser (c), wheels (c), quick (c), generator (c)
    {
        for (auto* comp : std::initializer_list<juce::Component*> { &top, &synth, &fx, &seq, &strip, &tabs, &footer })
            addAndMakeVisible (comp);
        addChildComponent (generator);
        addChildComponent (browser);
        addAndMakeVisible (linkOverlay);
        addAndMakeVisible (wheels);
        addAndMakeVisible (quick);
        addChildComponent (appearance);
        addChildComponent (updates);
        updates.onClose = [this] { showUpdates (false); };
        appearance.onChange = [this] (const ui::Appearance& a) { ui::applyAppearance (a, this); };
        appearance.onClose = [this] { repaint(); };
        quick.blocked = [this] {
            auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor (this);
            return browser.isVisible() || appearance.isVisible() || ctx.draggingSource >= 0 || (dnd != nullptr && dnd->isDragAndDropActive());
        };
        quick.tileBounds = [this] (int src) { return getLocalArea (&strip, strip.tileBounds (src)); };
        quick.onSourceClicked = [this] (int src) { showGenerator (false); tabs.showTabForSource (src); };
        wheels.tileBounds = [this] (int s) { return getLocalArea (&strip, strip.tileBounds (s)).toFloat(); };
        wheels.blocked = [this] {
            auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor (this);
            return browser.isVisible() || appearance.isVisible() || ctx.draggingSource >= 0 || quick.isConnecting() || (dnd != nullptr && dnd->isDragAndDropActive());
        };
        ctx.openWheels = [this] (juce::Component& target, int src) { wheels.open (target, src); };
        fx.setVisible (false);
        seq.setVisible (false);
        top.onPage = [this] (ui::Page p) { showPage (p); };
        top.onBrowser = [this] { showBrowser (! browser.isVisible()); };
        top.onPrev = [this] { browser.step (-1); };
        top.onNext = [this] { browser.step (1); };
        top.onSave = [this] { browser.saveOver(); };
        top.onGenerate = [this] { showGenerator (! generator.isVisible() || browser.isVisible()); };
        generator.onClose = [this] { showGenerator (false); };
        generator.onSave = [this] { browser.saveOver(); };
        browser.onClose = [this] { showBrowser (false); };
        strip.onSourceClicked = [this] (int s) { showGenerator (false); tabs.showTabForSource (s); };
        footer.onRoutes = [this] { showRoutes(); };
        addMouseListener (this, true); // see every click (to close the mod wheels / links)
        setSize (kW, kH);
    }

    // Help bar: describe the control under the mouse.
    void mouseMove (const juce::MouseEvent& e) override { updateHelp (e.eventComponent); }
    void mouseExit (const juce::MouseEvent& e) override
    {
        if (e.eventComponent == this)
            footer.setHelp ({});
    }
    juce::String lastHelpId, lastHelpText;
    uint32_t lastHelpEdit = 0;
    void updateHelp (juce::Component* c)
    {
        juce::String text;
        if (c == &wheels)
            text = "Mod wheels: hover one to see the range it sweeps; drag it up/down to change the amount (Shift = fine), "
                   "double-click to remove, right-click for more";
        if (c == &quick)
            text = quick.isConnecting() ? "Quick connect: drag a source up for a positive amount, down for a negative one (Shift = fine). "
                                          "Back to 0 or double-click removes it. Click another knob to connect that one. Esc or the + ends it"
                                        : "Quick connect: click the +, then drag any source in the strip below up or down to connect it to this control";
        for (; c != nullptr && c != this && c != &wheels && c != &quick; c = c->getParentComponent())
        {
            const auto id = c->getProperties()["paramId"].toString();
            if (id.isNotEmpty())
            {
                if (id != lastHelpId || ctx.lastEdit != lastHelpEdit) // the regex lookup only when it changes
                {
                    lastHelpId = id;
                    lastHelpEdit = ctx.lastEdit;
                    lastHelpText = ui::paramHelp (ctx, id);
                }
                text = lastHelpText;
                break;
            }
            if (auto* tc = dynamic_cast<juce::TooltipClient*> (c))
                if (const auto tip = tc->getTooltip(); tip.isNotEmpty())
                {
                    text = tip;
                    break;
                }
        }
        footer.setHelp (text);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        // A knob click lights up the sources modulating it; anything else clears that.
        // A click outside the mod wheels closes them (a click on their knob keeps them).
        if (e.eventComponent == &wheels || e.eventComponent == &quick || appearance.isParentOf (e.eventComponent) || e.eventComponent == &appearance
            || updates.isParentOf (e.eventComponent) || e.eventComponent == &updates)
            return;
        ui::ModTarget* target = nullptr;
        juce::Component* targetComp = nullptr;
        bool inStrip = false, onWheelTarget = false;
        for (auto* c = e.eventComponent; c != nullptr && c != this; c = c->getParentComponent())
        {
            if (target == nullptr)
                if (auto* t = dynamic_cast<ui::ModTarget*> (c); t != nullptr && t->modDest() >= 0)
                {
                    target = t;
                    targetComp = c;
                }
            inStrip = inStrip || c == &strip;
            onWheelTarget = onWheelTarget || c == wheels.getTarget();
        }
        if (wheels.isOpen() && ! onWheelTarget)
            wheels.dismiss();
        // Quick connect: a "+" beside the clicked control (another click elsewhere hides it).
        if (targetComp != nullptr && ! e.mods.isPopupMenu())
            quick.showPlus (*targetComp);
        else if (targetComp != quick.getTarget() || targetComp == nullptr)
            quick.hide();
        ctx.focusDest (target != nullptr ? target->modDest() : -1);
        // Showing a source's links: a click on empty space (not a control or the strip) ends it.
        if (ctx.selectedSource < 0 || target != nullptr || inStrip)
            return;
        ctx.clearSource();
    }

    // --- Mod links (see ModLinksOverlay) ---------------------------------------------
    ModLinks computeLinks()
    {
        ModLinks L;
        const int src = ctx.selectedSource;
        if (src < 0 || browser.isVisible())
            return L;
        L.src = src;
        const auto tile = getLocalArea (&strip, strip.tileBounds (src)).toFloat();
        std::set<int> shown;
        std::function<void (juce::Component&)> walk = [&] (juce::Component& comp) {
            for (auto* ch : comp.getChildren())
            {
                if (ch == &browser || ch == &linkOverlay || ! ch->isVisible())
                    continue;
                if (ch == &wheels)
                    continue;
                if (auto* k = dynamic_cast<ui::ModTarget*> (ch))
                {
                    if (k->modDest() >= 0 && ui::visibleInEditor (*ch) && ctx.hasRoute (src, k->modDest()))
                    {
                        const auto dial = getLocalArea (ch, k->modBounds());
                        const juce::Point<float> from (tile.getCentreX(), dial.getCentreY() < tile.getY() ? tile.getY() : tile.getBottom());
                        L.lines.push_back ({ from, dial });
                        shown.insert (k->modDest());
                    }
                    continue;
                }
                walk (*ch);
            }
        };
        walk (*this);
        // Targets not on screen: count them on the tab or page button that shows them.
        std::map<juce::String, std::pair<juce::Rectangle<float>, int>> badge;
        auto addBadge = [&] (const juce::String& where, juce::Rectangle<int> r) {
            auto& b = badge[where];
            b.first = r.toFloat();
            ++b.second;
        };
        const auto& dests = cs::modDestinations();
        const auto& routes = ctx.routes();
        std::set<int> counted;
        for (int i = 0; i < routes.count; ++i)
        {
            const int d = routes.routes[i].dest;
            if (routes.routes[i].source != src || d < 0 || d >= (int) dests.size() || shown.count (d) > 0 || ! counted.insert (d).second)
                continue;
            const juce::String id (dests[(size_t) d].id);
            const auto onTop = [this] (ui::Page p) { return getLocalArea (&top, top.pageButtonBounds (p)); };
            if (id.startsWith ("fx_"))
            {
                if (top.page != ui::Page::Fx)
                    addBadge ("fx", onTop (ui::Page::Fx));
            }
            else if (id.startsWith ("seq_"))
            {
                if (top.page != ui::Page::Seq)
                    addBadge ("seq", onTop (ui::Page::Seq));
            }
            else if (const int t = id.startsWith ("env") ? 1 : id.startsWith ("lfo") ? 2 : id.startsWith ("func") ? 3
                                 : id.startsWith ("rand") ? 4 : id.startsWith ("comb") ? 5 : -1; t >= 0)
            {
                if (tabs.currentTab() != t)
                    addBadge ("tab" + juce::String (t), getLocalArea (&tabs, tabs.tabBounds (t)));
            }
            else if (top.page != ui::Page::Synth)
                addBadge ("synth", onTop (ui::Page::Synth));
            else if (const int e = id.startsWith ("e1_") ? 0 : id.startsWith ("e2_") ? 1 : id.startsWith ("u_") ? 2 : -1;
                     e >= 0 && synth.engineTab() != e)
                addBadge ("eng" + juce::String (e), getLocalArea (&synth, synth.engineTabBounds (e)));
        }
        for (const auto& [where, b] : badge)
            L.badges.push_back (b);
        L.key << src << ":";
        for (const auto& [from, dial] : L.lines)
            L.key << (int) dial.getX() << "," << (int) dial.getY() << ";";
        for (const auto& [r, n] : L.badges)
            L.key << (int) r.getX() << "," << (int) r.getY() << "x" << n << ";";
        return L;
    }

    void updateLinks()
    {
        auto L = computeLinks();
        if (L.key != linkOverlay.links.key)
        {
            linkOverlay.links = std::move (L);
            linkOverlay.repaint();
        }
    }

    void resized() override
    {
        top.setBounds (0, 0, kW, 44);
        for (auto* page : std::initializer_list<juce::Component*> { &synth, &fx, &seq })
            page->setBounds (2, 48, kW - 4, 340);
        strip.setBounds (2, 392, kW - 4, 104);
        tabs.setBounds (2, 500, kW - 4, 270);
        footer.setBounds (0, kH - 28, kW, 28);
        generator.setBounds (2, 500, 1060, 270); // over the mod tabs; the macros stay visible
        browser.setBounds (0, 44, kW, kH - 44 - 28);
        linkOverlay.setBounds (getLocalBounds());
        wheels.setBounds (getLocalBounds());
        quick.setBounds (getLocalBounds());
        appearance.setBounds (getLocalBounds());
        updates.setBounds (getLocalBounds());
    }

    void paint (juce::Graphics& g) override { g.fillAll (ui::col::bg); }

    void showPage (ui::Page p)
    {
        top.page = p;
        synth.setVisible (p == ui::Page::Synth);
        fx.setVisible (p == ui::Page::Fx);
        seq.setVisible (p == ui::Page::Seq);
        showBrowser (false);
        refreshAll();
    }

    void showBrowser (bool show)
    {
        browser.setVisible (show);
        top.browserOpen = show;
        if (show)
        {
            browser.refresh();
            browser.toFront (true);
            wheels.close();
            wheels.toFront (false);
            quick.hide();
            quick.toFront (false);
            browser.grabKeyboardFocus();
            updateLinks();
        }
        top.refresh();
    }

    void showGenerator (bool show)
    {
        if (show)
        {
            if (browser.isVisible())
                showBrowser (false);
            ctx.clearSource(); // its connection lines would point behind the panel
        }
        generator.setVisible (show);
        top.generatorOpen = show;
        top.refresh();
    }

    // Main menu > Check for updates / Download preset pack. The panel is the only thing that starts either.
    void showUpdates (bool show, update::Updater::Job job = update::Updater::Job::None)
    {
        updates.setVisible (show);
        if (show)
        {
            updates.toFront (true);
            updates.start (job);
        }
        else if (browser.isVisible())
            browser.refresh(); // new presets
    }

    void showAppearance()
    {
        appearance.set (ui::currentAppearance());
        appearance.setVisible (true);
        appearance.toFront (true);
    }

    void showRoutes()
    {
        auto panel = std::make_unique<RoutePanel> (ctx.proc);
        panel->setSize (760, 420);
        juce::CallOutBox::launchAsynchronously (std::move (panel), footer.getScreenBounds().withWidth (200).translated (500, 0), nullptr);
    }

    void refreshAll()
    {
        ctx.refreshRoutes();
        if (synth.isVisible()) synth.refreshView();
        if (fx.isVisible()) fx.refreshView();
        if (seq.isVisible()) seq.refreshView();
        tabs.refreshView();
        top.refresh();
        footer.refresh();
        generator.refresh();
        if (browser.isVisible())
            browser.repaint();
    }

    void tick (bool slow)
    {
        if (! browser.isVisible())
            ctx.liveTick(); // knob arcs / filter curves follow their modulation
        updateLinks();
        quick.tick();
        wheels.tick();
        top.tickMeter();
        strip.tick();
        tabs.tick();
        if (seq.isVisible())
            seq.tick();
        if (slow)
            footer.refresh();
    }

    ui::UiContext& ctx;
    ui::TopBar top;
    ui::SynthPage synth;
    ui::FxPage fx;
    ui::SeqPage seq;
    ui::ModStrip strip;
    ui::ModTabs tabs;
    ui::Footer footer;
    ui::PresetBrowser browser;
    ModLinksOverlay linkOverlay;
    ui::ModWheels wheels;
    ui::QuickConnect quick;
    ui::GeneratorPanel generator;
    AppearancePanel appearance;
    ui::UpdatePanel updates;
};

ChurchSynthEditor::ChurchSynthEditor (ChurchSynthProcessor& p) : AudioProcessorEditor (p), proc (p), ctx (p)
{
    ++openEditors;
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf.get()); // menus and dialogs too
    setLookAndFeel (&lnf.get());
    if (openEditors == 1) // the first window: the saved appearance (later ones share the palette)
        ui::applyAppearance (ui::savedAppearance());
    root = std::make_unique<Root> (ctx);
    addAndMakeVisible (*root);
    root->top.onMenu = [this] { showMenu(); };
    tooltips = std::make_unique<juce::TooltipWindow> (this, 700);

    const float scale = loadScale();
    setResizable (true, true);
    if (auto* c = getConstrainer())
    {
        c->setFixedAspectRatio ((double) kW / kH);
        c->setSizeLimits (kW * 6 / 10, kH * 6 / 10, kW * 2, kH * 2);
    }
    setSize (juce::roundToInt (kW * scale), juce::roundToInt (kH * scale));
    proc.setEditorOpen (true);
    setWantsKeyboardFocus (true);
    lastEdit = proc.getEditCounter();
    root->refreshAll();
    startTimerHz (30);
}

ChurchSynthEditor::~ChurchSynthEditor()
{
    stopTimer();
    proc.setEditorOpen (false);
    proc.cancelMidiLearn();
    tooltips.reset();
    root.reset();
    setLookAndFeel (nullptr);
    if (--openEditors == 0) // last editor: stop using our look before it goes away
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

void ChurchSynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::col::bg);
}

void ChurchSynthEditor::resized()
{
    const float scale = (float) getWidth() / (float) kW;
    root->setTransform (juce::AffineTransform::scale (scale));
    root->setBounds (0, 0, kW, kH);
    saveTimer = 30; // save the size once resizing settles
}

void ChurchSynthEditor::timerCallback()
{
    ++ticks;
    const auto edit = proc.getEditCounter();
    // Sound changed (parameter edit, preset, undo...): refresh the visible views at ~15 Hz.
    if (edit != lastEdit || ticks % 2 == 0)
    {
        if (edit != lastEdit || ticks % 6 == 0)
            root->refreshAll();
        lastEdit = edit;
    }
    root->tick (ticks % 6 == 0);
    if (saveTimer > 0 && --saveTimer == 0)
        saveScale ((float) getWidth() / (float) kW);
}

bool ChurchSynthEditor::keyPressed (const juce::KeyPress& k)
{
    const auto cmd = juce::ModifierKeys::commandModifier;
    if (k == juce::KeyPress ('z', cmd, 0))
    {
        proc.undo();
        return true;
    }
    if (k == juce::KeyPress ('z', cmd | juce::ModifierKeys::shiftModifier, 0) || k == juce::KeyPress ('y', cmd, 0))
    {
        proc.redo();
        return true;
    }
    if (k == juce::KeyPress::escapeKey && root->updates.isVisible())
    {
        root->showUpdates (false);
        return true;
    }
    if (k == juce::KeyPress::escapeKey && root->appearance.isVisible())
    {
        root->appearance.close();
        return true;
    }
    if (k == juce::KeyPress::escapeKey && root->quick.isPlusShown())
    {
        root->quick.hide();
        return true;
    }
    if (k == juce::KeyPress::escapeKey && root->generator.isVisible() && ! root->browser.isVisible() && ! root->wheels.isOpen())
    {
        root->showGenerator (false);
        return true;
    }
    if (k == juce::KeyPress::escapeKey && root->wheels.isOpen())
    {
        root->wheels.dismiss();
        return true;
    }
    if (k == juce::KeyPress::escapeKey && ctx.selectedSource >= 0)
    {
        ctx.clearSource();
        return true;
    }
    return false;
}

void ChurchSynthEditor::tickForTest()
{
    timerCallback();
    std::function<void (juce::Component&)> walk = [&walk] (juce::Component& c) {
        for (auto* ch : c.getChildren())
        {
            if (auto* led = dynamic_cast<ui::SoundLed*> (ch))
                led->poll();
            walk (*ch);
        }
    };
    walk (*this);
}

void ChurchSynthEditor::selectModSource (int source, int focusedDest)
{
    if (source < 0)
        ctx.clearSource();
    else if (ctx.selectedSource != source)
        ctx.selectSource (source);
    ctx.focusDest (focusedDest);
}

void ChurchSynthEditor::dragOperationStarted (const juce::DragAndDropTarget::SourceDetails& d)
{
    const auto s = d.description.toString();
    if (s.startsWith ("modsrc:"))
    {
        root->wheels.close();
        ctx.setDraggingSource (s.fromFirstOccurrenceOf ("modsrc:", false, false).getIntValue());
    }
}

void ChurchSynthEditor::dragOperationEnded (const juce::DragAndDropTarget::SourceDetails&)
{
    ctx.setDraggingSource (-1);
}

void ChurchSynthEditor::setDraggingSourceForTest (int src)
{
    ctx.draggingSource = src;
    root->repaint();
}

namespace
{
juce::Component* findTarget (juce::Component& root, const juce::String& paramId)
{
    juce::Component* found = nullptr;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        for (auto* ch : c.getChildren())
        {
            if (found != nullptr)
                return;
            if (auto* t = dynamic_cast<ui::ModTarget*> (ch); t != nullptr && t->modParamId() == paramId && ui::visibleInEditor (*ch))
                found = ch;
            else
                walk (*ch);
        }
    };
    walk (root);
    return found;
}
} // namespace

bool ChurchSynthEditor::quickConnectForTest (const juce::String& paramId, bool openPanel)
{
    auto* found = findTarget (*root, paramId);
    if (found == nullptr)
    {
        root->quick.hide();
        return false;
    }
    root->quick.showPlus (*found);
    if (openPanel)
        root->quick.startConnecting();
    root->quick.tick();
    return true;
}

void ChurchSynthEditor::quickConnectSetForTest (int src, float amount)
{
    root->quick.setAmountForTest (src, amount);
}

float ChurchSynthEditor::liveKnobForTest (const juce::String& paramId)
{
    if (auto* k = dynamic_cast<ui::Knob*> (findTarget (*root, paramId)))
        return k->livePosition();
    return -2.0f;
}

bool ChurchSynthEditor::filterLiveForTest (int filter)
{
    bool live = false;
    int n = 0;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        for (auto* ch : c.getChildren())
        {
            if (auto* f = dynamic_cast<ui::FilterDisplay*> (ch); f != nullptr && n++ == filter)
                live = f->isLive();
            walk (*ch);
        }
    };
    walk (*root);
    return live;
}

void ChurchSynthEditor::showUpdatesForTest (const update::Updater::Status* s)
{
    root->showUpdates (s != nullptr);
    if (s != nullptr)
        root->updates.show (*s);
}

bool ChurchSynthEditor::generateForTest (int what, bool variation, int type, int style, uint32_t seed)
{
    root->showGenerator (what >= 0);
    if (what < 0)
        return true;
    root->generator.choose (type, style);
    return root->generator.generate ((gen::What) what, variation, seed);
}

void ChurchSynthEditor::setEnvViewForTest (bool bars)
{
    root->tabs.setEnvBars (bars);
}

void ChurchSynthEditor::setAppearanceForTest (float background, float text, float accent)
{
    const ui::Appearance a { background, text, accent };
    ui::applyAppearance (a, root.get());
    if (std::abs (background) + std::abs (text) + std::abs (accent) < 1.0e-6f)
        root->appearance.setVisible (false);
    else
        root->showAppearance();
}

juce::String ChurchSynthEditor::openModWheelsForTest (const juce::String& paramId, int activeSource)
{
    auto* found = findTarget (*root, paramId);
    if (found == nullptr)
    {
        root->wheels.close();
        return {};
    }
    root->wheels.open (*found, activeSource);
    return root->wheels.rangeTextForTest();
}

bool ChurchSynthEditor::modWheelsMenuForTest (int src, int item)
{
    return root->wheels.menuForTest (src, item);
}

void ChurchSynthEditor::showBrowserView (int bank, const juce::String& folder, bool allTags)
{
    root->showBrowser (true);
    root->browser.setView (bank, folder, allTags);
}

void ChurchSynthEditor::showView (int view, int modTab, int engineTab)
{
    if (view == 3)
        root->showBrowser (true);
    else
        root->showPage (view == 1 ? ui::Page::Fx : view == 2 ? ui::Page::Seq : ui::Page::Synth);
    if (modTab >= 0)
        root->tabs.showTab (modTab);
    if (engineTab >= 0)
    {
        if (view == 1)
            root->fx.selectBus (engineTab); // FX page: the bus
        else
            root->synth.showEngineTab (engineTab);
    }
    root->refreshAll();
    for (int i = 0; i < 8; ++i)
        root->tick (true);
}

void ChurchSynthEditor::showMenu()
{
    juce::PopupMenu m, size;
    m.addItem (1, "Init preset");
    m.addItem (2, "Save preset");
    m.addItem (3, "Save preset as...");
    m.addItem (4, "Preset browser");
    m.addItem (9, "Generator");
    m.addSeparator();
    m.addItem (5, "Mod routes list...");
    m.addItem (6, "Open the Church Synth folder");
    for (int pct : { 70, 85, 100, 115, 130, 150 })
        size.addItem (100 + pct, juce::String (pct) + " %", true, std::abs ((float) getWidth() / kW * 100.0f - (float) pct) < 2.0f);
    m.addSubMenu ("Window size", size);
    m.addItem (8, "Appearance...");
    m.addSeparator();
    m.addItem (10, "Check for updates...");
    m.addItem (11, "Download preset pack...");
    m.addSeparator();
    m.addItem (7, "About Church Synth");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&root->top), [this] (int r) {
        if (r == 1) proc.presets().loadInit();
        else if (r == 2) root->browser.saveOver();
        else if (r == 3) root->browser.saveAs();
        else if (r == 4) root->showBrowser (true);
        else if (r == 9) root->showGenerator (true);
        else if (r == 10) root->showUpdates (true, update::Updater::Job::Check);
        else if (r == 11) root->showUpdates (true, update::Updater::Job::Presets);
        else if (r == 5) root->showRoutes();
        else if (r == 6)
        {
            PresetManager::userPresetFolder().createDirectory();
            PresetManager::rootFolder().startAsProcess();
        }
        else if (r == 7)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Church Synth",
                                                    "Church Synth " JucePlugin_VersionString "\nA lean hybrid synth for live worship.\n\nFont: Inter (SIL Open Font License).");
        else if (r == 8)
            root->showAppearance();
        else if (r > 100)
            setSize (juce::roundToInt (kW * (r - 100) / 100.0f), juce::roundToInt (kH * (r - 100) / 100.0f));
    });
}

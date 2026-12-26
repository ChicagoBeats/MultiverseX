#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "TypeCategories.h"
#include <vector>

// VISUALS browser, set up like the instrument browser: popular categories left
// (dice per category), endless seeded visual list right (400/page), category
// randomizer + endless randomizer, Duo (2 visuals) and 4-Layer modes.
// Entire interface is the visual; master ON/OFF, OFF on load.
struct VisualCat { const char* name; int vfx; int variant; juce::int64 count; };
inline const VisualCat kVisualCats[] = {
    {"Cymatics",VfxChladni,0,4200000000LL},{"Water Ripples",VfxWater,0,3600000000LL},
    {"Fire",VfxFire,0,3100000000LL},{"Elements",VfxEndless,1,5200000000LL},
    {"Space",VfxStarfield,2,4800000000LL},{"Galaxies",VfxGalaxy,0,3900000000LL},
    {"Stars",VfxStarfield,0,3400000000LL},{"Light Speed",VfxStarfield,1,2900000000LL},
    {"Thunder",VfxLightning,0,2700000000LL},{"Electric",VfxLightning,2,2600000000LL},
    {"Plasma",VfxLightning,3,2400000000LL},{"VJ Loops",VfxEndless,0,6800000000LL},
    {"Bars and Waves",VfxMandala,1,2200000000LL},{"Galaxy",VfxGalaxy,3,2100000000LL},
    {"2D Legacy",VfxGradient,0,3300000000LL},{"Aurora",VfxAurora,0,2300000000LL},
    {"Nebula",VfxGalaxy,6,2500000000LL},{"Black Hole",VfxGalaxy,9,2000000000LL},
    {"Kaleidoscope",VfxMandala,0,2800000000LL},{"Matrix",VfxMatrix,0,3000000000LL},
    {"Fireworks",VfxPyro,0,2600000000LL}
};
inline constexpr int kNumVisualCats = (int)(sizeof(kVisualCats)/sizeof(kVisualCats[0]));

class VisualBrowser : public juce::Component
{
    struct Model : juce::ListBoxModel {
        std::function<int()> count; std::function<juce::String(int)> text; std::function<void(int)> pick;
        int getNumRows() override { return count(); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override {
            if (row < 0 || row >= count()) return;
            if (sel) g.fillAll(juce::Colour(0xff7a2bd0));
            g.setColour(juce::Colours::white); g.setFont(15.f);
            g.drawText(text(row), 8, 0, w - 12, h, juce::Justification::centredLeft, true);
        }
        void selectedRowsChanged(int row) override { if (row >= 0 && row < count()) pick(row); }
    };
public:
    explicit VisualBrowser(MultiverseXProcessor& p) : proc(p)
    {
        catModel.count = [] { return kNumVisualCats; };
        catModel.text = [](int r) { return juce::String(kVisualCats[r].name) + "  dice  (" + juce::String(kVisualCats[r].count) + ")"; };
        catModel.pick = [this](int r) { cat = r; page = 0; refill(); roll(cat, 0); };
        listModel.count = [this] { return 400; };
        listModel.text = [this](int r) { return conceptName(cat, page * 400 + r); };
        listModel.pick = [this](int r) { loadConcept(cat, page * 400 + r, 0); };
        cats.setModel(&catModel); list.setModel(&listModel);
        for (auto* l : { &cats, &list }) { l->setRowHeight(24); l->setColour(juce::ListBox::backgroundColourId, juce::Colour(0xe6070a1f)); }
        onOff.onClick = [this] { setVisualsOn(onOff.getToggleState()); };
        diceCat.onClick = [this] { juce::Random r; cat = r.nextInt(kNumVisualCats); cats.selectRow(cat); page = 0; refill(); roll(cat, 0); };
        diceList.onClick = [this] { roll(cat, 0); };
        duoBtn.onClick = [this] { juce::Random r; int a = r.nextInt(kNumVisualCats), b = r.nextInt(kNumVisualCats);
            if (b == a) b = (b + 1) % kNumVisualCats; roll(a, 0); roll(b, 1); info.setText("DUO: " + juce::String(kVisualCats[a].name) + " + " + kVisualCats[b].name, juce::dontSendNotification); };
        layersBtn.onClick = [this] { juce::Random r; for (int i = 0; i < kNumLayers; ++i) roll(r.nextInt(kNumVisualCats), i);
            info.setText("4 LAYERS randomized", juce::dontSendNotification); };
        back400.onClick = [this] { page = juce::jmax<juce::int64>(0, page - 1); refill(); };
        next400.onClick = [this] { ++page; refill(); };
        jump.setTextToShowWhenEmpty("Go to #", juce::Colours::grey);
        jump.onReturnKey = [this] { auto n = jump.getText().getLargeIntValue() - 1; if (n >= 0) { page = n / 400; refill(); list.selectRow((int)(n % 400)); } };
        hide.onClick = [this] { setVisible(false); };
        search.setTextToShowWhenEmpty("Search visuals...", juce::Colours::grey);
        search.onTextChange = [this] { refill(); };
        for (auto* c : std::initializer_list<juce::Component*>{ &onOff,&diceCat,&diceList,&duoBtn,&layersBtn,&back400,&next400,&jump,&hide,&search,&cats,&list,&info })
            addAndMakeVisible(c);
        refill();
    }
    void setVisualsOn(bool on)
    {
        onOff.setToggleState(on, juce::dontSendNotification);
        proc.editSkin([on](SkinData& d) { for (auto& l : d.layers) if (l.type != VfxNone) l.enabled = on; });
    }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xf2070a1f)); }
    void resized() override
    {
        auto r = getLocalBounds().reduced(8);
        auto top = r.removeFromTop(28);
        hide.setBounds(top.removeFromRight(110)); search.setBounds(top.removeFromRight(240).reduced(4,0)); onOff.setBounds(top.removeFromLeft(150));
        r.removeFromTop(6); auto row = r.removeFromTop(28);
        for (auto* c : std::initializer_list<juce::Component*>{ &diceCat,&diceList,&duoBtn,&layersBtn,&back400,&next400,&jump })
            c->setBounds(row.removeFromLeft(148).reduced(2,0));
        info.setBounds(r.removeFromBottom(22)); r.removeFromBottom(6);
        cats.setBounds(r.removeFromLeft(360)); r.removeFromLeft(6); list.setBounds(r);
    }
private:
    juce::String conceptName(int c, juce::int64 idx) const
    {
        static const char* const adj[]={"Velvet","Crystal","Golden","Midnight","Electric","Cosmic","Neon","Astral","Diamond","Dreamy","Royal","Infinite"};
        juce::uint64 s = mvxHash((juce::uint64)(c+7) * 1000003ULL ^ (juce::uint64)idx * 2654435761ULL);
        return juce::String(adj[(int)(mvxUnit(s)*12.f)%12]) + " " + kVisualCats[c].name + " #" + juce::String(idx+1);
    }
    void loadConcept(int c, juce::int64 idx, int layer)
    {
        juce::uint64 s = mvxHash((juce::uint64)(c+7) * 1000003ULL ^ (juce::uint64)idx * 2654435761ULL);
        const float hue = mvxUnit(s), hue2 = mvxUnit(s);
        proc.editSkin([&](SkinData& d) {
            auto& l = d.layers[juce::jlimit(0, kNumLayers-1, layer)];
            l.enabled = true; l.type = kVisualCats[c].vfx;
            l.variant = kVisualCats[c].variant + (int)(mvxUnit(s) * 10.f);
            l.c1 = juce::Colour::fromHSV(hue, 0.85f, 1.f, 1.f);
            l.c2 = juce::Colour::fromHSV(hue2, 0.8f, 0.9f, 1.f);
            l.c3 = juce::Colour::fromHSV(hue, 0.9f, 0.25f, 1.f);
            l.speed = 0.4f + mvxUnit(s) * 1.6f; l.intensity = 0.5f + mvxUnit(s) * 0.5f;
            l.scale = mvxUnit(s); l.density = mvxUnit(s); l.opacity = layer == 0 ? 1.f : 0.65f;
            l.react = 0.4f + mvxUnit(s) * 0.6f;
        });
        onOff.setToggleState(true, juce::dontSendNotification);
        info.setText(conceptName(c, idx), juce::dontSendNotification);
    }
    void roll(int c, int layer) { juce::Random r; loadConcept(c, (juce::int64)(r.nextDouble() * (double)kVisualCats[c].count), layer); }
    void refill() { list.deselectAllRows(); list.updateContent(); list.repaint();
        info.setText(juce::String(kVisualCats[cat].name) + " - page " + juce::String(page+1), juce::dontSendNotification); }
    MultiverseXProcessor& proc; Model catModel, listModel;
    juce::ListBox cats, list; juce::TextEditor search, jump; juce::Label info;
    juce::ToggleButton onOff{"VISUALS ON/OFF"};
    juce::TextButton diceCat{"Dice Category"}, diceList{"Dice In Category"}, duoBtn{"Duo 2 Visuals"},
                     layersBtn{"Randomize 4 Layers"}, back400{"-400"}, next400{"+400"}, hide{"Hide Visuals"};
    int cat = 0; juce::int64 page = 0;
};

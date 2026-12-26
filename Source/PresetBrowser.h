#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "PluginProcessor.h"
#include "TypeCategories.h"
#include <vector>

// Exact embedded presets (262,179 from presets.tsv.gz) first in each type folder,
// then seeded generator presets continuing the numbering. 36 instrument types,
// millions each, one folder per type, no divisions. Right-side scrollbar only
// (JUCE ListBox vertical bar) with up/down steppers from the OS look.
struct PresetData
{
    struct Item { juce::String name, origin; int cat = 0; int wave = 0; float v[9] = {}; };
    std::vector<Item> items; std::vector<int> counts;
    static const PresetData& get() { static const PresetData d; return d; }
private:
    PresetData() : counts(kNumTypeCats, 0)
    {
        juce::MemoryInputStream mem(BinaryData::presets_tsv_gz, (size_t)BinaryData::presets_tsv_gzSize, false);
        juce::GZIPDecompressorInputStream gz(&mem, false, juce::GZIPDecompressorInputStream::gzipFormat);
        for (const auto& line : juce::StringArray::fromLines(gz.readEntireStreamAsString())) {
            const auto f = juce::StringArray::fromTokens(line, "\t", "");
            if (f.size() < 12) continue;
            int cat = -1;
            for (int i = 0; i < kNumTypeCats; ++i) if (f[0] == kTypeCats[i].name) cat = i;
            if (cat < 0) cat = 19; // Synths fallback, never lost
            Item it; it.cat = cat; it.name = f[1]; it.wave = f[2].getIntValue();
            for (int i = 0; i < 9; ++i) it.v[i] = f[3 + i].getFloatValue();
            it.origin = f.size() > 12 ? f[12] : "MultiverseX v0.3";
            ++counts[(size_t)cat]; items.push_back(it);
        }
    }
};

class PresetBrowser : public juce::Component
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
    explicit PresetBrowser(MultiverseXProcessor& p) : proc(p)
    {
        favs.addTokens(mvxGetSetting("favs"), "|", ""); favs.removeEmptyStrings();
        catModel.count = [] { return kNumTypeCats + 2; };
        catModel.text = [](int r) {
            if (r == 0) return "All Presets  (" + juce::String(typeCatTotal()) + ")";
            if (r == 1) return juce::String("Favorites");
            return juce::String(kTypeCats[r-2].name) + "  (" + juce::String(kTypeCats[r-2].count) + ")";
        };
        catModel.pick = [this](int r) { cat = r; page = 0; refill(); };
        preModel.count = [this] { return (int)shown.size(); };
        preModel.text = [this](int r) { return shown[(size_t)r].label; };
        preModel.pick = [this](int r) { load(shown[(size_t)r]); };
        search.setTextToShowWhenEmpty("Search presets / origin...", juce::Colours::grey);
        search.onTextChange = [this] { page = 0; refill(); };
        fav.onClick = [this] { if (currentName.isNotEmpty()) { if (favs.contains(currentName)) favs.removeString(currentName); else favs.add(currentName);
            mvxSetSetting("favs", favs.joinIntoString("|")); } };
        hide.onClick = [this] { setVisible(false); };
        cats.setModel(&catModel); presets.setModel(&preModel);
        for (auto* l : { &cats, &presets }) { l->setRowHeight(24); l->setColour(juce::ListBox::backgroundColourId, juce::Colour(0xe6070a1f)); }
        prevB.onClick = [this] { step(-1); }; nextB.onClick = [this] { step(1); };
        randB.onClick = [this] { juce::Random r; cat = 2 + r.nextInt(kNumTypeCats); cats.selectRow(cat); page = (juce::int64)(r.nextDouble() * (double)juce::jmax<juce::int64>(1, total()/400)); refill(); pickRandom(); };
        diceB.onClick = [this] { pickRandom(); };   // dice in current instrument type
        back400.onClick = [this] { page = juce::jmax<juce::int64>(0, page - 1); refill(); };
        next400.onClick = [this] { ++page; refill(); };
        jump.setTextToShowWhenEmpty("Go to #", juce::Colours::grey);
        jump.onReturnKey = [this] { auto n = jump.getText().getLargeIntValue() - 1; if (n >= 0) { page = n / 400; refill(); presets.selectRow((int)(n % 400)); } };
        for (int i = 0; i < kNumEngines; ++i) engineB.addItem(kEngines[i].name, i + 1);
        engAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "engine2", engineB);
        blendAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "engBlend", blend);
        blendOn.setToggleState(false, juce::dontSendNotification); // 29 engines cut off until activated
        blendOn.onClick = [this] { if (!blendOn.getToggleState()) if (auto* q = proc.apvts.getParameter("engBlend")) q->setValueNotifyingHost(0.f); };
        for (auto* c : std::initializer_list<juce::Component*>{ &search,&fav,&hide,&cats,&presets,&prevB,&nextB,&randB,&diceB,&back400,&next400,&jump,&blendOn,&engineB,&blend,&info })
            addAndMakeVisible(c);
        cats.selectRow(0); refill();
    }
    int currentType() const { return cat >= 2 ? cat - 2 : 3; } // default Leads
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xf2070a1f)); }
    void resized() override
    {
        auto r = getLocalBounds().reduced(8);
        auto top = r.removeFromTop(28);
        hide.setBounds(top.removeFromRight(120)); fav.setBounds(top.removeFromRight(120).reduced(4,0)); search.setBounds(top);
        r.removeFromTop(6); auto row = r.removeFromTop(28);
        for (auto* c : std::initializer_list<juce::Component*>{ &prevB,&nextB,&randB,&diceB,&back400,&next400,&jump }) c->setBounds(row.removeFromLeft(148).reduced(2,0));
        r.removeFromTop(6); auto mixRow = r.removeFromBottom(30);
        blendOn.setBounds(mixRow.removeFromLeft(230)); engineB.setBounds(mixRow.removeFromLeft(280)); blend.setBounds(mixRow.reduced(8,0));
        info.setBounds(r.removeFromBottom(22)); r.removeFromBottom(6);
        cats.setBounds(r.removeFromLeft(360)); r.removeFromLeft(6); presets.setBounds(r);
    }
private:
    struct Row { juce::String label, name, origin; int type=0, wave=0; float v[9]={}; };
    juce::int64 total() const { return cat >= 2 ? kTypeCats[cat-2].count : typeCatTotal(); }
    void load(const Row& row) { currentName = row.name; proc.applyPatch(row.wave, row.name, row.v, blendOn.getToggleState());
        info.setText(row.name + "  -  " + row.origin, juce::dontSendNotification); }
    void pickRandom() { if (!shown.empty()) { juce::Random r; int i = r.nextInt((int)shown.size()); presets.selectRow(i); load(shown[(size_t)i]); } }
    void step(int d) { int i = presets.getSelectedRow() + d; if (i < 0 && page > 0) { --page; refill(); i = 399; }
        if (i >= (int)shown.size()) { ++page; refill(); i = 0; } if (i >= 0 && i < (int)shown.size()) { presets.selectRow(i); load(shown[(size_t)i]); } }
    void refill()
    {
        shown.clear();
        const auto& d = PresetData::get(); const auto q = search.getText();
        juce::int64 start = page * 400;
        if (cat == 1) { for (auto& n : favs) shown.push_back({n, n, "Favorite", 3, 0, {}}); }
        else if (q.isNotEmpty()) {
            for (auto& it : d.items) { if (cat >= 2 && it.cat != cat-2) continue;
                if (it.name.containsIgnoreCase(q) || it.origin.containsIgnoreCase(q)) {
                    Row row; row.label = it.name + "  -  " + it.origin; row.name = it.name; row.origin = it.origin; row.type = it.cat; row.wave = it.wave;
                    for (int i=0;i<9;++i) row.v[i]=it.v[i]; shown.push_back(row); if (shown.size() >= 400) break; } }
            if (shown.empty() && cat >= 2) for (int i = 0; i < 400; ++i) { auto g = genPreset(cat-2, start+i);
                if (g.name.containsIgnoreCase(q) || g.origin.containsIgnoreCase(q)) { Row row; row.label=g.name+"  -  "+g.origin; row.name=g.name; row.origin=g.origin; row.type=cat-2; row.wave=g.wave; for(int k=0;k<9;++k)row.v[k]=g.v[k]; shown.push_back(row);} }
        } else if (cat >= 2) {
            int type = cat - 2; juce::int64 exactSeen = 0;
            for (auto& it : d.items) { if (it.cat != type) continue; if (exactSeen++ < start) continue;
                Row row; row.label = it.name + "  -  " + it.origin; row.name = it.name; row.origin = it.origin; row.type = type; row.wave = it.wave;
                for (int i=0;i<9;++i) row.v[i]=it.v[i]; shown.push_back(row); if (shown.size() >= 400) break; }
            juce::int64 genStart = juce::jmax<juce::int64>(0, start - d.counts[(size_t)type]) + (juce::int64)shown.size();
            while (shown.size() < 400 && start + (juce::int64)shown.size() < kTypeCats[type].count) {
                auto g = genPreset(type, genStart++); Row row; row.label=g.name+"  -  "+g.origin; row.name=g.name; row.origin=g.origin; row.type=type; row.wave=g.wave;
                for(int k=0;k<9;++k)row.v[k]=g.v[k]; shown.push_back(row); }
        } else {
            for (int i = 0; i < 400; ++i) { juce::int64 n = start + i; int type = (int)(n % kNumTypeCats);
                auto g = genPreset(type, n / kNumTypeCats); Row row; row.label=g.name+"  -  "+g.origin; row.name=g.name; row.origin=g.origin; row.type=type; row.wave=g.wave;
                for(int k=0;k<9;++k)row.v[k]=g.v[k]; shown.push_back(row); }
        }
        presets.deselectAllRows(); presets.updateContent(); presets.repaint();
        info.setText(juce::String(kTypeCats[currentType()].name) + " - page " + juce::String(page+1) + " - " + juce::String(total()) + " presets", juce::dontSendNotification);
    }
    MultiverseXProcessor& proc; Model catModel, preModel;
    juce::ListBox cats, presets; juce::TextEditor search, jump; juce::Label info;
    juce::TextButton prevB{"< Prev"}, nextB{"Next >"}, randB{"Random"}, diceB{"Dice in type"}, back400{"-400"}, next400{"+400"};
    juce::ToggleButton blendOn{"Blend MultiverseX synth (B)"};
    juce::ComboBox engineB; juce::Slider blend{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> engAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> blendAtt;
    juce::TextButton fav{"Favorite"}, hide{"Hide Browser"};
    juce::StringArray favs; juce::String currentName;
    std::vector<Row> shown; int cat = 0; juce::int64 page = 0;
};

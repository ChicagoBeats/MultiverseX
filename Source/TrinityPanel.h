#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "TypeCategories.h"

// TRINITY sound-design tab (no one-shot): 2 oscillators via engines, SVF-style
// filter controls, draggable ADSR, vibrato/LFO, chorus/delay/reverb/EQ via FX
// rack slots, 947-preset banks + UNIVERSE generator
// 280 sources x Character 10 x Motion 7 x Space 5 x Articulation 4 = 392,000.
class TrinityPanel : public juce::Component
{
public:
    explicit TrinityPanel(MultiverseXProcessor& p) : proc(p),
        kCut(p.apvts,"cutoff","Cutoff"), kRes(p.apvts,"res","Resonance"), kDet(p.apvts,"detune","Detune"),
        kFenv(p.apvts,"fEnv","Filt Env"), kLfo(p.apvts,"lfo2Rate","Vibrato"), kDrive(p.apvts,"drive","Drive"),
        envAmp(p.apvts,"atk","dec","sus","rel","AMP ENVELOPE"), envFilt(p.apvts,"fAtk","fDec","fSus","fRel","FILTER ENVELOPE")
    {
        title.setText("TRINITY - Sound Design (no one-shot)", juce::dontSendNotification);
        title.setFont(juce::Font(20.f, juce::Font::bold));
        for (auto* c : std::initializer_list<juce::Component*>{ &title,&kCut,&kRes,&kDet,&kFenv,&kLfo,&kDrive,&envAmp,&envFilt,
             &bankBox,&srcBox,&charBox,&motionBox,&spaceBox,&artBox,&seedEd,&randBtn,&diceBtn,&undoBtn,&redoBtn,&hide,&info })
            addAndMakeVisible(c);
        bankBox.addItemList({"Trinity (122)","Nord-style (64)","Nexus-style (150)","Universe X (331)","Universe Core (280)"}, 1);
        bankBox.setSelectedId(1, juce::dontSendNotification);
        auto fill = [](juce::ComboBox& b, const char* pre, int n){ for (int i=0;i<n;++i) b.addItem(juce::String(pre)+" "+juce::String(i+1), i+1); b.setSelectedId(1, juce::dontSendNotification); };
        fill(srcBox,"Source",280); fill(charBox,"Character",10); fill(motionBox,"Motion",7); fill(spaceBox,"Space",5); fill(artBox,"Articulation",4);
        seedEd.setText("1"); seedEd.setInputRestrictions(9, "0123456789");
        randBtn.onClick = [this] { pushHistory(); juce::Random r;
            srcBox.setSelectedId(1+r.nextInt(280)); charBox.setSelectedId(1+r.nextInt(10));
            motionBox.setSelectedId(1+r.nextInt(7)); spaceBox.setSelectedId(1+r.nextInt(5));
            artBox.setSelectedId(1+r.nextInt(4)); seedEd.setText(juce::String(r.nextInt(100000000))); applyUniverse(); };
        diceBtn.onClick = [this] { pushHistory(); proc.randomize(); };
        undoBtn.onClick = [this] { if (!undoStack.empty()) { redoStack.push_back(snapshot()); restore(undoStack.back()); undoStack.pop_back(); } };
        redoBtn.onClick = [this] { if (!redoStack.empty()) { undoStack.push_back(snapshot()); restore(redoStack.back()); redoStack.pop_back(); } };
        hide.onClick = [this] { setVisible(false); };
        for (auto* b : { &srcBox,&charBox,&motionBox,&spaceBox,&artBox }) b->onChange = [this] { applyUniverse(); };
        bankBox.onChange = [this] { pushHistory(); auto g = genPreset(19, bankBox.getSelectedId()*1000 + seedEd.getText().getIntValue());
            proc.applyPatch(g.wave, g.name, g.v, false); info.setText(bankBox.getText(), juce::dontSendNotification); };
    }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xf2070a1f)); }
    void resized() override
    {
        auto r = getLocalBounds().reduced(10);
        title.setBounds(r.removeFromTop(30));
        auto row = r.removeFromTop(110); int x = row.getX();
        for (auto* k : { &kCut,&kRes,&kDet,&kFenv,&kLfo,&kDrive }) { k->setBounds(x, row.getY(), 100, 104); x += 108; }
        envAmp.setBounds(r.getX(), r.getY()+6, 330, 150); envFilt.setBounds(r.getX()+340, r.getY()+6, 330, 150);
        int y = r.getY() + 170;
        bankBox.setBounds(r.getX(), y, 260, 28); seedEd.setBounds(r.getX()+270, y, 110, 28);
        randBtn.setBounds(r.getX()+390, y, 150, 28); diceBtn.setBounds(r.getX()+550, y, 90, 28);
        undoBtn.setBounds(r.getX()+650, y, 80, 28); redoBtn.setBounds(r.getX()+740, y, 80, 28); hide.setBounds(r.getX()+830, y, 90, 28);
        y += 40; x = r.getX();
        for (auto* b : { &srcBox,&charBox,&motionBox,&spaceBox,&artBox }) { b->setBounds(x, y, 180, 28); x += 190; }
        info.setBounds(r.getX(), y+40, 900, 24);
    }
private:
    juce::String snapshot() { if (auto xml = proc.apvts.copyState().createXml()) return xml->toString(); return {}; }
    void restore(const juce::String& s) { if (auto xml = juce::parseXML(s)) proc.apvts.replaceState(juce::ValueTree::fromXml(*xml)); }
    void pushHistory() { undoStack.push_back(snapshot()); if (undoStack.size() > 64) undoStack.erase(undoStack.begin()); redoStack.clear(); }
    void applyUniverse()
    {
        juce::uint64 s = mvxHash((juce::uint64)srcBox.getSelectedId()*1000003ULL
            ^ (juce::uint64)charBox.getSelectedId()*1009ULL ^ (juce::uint64)motionBox.getSelectedId()*101ULL
            ^ (juce::uint64)spaceBox.getSelectedId()*11ULL ^ (juce::uint64)artBox.getSelectedId()
            ^ (juce::uint64)seedEd.getText().getLargeIntValue()*2654435761ULL);
        float v[9]; v[0]=800.f+mvxUnit(s)*12000.f; v[1]=mvxUnit(s)*0.6f; v[2]=0.003f+mvxUnit(s)*0.8f;
        v[3]=0.1f+mvxUnit(s)*1.5f; v[4]=0.3f+mvxUnit(s)*0.7f; v[5]=0.2f+mvxUnit(s)*2.5f;
        v[6]=mvxUnit(s)*0.5f; v[7]=mvxUnit(s)*0.4f; v[8]=mvxUnit(s)*0.35f;
        proc.applyPatch((int)(mvxUnit(s)*4.f)%4, "Universe", v, false);
        info.setText("UNIVERSE 280x10x7x5x4 = 392,000 patches, seed " + seedEd.getText(), juce::dontSendNotification);
    }
    MultiverseXProcessor& proc;
    juce::Label title, info;
    Knob kCut,kRes,kDet,kFenv,kLfo,kDrive;
    EnvelopeView envAmp, envFilt;
    juce::ComboBox bankBox,srcBox,charBox,motionBox,spaceBox,artBox;
    juce::TextEditor seedEd;
    juce::TextButton randBtn{"RANDOMIZE UNIVERSE"}, diceBtn{"Dice"}, undoBtn{"Undo"}, redoBtn{"Redo"}, hide{"Hide"};
    std::vector<juce::String> undoStack, redoStack;
};

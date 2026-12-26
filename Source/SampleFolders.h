#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// One-shot folders: add or drag in folders, click a sound to load it into the sampler.
class SampleFolders : public juce::Component, public juce::FileDragAndDropTarget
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
    explicit SampleFolders(MultiverseXProcessor& p) : proc(p)
    {
        dirs.addTokens(mvxGetSetting("shotDirs"), "|", ""); dirs.removeEmptyStrings();
        dirModel.count = [this] { return dirs.size(); };
        dirModel.text = [this](int r) { const juce::File f(dirs[r]); return f.getFileName() + "  -  " + f.getParentDirectory().getFullPathName(); };
        dirModel.pick = [this](int r) { current = r; scan(); };
        fileModel.count = [this] { return files.size(); };
        fileModel.text = [this](int r) { return files[r].getFileNameWithoutExtension(); };
        fileModel.pick = [this](int r) { proc.loadSample(files[r]); };
        add.onClick = [this] {
            chooser = std::make_unique<juce::FileChooser>("Add a one-shot folder");
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                [this](const juce::FileChooser& fc) { addFolder(fc.getResult()); });
        };
        remove.onClick = [this] { if (current >= 0 && current < dirs.size()) { dirs.remove(current); current = -1; store(); files.clear(); refresh(); } };
        hide.onClick = [this] { setVisible(false); };
        folderList.setModel(&dirModel); fileList.setModel(&fileModel);
        for (auto* l : { &folderList, &fileList }) { l->setRowHeight(24); l->setColour(juce::ListBox::backgroundColourId, juce::Colour(0xe6070a1f)); }
        for (auto* c : std::initializer_list<juce::Component*>{ &add, &remove, &hide, &folderList, &fileList }) addAndMakeVisible(c);
    }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xf2070a1f)); g.setColour(juce::Colours::grey);
        g.drawText("Drag folders or one-shot files here", getLocalBounds().removeFromBottom(24), juce::Justification::centred);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced(8);
        r.removeFromBottom(22);
        auto top = r.removeFromTop(28);
        add.setBounds(top.removeFromLeft(140)); remove.setBounds(top.removeFromLeft(160).reduced(6, 0)); hide.setBounds(top.removeFromRight(100));
        r.removeFromTop(6);
        folderList.setBounds(r.removeFromLeft(380)); r.removeFromLeft(6); fileList.setBounds(r);
    }
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void filesDropped(const juce::StringArray& paths, int, int) override
    {
        for (const auto& path : paths) {
            const juce::File f(path);
            if (f.isDirectory()) addFolder(f);
            else if (f.hasFileExtension("wav;aif;aiff;flac")) { addFolder(f.getParentDirectory()); proc.loadSample(f); }
        }
    }

private:
    void addFolder(const juce::File& f)
    {
        if (!f.isDirectory()) return;
        dirs.addIfNotAlreadyThere(f.getFullPathName()); current = dirs.indexOf(f.getFullPathName());
        store(); refresh(); folderList.selectRow(current); scan();
    }
    void scan()
    {
        files = juce::File(dirs[current]).findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac");
        files.sort(); fileList.deselectAllRows(); refresh();
    }
    void store() { mvxSetSetting("shotDirs", dirs.joinIntoString("|")); }
    void refresh() { folderList.updateContent(); fileList.updateContent(); repaint(); }

    MultiverseXProcessor& proc;
    juce::TextButton add{ "Add Folder" }, remove{ "Remove Folder" }, hide{ "Hide" };
    Model dirModel, fileModel;
    juce::ListBox folderList, fileList;
    juce::StringArray dirs;
    juce::Array<juce::File> files;
    std::unique_ptr<juce::FileChooser> chooser;
    int current = -1;
};

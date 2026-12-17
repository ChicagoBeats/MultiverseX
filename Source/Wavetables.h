#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <array>
#include <vector>

// ============================================================================
//  Built-in wavetable bank. Nothing is sampled: every table is generated from
//  harmonic recipes / FM / sync maths when the plugin loads.
//  Folders:  Analog, Digital, Spectral, Vowel, Organ, Reed / Hollow,
//            Bells / Glass / Metal, Sync / FM, User (your own WAVs)
//  Each folder has 8 tables, each table has 16 morph frames of 1024 samples.
// ============================================================================
class WtBank
{
public:
    static constexpr int kFrames = 16, kLen = 1024, kTables = 8, kFolders = 9, kUserFolder = 8, kUserSlots = 16, kDrawnSlot = 15;   // slot 15 = your drawn wave

    static WtBank& get();
    const float* frame(int folder, int table, int f) const;      // kLen samples
    int numTables(int folder) const { return folder == kUserFolder ? kUserSlots : kTables; }
    static const char* folderName(int folder);
    juce::String tableName(int folder, int table) const;

    // User wavetables: put WAVs in Documents\Hazel Bandz\MultiverseX\Wavetables
    // (single cycle, or frames of 2048 samples like Serum). Up to 16.
    static juce::File userDir();
    int scanUserFolder();                          // reloads every file in the folder, returns count
    int importUserFile(const juce::File& f);       // copies the file into the folder, returns its slot or -1
    bool loadUser(int slot, const juce::File& f);
    void setDrawn(const std::vector<float>& points);   // single-cycle wave drawn in the editor -> User table 16

private:
    WtBank();
    std::vector<float> factory, user;
    std::array<std::atomic<int>, kUserSlots> userReady;
    juce::String userNames[kUserSlots];
};

#pragma once
#include <juce_core/juce_core.h>
#include <cstdint>

// 36 instrument-type categories. The type of sound IS the category: all leads
// in Leads, all keys in Keys, all piano in Piano. No divisions inside a type.
// Counts are millions per category (seeded generator ranges + exact presets).
struct TypeCat { const char* name; juce::int64 count; };
inline const TypeCat kTypeCats[] = {
    {"Piano",30420315},{"Keys",96948253},{"Electric Piano",21009522},{"Leads",127956817},
    {"Bells",44526654},{"Bass",100458576},{"Pads",99971071},{"Plucks",49925180},
    {"Brass",33924284},{"Strings",43925126},{"Voices/Choir",23449092},{"Organ",28925450},
    {"Guitar",23918453},{"Flute",5002402},{"Woodwinds",10002813},{"Mallet",2502568},
    {"Orchestra",7525411},{"Classical",10002477},{"Chords",19513547},{"Synths",28512541},
    {"Arpeggios",30445083},{"Sequences",2503139},{"Trancegate",2247000},{"Drums/Percussion",2246000},
    {"Loops",6674000},{"FX",18306149},{"Atmospheres",19632031},{"Textures",126158792},
    {"Splits/Layers",11400833},{"Single Layer Leads",2160000},{"Single Layer Pads",2160000},
    {"Single Layer Sequences",2160000},{"Arpeggio Library",2160000},{"Effect Library",2160000},
    {"Trance Gate Library",2160000},{"Ocarina",27180462}
};
inline constexpr int kNumTypeCats = (int)(sizeof(kTypeCats)/sizeof(kTypeCats[0]));
inline juce::int64 typeCatTotal() { juce::int64 t=0; for (auto& c:kTypeCats) t+=c.count; return t; }

// Deterministic seeded preset: same (category,index) always rebuilds same sound.
struct GenPreset { juce::String name, origin; int wave=0; float v[9]={}; };
inline juce::uint64 mvxHash(juce::uint64 x){ x^=x>>33; x*=0xff51afd7ed558ccdULL; x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; x^=x>>33; return x; }
inline float mvxUnit(juce::uint64& s){ s=mvxHash(s+0x9e3779b97f4a7c15ULL); return (float)((s>>40)&0xffffff)/(float)0x1000000; }

inline GenPreset genPreset(int cat, juce::int64 idx)
{
    static const char* const adj[]={"Velvet","Crystal","Golden","Midnight","Electric","Silk","Royal","Dreamy","Warm","Neon","Ivory","Cosmic","Honey","Diamond","Velour","Astral"};
    static const char* const noun[]={"Pulse","Glow","Horizon","Ember","Cascade","Mirage","Bloom","Drift","Crown","Wave","Garden","Echo","Starlight","Velvetine","Halo","River"};
    static const char* const src[]={"Nexus","Trinity","Trance","GOD PARTICLE","GANGSTER","OCARINA GALAXIES","MultiverseX","Fantasy","Earlier Preset Pack","Motherland R&B","InfiniteX","True BeautyX"};
    juce::uint64 s = mvxHash((juce::uint64)(cat+1)*1000003ULL ^ (juce::uint64)idx*2654435761ULL);
    GenPreset g;
    g.origin = src[(int)(mvxUnit(s)*12.f)%12];
    g.name = juce::String(adj[(int)(mvxUnit(s)*16.f)%16])+" "+noun[(int)(mvxUnit(s)*16.f)%16]+" "+kTypeCats[cat].name+" #"+juce::String(idx+1);
    g.wave = (int)(mvxUnit(s)*4.f)%4;
    // v: cutoff,res,atk,dec,sus,rel,reverb,chorus,delay — type-true ranges
    const juce::String t = kTypeCats[cat].name;
    float atk=0.01f, dec=0.4f, sus=0.7f, rel=0.8f, cut=6000.f;
    if (t=="Pads"||t=="Atmospheres"||t=="Textures"||t=="Strings"||t=="Voices/Choir"){ atk=0.6f; dec=1.2f; sus=0.85f; rel=2.5f; cut=3500.f; }
    else if (t=="Bass"){ atk=0.005f; dec=0.25f; sus=0.6f; rel=0.3f; cut=1800.f; }
    else if (t=="Piano"||t=="Keys"||t=="Electric Piano"||t=="Plucks"||t=="Bells"||t=="Mallet"){ atk=0.003f; dec=0.8f; sus=0.25f; rel=1.2f; cut=9000.f; }
    else if (t=="Leads"||t=="Synths"){ atk=0.02f; dec=0.3f; sus=0.8f; rel=0.6f; cut=8000.f; }
    g.v[0]=cut*(0.4f+mvxUnit(s)*1.2f); g.v[1]=mvxUnit(s)*0.5f;
    g.v[2]=atk*(0.5f+mvxUnit(s)); g.v[3]=dec*(0.5f+mvxUnit(s)); g.v[4]=juce::jlimit(0.f,1.f,sus+(mvxUnit(s)-0.5f)*0.3f);
    g.v[5]=rel*(0.5f+mvxUnit(s)); g.v[6]=mvxUnit(s)*0.45f; g.v[7]=mvxUnit(s)*0.35f; g.v[8]=mvxUnit(s)*0.3f;
    return g;
}

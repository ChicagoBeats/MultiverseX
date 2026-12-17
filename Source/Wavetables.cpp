#include "Wavetables.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr int N = WtBank::kLen, F = WtBank::kFrames, MAXH = 64;
    constexpr float PI_ = 3.14159265358979f, TWO_PI_ = 6.28318530717959f;

    const char* const kFolderNames[WtBank::kFolders] = {
        "Analog", "Digital", "Spectral", "Vowel", "Organ", "Reed / Hollow", "Bells / Glass / Metal", "Sync / FM", "User" };

    const char* const kTableNames[8][8] = {
        { "Sine > Saw", "Saw > Square", "Pulse Width", "Triangle > Saw", "Warm Stack", "Hollow Odd", "Soft Saw", "Analog Stack" },
        { "Glassy", "Metallic", "PPG Sweep", "Harsh Comb", "Bit Spectrum", "Formant Digital", "Spiky Odd", "Noise Spectrum" },
        { "Rising Partials", "Falling Partials", "Even <> Odd", "Resynth Choir", "Breath", "Shimmer", "Spectral Tilt", "Peaks Sweep" },
        { "Vowel A > E", "Vowel E > I", "Vowel I > O", "Vowel O > U", "Vowel U > A", "Vowel A > O", "Vowel E > U", "AEIOU Sweep" },
        { "Basic Organ", "Jazz Organ", "Full Drawbars", "Church", "Rock Organ", "Principal", "Flute", "Reed Organ" },
        { "Clarinet", "Oboe", "Square Hollow", "Sax", "Bassoon", "Pan Flute", "Pulse 25%", "Accordion" },
        { "FM Bell 2:1", "FM Glass 3:1", "Metal 5:1", "Tubular 7:1", "Crystal", "Gong", "Chime", "Metal Hit" },
        { "Hard Sync Sine", "Hard Sync Saw", "Soft Sync", "FM 1:1", "FM 1:2", "FM 2:3", "Ring Mod", "Phase Distortion" } };

    inline float hsh(int x)
    {
        uint32_t h = (uint32_t)x * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
        return (float)(h & 0xFFFFu) / 65535.f;
    }
    inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
    inline float frac(float x) { return x - std::floor(x); }

    struct Harm
    {
        float a[MAXH + 1], p[MAXH + 1];
        Harm() { clear(); }
        void clear() { for (int i = 0; i <= MAXH; ++i) a[i] = p[i] = 0.f; }
    };

    void pulse(Harm& h, float w)
    {
        for (int k = 1; k <= MAXH; ++k) {
            const float c = std::sin(PI_ * (float)k * w);
            h.a[k] = std::fabs(c) / (float)k;
            h.p[k] = PI_ * 0.5f - PI_ * (float)k * w + (c < 0.f ? PI_ : 0.f);
        }
    }

    const float kVowel[5][3] = { { 800, 1200, 2800 }, { 400, 1700, 2600 }, { 270, 2100, 3000 }, { 450, 800, 2800 }, { 325, 700, 2700 } };

    void vowelMix(Harm& h, int vA, int vB, float m)
    {
        float f[3]; const float g[3] = { 1.f, 0.6f, 0.35f };
        for (int j = 0; j < 3; ++j) f[j] = lerpf(kVowel[vA][j], kVowel[vB][j], m);
        for (int k = 1; k <= MAXH; ++k) {
            float s = 0.f;
            for (int j = 0; j < 3; ++j) { const float c = f[j] / 130.8f, d = (float)k - c; s += g[j] * std::exp(-(d * d) / (2.f * 1.4f * 1.4f)); }
            h.a[k] = s / std::pow((float)k, 0.4f) + 0.02f / (float)k;
        }
    }

    const float kOrgan[8][2][7] = {
        { {1,0.4f,0,0,0,0,0}, {1,0.8f,0.6f,0.5f,0,0,0} },
        { {1,0.6f,0.2f,0,0,0,0}, {1,1,0.5f,0.1f,0,0,0} },
        { {1,1,1,0,0,0,0}, {1,1,1,1,1,1,1} },
        { {1,0.2f,0.2f,0.1f,0,0,0}, {1,0.7f,0.8f,0.6f,0.5f,0.4f,0.3f} },
        { {1,0.8f,0.8f,0,0,0,0.6f}, {1,1,1,0.5f,0.3f,0.4f,1} },
        { {1,0.5f,0.1f,0,0,0,0}, {1,0.5f,0.3f,0.2f,0.1f,0.1f,0} },
        { {1,0,0.1f,0,0,0,0}, {1,0.1f,0.2f,0.05f,0,0,0} },
        { {1,0.3f,0.6f,0.2f,0.4f,0.1f,0.1f}, {1,0.5f,0.9f,0.4f,0.7f,0.3f,0.2f} } };
    const int kBarHarm[7] = { 1, 2, 3, 4, 5, 6, 8 };

    // additive recipes for folders 0..5
    void recipe(int folder, int t, float m, Harm& h)
    {
        h.clear();
        auto A = [&](int k, float v) { if (k >= 1 && k <= MAXH) h.a[k] = v; };
        switch (folder)
        {
        case 0: // Analog
            switch (t) {
            case 0: A(1, 1.f); for (int k = 2; k <= MAXH; ++k) A(k, m / (float)k); break;
            case 1: for (int k = 1; k <= MAXH; ++k) A(k, (1.f / (float)k) * ((k & 1) ? 1.f : (1.f - m))); break;
            case 2: pulse(h, 0.5f - 0.45f * m); break;
            case 3: for (int k = 1; k <= MAXH; ++k) {
                        const float tri = (k & 1) ? (((k % 4) == 1 ? 1.f : -1.f) / (float)(k * k)) * 0.81f : 0.f;
                        const float c = (1.f - m) * tri + m * (1.f / (float)k);
                        h.a[k] = std::fabs(c); h.p[k] = c < 0.f ? PI_ : 0.f; } break;
            case 4: { const float kk = 0.02f + 0.3f * (1.f - m); for (int k = 1; k <= MAXH; ++k) A(k, std::exp(-(float)k * kk) / (float)k); } break;
            case 5: for (int k = 1; k <= MAXH; ++k) A(k, (k & 1) ? 1.f / std::pow((float)k, 0.9f) : m * 0.5f / (float)k); break;
            case 6: for (int k = 1; k <= MAXH; ++k) A(k, (1.f / (float)k) * (1.f + 0.5f * std::sin((float)k * m * 3.f))); break;
            default: A(1, 1.f); for (int k = 2; k <= MAXH; ++k) A(k, 0.5f / (float)k + ((k & 1) ? 0.5f * m / (float)k : 0.f)); break;
            } break;
        case 1: // Digital
            switch (t) {
            case 0: for (int k = 1; k <= MAXH; ++k) A(k, ((k & 1) ? 1.f : 0.2f) / std::pow((float)k, 0.7f) * (0.6f + 0.4f * std::sin((float)k * 0.5f + m * 6.f))); break;
            case 1: for (int k = 1; k <= MAXH; ++k) A(k, (((k % 3) == 0 || (k % 5) == 0) ? 1.f / std::sqrt((float)k) : 0.1f / (float)k) * (0.5f + 0.5f * std::cos((float)k * m * 0.8f))); break;
            case 2: { const float c = 2.f + m * 30.f; for (int k = 1; k <= MAXH; ++k) A(k, std::exp(-std::fabs((float)k - c) / 4.f) / std::sqrt((float)k) + 0.5f / (float)k); } break;
            case 3: { const int d = 2 + (int)(m * 5.f); for (int k = 1; k <= MAXH; ++k) A(k, ((k % d) == 0 ? 1.f : 0.05f) / std::sqrt((float)k)); } break;
            case 4: { const float x = m * 4.f; const int b = (int)x; const float fr = x - (float)b;
                      for (int k = 1; k <= MAXH; ++k) { A(k, lerpf(hsh(k * 13 + b * 101), hsh(k * 13 + (b + 1) * 101), fr) / std::pow((float)k, 0.6f)); h.p[k] = hsh(k * 7 + 5) * TWO_PI_; } } break;
            case 5: { const float c1 = 3.f + m * 10.f, c2 = 12.f + m * 20.f;
                      for (int k = 1; k <= MAXH; ++k) { const float d1 = (float)k - c1, d2 = (float)k - c2; A(k, std::exp(-d1 * d1 / 8.f) + 0.7f * std::exp(-d2 * d2 / 12.f) + 0.05f / (float)k); } } break;
            case 6: for (int k = 1; k <= MAXH; ++k) A(k, (k & 1) ? (((float)k / (float)MAXH < m) ? 1.f : 0.1f) / std::pow((float)k, 0.4f) : 0.f); break;
            default: for (int k = 1; k <= MAXH; ++k) { A(k, (0.5f + 0.5f * hsh(k * 31 + (int)(m * 3.f))) / std::sqrt((float)k)); h.p[k] = hsh(k * 17 + 3) * TWO_PI_; } break;
            } break;
        case 2: // Spectral
            switch (t) {
            case 0: { const float n = 1.f + m * 40.f; for (int k = 1; k <= MAXH; ++k) A(k, juce::jlimit(0.f, 1.f, n - (float)k + 1.f) / (float)k); } break;
            case 1: { const float n = 40.f - m * 38.f; for (int k = 1; k <= MAXH; ++k) A(k, juce::jlimit(0.f, 1.f, n - (float)k + 1.f) / (float)k); } break;
            case 2: A(1, 1.f); for (int k = 2; k <= MAXH; ++k) A(k, ((k & 1) ? (1.f - m) : m) / (float)k); break;
            case 3: { const float c[3] = { 4.f + 2.f * m, 9.f + 4.f * m, 18.f + 6.f * m };
                      for (int k = 1; k <= MAXH; ++k) { float s = 0.f; for (int j = 0; j < 3; ++j) { const float d = (float)k - c[j]; s += std::exp(-d * d / 4.5f); } A(k, s); } } break;
            case 4: for (int k = 1; k <= MAXH; ++k) A(k, (0.5f + 0.5f * std::sin((float)k * 7.3f + m * TWO_PI_ * (float)(1 + (k % 3)))) / std::sqrt((float)k)); break;
            case 5: for (int k = 1; k <= MAXH; ++k) { const bool p2 = (k & (k - 1)) == 0; A(k, p2 ? 1.f / std::pow((float)k, 0.3f) : 0.1f * m / (float)k); } break;
            case 6: for (int k = 1; k <= MAXH; ++k) A(k, std::pow((float)k, -(0.2f + (1.f - m) * 2.f))); break;
            default: { const float c = 1.f + m * 40.f; for (int k = 1; k <= MAXH; ++k) { const float d = (float)k - c; A(k, std::exp(-d * d / 2.f) + 0.3f / (float)k); } } break;
            } break;
        case 3: // Vowel (formant tables)
            if (t < 5) vowelMix(h, t, (t + 1) % 5, m);
            else if (t == 5) vowelMix(h, 0, 3, m);
            else if (t == 6) vowelMix(h, 1, 4, m);
            else { const float x = m * 4.f; const int b = juce::jmin(3, (int)x); vowelMix(h, b, b + 1, x - (float)b); }
            break;
        case 4: // Organ drawbars
            for (int j = 0; j < 7; ++j) A(kBarHarm[j], lerpf(kOrgan[t][0][j], kOrgan[t][1][j], m));
            break;
        case 5: // Reed / hollow
            switch (t) {
            case 0: for (int k = 1; k <= MAXH; ++k) A(k, (((k & 1) ? 1.f : 0.05f) / std::pow((float)k, 0.8f)) * std::exp(-(float)k * (0.15f - 0.1f * m))); break;
            case 1: for (int k = 1; k <= MAXH; ++k) { const float d = (float)k - (6.f + 8.f * m); A(k, (1.f / std::pow((float)k, 0.6f)) * (0.3f + 1.5f * std::exp(-d * d / 20.f))); } break;
            case 2: for (int k = 1; k <= MAXH; k += 2) A(k, (1.f / (float)k) * (1.f + m * 0.5f * std::sin((float)k))); break;
            case 3: for (int k = 1; k <= MAXH; ++k) { const float d = (float)k - (4.f + 6.f * m); A(k, (1.f / std::pow((float)k, 0.7f)) * (0.5f + std::exp(-d * d / 12.f))); } break;
            case 4: for (int k = 1; k <= MAXH; ++k) { const float d = (float)k - (3.f + 3.f * m); A(k, (1.f / std::pow((float)k, 0.9f)) * (0.4f + std::exp(-d * d / 6.f))); } break;
            case 5: A(1, 1.f); for (int k = 2; k <= MAXH; ++k) { A(k, (k == 2 ? 0.2f * m : 0.f) + 0.05f * m * hsh(k * 5) / (float)k); h.p[k] = hsh(k * 3) * TWO_PI_; } break;
            case 6: pulse(h, 0.25f - 0.15f * m); break;
            default: for (int k = 1; k <= MAXH; ++k) A(k, (1.f / (float)k) * (1.f + std::cos((float)k * m * 1.2f))); break;
            } break;
        default: break;
        }
    }

    // time-domain recipes for folders 6 and 7
    void timeDomain(int folder, int t, float m, float* out)
    {
        for (int i = 0; i < N; ++i) {
            const float u = (float)i / (float)N, x = TWO_PI_ * u;
            float s = 0.f;
            if (folder == 6) {
                switch (t) {
                case 0: s = std::sin(x + m * 6.f * std::sin(2.f * x)); break;
                case 1: s = std::sin(x + m * 5.f * std::sin(3.f * x)); break;
                case 2: s = std::sin(x + m * 8.f * std::sin(5.f * x)); break;
                case 3: s = std::sin(x + m * 6.f * std::sin(7.f * x)); break;
                case 4: s = 0.6f * std::sin(x + m * 4.f * std::sin(3.f * x)) + 0.4f * std::sin(2.f * x + m * 3.f * std::sin(5.f * x)); break;
                case 5: s = std::sin(x + m * 10.f * std::sin(4.f * x)) + 0.5f * std::sin(3.f * x + m * 5.f * std::sin(x)); break;
                case 6: s = std::sin(2.f * x + m * 4.f * std::sin(3.f * x)) + 0.5f * m * std::sin(5.f * x); break;
                default: s = std::sin(x + m * 7.f * std::sin(11.f * x)); break;
                }
            } else {
                const float r = 1.f + m * 7.f;
                switch (t) {
                case 0: s = std::sin(TWO_PI_ * frac(u * r)); break;
                case 1: s = 2.f * frac(u * r) - 1.f; break;
                case 2: s = std::sin(TWO_PI_ * u * r) * (0.5f - 0.5f * std::cos(x)); break;
                case 3: s = std::sin(x + m * 6.f * std::sin(x)); break;
                case 4: s = std::sin(x + m * 6.f * std::sin(2.f * x)); break;
                case 5: s = std::sin(2.f * x + m * 5.f * std::sin(3.f * x)); break;
                case 6: { const float q = m * 7.f; const int r0 = (int)q; const float fr = q - (float)r0;
                          s = std::sin(x) * ((1.f - fr) * std::sin((float)(r0 + 1) * x) + fr * std::sin((float)(r0 + 2) * x)); } break;
                default: s = std::sin(TWO_PI_ * (u + m * 0.35f * std::sin(x))); break;
                }
            }
            out[i] = s;
        }
    }

    void normalise(float* d, int n, float peakTo)
    {
        float pk = 0.f; for (int i = 0; i < n; ++i) pk = juce::jmax(pk, std::fabs(d[i]));
        if (pk > 1.0e-6f) { const float g = peakTo / pk; for (int i = 0; i < n; ++i) d[i] *= g; }
    }
}

// ----------------------------------------------------------------------------
WtBank& WtBank::get() { static WtBank bank; return bank; }

WtBank::WtBank()
{
    for (auto& r : userReady) r.store(0);
    factory.assign((size_t)kFolders * kTables * kFrames * kLen, 0.f);
    user.assign((size_t)kUserSlots * kFrames * kLen, 0.f);

    std::vector<float> sinTab((size_t)N);
    for (int i = 0; i < N; ++i) sinTab[(size_t)i] = std::sin(TWO_PI_ * (float)i / (float)N);

    Harm h;
    for (int folder = 0; folder < kUserFolder; ++folder)
        for (int t = 0; t < kTables; ++t)
            for (int f = 0; f < kFrames; ++f)
            {
                float* out = &factory[(((size_t)folder * kTables + (size_t)t) * kFrames + (size_t)f) * kLen];
                const float m = (float)f / (float)(kFrames - 1);
                if (folder >= 6) timeDomain(folder, t, m, out);
                else {
                    recipe(folder, t, m, h);
                    for (int i = 0; i < N; ++i) {
                        float s = 0.f;
                        for (int k = 1; k <= MAXH; ++k) {
                            if (h.a[k] == 0.f) continue;
                            const int shift = (int)std::lround(h.p[k] / TWO_PI_ * (float)N);
                            s += h.a[k] * sinTab[(size_t)((k * i + shift) & (N - 1))];
                        }
                        out[i] = s;
                    }
                }
                normalise(out, kLen, 0.9f);
            }
}

const float* WtBank::frame(int folder, int table, int f) const
{
    folder = juce::jlimit(0, kFolders - 1, folder); f = juce::jlimit(0, kFrames - 1, f);
    if (folder == kUserFolder) {
        table = juce::jlimit(0, kUserSlots - 1, table);
        return &user[((size_t)table * kFrames + (size_t)f) * kLen];
    }
    table = juce::jlimit(0, kTables - 1, table);
    return &factory[(((size_t)folder * kTables + (size_t)table) * kFrames + (size_t)f) * kLen];
}

const char* WtBank::folderName(int folder) { return kFolderNames[juce::jlimit(0, kFolders - 1, folder)]; }

juce::String WtBank::tableName(int folder, int table) const
{
    if (folder == kUserFolder) {
        table = juce::jlimit(0, kUserSlots - 1, table);
        return userReady[(size_t)table].load() == 1 ? userNames[table] : juce::String("(empty slot)");
    }
    return kTableNames[juce::jlimit(0, 7, folder)][juce::jlimit(0, 7, table)];
}

juce::File WtBank::userDir()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("Hazel Bandz").getChildFile("MultiverseX").getChildFile("Wavetables");
}

bool WtBank::loadUser(int slot, const juce::File& file)
{
    if (slot < 0 || slot >= kUserSlots) return false;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(file));
    if (r == nullptr || r->lengthInSamples < 64 || r->lengthInSamples > 4000000) return false;
    const int L = (int)r->lengthInSamples;
    juce::AudioBuffer<float> buf((int)juce::jmax(1u, r->numChannels), L);
    r->read(&buf, 0, L, 0, true, true);
    const float* src = buf.getReadPointer(0);

    int frameLen = L, nSrc = 1;
    if (L >= 4096 && (L % 2048) == 0) { frameLen = 2048; nSrc = L / 2048; }     // Serum-style multi-frame table

    userReady[(size_t)slot].store(0);
    float* dst = &user[(size_t)slot * kFrames * kLen];
    auto at = [&](int fr, int j) { return src[fr * frameLen + (j % frameLen)]; };
    for (int f = 0; f < kFrames; ++f) {
        const float sp = nSrc > 1 ? (float)f / (float)(kFrames - 1) * (float)(nSrc - 1) : 0.f;
        const int s0 = (int)sp, s1 = juce::jmin(s0 + 1, nSrc - 1); const float sf = sp - (float)s0;
        for (int i = 0; i < kLen; ++i) {
            const float u = (float)i / (float)kLen * (float)frameLen;
            const int j0 = (int)u; const float jf = u - (float)j0;
            const float a = at(s0, j0) * (1.f - jf) + at(s0, j0 + 1) * jf;
            const float b = at(s1, j0) * (1.f - jf) + at(s1, j0 + 1) * jf;
            dst[f * kLen + i] = a * (1.f - sf) + b * sf;
        }
    }
    normalise(dst, kFrames * kLen, 0.9f);
    userNames[slot] = file.getFileNameWithoutExtension().substring(0, 28);
    userReady[(size_t)slot].store(1);
    return true;
}

int WtBank::scanUserFolder()
{
    auto dir = userDir();
    if (!dir.isDirectory()) return 0;
    auto files = dir.findChildFiles(juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac");
    std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) { return a.getFileName().compareIgnoreCase(b.getFileName()) < 0; });
    for (int s = 0; s < kDrawnSlot; ++s) { userReady[(size_t)s].store(0); userNames[s] = juce::String(); }
    int n = 0;
    for (auto& f : files) { if (n >= kDrawnSlot) break; if (loadUser(n, f)) ++n; }
    return n;
}

int WtBank::importUserFile(const juce::File& f)
{
    auto dir = userDir(); dir.createDirectory();
    auto dest = dir.getChildFile(f.getFileName());
    if (dest != f) f.copyFileTo(dest);
    scanUserFolder();
    for (int s = 0; s < kDrawnSlot; ++s)
        if (userReady[(size_t)s].load() == 1 && userNames[s] == dest.getFileNameWithoutExtension().substring(0, 28)) return s;
    return -1;
}

void WtBank::setDrawn(const std::vector<float>& pts)
{
    if (pts.size() < 2) return;
    const int n = (int)pts.size();
    userReady[(size_t)kDrawnSlot].store(0);
    float* dst = &user[(size_t)kDrawnSlot * kFrames * kLen];
    float mean = 0.f;
    for (int i = 0; i < kLen; ++i) {
        const float u = (float)i / (float)kLen * (float)n;
        const int a = (int)u; const float fr = u - (float)a;
        const float v0 = pts[(size_t)(a % n)], v1 = pts[(size_t)((a + 1) % n)];
        dst[i] = v0 + (v1 - v0) * fr; mean += dst[i];
    }
    mean /= (float)kLen;
    for (int i = 0; i < kLen; ++i) dst[i] -= mean;
    normalise(dst, kLen, 0.9f);
    for (int f = 1; f < kFrames; ++f) std::copy(dst, dst + kLen, dst + (size_t)f * kLen);
    userNames[kDrawnSlot] = "Drawn wave";
    userReady[(size_t)kDrawnSlot].store(1);
}

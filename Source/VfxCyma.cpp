// Cymatic visuals ported from the MULTIVERSEX 2 web app. Uses the layer's colours, speed, scale, density, react.
#include "Vfx.h"
#include <cmath>

void VfxRenderer::paintCyma(juce::Graphics& g, int kind)
{
    const float tau = juce::MathConstants<float>::twoPi, pi = juce::MathConstants<float>::pi;
    const float cx = W * 0.5f, cy = H * 0.5f, I = L_->intensity;
    const float R = juce::jmin(W, H) * 0.48f * (0.6f + L_->scale * 0.8f);
    // the lowest held note picks the figure
    int note = 48;
    for (int i = 0; i < 128; ++i) if (curVel[i] > 0.f) { note = i; break; }
    const float n = (float)(3 + (var_ % 10) + (note % 12) / 2);

    if (kind == 4) {                                  // seeded curves: a new concept every few seconds
        juce::Random s((juce::int64)((int)(t / 8.f) * 7919 + var_ * 131 + 1));
        const int curves = 3 + (int)(L_->density * 6.f);
        const float a = (float)(1 + s.nextInt(7)), b = (float)(2 + s.nextInt(9)), fold = (float)(2 + s.nextInt(11)), depth = 0.15f + s.nextFloat() * 0.5f;
        for (int c = 0; c < curves; ++c) {
            juce::Path path;
            for (int j = 0; j <= 360; ++j) {
                const float th = (float)j / 360.f * tau;
                const float rad = R * (0.3f + 0.7f * (float)(c + 1) / (float)curves)
                    * (1.f - depth + depth * std::sin(fold * th + t + (float)c * 0.4f) * std::cos(a * th - t * 0.5f) + lvl_ * 0.25f * std::sin(b * th));
                const float x = cx + rad * std::cos(th), y = cy + rad * std::sin(th);
                if (j == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
            }
            g.setColour(pick((float)c / (float)curves).withAlpha(juce::jlimit(0.f, 1.f, (0.5f + lvl_) * I)));
            g.strokePath(path, juce::PathStrokeType(1.4f));
        }
    }
    else if (kind == 0 || kind == 3) {
        const int rings = kind == 0 ? 5 + (int)(L_->density * 9.f) : 1;
        for (int r = 0; r < rings; ++r) {
            juce::Path path;
            for (int j = 0; j <= 240; ++j) {
                const float a = (float)j / 240.f * tau;
                float rad;
                if (kind == 0) {
                    const float ph = a * n + (r & 1 ? t : -t);
                    rad = R * (0.15f + 0.85f * (float)(r + 1) / (float)rings)
                        * (1.f + (std::sin(ph) + 0.4f * std::sin(3.f * ph)) * (0.04f + lvl_ * 0.14f));
                } else {
                    const float s = std::abs(std::sin(a * n * 0.5f + std::sin(t) * 0.5f));
                    rad = R * (0.5f + std::pow(s, 6.f) * (0.18f + lvl_ * 0.5f) + 0.04f * std::sin(a * 3.f + t * 2.f));
                }
                const float x = cx + rad * std::cos(a), y = cy + rad * std::sin(a);
                if (j == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
            }
            const auto col = pick((float)r / (float)rings).withAlpha(juce::jlimit(0.f, 1.f, (0.45f + lvl_) * I));
            g.setColour(col);
            if (kind == 3) g.fillPath(path);
            else g.strokePath(path, juce::PathStrokeType(1.5f));
        }
    }
    else if (kind == 1) {
        const int count = 400 + (int)(L_->density * 1600.f);
        if ((int)ps.size() != count) {
            ps.assign((size_t)count, P());
            for (auto& p : ps) { p.x = rng.nextFloat(); p.y = rng.nextFloat(); }
        }
        const float m = (float)(1 + (var_ % 10) % 5 + (note % 5)), q = m + 1.f + (float)(note % 3);
        g.setColour(pick(0.8f).withAlpha(juce::jlimit(0.f, 1.f, I)));
        for (auto& p : ps) {
            const float z = std::cos(q * pi * p.x) * std::cos(m * pi * p.y) - std::cos(m * pi * p.x) * std::cos(q * pi * p.y);
            const float j = (0.003f + std::abs(z) * (0.012f + lvl_ * 0.05f)) * juce::jmin(1.f, dt_ * 30.f);
            p.x = juce::jlimit(0.f, 1.f, p.x + (rng.nextFloat() - 0.5f) * j);
            p.y = juce::jlimit(0.f, 1.f, p.y + (rng.nextFloat() - 0.5f) * j);
            g.fillRect(cx - R + p.x * R * 2.f, cy - R + p.y * R * 2.f, 2.f, 2.f);
        }
    }
    else {
        const int cells = 24 + (int)(L_->density * 24.f);
        const float cw = R * 2.f / (float)cells;
        for (int i = 0; i < cells; ++i)
            for (int j = 0; j < cells; ++j) {
                const float u = ((float)i + 0.5f) / (float)cells * 2.f - 1.f, v = ((float)j + 0.5f) / (float)cells * 2.f - 1.f;
                if (u * u + v * v > 1.f) continue;
                float z = 0;
                for (int k = 0; k < 3; ++k) {
                    const float a = (float)k * pi / 3.f;
                    z += std::cos((u * std::cos(a) + v * std::sin(a)) * n * 2.f + std::sin(t + a) * (1.f + lvl_ * 3.f));
                }
                const float b = std::abs(z) / 3.f;
                g.setColour(pick(b).withAlpha(juce::jlimit(0.f, 1.f, b * b * (0.7f + lvl_) * I)));
                g.fillRect(cx - R + (float)i * cw, cy - R + (float)j * cw, cw + 0.5f, cw + 0.5f);
            }
    }
}

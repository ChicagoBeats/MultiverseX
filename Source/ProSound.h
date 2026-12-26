#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

namespace prosound {

// Final output stage: loudness boost into a stereo-linked look-ahead peak limiter.
class Master {
public:
    void prepare(double sampleRate)
    {
        len = std::max(8, (int)(sampleRate * 0.005));            // 5 ms look-ahead
        rel = (float)std::exp(-1.0 / (0.08 * sampleRate));       // 80 ms release
        smooth = (float)std::exp(-1.0 / (0.02 * sampleRate));
        dl.assign((size_t)len, 0.f); dr = dl; avg.assign((size_t)len, 1.f);
        qv = dl; qt.assign((size_t)len, 0);
        head = count = pos = 0; t = 0; env = 1.f; sum = (double)len; gain = -1.f;
    }
    int latency() const { return len - 1; }

    void process(float* L, float* R, int n, float boostDb)
    {
        const float target = std::pow(10.f, boostDb / 20.f);
        const float ceil = 0.955f;                               // -0.4 dBFS
        if (gain < 0.f) gain = target;
        for (int i = 0; i < n; ++i, ++t) {
            gain = target + smooth * (gain - target);
            float l = L[i] * gain, r = R != nullptr ? R[i] * gain : l;
            if (!std::isfinite(l)) l = 0.f;
            if (!std::isfinite(r)) r = 0.f;
            const float pk = std::max(std::abs(l), std::abs(r));
            const float need = pk > ceil ? ceil / pk : 1.f;

            // minimum of the needed gain over the look-ahead window
            if (count > 0 && qt[(size_t)head] <= t - len) { head = (head + 1) % len; --count; }
            while (count > 0 && qv[(size_t)((head + count - 1) % len)] >= need) --count;
            const size_t back = (size_t)((head + count) % len);
            qv[back] = need; qt[back] = t; ++count;
            const float hold = qv[(size_t)head];

            env = hold < env ? hold : hold + rel * (env - hold);
            sum += env - avg[(size_t)pos]; avg[(size_t)pos] = env;
            const float g = (float)(sum / len);

            dl[(size_t)pos] = l; dr[(size_t)pos] = r;
            pos = (pos + 1) % len;                               // now the oldest sample
            L[i] = std::clamp(dl[(size_t)pos] * g, -ceil, ceil);
            if (R != nullptr) R[i] = std::clamp(dr[(size_t)pos] * g, -ceil, ceil);
        }
    }
private:
    std::vector<float> dl, dr, avg, qv;
    std::vector<long long> qt;
    int len = 8, head = 0, count = 0, pos = 0;
    long long t = 0;
    float env = 1.f, rel = 0.f, smooth = 0.f, gain = -1.f;
    double sum = 8.0;
};

} // namespace prosound

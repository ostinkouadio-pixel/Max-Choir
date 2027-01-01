// Moteur audio de Batterie Pro (C++ pur, sans dependance, latence nulle)
#pragma once
#include <algorithm>
#include <cmath>

namespace bp {
constexpr float kPi = 3.14159265358979f;
inline float dbToLin(float db) { return std::pow(10.0f, db / 20.0f); }
inline float linToDb(float x)  { return 20.0f * std::log10(std::max(x, 1.0e-6f)); }

struct Params {
    float input = 0, hpf = 20, gate = -80, low = 0, mid = 0, midFreq = 500, high = 0,
          attack = 0, sustain = 0, thresh = 0, ratio = 1, release = 120, compMix = 100,
          drive = 0, width = 100, output = 0;
};

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] = {}, z2[2] = {};
    void set(float B0, float B1, float B2, float A0, float A1, float A2) {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    float run(float x, int c) {
        float y = b0 * x + z1[c];
        z1[c] = b1 * x - a1 * y + z2[c];
        z2[c] = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    void highPass(float sr, float f) {
        float w = 2 * kPi * f / sr, c = std::cos(w), al = std::sin(w) / 1.414f;
        set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak(float sr, float f, float db) {
        float A = std::pow(10.0f, db / 40), w = 2 * kPi * f / sr, c = std::cos(w), al = std::sin(w) / 2.0f;
        set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf(float sr, float f, float db, bool isHigh) {
        float A = std::pow(10.0f, db / 40), w = 2 * kPi * f / sr, c = std::cos(w);
        float al = std::sin(w) / 2 * 1.414f, k = 2 * std::sqrt(A) * al, s = isHigh ? -1.0f : 1.0f;
        set(A * ((A + 1) - s * (A - 1) * c + k),
            s * 2 * A * ((A - 1) - s * (A + 1) * c),
            A * ((A + 1) - s * (A - 1) * c - k),
            (A + 1) + s * (A - 1) * c + k,
            -s * 2 * ((A - 1) + s * (A + 1) * c),
            (A + 1) + s * (A - 1) * c - k);
    }
};

struct Env {
    float a = 0, r = 0, v = 0;
    void set(float sr, float attMs, float relMs) {
        a = std::exp(-1.0f / (0.001f * attMs * sr));
        r = std::exp(-1.0f / (0.001f * relMs * sr));
    }
    float run(float x) { float c = x > v ? a : r; v = x + c * (v - x); return v; }
};

class Engine {
public:
    void prepare(double sampleRate) { sr = (float) sampleRate; reset(); setParams(p); inG = inT; outG = outT; }
    void reset() {
        hp.reset(); lo.reset(); md.reset(); hi.reset();
        gateEnv.v = fastA.v = slowA.v = longS.v = shortS.v = compEnv.v = 0;
        gateGain = 1;
    }
    void setParams(const Params& n) {
        p = n;
        hp.highPass(sr, p.hpf);
        lo.shelf(sr, 90, p.low, false);
        md.peak(sr, std::min(p.midFreq, sr * 0.45f), p.mid);
        hi.shelf(sr, std::min(7000.0f, sr * 0.45f), p.high, true);
        gateEnv.set(sr, 0.1f, 80);
        fastA.set(sr, 0.3f, 60); slowA.set(sr, 20, 60);
        longS.set(sr, 1, 300);   shortS.set(sr, 1, 40);
        compEnv.set(sr, 8, p.release);
        inT = dbToLin(p.input); outT = dbToLin(p.output);
        smooth = std::exp(-1.0f / (0.01f * sr));
        gateClose = std::exp(-1.0f / (0.06f * sr));
        gateOpen = std::exp(-1.0f / (0.0005f * sr));
    }
    // r peut etre nul (piste mono)
    void process(float* l, float* r, int n) {
        const int ch = r ? 2 : 1;
        const float slope = 1.0f - 1.0f / std::max(p.ratio, 1.0f);
        const float makeup = -p.thresh * slope * 0.4f;
        const float mix = p.compMix * 0.01f, d = p.drive * 0.01f, k = 1 + 4 * d;
        for (int i = 0; i < n; ++i) {
            inG = inT + smooth * (inG - inT);
            outG = outT + smooth * (outG - outT);
            float s[2] = { l[i] * inG, r ? r[i] * inG : 0 };
            for (int c = 0; c < ch; ++c)
                {
                if (p.hpf > 20.5f) s[c] = hp.run(s[c], c);
                s[c] = hi.run(md.run(lo.run(s[c], c), c), c);
            }

            float det = std::max(std::fabs(s[0]), std::fabs(s[1]));
            // Gate (-80 = desactive)
            float target = 1;
            if (p.gate > -79.5f && linToDb(gateEnv.run(det)) < p.gate) target = 0.03f;
            gateGain = target + (target > gateGain ? gateOpen : gateClose) * (gateGain - target);

            // Transitoires
            float fa = linToDb(fastA.run(det)), sa = linToDb(slowA.run(det));
            float ls = linToDb(longS.run(det)), ss = linToDb(shortS.run(det));
            float tdb = 0;
            if (det > 1.0e-4f || ls > -60)
                tdb = p.attack * 0.01f * std::clamp(fa - sa, 0.0f, 12.0f)
                    + p.sustain * 0.01f * std::clamp(ls - ss, 0.0f, 12.0f);
            float g = gateGain * dbToLin(tdb);
            for (int c = 0; c < ch; ++c) s[c] *= g;

            // Compression (parallele selon compMix)
            float over = linToDb(compEnv.run(det * g)) - p.thresh;
            float cg = dbToLin(makeup - (over > 0 ? over * slope : 0));
            float cgMix = 1 - mix + mix * cg;
            for (int c = 0; c < ch; ++c) {
                s[c] *= cgMix;
                if (d > 0) s[c] = (1 - d) * s[c] + d * std::tanh(k * s[c]) / std::tanh(k) ;
            }
            if (r) {
                float m = 0.5f * (s[0] + s[1]), side = 0.5f * (s[0] - s[1]) * p.width * 0.01f;
                s[0] = m + side; s[1] = m - side;
            }
            l[i] = safety(s[0] * outG);
            if (r) r[i] = safety(s[1] * outG);
        }
    }
private:
    // Ecretage doux au-dessus de -1 dBFS : la sortie ne depasse jamais 0 dBFS
    static float safety(float x) {
        float a = std::fabs(x);
        return a <= 0.89f ? x : std::copysign(0.89f + 0.11f * std::tanh((a - 0.89f) / 0.11f), x);
    }
    float sr = 44100, inG = 1, inT = 1, outG = 1, outT = 1, smooth = 0, gateGain = 1, gateOpen = 0, gateClose = 0;
    Params p;
    Biquad hp, lo, md, hi;
    Env gateEnv, fastA, slowA, longS, shortS, compEnv;
};
} // namespace bp

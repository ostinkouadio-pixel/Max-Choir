#pragma once
// Moteur sonore de Max Choir. C++ standard uniquement (testable sans JUCE).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace choir
{
constexpr float kPi = 3.14159265358979323846f;

struct Params
{
    int   voices     = 12;    // 2..32
    float detune     = 14.0f; // cents, 0..50
    float timing     = 30.0f; // ms, 0..80
    float width      = 0.8f;  // 0..1
    float octaveLow  = 0.2f;  // 0..1
    float octaveHigh = 0.1f;  // 0..1
    float space      = 0.3f;  // 0..1
    float mix        = 0.7f;  // 0..1
    float outputDb   = 0.0f;  // -24..+12
};

// Ligne à retard circulaire avec interpolation cubique.
class Delay
{
public:
    void prepare (int size)
    {
        int n = 1;
        while (n < size + 4) n <<= 1;
        data.assign ((std::size_t) n, 0.0f);
        mask = n - 1;
        pos = 0;
    }
    void clear() { std::fill (data.begin(), data.end(), 0.0f); }
    void push (float x) { pos = (pos + 1) & mask; data[(std::size_t) pos] = x; }
    float read (float d) const // d en échantillons, >= 1
    {
        const int i = (int) d;
        const float f = d - (float) i;
        const float a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2);
        return b + 0.5f * f * (c - a + f * (2.0f * a - 5.0f * b + 4.0f * c - e
                                            + f * (3.0f * (b - c) + e - a)));
    }
    float at (int d) const { return data[(std::size_t) ((pos - d) & mask)]; }

private:
    std::vector<float> data;
    int mask = 0, pos = 0;
};

// Transposeur à deux têtes de lecture en fondu croisé (pour les octaves).
class Shifter
{
public:
    void prepare (double sr, float r)
    {
        ratio = r;
        window = (float) (sr * 0.045);
        line.prepare ((int) window + 8);
        phase = 0.0f;
    }
    void clear() { line.clear(); phase = 0.0f; }
    float process (float x)
    {
        line.push (x);
        phase += (1.0f - ratio) / window;
        phase -= std::floor (phase);
        const float p2 = phase < 0.5f ? phase + 0.5f : phase - 0.5f;
        const float s = std::sin (kPi * phase);
        const float g = s * s; // les deux gains font toujours 1
        return g * line.read (2.0f + phase * window) + (1.0f - g) * line.read (2.0f + p2 * window);
    }

private:
    Delay line;
    float ratio = 1.0f, window = 1.0f, phase = 0.0f;
};

// Réverbération à 8 lignes (matrice de Householder), grande salle.
class Reverb
{
public:
    void prepare (double sr)
    {
        static const float ms[8] = { 31.3f, 37.9f, 41.7f, 47.3f, 53.9f, 61.1f, 67.7f, 73.1f };
        for (int i = 0; i < 8; ++i)
        {
            len[i] = (int) (ms[i] * 0.001 * sr);
            lines[i].prepare (len[i]);
            gain[i] = std::pow (10.0f, -3.0f * ms[i] * 0.001f / 3.2f); // RT60 = 3,2 s
        }
        damp = 1.0f - std::exp (-2.0f * kPi * 6000.0f / (float) sr);
        clear();
    }
    void clear()
    {
        for (auto& l : lines) l.clear();
        lp.fill (0.0f);
    }
    void process (float inL, float inR, float& outL, float& outR)
    {
        float v[8], sum = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            lp[(std::size_t) i] += damp * (lines[i].at (len[i] - 1) - lp[(std::size_t) i]);
            v[i] = lp[(std::size_t) i];
            sum += v[i];
        }
        outL = 0.35f * (v[0] - v[1] + v[2] - v[3] + v[4] - v[5] + v[6] - v[7]);
        outR = 0.35f * (v[0] + v[1] - v[2] - v[3] + v[4] + v[5] - v[6] - v[7]);
        for (int i = 0; i < 8; ++i)
            lines[i].push ((v[i] - 0.25f * sum) * gain[i] + 0.5f * ((i & 1) ? inR : inL));
    }

private:
    Delay lines[8];
    std::array<float, 8> lp {};
    int len[8] {};
    float gain[8] {}, damp = 1.0f;
};

class Engine
{
public:
    static constexpr int kMaxVoices = 32;
    static constexpr int kOctaveVoices = 4; // par octave

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const int maxDelay = (int) (sr * 0.2);
        dry.prepare (maxDelay);
        low.prepare (maxDelay);
        high.prepare (maxDelay);
        down.prepare (sr, 0.5f);
        up.prepare (sr, 2.0f);
        reverb.prepare (sr);
        smooth = 1.0f - std::exp (-1.0f / (float) (0.05 * sr));

        for (int i = 0; i < kTotal; ++i)
        {
            auto& v = voice[(std::size_t) i];
            // Suites quasi aléatoires : toujours le même chœur à chaque lecture.
            v.spread = frac (0.5f + 0.6180339f * (float) i);
            v.rate1 = 0.35f + 0.65f * frac (0.1f + 0.7548777f * (float) i);
            v.rate2 = 1.3f + 1.9f * frac (0.3f + 0.5698403f * (float) i);
            v.ph1 = frac (0.7f * (float) i + 0.13f);
            v.ph2 = frac (0.37f * (float) i + 0.71f);
            const int k = i < kMaxVoices ? i : i - kMaxVoices;
            const float side = (k & 1) ? 1.0f : -1.0f;
            v.pan = side * (1.0f - 0.75f * frac (0.4142136f * (float) (k / 2)));
        }
        reset();
    }

    void reset()
    {
        dry.clear(); low.clear(); high.clear();
        down.clear(); up.clear(); reverb.clear();
        primed = false;
    }

    // Traite sur place. left et right contiennent l'entrée (identiques si mono).
    void process (float* left, float* right, int numSamples, const Params& p)
    {
        updateTargets (p);
        for (int n = 0; n < numSamples; ++n)
        {
            const float inL = left[n], inR = right[n];
            const float mono = 0.5f * (inL + inR);
            dry.push (mono);
            low.push (down.process (mono));
            high.push (up.process (mono));

            float wetL = 0.0f, wetR = 0.0f;
            for (int i = 0; i < kTotal; ++i)
            {
                auto& v = voice[(std::size_t) i];
                v.gain += smooth * (v.gainT - v.gain);
                v.base += smooth * 0.15f * (v.baseT - v.base); // lent : pas de saut de hauteur
                v.d1 += smooth * (v.d1T - v.d1);
                v.d2 += smooth * (v.d2T - v.d2);
                v.gl += smooth * (v.glT - v.gl);
                v.gr += smooth * (v.grT - v.gr);
                v.ph1 = frac (v.ph1 + v.rate1 / (float) sr);
                v.ph2 = frac (v.ph2 + v.rate2 / (float) sr);
                if (v.gain < 1.0e-5f) continue;

                const float d = v.base + v.d1 * (1.0f + std::sin (2.0f * kPi * v.ph1))
                                       + v.d2 * (1.0f + std::sin (2.0f * kPi * v.ph2));
                const Delay& src = i < kMaxVoices ? dry : (i < kMaxVoices + kOctaveVoices ? low : high);
                const float s = src.read (d) * v.gain;
                wetL += s * v.gl;
                wetR += s * v.gr;
            }

            space += smooth * (spaceT - space);
            mix += smooth * (mixT - mix);
            out += smooth * (outT - out);

            float revL, revR;
            reverb.process (wetL, wetR, revL, revR);
            wetL += space * (revL - 0.3f * wetL);
            wetR += space * (revR - 0.3f * wetR);

            const float dryGain = std::cos (0.5f * kPi * mix), wetGain = std::sin (0.5f * kPi * mix);
            left[n]  = out * (dryGain * inL + wetGain * softClip (wetL));
            right[n] = out * (dryGain * inR + wetGain * softClip (wetR));
        }
    }

private:
    static constexpr int kTotal = kMaxVoices + 2 * kOctaveVoices;

    struct Voice
    {
        float spread = 0, pan = 0, rate1 = 1, rate2 = 2, ph1 = 0, ph2 = 0;
        float gain = 0, base = 2, d1 = 0, d2 = 0, gl = 0, gr = 0;
        float gainT = 0, baseT = 2, d1T = 0, d2T = 0, glT = 0, grT = 0;
    };

    static float frac (float x) { return x - std::floor (x); }

    // Protège contre la saturation numérique quand toutes les voix s'additionnent.
    static float softClip (float x)
    {
        const float a = std::fabs (x);
        return a <= 0.7f ? x : std::copysign (0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f), x);
    }

    void updateTargets (const Params& p)
    {
        const int n = std::clamp (p.voices, 2, kMaxVoices);
        const float norm = 1.0f / std::sqrt ((float) n);
        const float octNorm = 1.0f / std::sqrt ((float) kOctaveVoices);
        const float cents = std::clamp (p.detune, 0.0f, 50.0f);
        // Écart de hauteur voulu -> pente maximale du retard.
        const float slope = std::pow (2.0f, cents / 1200.0f) - 1.0f;

        for (int i = 0; i < kTotal; ++i)
        {
            auto& v = voice[(std::size_t) i];
            if (i < kMaxVoices)                      v.gainT = i < n ? norm : 0.0f;
            else if (i < kMaxVoices + kOctaveVoices) v.gainT = octNorm * p.octaveLow;
            else                                     v.gainT = octNorm * p.octaveHigh;

            const float amount = 0.4f + 0.6f * frac (v.spread * 3.0f);
            v.d1T = 0.75f * amount * slope / (2.0f * kPi * v.rate1) * (float) sr;
            v.d2T = 0.25f * amount * slope / (2.0f * kPi * v.rate2) * (float) sr;
            v.baseT = 2.0f + (float) sr * 0.001f * (4.0f + v.spread * std::clamp (p.timing, 0.0f, 80.0f));

            const float angle = 0.25f * kPi * (1.0f + v.pan * p.width);
            v.glT = std::cos (angle) * 1.4142136f;
            v.grT = std::sin (angle) * 1.4142136f;
        }
        spaceT = std::clamp (p.space, 0.0f, 1.0f);
        mixT = std::clamp (p.mix, 0.0f, 1.0f);
        outT = std::pow (10.0f, p.outputDb / 20.0f);

        if (! primed) // premier bloc : pas de glissement depuis zéro
        {
            for (auto& v : voice)
            {
                v.gain = v.gainT; v.base = v.baseT; v.d1 = v.d1T;
                v.d2 = v.d2T; v.gl = v.glT; v.gr = v.grT;
            }
            space = spaceT; mix = mixT; out = outT;
            primed = true;
        }
    }

    std::array<Voice, kTotal> voice {};
    Delay dry, low, high;
    Shifter down, up;
    Reverb reverb;
    double sr = 44100.0;
    float smooth = 1.0f, space = 0, mix = 0, out = 1, spaceT = 0, mixT = 0, outT = 1;
    bool primed = false;
};
} // namespace choir

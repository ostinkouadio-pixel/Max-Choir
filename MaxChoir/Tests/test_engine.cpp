#include "../Source/ChoirEngine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

static void run (double sr, const choir::Params& p, int block, const char* name)
{
    choir::Engine e;
    e.prepare (sr);
    std::vector<float> l ((std::size_t) block), r (l);
    double peak = 0, rms = 0, diff = 0, tail = 0, phase = 0;
    const long total = (long) (sr * 10), stop = (long) (sr * 3);
    const auto t0 = std::chrono::steady_clock::now();
    for (long pos = 0; pos < total; pos += block)
    {
        for (int i = 0; i < block; ++i)
        {
            phase += 220.0 / sr;
            l[(std::size_t) i] = r[(std::size_t) i] = pos + i < stop ? 0.5f * (float) std::sin (6.283185307 * phase) : 0.0f;
        }
        e.process (l.data(), r.data(), block, p);
        for (int i = 0; i < block; ++i)
        {
            const float a = l[(std::size_t) i], b = r[(std::size_t) i];
            if (! std::isfinite (a) || ! std::isfinite (b)) { std::puts ("ECHEC : valeur invalide"); std::exit (1); }
            peak = std::max (peak, (double) std::max (std::fabs (a), std::fabs (b)));
            if (pos < stop) { rms += a * a; diff += (a - b) * (a - b); }
            if (pos > total - sr) tail = std::max (tail, (double) std::fabs (a));
        }
    }
    const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    std::printf ("%-12s sr=%6.0f crete=%.2f rms=%.3f stereo=%.3f queue=%.5f CPU=%.1f%%\n",
                 name, sr, peak, std::sqrt (rms / stop), std::sqrt (diff / stop), tail, secs * 10.0);
}

int main()
{
    choir::Params def, max, dry, mono;
    max.voices = 32; max.detune = 50; max.timing = 80; max.width = 1; max.octaveLow = 1;
    max.octaveHigh = 1; max.space = 1; max.mix = 1;
    dry.mix = 0; mono.width = 0; mono.space = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        run (sr, def, 512, "defaut");
        run (sr, max, 64, "maximum");
    }
    run (48000, dry, 1, "mix=0");
    run (48000, mono, 4096, "largeur=0");
}

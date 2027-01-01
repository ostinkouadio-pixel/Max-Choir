#include "../Source/Presets.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

static void loop(std::vector<float>& l, std::vector<float>& r, int sr) {
    l.assign(sr * 4, 0); r = l; std::srand(1);
    for (size_t i = 0; i < l.size(); ++i) {
        float t = (i % (sr / 2)) / (float) sr, h = (i % (sr / 8)) / (float) sr;
        float kick = 0.5f * std::sin(2 * bp::kPi * 60 * t) * std::exp(-t * 18);
        float hat = 0.1f * (std::rand() / (float) RAND_MAX * 2 - 1) * std::exp(-h * 80);
        l[i] = kick + hat; r[i] = kick - hat;
    }
}
int main() {
    int fails = 0;
    for (int sr : {44100, 48000, 96000, 192000})
        for (const auto& pr : bp::presets) {
            std::vector<float> l, r; loop(l, r, sr);
            auto ref = l;
            bp::Engine e; e.setParams(pr.p); e.prepare(sr);
            for (size_t i = 0; i < l.size(); i += 256)
                e.process(&l[i], &r[i], (int) std::min<size_t>(256, l.size() - i));
            float peak = 0, diff = 0; bool bad = false;
            for (size_t i = 0; i < l.size(); ++i) {
                bad |= !std::isfinite(l[i]) || !std::isfinite(r[i]);
                peak = std::max(peak, std::max(std::fabs(l[i]), std::fabs(r[i])));
                diff = std::max(diff, std::fabs(l[i] - ref[i]));
            }
            bool neutral = &pr == &bp::presets[0];
            bool ko = bad || peak > 1.0f || (neutral && diff > 0.01f);
            fails += ko;
            if (sr == 48000) std::printf("%-22s crete %6.1f dB%s\n", pr.name, bp::linToDb(peak), ko ? "  ECHEC" : "");
            else if (ko) std::printf("ECHEC %s a %d Hz (crete %.2f)\n", pr.name, sr, peak);
        }
    std::printf("%d preset(s), %d echec(s)\n", bp::numPresets, fails);
    return fails != 0;
}

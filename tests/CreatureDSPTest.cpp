#include "CreatureDSP.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
    constexpr int sr = 48000;
    constexpr int block = 256;
    constexpr int total = sr * 2;
    std::array<std::vector<float>, 2> audio{std::vector<float>(total), std::vector<float>(total)};
    for (int i = 0; i < total; ++i) {
        const float t = static_cast<float>(i) / sr;
        const float vowel = 0.22f * std::sin(2.0f * 3.14159265f * 220.0f * t)
                          + 0.10f * std::sin(2.0f * 3.14159265f * 440.0f * t)
                          + 0.05f * std::sin(2.0f * 3.14159265f * 880.0f * t);
        audio[0][i] = audio[1][i] = vowel;
    }

    creature::CreatureDSP dsp;
    dsp.prepare(sr, block, 2);
    creature::Parameters p;
    p.mix = 1.0f; p.bands = 32; p.carrierTranspose = -12.0f;
    dsp.setParameters(p);
    for (int offset = 0; offset < total; offset += block) {
        const int count = std::min(block, total - offset);
        float* ptrs[] = {audio[0].data() + offset, audio[1].data() + offset};
        dsp.process(ptrs, 2, count);
    }

    double energy = 0.0;
    for (float x : audio[0]) { assert(std::isfinite(x)); energy += x * x; }
    const float tracked = dsp.trackedFrequencyHz();
    std::cout << "energy=" << energy / total << " trackedHz=" << tracked << '\n';
    assert(energy > 0.001);
    assert(tracked > 180.0f && tracked < 260.0f);
}


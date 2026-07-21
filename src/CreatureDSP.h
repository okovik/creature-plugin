#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace creature {

struct Parameters {
    float mix = 1.0f;
    float outputDb = -6.0f;
    float carrierTranspose = -24.0f;
    float formantShift = -2.0f;
    float tracking = 0.85f;
    float attackMs = 2.0f;
    float releaseMs = 35.0f;
    float air = 0.18f;
    float glass = 0.12f;
    float stereo = 0.35f;
    float pulseBlend = 0.15f;
    float noiseBlend = 0.06f;
    int bands = 32;
};

class CreatureDSP {
public:
    static constexpr int maxBands = 64;

    void prepare(double sampleRate, int maximumBlockSize, int channels);
    void reset();
    void setParameters(const Parameters& parameters) noexcept;
    const Parameters& parameters() const noexcept { return params_; }

    // Non-interleaved in-place processing. Supports mono or stereo.
    void process(float* const* channels, int channelCount, int sampleCount) noexcept;
    float trackedFrequencyHz() const noexcept { return smoothedPitchHz_; }

private:
    struct Biquad {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float z1 = 0, z2 = 0;
        float process(float x) noexcept;
        void setBandPass(float frequency, float q, float sampleRate) noexcept;
        void setHighPass(float frequency, float q, float sampleRate) noexcept;
        void reset() noexcept { z1 = z2 = 0; }
    };

    struct Band {
        std::array<Biquad, 2> modulator;
        std::array<Biquad, 2> carrier;
        std::array<float, 2> envelope{};
        float frequency = 1000.0f;
    };

    void rebuildBank() noexcept;
    void updatePitch(float monoInput) noexcept;
    float makeCarrier(float pitchHz, float detune, int channel) noexcept;
    static float dbToGain(float db) noexcept;

    Parameters params_{};
    double sampleRate_ = 44100.0;
    int channels_ = 2;
    int activeBands_ = 32;
    int pitchCounter_ = 0;
    int pitchWrite_ = 0;
    uint32_t noiseState_ = 0x12345678u;
    float smoothedPitchHz_ = 110.0f;
    float lastReliablePitchHz_ = 110.0f;
    std::array<float, 2048> pitchBuffer_{};
    std::array<float, 2> sawPhase_{};
    std::array<float, 2> subPhase_{};
    std::array<Biquad, 2> airHighPass_{};
    std::array<std::array<Biquad, 3>, 2> glassResonators_{};
    std::array<Band, maxBands> bank_{};
};

} // namespace creature


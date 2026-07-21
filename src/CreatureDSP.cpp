#include "CreatureDSP.h"

#include <algorithm>
#include <cmath>

namespace creature {
namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr float minBandHz = 90.0f;
constexpr float maxBandHz = 12000.0f;

float clamp(float v, float lo, float hi) noexcept { return std::max(lo, std::min(v, hi)); }
}

float CreatureDSP::Biquad::process(float x) noexcept {
    const float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
}

void CreatureDSP::Biquad::setBandPass(float frequency, float q, float sampleRate) noexcept {
    frequency = clamp(frequency, 20.0f, sampleRate * 0.47f);
    const float w = 2.0f * pi * frequency / sampleRate;
    const float alpha = std::sin(w) / (2.0f * std::max(q, 0.05f));
    const float inv = 1.0f / (1.0f + alpha);
    b0 = alpha * inv; b1 = 0.0f; b2 = -alpha * inv;
    a1 = -2.0f * std::cos(w) * inv; a2 = (1.0f - alpha) * inv;
}

void CreatureDSP::Biquad::setHighPass(float frequency, float q, float sampleRate) noexcept {
    const float w = 2.0f * pi * frequency / sampleRate;
    const float alpha = std::sin(w) / (2.0f * q);
    const float inv = 1.0f / (1.0f + alpha);
    b0 = (1.0f + std::cos(w)) * 0.5f * inv;
    b1 = -(1.0f + std::cos(w)) * inv;
    b2 = b0;
    a1 = -2.0f * std::cos(w) * inv;
    a2 = (1.0f - alpha) * inv;
}

float CreatureDSP::dbToGain(float db) noexcept { return std::pow(10.0f, db / 20.0f); }

void CreatureDSP::prepare(double sampleRate, int, int channels) {
    sampleRate_ = std::max(8000.0, sampleRate);
    channels_ = std::clamp(channels, 1, 2);
    rebuildBank();
    reset();
}

void CreatureDSP::reset() {
    pitchBuffer_.fill(0.0f);
    pitchCounter_ = pitchWrite_ = 0;
    sawPhase_.fill(0.0f); subPhase_.fill(0.0f);
    smoothedPitchHz_ = 110.0f;
    lastReliablePitchHz_ = 0.0f;
    for (auto& b : bank_) {
        b.envelope.fill(0.0f);
        for (auto& f : b.modulator) f.reset();
        for (auto& f : b.carrier) f.reset();
    }
    for (auto& f : airHighPass_) f.reset();
    for (auto& channel : glassResonators_) for (auto& f : channel) f.reset();
}

void CreatureDSP::setParameters(const Parameters& p) noexcept {
    const int oldBands = activeBands_;
    params_ = p;
    params_.mix = clamp(params_.mix, 0.0f, 1.0f);
    params_.tracking = clamp(params_.tracking, 0.0f, 1.0f);
    params_.air = clamp(params_.air, 0.0f, 1.0f);
    params_.glass = clamp(params_.glass, 0.0f, 1.0f);
    params_.stereo = clamp(params_.stereo, 0.0f, 1.0f);
    params_.bands = std::clamp(params_.bands, 8, maxBands);
    activeBands_ = params_.bands;
    if (activeBands_ != oldBands) rebuildBank();
}

void CreatureDSP::rebuildBank() noexcept {
    activeBands_ = std::clamp(params_.bands, 8, maxBands);
    const float hi = std::min(maxBandHz, static_cast<float>(sampleRate_) * 0.44f);
    const float ratio = std::pow(hi / minBandHz, 1.0f / std::max(1, activeBands_ - 1));
    const float q = std::max(1.2f, 0.72f / (ratio - 1.0f));
    float frequency = minBandHz;
    for (int i = 0; i < activeBands_; ++i) {
        bank_[i].frequency = frequency;
        for (int ch = 0; ch < 2; ++ch) {
            bank_[i].modulator[ch].setBandPass(frequency, q, static_cast<float>(sampleRate_));
            bank_[i].carrier[ch].setBandPass(frequency, q, static_cast<float>(sampleRate_));
        }
        frequency *= ratio;
    }
    for (auto& f : airHighPass_) f.setHighPass(4200.0f, 0.707f, static_cast<float>(sampleRate_));
    constexpr float glassHz[3] = { 2470.0f, 3910.0f, 6730.0f };
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 3; ++i)
            glassResonators_[ch][i].setBandPass(glassHz[i] * (ch ? 1.009f : 1.0f), 18.0f, static_cast<float>(sampleRate_));
}

void CreatureDSP::updatePitch(float input) noexcept {
    pitchBuffer_[pitchWrite_] = input;
    pitchWrite_ = (pitchWrite_ + 1) % static_cast<int>(pitchBuffer_.size());
    if (++pitchCounter_ < 256) return;
    pitchCounter_ = 0;

    // Downsampled normalized autocorrelation. Deliberately conservative: silence
    // holds the previous note instead of making the carrier jump randomly.
    constexpr int n = 768;
    std::array<float, n> frame{};
    float energy = 0.0f;
    for (int i = 0; i < n; ++i) {
        const int index = (pitchWrite_ - 1 - i * 2 + static_cast<int>(pitchBuffer_.size()) * 3)
                        % static_cast<int>(pitchBuffer_.size());
        frame[n - 1 - i] = pitchBuffer_[index];
        energy += frame[n - 1 - i] * frame[n - 1 - i];
    }
    if (energy < 0.001f) return;

    const float ds = static_cast<float>(sampleRate_ * 0.5);
    const int minLag = std::max(8, static_cast<int>(ds / 800.0f));
    const int maxLag = std::min(n / 2, static_cast<int>(ds / 55.0f));
    float best = 0.0f; int bestLag = 0;
    for (int lag = minLag; lag <= maxLag; ++lag) {
        float xy = 0, xx = 0, yy = 0;
        for (int i = lag; i < n; ++i) {
            xy += frame[i] * frame[i - lag];
            xx += frame[i] * frame[i];
            yy += frame[i - lag] * frame[i - lag];
        }
        const float score = xy / std::sqrt(xx * yy + 1.0e-12f);
        if (score > best) { best = score; bestLag = lag; }
    }
    if (best > 0.42f && bestLag > 0) {
        float detected = ds / static_cast<float>(bestLag);
        if (lastReliablePitchHz_ > 0.0f) {
            while (detected > lastReliablePitchHz_ * 1.9f) detected *= 0.5f;
            while (detected < lastReliablePitchHz_ * 0.52f) detected *= 2.0f;
        }
        lastReliablePitchHz_ = clamp(detected, 55.0f, 800.0f);
    }
}

float CreatureDSP::makeCarrier(float pitchHz, float detune, int channel) noexcept {
    const float ratio = std::pow(2.0f, (params_.carrierTranspose + detune) / 12.0f);
    const float frequency = clamp(pitchHz * ratio, 18.0f, 4000.0f);
    sawPhase_[channel] += frequency / static_cast<float>(sampleRate_);
    subPhase_[channel] += frequency * 0.5f / static_cast<float>(sampleRate_);
    sawPhase_[channel] -= std::floor(sawPhase_[channel]);
    subPhase_[channel] -= std::floor(subPhase_[channel]);
    const float saw = 2.0f * sawPhase_[channel] - 1.0f;
    const float pulse = sawPhase_[channel] < 0.28f ? 1.0f : -1.0f;
    const float sub = std::sin(2.0f * pi * subPhase_[channel]);
    noiseState_ ^= noiseState_ << 13; noiseState_ ^= noiseState_ >> 17; noiseState_ ^= noiseState_ << 5;
    const float noise = static_cast<float>(static_cast<int32_t>(noiseState_)) / 2147483648.0f;
    return 0.62f * saw + params_.pulseBlend * pulse + 0.22f * sub + params_.noiseBlend * noise;
}

void CreatureDSP::process(float* const* channels, int channelCount, int sampleCount) noexcept {
    if (!channels || sampleCount <= 0) return;
    channelCount = std::clamp(channelCount, 1, channels_);
    const float attack = std::exp(-1.0f / (0.001f * std::max(params_.attackMs, 0.1f) * static_cast<float>(sampleRate_)));
    const float release = std::exp(-1.0f / (0.001f * std::max(params_.releaseMs, 1.0f) * static_cast<float>(sampleRate_)));
    const float formantBands = params_.formantShift / 12.0f * (activeBands_ - 1)
                             / std::log2(std::min(maxBandHz, static_cast<float>(sampleRate_) * 0.44f) / minBandHz);
    const float output = dbToGain(params_.outputDb) * (50.0f / std::sqrt(static_cast<float>(activeBands_)));

    for (int s = 0; s < sampleCount; ++s) {
        const float dryL = channels[0][s];
        const float dryR = channelCount > 1 ? channels[1][s] : dryL;
        const float mono = 0.5f * (dryL + dryR);
        updatePitch(mono);
        smoothedPitchHz_ += 0.0025f * (lastReliablePitchHz_ - smoothedPitchHz_);

        for (int ch = 0; ch < channelCount; ++ch) {
            const float dry = channels[ch][s];
            const float detune = ch == 0 ? -params_.stereo * 0.09f : params_.stereo * 0.09f;
            const float carrier = makeCarrier(smoothedPitchHz_, detune, ch);
            float wet = 0.0f;
            for (int i = 0; i < activeBands_; ++i) {
                const float mod = bank_[i].modulator[ch].process(dry);
                const float level = std::abs(mod);
                const float coefficient = level > bank_[i].envelope[ch] ? attack : release;
                bank_[i].envelope[ch] = coefficient * bank_[i].envelope[ch] + (1.0f - coefficient) * level;
                const int sourceBand = std::clamp(static_cast<int>(std::round(i - formantBands)), 0, activeBands_ - 1);
                const float shapedCarrier = bank_[i].carrier[ch].process(carrier);
                wet += shapedCarrier * bank_[sourceBand].envelope[ch];
            }
            const float air = airHighPass_[ch].process(dry) * params_.air;
            float glass = 0.0f;
            for (auto& resonator : glassResonators_[ch]) glass += resonator.process(wet + air * 0.3f);
            wet = wet * output + air + glass * params_.glass * 1.8f;
            wet = std::tanh(wet * 1.4f) / 1.4f;
            channels[ch][s] = dry + params_.mix * (wet - dry);
        }
    }
}

} // namespace creature

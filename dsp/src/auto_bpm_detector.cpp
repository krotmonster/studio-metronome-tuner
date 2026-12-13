#include "auto_bpm_detector.hpp"

#include <algorithm>
#include <cmath>

namespace studio_dsp {

namespace {
constexpr float kMinBpm = 45.0f;
constexpr float kMaxBpm = 220.0f;
} // namespace

AutoBpmDetector::AutoBpmDetector(double sampleRate) {
    setSampleRate(sampleRate);
    reset();
}

void AutoBpmDetector::setSampleRate(double sampleRate) {
    if (sampleRate < 8000.0 || sampleRate > 192000.0) {
        return;
    }
    sampleRate_ = sampleRate;
    hopSize_ = std::max<size_t>(128, static_cast<size_t>(std::round(sampleRate_ * 0.0106667)));
    onsetRateHz_ = sampleRate_ / static_cast<double>(hopSize_);
    historySize_ = std::max<size_t>(256, static_cast<size_t>(std::round(onsetRateHz_ * 5.2)));

    hopAccum_.assign(hopSize_, 0.0f);
    onsetHistory_.assign(historySize_, 0.0f);
}

void AutoBpmDetector::reset() {
    std::fill(hopAccum_.begin(), hopAccum_.end(), 0.0f);
    std::fill(onsetHistory_.begin(), onsetHistory_.end(), 0.0f);
    waveformBars_.fill(0.08f);
    hopFill_ = 0;
    prevSample_ = 0.0f;
    prevFluxEnergy_ = 0.0f;
    onsetWritePos_ = 0;
    onsetCount_ = 0;
    hopsSinceEstimate_ = 0;
    waveWritePos_ = 0;
    lastReading_ = AutoBpmReading{};
}

void AutoBpmDetector::pushSamples(const float* samples, size_t count) {
    if (!samples || count == 0 || hopSize_ == 0) {
        return;
    }

    for (size_t i = 0; i < count; ++i) {
        hopAccum_[hopFill_++] = samples[i];
        if (hopFill_ >= hopSize_) {
            hopFill_ = 0;
            processHop(hopAccum_.data());
        }
    }
}

void AutoBpmDetector::processHop(const float* hopSamples) {
    double sumSq = 0.0;
    double hpSumSq = 0.0;

    for (size_t i = 0; i < hopSize_; ++i) {
        const float s = hopSamples[i];
        const float hp = s - prevSample_;
        prevSample_ = s;
        sumSq += static_cast<double>(s) * static_cast<double>(s);
        hpSumSq += static_cast<double>(hp) * static_cast<double>(hp);
    }

    const float rms = static_cast<float>(std::sqrt(sumSq / static_cast<double>(hopSize_)));
    const float hpRms = static_cast<float>(std::sqrt(hpSumSq / static_cast<double>(hopSize_)));
    const float combinedEnergy = std::log1p(25.0f * (0.65f * rms + 0.35f * hpRms));

    // Positive onset flux captures attack transients while ignoring decay tails
    const float flux = std::max(0.0f, combinedEnergy - prevFluxEnergy_);
    prevFluxEnergy_ = 0.72f * prevFluxEnergy_ + 0.28f * combinedEnergy;

    onsetHistory_[onsetWritePos_] = flux;
    onsetWritePos_ = (onsetWritePos_ + 1) % historySize_;
    if (onsetCount_ < historySize_) {
        ++onsetCount_;
    }

    // Update live waveform bars for UI
    const float barVal = std::clamp(rms * 6.0f + flux * 1.4f, 0.08f, 1.0f);
    waveformBars_[waveWritePos_] = barVal;
    waveWritePos_ = (waveWritePos_ + 1) % kWaveformBars;

    lastReading_.inputLevel = std::clamp(rms * 4.5f, 0.0f, 1.0f);

    ++hopsSinceEstimate_;
    // Estimate every ~120 ms once we have at least ~2 seconds of audio
    const size_t minFrames = static_cast<size_t>(std::round(onsetRateHz_ * 2.0));
    const size_t updateStep = std::max<size_t>(6, static_cast<size_t>(std::round(onsetRateHz_ * 0.12)));

    if (onsetCount_ >= minFrames && hopsSinceEstimate_ >= updateStep) {
        hopsSinceEstimate_ = 0;
        estimateTempo();
    }
}

void AutoBpmDetector::estimateTempo() {
    const size_t n = onsetCount_;
    std::vector<float> signal(n, 0.0f);
    const size_t start = (onsetCount_ < historySize_) ? 0 : onsetWritePos_;

    double energySum = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const float v = onsetHistory_[(start + i) % historySize_];
        signal[i] = v;
        energySum += v;
    }

    // Silence guard
    if (energySum / static_cast<double>(n) < 0.008) {
        lastReading_.hasEstimate = false;
        lastReading_.confidence = 0.0f;
        return;
    }

    // Local moving average subtraction to sharpen rhythmic peaks
    const int halfWin = 8;
    std::vector<float> odf(n, 0.0f);
    double odfEnergy = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const size_t lo = (i > static_cast<size_t>(halfWin)) ? (i - halfWin) : 0;
        const size_t hi = std::min(n - 1, i + static_cast<size_t>(halfWin));
        double localSum = 0.0;
        for (size_t j = lo; j <= hi; ++j) {
            localSum += signal[j];
        }
        const float localMean = static_cast<float>(localSum / static_cast<double>(hi - lo + 1));
        const float centered = std::max(0.0f, signal[i] - localMean * 0.95f);
        odf[i] = centered;
        odfEnergy += static_cast<double>(centered) * static_cast<double>(centered);
    }

    if (odfEnergy < 1e-6) {
        lastReading_.hasEstimate = false;
        lastReading_.confidence = 0.0f;
        return;
    }

    const size_t minLag = std::max<size_t>(4, static_cast<size_t>(std::floor((60.0 * onsetRateHz_) / kMaxBpm)));
    const size_t maxLag = std::min<size_t>(n / 2, static_cast<size_t>(std::ceil((60.0 * onsetRateHz_) / kMinBpm)));
    if (maxLag <= minLag + 2) {
        return;
    }

    auto normalizedAcf = [&](size_t lag) -> double {
        if (lag >= n) return 0.0;
        double corr = 0.0;
        double e1 = 0.0;
        double e2 = 0.0;
        const size_t count = n - lag;
        for (size_t i = 0; i < count; ++i) {
            const double a = odf[i];
            const double b = odf[i + lag];
            corr += a * b;
            e1 += a * a;
            e2 += b * b;
        }
        const double denom = std::sqrt(e1 * e2);
        return (denom > 1e-9) ? (corr / denom) : 0.0;
    };

    double bestScore = -1.0;
    double bestRawCorr = 0.0;
    size_t bestLag = minLag;
    std::vector<double> scores(maxLag + 2, 0.0);

    for (size_t lag = minLag; lag <= maxLag; ++lag) {
        const double r1 = normalizedAcf(lag);
        const double r2 = (lag * 2 < n - 4) ? normalizedAcf(lag * 2) : 0.0;
        const double comb = 0.72 * r1 + 0.28 * r2;

        // Gentle human-tempo perceptual prior centered around 115 BPM
        const double candidateBpm = (60.0 * onsetRateHz_) / static_cast<double>(lag);
        const double logDist = std::log2(candidateBpm / 115.0);
        const double prior = std::exp(-0.5 * (logDist / 0.85) * (logDist / 0.85));

        const double score = comb * (0.82 + 0.18 * prior);
        scores[lag] = score;

        if (score > bestScore) {
            bestScore = score;
            bestRawCorr = r1;
            bestLag = lag;
        }
    }

    // Sub-harmonic guard: if lag/2 or lag/3 is inside [minLag, maxLag] and nearly as correlated,
    // prefer the faster true beat period rather than a 2x/3x bar sub-multiple.
    const size_t subDivs[] = {3, 2};
    for (size_t div : subDivs) {
        const size_t subLag = static_cast<size_t>(std::llround(static_cast<double>(bestLag) / static_cast<double>(div)));
        if (subLag >= minLag && subLag < bestLag) {
            const double subCorr = normalizedAcf(subLag);
            if (subCorr >= bestRawCorr * 0.78 && subCorr >= 0.45) {
                bestLag = subLag;
                bestRawCorr = subCorr;
                break;
            }
        }
    }

    // Parabolic refinement around bestLag
    double refinedLag = static_cast<double>(bestLag);
    if (bestLag > minLag && bestLag < maxLag) {
        const double s0 = scores[bestLag - 1];
        const double s1 = scores[bestLag];
        const double s2 = scores[bestLag + 1];
        const double denom = s0 - 2.0 * s1 + s2;
        if (std::abs(denom) > 1e-9) {
            const double shift = (s0 - s2) / (2.0 * denom);
            if (std::abs(shift) < 1.0) {
                refinedLag += shift;
            }
        }
    }

    const float rawBpm = static_cast<float>((60.0 * onsetRateHz_) / refinedLag);
    const float confidence = std::clamp(static_cast<float>(bestRawCorr * 1.25), 0.0f, 1.0f);

    if (confidence < 0.20f) {
        lastReading_.hasEstimate = false;
        lastReading_.confidence = confidence;
        return;
    }

    if (lastReading_.hasEstimate && std::abs(rawBpm - lastReading_.bpm) < 8.0f) {
        lastReading_.bpm = 0.6f * rawBpm + 0.4f * lastReading_.bpm;
    } else {
        lastReading_.bpm = rawBpm;
    }

    lastReading_.hasEstimate = true;
    lastReading_.confidence = confidence;
}

void AutoBpmDetector::getWaveformBars(float* outBars, size_t maxBars) const {
    if (!outBars || maxBars == 0) {
        return;
    }
    const size_t count = std::min(maxBars, kWaveformBars);
    for (size_t i = 0; i < count; ++i) {
        outBars[i] = waveformBars_[(waveWritePos_ + i) % kWaveformBars];
    }
}

} // namespace studio_dsp

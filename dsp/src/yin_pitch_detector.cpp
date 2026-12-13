#include "yin_pitch_detector.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace studio_dsp {

YinPitchDetector::YinPitchDetector(double sampleRate) {
    setSampleRate(sampleRate);
    reset();
}

void YinPitchDetector::setSampleRate(double sampleRate) {
    if (sampleRate < 8000.0 || sampleRate > 192000.0) {
        return;
    }
    sampleRate_ = sampleRate;
    const size_t maxTau = static_cast<size_t>(std::ceil(sampleRate_ / minFreq_)) + 8;
    integrationWindow_ = std::max<size_t>(512, static_cast<size_t>(std::round(sampleRate_ * 0.022)));
    frameSize_ = maxTau + integrationWindow_ + 4;
    hopSize_ = std::max<size_t>(256, static_cast<size_t>(std::round(sampleRate_ * 0.011)));

    ringBuffer_.assign(frameSize_, 0.0f);
    frameWork_.assign(frameSize_, 0.0f);
    diffBuffer_.assign(maxTau + 2, 0.0f);
    cmndBuffer_.assign(maxTau + 2, 1.0f);
}

void YinPitchDetector::setA4Reference(float a4Hz) {
    a4Hz_ = std::clamp(a4Hz, 415.0f, 466.0f);
    if (lastReading_.valid && lastReading_.frequencyHz > 0.0f) {
        const float midiFloat = 69.0f + 12.0f * std::log2(lastReading_.frequencyHz / a4Hz_);
        const int midiInt = static_cast<int>(std::lround(midiFloat));
        lastReading_.midiNote = midiInt;
        lastReading_.cents = (midiFloat - static_cast<float>(midiInt)) * 100.0f;
        lastReading_.noteIndex = ((midiInt % 12) + 12) % 12;
        lastReading_.octave = (midiInt / 12) - 1;
    }
}

void YinPitchDetector::setRmsThreshold(float threshold) {
    rmsThreshold_ = std::max(0.0001f, threshold);
}

void YinPitchDetector::setYinThreshold(float threshold) {
    yinThreshold_ = std::clamp(threshold, 0.05f, 0.45f);
}

void YinPitchDetector::reset() {
    std::fill(ringBuffer_.begin(), ringBuffer_.end(), 0.0f);
    ringWritePos_ = 0;
    totalPushed_ = 0;
    samplesSinceAnalysis_ = 0;
    smoothedFreq_ = 0.0f;
    hasSmoothed_ = false;
    lastReading_ = PitchReading{};
}

void YinPitchDetector::pushSamples(const float* samples, size_t count) {
    if (!samples || count == 0 || ringBuffer_.empty()) {
        return;
    }

    for (size_t i = 0; i < count; ++i) {
        ringBuffer_[ringWritePos_] = samples[i];
        ringWritePos_ = (ringWritePos_ + 1) % frameSize_;
        ++totalPushed_;
        ++samplesSinceAnalysis_;

        if (totalPushed_ >= frameSize_ && samplesSinceAnalysis_ >= hopSize_) {
            samplesSinceAnalysis_ = 0;
            analyzeLatestFrame();
        }
    }
}

void YinPitchDetector::analyzeLatestFrame() {
    // Copy chronological frame from ring buffer
    double sumSq = 0.0;
    for (size_t i = 0; i < frameSize_; ++i) {
        const float s = ringBuffer_[(ringWritePos_ + i) % frameSize_];
        frameWork_[i] = s;
        sumSq += static_cast<double>(s) * static_cast<double>(s);
    }

    const float rms = static_cast<float>(std::sqrt(sumSq / static_cast<double>(frameSize_)));
    if (rms < rmsThreshold_) {
        hasSmoothed_ = false;
        lastReading_.valid = false;
        lastReading_.rmsLevel = rms;
        lastReading_.confidence = 0.0f;
        return;
    }

    const size_t minTau = std::max<size_t>(2, static_cast<size_t>(std::floor(sampleRate_ / maxFreq_)));
    const size_t maxTau = std::min<size_t>(
        diffBuffer_.size() - 2,
        static_cast<size_t>(std::ceil(sampleRate_ / minFreq_))
    );

    if (maxTau <= minTau + 2) {
        return;
    }

    // Step 1 & 2: Difference function d(tau) and CMND d'(tau)
    diffBuffer_[0] = 0.0f;
    cmndBuffer_[0] = 1.0f;
    double runningSum = 0.0;

    for (size_t tau = 1; tau <= maxTau; ++tau) {
        double diffSum = 0.0;
        for (size_t j = 0; j < integrationWindow_; ++j) {
            const double delta = static_cast<double>(frameWork_[j]) - static_cast<double>(frameWork_[j + tau]);
            diffSum += delta * delta;
        }
        diffBuffer_[tau] = static_cast<float>(diffSum);
        runningSum += diffSum;
        cmndBuffer_[tau] = (runningSum > 1e-12)
            ? static_cast<float>((diffSum * static_cast<double>(tau)) / runningSum)
            : 1.0f;
    }

    // Step 3: Absolute threshold local minimum search
    size_t bestTau = 0;
    for (size_t tau = minTau; tau <= maxTau; ++tau) {
        if (cmndBuffer_[tau] < yinThreshold_) {
            while (tau + 1 <= maxTau && cmndBuffer_[tau + 1] < cmndBuffer_[tau]) {
                ++tau;
            }
            bestTau = tau;
            break;
        }
    }

    // Fallback to global minimum if slightly above strict threshold
    if (bestTau == 0) {
        float minVal = std::numeric_limits<float>::max();
        size_t minIdx = 0;
        for (size_t tau = minTau; tau <= maxTau; ++tau) {
            if (cmndBuffer_[tau] < minVal) {
                minVal = cmndBuffer_[tau];
                minIdx = tau;
            }
        }
        if (minVal < 0.35f) {
            bestTau = minIdx;
        }
    }

    if (bestTau == 0) {
        hasSmoothed_ = false;
        lastReading_.valid = false;
        lastReading_.rmsLevel = rms;
        lastReading_.confidence = 0.0f;
        return;
    }

    // Step 4: Parabolic interpolation on raw difference function d(tau) around bestTau
    size_t localMinTau = bestTau;
    if (localMinTau > minTau && diffBuffer_[localMinTau - 1] < diffBuffer_[localMinTau]) {
        --localMinTau;
    } else if (localMinTau < maxTau && diffBuffer_[localMinTau + 1] < diffBuffer_[localMinTau]) {
        ++localMinTau;
    }

    double refinedTau = static_cast<double>(localMinTau);
    if (localMinTau > minTau && localMinTau < maxTau) {
        const double s0 = diffBuffer_[localMinTau - 1];
        const double s1 = diffBuffer_[localMinTau];
        const double s2 = diffBuffer_[localMinTau + 1];
        const double denom = s0 - 2.0 * s1 + s2;
        if (std::abs(denom) > 1e-9) {
            const double shift = (s0 - s2) / (2.0 * denom);
            if (std::abs(shift) < 1.0) {
                refinedTau += shift;
            }
        }
    }

    const float rawFreq = static_cast<float>(sampleRate_ / refinedTau);
    const float confidence = std::clamp(1.0f - cmndBuffer_[bestTau], 0.0f, 1.0f);

    if (rawFreq < minFreq_ || rawFreq > maxFreq_) {
        lastReading_.valid = false;
        lastReading_.rmsLevel = rms;
        return;
    }

    // Light EMA smoothing only when tracking the same note (within ~1 semitone)
    if (hasSmoothed_ && std::abs(std::log2(rawFreq / smoothedFreq_)) < (1.0f / 12.0f)) {
        smoothedFreq_ = 0.65f * rawFreq + 0.35f * smoothedFreq_;
    } else {
        smoothedFreq_ = rawFreq;
        hasSmoothed_ = true;
    }

    const float midiFloat = 69.0f + 12.0f * std::log2(smoothedFreq_ / a4Hz_);
    const int midiInt = static_cast<int>(std::lround(midiFloat));
    const float cents = (midiFloat - static_cast<float>(midiInt)) * 100.0f;

    lastReading_.valid = true;
    lastReading_.frequencyHz = smoothedFreq_;
    lastReading_.confidence = confidence;
    lastReading_.cents = std::clamp(cents, -50.0f, 50.0f);
    lastReading_.midiNote = midiInt;
    lastReading_.noteIndex = ((midiInt % 12) + 12) % 12;
    lastReading_.octave = (midiInt / 12) - 1;
    lastReading_.rmsLevel = rms;
}

} // namespace studio_dsp

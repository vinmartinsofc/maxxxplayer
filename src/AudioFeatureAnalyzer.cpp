#include "AudioFeatureAnalyzer.h"

#include <QtMath>

#include <algorithm>
#include <complex>
#include <numbers>

namespace
{
constexpr int MinimumBpm = 60;
constexpr int MaximumBpm = 200;
constexpr int FftSize = 8192;
constexpr int FftHop = FftSize / 2;
constexpr float MinimumEnvelopeEnergy = 0.00001f;
constexpr double MinimumTempoConfidence = 0.24;
constexpr double MinimumKeyConfidence = 0.06;

const double MajorProfile[12] = {
    6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88
};
const double MinorProfile[12] = {
    6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17
};
const char* const KeyNames[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

double normalizedCorrelation(const QVector<float>& envelope, int lag)
{
    double dot = 0.0;
    double currentEnergy = 0.0;
    double delayedEnergy = 0.0;
    for (qsizetype index = lag; index < envelope.size(); ++index) {
        const double current = qMax(0.0f, envelope.at(index) - envelope.at(index - 1));
        const double delayed = qMax(0.0f, envelope.at(index - lag) - envelope.at(index - lag - 1));
        dot += current * delayed;
        currentEnergy += current * current;
        delayedEnergy += delayed * delayed;
    }

    if (currentEnergy <= 0.0 || delayedEnergy <= 0.0) {
        return 0.0;
    }
    return dot / std::sqrt(currentEnergy * delayedEnergy);
}

int estimateBpm(const QVector<float>& envelope)
{
    if (envelope.size() < 500) {
        return 0;
    }

    double signalEnergy = 0.0;
    for (float value : envelope) {
        signalEnergy += static_cast<double>(value) * value;
    }
    if (signalEnergy / envelope.size() < MinimumEnvelopeEnergy) {
        return 0;
    }

    const int minimumLag = qMax(1, qRound(6000.0 / MaximumBpm));
    const int maximumLag = qRound(6000.0 / MinimumBpm);
    double bestScore = 0.0;
    int bestLag = 0;
    for (int lag = minimumLag; lag <= maximumLag; ++lag) {
        const double score = normalizedCorrelation(envelope, lag);
        if (score > bestScore) {
            bestScore = score;
            bestLag = lag;
        }
    }

    if (bestLag == 0 || bestScore < MinimumTempoConfidence) {
        return 0;
    }
    return qBound(MinimumBpm, qRound(6000.0 / bestLag), MaximumBpm);
}

void fft(QVector<std::complex<double>>& values)
{
    const int size = values.size();
    for (int index = 1, reversed = 0; index < size; ++index) {
        int bit = size >> 1;
        for (; reversed & bit; bit >>= 1) {
            reversed ^= bit;
        }
        reversed ^= bit;
        if (index < reversed) {
            std::swap(values[index], values[reversed]);
        }
    }

    for (int length = 2; length <= size; length <<= 1) {
        const double angle = -2.0 * std::numbers::pi / length;
        const std::complex<double> root(std::cos(angle), std::sin(angle));
        for (int start = 0; start < size; start += length) {
            std::complex<double> factor(1.0, 0.0);
            for (int offset = 0; offset < length / 2; ++offset) {
                const auto even = values[start + offset];
                const auto odd = values[start + offset + length / 2] * factor;
                values[start + offset] = even + odd;
                values[start + offset + length / 2] = even - odd;
                factor *= root;
            }
        }
    }
}

QVector<double> buildChroma(const QVector<float>& samples, int sampleRate)
{
    QVector<double> chroma(12, 0.0);
    if (sampleRate <= 0 || samples.size() < FftSize) {
        return chroma;
    }

    QVector<std::complex<double>> spectrum(FftSize);
    for (int start = 0; start + FftSize <= samples.size(); start += FftHop) {
        for (int index = 0; index < FftSize; ++index) {
            const double window = 0.5 - 0.5 * std::cos(
                2.0 * std::numbers::pi * index / (FftSize - 1));
            spectrum[index] = std::complex<double>(samples.at(start + index) * window, 0.0);
        }
        fft(spectrum);

        for (int bin = 1; bin < FftSize / 2; ++bin) {
            const double frequency = static_cast<double>(bin) * sampleRate / FftSize;
            if (frequency < 55.0 || frequency > 1760.0) {
                continue;
            }
            const int midiNote = qRound(69.0 + 12.0 * std::log2(frequency / 440.0));
            const double cents = std::abs(1200.0 * std::log2(
                frequency / (440.0 * std::pow(2.0, (midiNote - 69) / 12.0))));
            if (cents > 45.0) {
                continue;
            }
            chroma[midiNote % 12] += std::abs(spectrum.at(bin));
        }
    }
    return chroma;
}

double profileCorrelation(const QVector<double>& chroma, const double* profile, int tonic)
{
    double chromaMean = 0.0;
    double profileMean = 0.0;
    for (int pitch = 0; pitch < 12; ++pitch) {
        chromaMean += chroma.at(pitch);
        profileMean += profile[pitch];
    }
    chromaMean /= 12.0;
    profileMean /= 12.0;

    double covariance = 0.0;
    double chromaVariance = 0.0;
    double profileVariance = 0.0;
    for (int pitch = 0; pitch < 12; ++pitch) {
        const double centeredChroma = chroma.at(pitch) - chromaMean;
        const double centeredProfile = profile[(pitch - tonic + 12) % 12] - profileMean;
        covariance += centeredChroma * centeredProfile;
        chromaVariance += centeredChroma * centeredChroma;
        profileVariance += centeredProfile * centeredProfile;
    }
    if (chromaVariance == 0.0 || profileVariance == 0.0) {
        return 0.0;
    }
    return covariance / std::sqrt(chromaVariance * profileVariance);
}

QString estimateKey(const QVector<float>& samples, int sampleRate)
{
    const QVector<double> chroma = buildChroma(samples, sampleRate);
    const double maximumEnergy = *std::max_element(chroma.cbegin(), chroma.cend());
    if (maximumEnergy <= 0.0) {
        return {};
    }

    double bestScore = -1.0;
    double secondScore = -1.0;
    int bestTonic = -1;
    bool bestMinor = false;
    for (int tonic = 0; tonic < 12; ++tonic) {
        for (const bool minor : {false, true}) {
            const double score = profileCorrelation(
                chroma, minor ? MinorProfile : MajorProfile, tonic);
            if (score > bestScore) {
                secondScore = bestScore;
                bestScore = score;
                bestTonic = tonic;
                bestMinor = minor;
            } else if (score > secondScore) {
                secondScore = score;
            }
        }
    }

    if (bestTonic < 0 || bestScore - secondScore < MinimumKeyConfidence) {
        return {};
    }
    return QString::fromLatin1(KeyNames[bestTonic]) + (bestMinor ? "m" : "");
}
}

AudioFeatureEstimate AudioFeatureAnalyzer::estimate(const QVector<float>& energyEnvelope,
                                                    const QVector<float>& samples,
                                                    int sampleRate)
{
    return {estimateBpm(energyEnvelope), estimateKey(samples, sampleRate)};
}

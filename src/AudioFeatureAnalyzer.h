#pragma once

#include <QString>
#include <QVector>

struct AudioFeatureEstimate
{
    int bpm = 0;
    QString key;
};

class AudioFeatureAnalyzer final
{
public:
    static AudioFeatureEstimate estimate(const QVector<float>& energyEnvelope,
                                         const QVector<float>& samples,
                                         int sampleRate);
};

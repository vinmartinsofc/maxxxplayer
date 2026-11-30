#pragma once

#include <QString>

struct AudioTagValues
{
    int bpm = 0;
    QString key;
};

class AudioTagReader final
{
public:
    static AudioTagValues readMusicalTags(const QString& path);
};

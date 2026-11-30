#pragma once

#include <QStringList>

class AudioFileScanner final
{
public:
    static bool supportsAudioExtension(const QString& path);
    static QStringList scan(const QStringList& paths);
    static QStringList sortSelectedFiles(const QStringList& paths);
};

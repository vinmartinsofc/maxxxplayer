#pragma once

#include <QStringList>

class AudioFileScanner final
{
public:
    static QStringList scan(const QStringList& paths);
};

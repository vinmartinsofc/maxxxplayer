#pragma once

#include <QStringList>

struct PlaylistLoadResult
{
    QStringList paths;
    int missingCount = 0;
    int unsupportedCount = 0;
    QString error;
};

class PlaylistFile final
{
public:
    static PlaylistLoadResult load(const QString& path);
    static bool save(const QString& path, const QStringList& trackPaths, QString* error = nullptr);
};

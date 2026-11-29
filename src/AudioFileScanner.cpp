#include "AudioFileScanner.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>

#include <algorithm>

namespace
{
bool isAudioFile(const QFileInfo& fileInfo)
{
    static const QSet<QString> extensions = {
        "aac", "aiff", "flac", "m4a", "mp3", "ogg", "opus", "wav", "wma"
    };

    return fileInfo.isFile() && extensions.contains(fileInfo.suffix().toCaseFolded());
}

QString normalizedPath(const QString& path)
{
    const QFileInfo fileInfo(path);
    const QString canonical = fileInfo.canonicalFilePath();
    const QString absolute = canonical.isEmpty() ? fileInfo.absoluteFilePath() : canonical;
    return QDir::cleanPath(absolute).toCaseFolded();
}

QStringList scanDirectory(const QString& path)
{
    QStringList files;
    QDirIterator iterator(path, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QString filePath = iterator.next();
        if (isAudioFile(iterator.fileInfo())) {
            files.append(QDir::cleanPath(filePath));
        }
    }

    std::sort(files.begin(), files.end(), [](const QString& left, const QString& right) {
        const int comparison = QString::compare(left, right, Qt::CaseInsensitive);
        return comparison == 0 ? left < right : comparison < 0;
    });
    return files;
}
}

QStringList AudioFileScanner::scan(const QStringList& paths)
{
    QStringList tracks;
    QSet<QString> seen;

    const auto appendIfNew = [&tracks, &seen](const QString& path) {
        const QString normalized = normalizedPath(path);
        if (!normalized.isEmpty() && !seen.contains(normalized)) {
            seen.insert(normalized);
            tracks.append(QDir::cleanPath(path));
        }
    };

    for (const QString& path : paths) {
        const QFileInfo fileInfo(path);
        if (fileInfo.isDir()) {
            const QStringList files = scanDirectory(fileInfo.absoluteFilePath());
            for (const QString& file : files) {
                appendIfNew(file);
            }
        } else if (isAudioFile(fileInfo)) {
            appendIfNew(fileInfo.absoluteFilePath());
        }
    }

    return tracks;
}

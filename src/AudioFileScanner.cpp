#include "AudioFileScanner.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QCollator>
#include <QSet>

#include <algorithm>

namespace
{
bool isAudioFile(const QFileInfo& fileInfo)
{
    return fileInfo.isFile() && AudioFileScanner::supportsAudioExtension(fileInfo.fileName());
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

bool AudioFileScanner::supportsAudioExtension(const QString& path)
{
    static const QSet<QString> extensions = {
        "aac", "aiff", "flac", "m4a", "mp3", "ogg", "opus", "wav", "wma"
    };
    return extensions.contains(QFileInfo(path).suffix().toCaseFolded());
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

QStringList AudioFileScanner::sortSelectedFiles(const QStringList& paths)
{
    QStringList sorted = paths;
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setNumericMode(true);
    std::stable_sort(sorted.begin(), sorted.end(), [&collator](const QString& left, const QString& right) {
        const QFileInfo leftInfo(left);
        const QFileInfo rightInfo(right);
        const int directoryOrder = collator.compare(leftInfo.absolutePath(), rightInfo.absolutePath());
        if (directoryOrder != 0) {
            return directoryOrder < 0;
        }
        const int fileOrder = collator.compare(leftInfo.fileName(), rightInfo.fileName());
        return fileOrder == 0 ? left < right : fileOrder < 0;
    });
    return sorted;
}

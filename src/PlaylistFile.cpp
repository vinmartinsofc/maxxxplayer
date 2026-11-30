#include "PlaylistFile.h"

#include "AudioFileScanner.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTextStream>
#include <QUrl>

PlaylistLoadResult PlaylistFile::load(const QString& path)
{
    PlaylistLoadResult result;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.error = file.errorString();
        return result;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    const QDir playlistDirectory(QFileInfo(path).absolutePath());
    while (!stream.atEnd()) {
        const QString line = stream.readLine();
        const QString trimmedLine = line.trimmed();
        if (trimmedLine.isEmpty() || trimmedLine.startsWith('#')) {
            continue;
        }

        QString entry = line;
        if (entry.startsWith("file:", Qt::CaseInsensitive)) {
            const QUrl url = QUrl::fromEncoded(entry.toUtf8(), QUrl::StrictMode);
            if (!url.isLocalFile()) {
                ++result.unsupportedCount;
                continue;
            }
            entry = url.toLocalFile();
        } else if (entry.contains("://")) {
            ++result.unsupportedCount;
            continue;
        }

        const QFileInfo entryInfo(entry);
        const QString absolutePath = QDir::cleanPath(
            entryInfo.isAbsolute() ? entryInfo.absoluteFilePath()
                                   : playlistDirectory.absoluteFilePath(entry));
        const QFileInfo trackInfo(absolutePath);
        if (!trackInfo.exists() || !trackInfo.isFile()) {
            ++result.missingCount;
            continue;
        }
        if (!AudioFileScanner::supportsAudioExtension(absolutePath)) {
            ++result.unsupportedCount;
            continue;
        }
        result.paths.append(absolutePath);
    }

    if (stream.status() != QTextStream::Ok) {
        result.paths.clear();
        result.error = "Could not read the playlist";
    }
    return result;
}

bool PlaylistFile::save(const QString& path, const QStringList& trackPaths, QString* error)
{
    if (path.trimmed().isEmpty()) {
        if (error) {
            *error = "Playlist path is empty";
        }
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << "#EXTM3U\n";
    const QDir playlistDirectory(QFileInfo(path).absolutePath());
    for (const QString& trackPath : trackPaths) {
        if (trackPath.contains('\n') || trackPath.contains('\r') || trackPath.isEmpty()) {
            file.cancelWriting();
            if (error) {
                *error = "A track path cannot be represented in an M3U8 playlist";
            }
            return false;
        }
        const QString absolutePath = QFileInfo(trackPath).absoluteFilePath();
        const QString relativePath = playlistDirectory.relativeFilePath(absolutePath);
        const QString storedPath = QFileInfo(relativePath).isAbsolute()
            ? absolutePath : relativePath;
        stream << QDir::fromNativeSeparators(storedPath) << '\n';
    }
    stream.flush();
    if (stream.status() != QTextStream::Ok) {
        file.cancelWriting();
        if (error) {
            *error = "Could not write the playlist";
        }
        return false;
    }
    if (!file.commit()) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }
    return true;
}

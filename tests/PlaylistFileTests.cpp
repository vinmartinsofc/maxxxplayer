#include "PlaylistFile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

namespace
{
bool writeFile(const QString& path, const QByteArray& contents = {})
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}
}

class PlaylistFileTests final : public QObject
{
    Q_OBJECT

private slots:
    void savesAndLoadsOrderWithUnicodeRelativePaths();
    void loadsCommentsAndReportsMissingOrUnsupportedEntries();
    void reportsPlaylistReadErrors();
};

void PlaylistFileTests::savesAndLoadsOrderWithUnicodeRelativePaths()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(QDir().mkpath(directory.filePath("music")));

    const QString firstTrack = directory.filePath(QStringLiteral("music/\u00e1udio um.mp3"));
    const QString secondTrack = directory.filePath("music/track two.flac");
    const QString playlistPath = directory.filePath("queue.m3u8");
    QVERIFY(writeFile(firstTrack));
    QVERIFY(writeFile(secondTrack));

    QString error;
    const bool saved = PlaylistFile::save(playlistPath, {secondTrack, firstTrack}, &error);
    QVERIFY2(saved,
             qPrintable(error));

    QFile playlist(playlistPath);
    QVERIFY(playlist.open(QIODevice::ReadOnly));
    const QString contents = QString::fromUtf8(playlist.readAll());
    QVERIFY(contents.startsWith("#EXTM3U"));
    QVERIFY(contents.contains("music/track two.flac"));
    QVERIFY(contents.contains(QStringLiteral("music/\u00e1udio um.mp3")));
    QVERIFY(!contents.contains(directory.path()));

    const PlaylistLoadResult loaded = PlaylistFile::load(playlistPath);
    QVERIFY2(loaded.error.isEmpty(), qPrintable(loaded.error));
    QCOMPARE(loaded.paths, QStringList({
        QFileInfo(secondTrack).absoluteFilePath(),
        QFileInfo(firstTrack).absoluteFilePath()
    }));
    QCOMPARE(loaded.missingCount, 0);
    QCOMPARE(loaded.unsupportedCount, 0);
}

void PlaylistFileTests::loadsCommentsAndReportsMissingOrUnsupportedEntries()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(QDir().mkpath(directory.filePath("music")));

    const QString existingTrack = directory.filePath("music/present.ogg");
    QVERIFY(writeFile(existingTrack));
    QVERIFY(writeFile(directory.filePath("notes.txt")));
    const QString playlistPath = directory.filePath("mixed.m3u8");
    const QString text = QString("#EXTM3U\n#EXTINF:123,Track\n"
                                 "music/present.ogg\n"
                                 "missing.mp3\n"
                                 "notes.txt\n"
                                 "https://example.invalid/stream.mp3\n"
                                 "%1\n")
                             .arg(QUrl::fromLocalFile(existingTrack).toString(QUrl::FullyEncoded));
    QVERIFY(writeFile(playlistPath, text.toUtf8()));

    const PlaylistLoadResult loaded = PlaylistFile::load(playlistPath);
    QVERIFY2(loaded.error.isEmpty(), qPrintable(loaded.error));
    QCOMPARE(loaded.paths, QStringList({
        QFileInfo(existingTrack).absoluteFilePath(),
        QFileInfo(existingTrack).absoluteFilePath()
    }));
    QCOMPARE(loaded.missingCount, 1);
    QCOMPARE(loaded.unsupportedCount, 2);
}

void PlaylistFileTests::reportsPlaylistReadErrors()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const PlaylistLoadResult loaded =
        PlaylistFile::load(directory.filePath("does-not-exist.m3u8"));
    QVERIFY(loaded.paths.isEmpty());
    QVERIFY(!loaded.error.isEmpty());
}

QTEST_GUILESS_MAIN(PlaylistFileTests)

#include "PlaylistFileTests.moc"

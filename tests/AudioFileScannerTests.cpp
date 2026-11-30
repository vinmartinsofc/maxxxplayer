#include "AudioFileScanner.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

namespace
{
bool createEmptyFile(const QString& path)
{
    const QFileInfo fileInfo(path);
    if (!QDir().mkpath(fileInfo.absolutePath())) {
        return false;
    }

    QFile file(path);
    return file.open(QIODevice::WriteOnly);
}

QString cleanAbsolutePath(const QString& path)
{
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}
}

class AudioFileScannerTests final : public QObject
{
    Q_OBJECT

private slots:
    void recursiveScanSortsAndFilters();
    void preservesInputOrderAndDeduplicates();
    void sortsDialogSelectionInNaturalFilenameOrder();
};

void AudioFileScannerTests::recursiveScanSortsAndFilters()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString library = QDir(temporaryDirectory.path()).filePath("library");
    QVERIFY(createEmptyFile(QDir(library).filePath("zeta.MP3")));
    QVERIFY(createEmptyFile(QDir(library).filePath("nested/beta.wav")));
    QVERIFY(createEmptyFile(QDir(library).filePath("ignore.txt")));
    QVERIFY(createEmptyFile(QDir(library).filePath("alpha.flac")));

    const QStringList actual = AudioFileScanner::scan({library});
    const QStringList expected = {
        cleanAbsolutePath(QDir(library).filePath("alpha.flac")),
        cleanAbsolutePath(QDir(library).filePath("nested/beta.wav")),
        cleanAbsolutePath(QDir(library).filePath("zeta.MP3"))
    };
    QCOMPARE(actual, expected);
}

void AudioFileScannerTests::preservesInputOrderAndDeduplicates()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString firstTrack = QDir(root).filePath("first.ogg");
    const QString folder = QDir(root).filePath("folder");
    QVERIFY(createEmptyFile(firstTrack));
    QVERIFY(createEmptyFile(QDir(folder).filePath("b.wav")));
    QVERIFY(createEmptyFile(QDir(folder).filePath("a.flac")));

    const QStringList actual = AudioFileScanner::scan({firstTrack, folder, firstTrack});
    const QStringList expected = {
        cleanAbsolutePath(firstTrack),
        cleanAbsolutePath(QDir(folder).filePath("a.flac")),
        cleanAbsolutePath(QDir(folder).filePath("b.wav"))
    };
    QCOMPARE(actual, expected);
}

void AudioFileScannerTests::sortsDialogSelectionInNaturalFilenameOrder()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QStringList actual = AudioFileScanner::sortSelectedFiles({
        QDir(root).filePath("track10.mp3"),
        QDir(root).filePath("track2.mp3"),
        QDir(root).filePath("track1.mp3")
    });
    const QStringList expected = {
        QDir(root).filePath("track1.mp3"),
        QDir(root).filePath("track2.mp3"),
        QDir(root).filePath("track10.mp3")
    };
    QCOMPARE(actual, expected);
}

QTEST_GUILESS_MAIN(AudioFileScannerTests)

#include "AudioFileScannerTests.moc"

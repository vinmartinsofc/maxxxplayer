#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QAbstractItemView>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSlider>
#include <QSplitter>
#include <QSplitterHandle>
#include <QTemporaryDir>
#include <QtTest>

class MainWindowTests final : public QObject
{
    Q_OBJECT

private slots:
    void playlistCanBeHiddenAndRestored();
    void playlistCanBeResizedByDraggingDivider();
    void playlistSupportsReorderingAndEditing();
    void playlistPersistenceActionsAreAvailable();
    void functionKeysNavigateTracks();
    void themeAndBlurChoicesArePersisted();
    void muteButtonAndShortcutTogglePlaybackMute();
    void shuffleAndRepeatModesNavigateQueue();
    void minimizeTransitionsThroughVerticalMiniPlayer();
    void sessionStateIsSavedWhenWindowCloses();
    void sessionRestoresTrackAndPausedPosition();
    void sessionRestoresPlayingState();
    void startupAudioPathsAreQueuedAndFirstTrackStarts();
};

namespace
{
bool writeSilentWaveFile(const QString& path)
{
    constexpr quint32 sampleRate = 44100;
    constexpr quint32 durationSeconds = 5;
    constexpr quint32 dataSize = sampleRate * durationSeconds * sizeof(qint16);

    QByteArray header;
    QDataStream stream(&header, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + dataSize);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16);
    stream << quint16(1);
    stream << quint16(1);
    stream << sampleRate;
    stream << quint32(sampleRate * sizeof(qint16));
    stream << quint16(sizeof(qint16));
    stream << quint16(16);
    stream.writeRawData("data", 4);
    stream << dataSize;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(header) != header.size()) {
        return false;
    }
    const QByteArray samples(static_cast<qsizetype>(dataSize), '\0');
    return file.write(samples) == samples.size();
}
}

void MainWindowTests::playlistCanBeHiddenAndRestored()
{
    MainWindow window;
    window.show();
    auto* playlistArea = window.findChild<QWidget*>("playlistArea");
    auto* toggleButton = window.findChild<QPushButton*>("playlistToggleButton");
    QVERIFY(playlistArea);
    QVERIFY(toggleButton);
    QTRY_VERIFY(playlistArea->isVisible());

    QTest::mouseClick(toggleButton, Qt::LeftButton);
    QVERIFY(playlistArea->isHidden());
    QCOMPARE(toggleButton->text(), QString("Show playlist"));

    QTest::mouseClick(toggleButton, Qt::LeftButton);
    QVERIFY(!playlistArea->isHidden());
    QCOMPARE(toggleButton->text(), QString("Hide playlist"));
}

void MainWindowTests::playlistCanBeResizedByDraggingDivider()
{
    MainWindow window;
    window.show();
    auto* splitter = window.findChild<QSplitter*>("contentSplitter");
    QVERIFY(splitter);
    QCOMPARE(splitter->orientation(), Qt::Vertical);
    QVERIFY(!splitter->childrenCollapsible());

    QTRY_VERIFY(splitter->height() > 0);
    auto* stage = window.findChild<QWidget*>("ambientStage");
    auto* waveform = window.findChild<QWidget*>("waveform");
    auto* cover = window.findChild<QLabel*>("coverSlot");
    QVERIFY(stage);
    QVERIFY(waveform);
    QVERIFY(cover);
    QCOMPARE(waveform->maximumHeight(), 56);
    QTRY_VERIFY(!waveform->geometry().intersects(cover->geometry()));

    auto* handle = splitter->handle(1);
    QVERIFY(handle);
    const QList<int> initialSizes = splitter->sizes();
    QVERIFY(initialSizes.size() == 2);

    const QPoint start = handle->rect().center();
    QTest::mousePress(handle, Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(handle, start - QPoint(0, 40), 100);
    QTest::mouseRelease(handle, Qt::LeftButton, Qt::NoModifier, start - QPoint(0, 40));

    QTRY_VERIFY(splitter->sizes().at(1) > initialSizes.at(1));
    QVERIFY(!waveform->geometry().intersects(cover->geometry()));
}

void MainWindowTests::playlistSupportsReorderingAndEditing()
{
    MainWindow window;
    window.show();
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    auto* playlist = window.findChild<QListWidget*>("playlist");
    auto* status = window.findChild<QLabel*>("playlistStatus");
    QVERIFY(playlist);
    QVERIFY(status);
    QCOMPARE(playlist->dragDropMode(), QAbstractItemView::InternalMove);
    QCOMPARE(playlist->selectionMode(), QAbstractItemView::ExtendedSelection);
    bool hasDeleteShortcut = false;
    for (QShortcut* shortcut : window.findChildren<QShortcut*>()) {
        hasDeleteShortcut = hasDeleteShortcut || shortcut->key() == QKeySequence(Qt::Key_Delete);
    }
    QVERIFY(hasDeleteShortcut);

    playlist->addItem("one.mp3");
    playlist->addItem("two.mp3");
    playlist->addItem("three.mp3");
    playlist->setCurrentRow(0);
    playlist->item(0)->setSelected(true);
    playlist->item(1)->setSelected(true);
    playlist->setFocus();
    QTest::keyClick(playlist->viewport(), Qt::Key_Delete);
    QCOMPARE(playlist->count(), 1);
    QCOMPARE(playlist->item(0)->text(), QString("three.mp3"));
    QCOMPARE(status->text(), QString("Removed selected track(s)"));

    QVERIFY(QMetaObject::invokeMethod(&window, "clearPlaylist"));
    QCOMPARE(playlist->count(), 0);
    QCOMPARE(status->text(), QString("Playlist cleared"));
    for (QLabel* label : window.findChildren<QLabel*>()) {
        if (label->text().endsWith(" tracks")) {
            QCOMPARE(label->text(), QString("0 tracks"));
            return;
        }
    }
    QFAIL("Playlist count label was not updated");
}

void MainWindowTests::functionKeysNavigateTracks()
{
    QSettings settings;
    settings.remove("playback");

    MainWindow window;
    window.show();
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    auto* playlist = window.findChild<QListWidget*>("playlist");
    QVERIFY(playlist);
    for (int row = 0; row < 2; ++row) {
        const QString path = QString("C:/music/function-key-%1.mp3").arg(row);
        auto* item = new QListWidgetItem(QString("Track %1").arg(row), playlist);
        item->setData(Qt::UserRole, path);
        item->setData(Qt::UserRole + 1,
                      QDir::cleanPath(QFileInfo(path).absoluteFilePath()).toCaseFolded());
    }
    playlist->setCurrentRow(0);

    QTest::keyClick(&window, Qt::Key_F2);
    QCOMPARE(playlist->currentRow(), 1);
    QTest::keyClick(&window, Qt::Key_F1);
    QCOMPARE(playlist->currentRow(), 0);
}

void MainWindowTests::playlistPersistenceActionsAreAvailable()
{
    MainWindow window;
    QAction* openPlaylistAction = nullptr;
    QAction* savePlaylistAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text() == "Open playlist...") {
            openPlaylistAction = action;
        } else if (action->text() == "Save playlist as...") {
            savePlaylistAction = action;
        }
    }

    QVERIFY(openPlaylistAction);
    QVERIFY(savePlaylistAction);
    QCOMPARE(openPlaylistAction->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O));
    QCOMPARE(savePlaylistAction->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_S));
    QVERIFY(!savePlaylistAction->isEnabled());
}

void MainWindowTests::themeAndBlurChoicesArePersisted()
{
    MainWindow window;
    QAction* lightThemeAction = nullptr;
    QAction* strongBlurAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text() == "Light") {
            lightThemeAction = action;
        } else if (action->text() == "Strong") {
            strongBlurAction = action;
        }
    }
    QVERIFY(lightThemeAction);
    QVERIFY(strongBlurAction);

    lightThemeAction->trigger();
    strongBlurAction->trigger();

    const QSettings settings;
    QCOMPARE(settings.value("appearance/theme").toString(), QString("light"));
    QCOMPARE(settings.value("appearance/artworkBlur").toInt(), 3);
    QVERIFY(window.styleSheet().contains("#F3F5F7"));
}

void MainWindowTests::muteButtonAndShortcutTogglePlaybackMute()
{
    MainWindow window;
    window.show();
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    auto* muteButton = window.findChild<QPushButton*>("muteButton");
    QVERIFY(muteButton);

    QTest::mouseClick(muteButton, Qt::LeftButton);
    QCOMPARE(muteButton->accessibleName(), QString("Unmute"));

    QTest::keyClick(muteButton, Qt::Key_M);
    QCOMPARE(muteButton->accessibleName(), QString("Mute"));

    auto* volumeSlider = window.findChild<QSlider*>("volumeSlider");
    QVERIFY(volumeSlider);
    volumeSlider->setValue(35);
    QCOMPARE(volumeSlider->value(), 35);
    QCOMPARE(muteButton->accessibleName(), QString("Mute"));

    QTest::mouseDClick(volumeSlider, Qt::LeftButton);
    QCOMPARE(volumeSlider->value(), 100);
}

void MainWindowTests::shuffleAndRepeatModesNavigateQueue()
{
    QSettings settings;
    settings.remove("playback");

    MainWindow window;
    auto* playlist = window.findChild<QListWidget*>("playlist");
    QPushButton* shuffleButton = nullptr;
    QPushButton* repeatButton = nullptr;
    for (QPushButton* button : window.findChildren<QPushButton*>("modeButton")) {
        if (button->text() == "Shuffle") {
            shuffleButton = button;
        } else {
            repeatButton = button;
        }
    }
    auto* nextButton = window.findChild<QPushButton*>("nextButton");
    auto* previousButton = window.findChild<QPushButton*>("previousButton");
    QVERIFY(playlist);
    QVERIFY(shuffleButton);
    QVERIFY(repeatButton);
    QVERIFY(nextButton);
    QVERIFY(previousButton);
    QCOMPARE(window.findChildren<QPushButton*>("modeButton").size(), 2);

    for (int index = 0; index < 3; ++index) {
        const QString path = QString("C:/music/track-%1.mp3").arg(index);
        auto* item = new QListWidgetItem(QString("Track %1").arg(index), playlist);
        item->setData(Qt::UserRole, path);
        item->setData(Qt::UserRole + 1,
                      QDir::cleanPath(QFileInfo(path).absoluteFilePath()).toCaseFolded());
    }
    playlist->setCurrentRow(0);

    QTest::mouseClick(shuffleButton, Qt::LeftButton);
    QCOMPARE(settings.value("playback/shuffle").toBool(), true);
    QTest::mouseClick(nextButton, Qt::LeftButton);
    QVERIFY(playlist->currentRow() != 0);
    QTest::mouseClick(previousButton, Qt::LeftButton);
    QCOMPARE(playlist->currentRow(), 0);

    QTest::mouseClick(shuffleButton, Qt::LeftButton);
    playlist->setCurrentRow(2);
    QTest::mouseClick(repeatButton, Qt::LeftButton);
    QCOMPARE(repeatButton->text(), QString("Repeat: All"));
    QTest::mouseClick(nextButton, Qt::LeftButton);
    QCOMPARE(playlist->currentRow(), 0);

    QTest::mouseClick(repeatButton, Qt::LeftButton);
    QCOMPARE(repeatButton->text(), QString("Repeat: One"));
    playlist->setCurrentRow(1);
    auto* playback = window.findChild<PlaybackService*>();
    QVERIFY(playback);
    QVERIFY(QMetaObject::invokeMethod(playback, "endOfMedia", Qt::DirectConnection));
    QCOMPARE(playlist->currentRow(), 1);
    QCOMPARE(settings.value("playback/repeatMode").toInt(), 2);

    QTest::mouseClick(repeatButton, Qt::LeftButton);
    QCOMPARE(repeatButton->text(), QString("Repeat: Off"));
    playlist->setCurrentRow(2);
    QTest::mouseClick(nextButton, Qt::LeftButton);
    QCOMPARE(playlist->currentRow(), 2);
    settings.remove("playback");
}

void MainWindowTests::minimizeTransitionsThroughVerticalMiniPlayer()
{
    MainWindow window;
    window.show();
    auto* content = window.findChild<QWidget*>("mainContent");
    auto* miniPlayer = window.findChild<QWidget*>("miniPlayer");
    auto* waveform = window.findChild<QWidget*>("waveform");
    auto* miniModeButton = window.findChild<QPushButton*>("miniModeButton");
    QVERIFY(content);
    QVERIFY(miniPlayer);
    QVERIFY(waveform);
    QVERIFY(miniModeButton);

    QPushButton* minimizeButton = nullptr;
    QPushButton* restoreButton = nullptr;
    for (QPushButton* button : window.findChildren<QPushButton*>("windowControl")) {
        if (button->accessibleName() == "Minimize") {
            minimizeButton = button;
        } else if (button->accessibleName() == "Maximize or restore") {
            restoreButton = button;
        }
    }
    QVERIFY(minimizeButton);
    QVERIFY(restoreButton);
    QVERIFY(content->isVisible());
    QVERIFY(!miniPlayer->isVisible());
    QVERIFY(waveform->isVisible());

    QTest::mouseClick(miniModeButton, Qt::LeftButton);
    QTRY_VERIFY(miniPlayer->isVisible());
    QVERIFY(content->isHidden());
    QVERIFY(window.width() < 500);
    QVERIFY(waveform->isVisible());
    QCOMPARE(waveform->maximumHeight(), 56);
    QVERIFY(waveform->height() <= 56);
    QCOMPARE(waveform->parentWidget(), miniPlayer);

    QTest::mouseClick(restoreButton, Qt::LeftButton);
    QTRY_VERIFY(content->isVisible());
    QVERIFY(miniPlayer->isHidden());
    QVERIFY(window.width() >= 720);
    QVERIFY(waveform->isVisible());
    QCOMPARE(waveform->parentWidget(), window.findChild<QWidget*>("ambientStage"));

    QTest::mouseClick(minimizeButton, Qt::LeftButton);
    QTRY_VERIFY(window.isMinimized());
    QVERIFY(content->isVisible());
    window.showNormal();
}

void MainWindowTests::sessionStateIsSavedWhenWindowCloses()
{
    QSettings settings;
    settings.remove("session");

    MainWindow window;
    auto* playlist = window.findChild<QListWidget*>("playlist");
    QVERIFY(playlist);
    const QStringList paths = {"C:/music/session-one.mp3", "C:/music/session-two.mp3"};
    for (const QString& path : paths) {
        auto* item = new QListWidgetItem(QFileInfo(path).fileName(), playlist);
        item->setData(Qt::UserRole, path);
    }
    playlist->setCurrentRow(1);

    QVERIFY(window.close());
    QCOMPARE(settings.value("session/trackPaths").toStringList(), paths);
    QCOMPARE(settings.value("session/currentTrackIndex").toInt(), 1);
    QCOMPARE(settings.value("session/position").toLongLong(), qint64(0));
    QCOMPARE(settings.value("session/wasPlaying").toBool(), false);
    settings.remove("session");
}

void MainWindowTests::sessionRestoresTrackAndPausedPosition()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString firstPath = directory.filePath("first.wav");
    const QString secondPath = directory.filePath("second.wav");
    QVERIFY(writeSilentWaveFile(firstPath));
    QVERIFY(writeSilentWaveFile(secondPath));

    QSettings settings;
    settings.remove("session");
    settings.setValue("session/trackPaths", QStringList{firstPath, secondPath});
    settings.setValue("session/currentTrackIndex", 1);
    settings.setValue("session/position", 1300);
    settings.setValue("session/wasPlaying", false);

    MainWindow window;
    window.show();
    auto* playlist = window.findChild<QListWidget*>("playlist");
    auto* playback = window.findChild<PlaybackService*>();
    QVERIFY(playlist);
    QVERIFY(playback);
    QTRY_COMPARE_WITH_TIMEOUT(playlist->count(), 2, 10000);
    QTRY_COMPARE_WITH_TIMEOUT(playlist->currentRow(), 1, 10000);
    QTRY_COMPARE_WITH_TIMEOUT(playback->source().toLocalFile(), secondPath, 10000);
    QTRY_VERIFY_WITH_TIMEOUT(!playback->isPlaying() && playback->position() >= 1300, 10000);

    window.close();
    QVERIFY(settings.value("session/position").toLongLong() >= 1300);
    QCOMPARE(settings.value("session/wasPlaying").toBool(), false);
    settings.remove("session");
}

void MainWindowTests::sessionRestoresPlayingState()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("playing.wav");
    QVERIFY(writeSilentWaveFile(path));

    QSettings settings;
    settings.remove("session");
    settings.setValue("session/trackPaths", QStringList{path});
    settings.setValue("session/currentTrackIndex", 0);
    settings.setValue("session/position", 1000);
    settings.setValue("session/wasPlaying", true);

    MainWindow window;
    window.show();
    auto* playback = window.findChild<PlaybackService*>();
    QVERIFY(playback);
    QTRY_VERIFY_WITH_TIMEOUT(playback->isPlaying() && playback->position() >= 1000, 10000);

    window.close();
    QVERIFY(settings.value("session/position").toLongLong() >= 1000);
    QCOMPARE(settings.value("session/wasPlaying").toBool(), true);
    settings.remove("session");
}

void MainWindowTests::startupAudioPathsAreQueuedAndFirstTrackStarts()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString firstPath = directory.filePath("first.wav");
    const QString secondPath = directory.filePath("second.wav");
    const QString forwardedPath = directory.filePath("forwarded.wav");
    const QString coverPath = directory.filePath("cover.jpg");
    const QString notesPath = directory.filePath("notes.txt");
    QVERIFY(writeSilentWaveFile(firstPath));
    QVERIFY(writeSilentWaveFile(secondPath));
    QVERIFY(writeSilentWaveFile(forwardedPath));
    QFile cover(coverPath);
    QVERIFY(cover.open(QIODevice::WriteOnly));
    cover.close();
    QFile notes(notesPath);
    QVERIFY(notes.open(QIODevice::WriteOnly));
    notes.close();

    QSettings settings;
    settings.remove("session");
    settings.setValue("session/trackPaths", QStringList{secondPath});
    settings.setValue("session/currentTrackIndex", 0);

    MainWindow window(QStringList{firstPath, coverPath, notesPath, secondPath});
    window.show();
    auto* playlist = window.findChild<QListWidget*>("playlist");
    auto* playback = window.findChild<PlaybackService*>();
    QVERIFY(playlist);
    QVERIFY(playback);
    QTRY_COMPARE_WITH_TIMEOUT(playlist->count(), 2, 10000);
    QTRY_COMPARE_WITH_TIMEOUT(playback->source().toLocalFile(), firstPath, 10000);
    QCOMPARE(playlist->item(0)->data(Qt::UserRole).toString(), firstPath);
    QCOMPARE(playlist->item(1)->data(Qt::UserRole).toString(), secondPath);

    window.openExternalPaths({coverPath, notesPath, forwardedPath});
    QTRY_COMPARE_WITH_TIMEOUT(playlist->count(), 3, 10000);
    QCOMPARE(playlist->item(2)->data(Qt::UserRole).toString(), forwardedPath);
    QCOMPARE(playback->source().toLocalFile(), firstPath);

    window.close();
    settings.remove("session");
}

int main(int argc, char* argv[])
{
    QTemporaryDir settingsDirectory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());

    QApplication application(argc, argv);
    application.setOrganizationName("MaXXXPlayerTests");
    application.setApplicationName("MaXXXPlayerTests");

    MainWindowTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "MainWindowTests.moc"

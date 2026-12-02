#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QAbstractItemView>
#include <QDir>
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
};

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

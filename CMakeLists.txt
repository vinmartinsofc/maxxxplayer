cmake_minimum_required(VERSION 3.24)

project(MaXXXPlayer
    VERSION 0.1.3
    DESCRIPTION "A lightweight music player with an interactive waveform"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Concurrent Multimedia Network)

qt_add_executable(MaXXXPlayer
    src/AmbientStageWidget.cpp
    src/AmbientStageWidget.h
    src/AudioFileScanner.cpp
    src/AudioFileScanner.h
    src/AudioTagReader.cpp
    src/AudioTagReader.h
    src/ArtworkBlurService.cpp
    src/ArtworkBlurService.h
    src/AudioFeatureAnalyzer.cpp
    src/AudioFeatureAnalyzer.h
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/PlaybackService.cpp
    src/PlaybackService.h
    src/PlaylistFile.cpp
    src/PlaylistFile.h
    src/SingleInstance.cpp
    src/SingleInstance.h
    src/WaveformAnalysisService.cpp
    src/WaveformAnalysisService.h
    resources/brand.qrc
    src/ThemeTokens.h
    src/TitleBarWidget.cpp
    src/TitleBarWidget.h
    src/WaveformWidget.cpp
    src/WaveformWidget.h
)

target_link_libraries(MaXXXPlayer PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Multimedia Qt6::Network)

if(WIN32)
    set_target_properties(MaXXXPlayer PROPERTIES WIN32_EXECUTABLE TRUE)
    enable_language(RC)
    target_sources(MaXXXPlayer PRIVATE resources/app.rc)
    set_property(SOURCE resources/app.rc APPEND PROPERTY OBJECT_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/maxxxplayer.ico"
    )
    target_link_libraries(MaXXXPlayer PRIVATE shell32 ole32)

    get_filename_component(QT_INSTALL_PREFIX "${Qt6_DIR}/../../.." ABSOLUTE)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_INSTALL_PREFIX}/bin" REQUIRED)

    set(QT_DEPLOY_OPTIONS --no-translations)
    if(MINGW)
        list(APPEND QT_DEPLOY_OPTIONS --compiler-runtime)
    endif()

    add_custom_command(TARGET MaXXXPlayer POST_BUILD
        COMMAND "${WINDEPLOYQT_EXECUTABLE}" ${QT_DEPLOY_OPTIONS} "$<TARGET_FILE:MaXXXPlayer>"
        COMMENT "Deploying Qt and compiler runtime dependencies"
        VERBATIM
    )
endif()

if(MSVC)
    target_compile_options(MaXXXPlayer PRIVATE /W4 /permissive-)
else()
    target_compile_options(MaXXXPlayer PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)

if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)

    qt_add_executable(AudioFileScannerTests
        src/AudioFileScanner.cpp
        src/AudioFileScanner.h
        tests/AudioFileScannerTests.cpp
    )
    target_include_directories(AudioFileScannerTests PRIVATE src)
    target_link_libraries(AudioFileScannerTests PRIVATE Qt6::Core Qt6::Test)
    add_test(NAME AudioFileScannerTests COMMAND AudioFileScannerTests)

    qt_add_executable(PlaylistFileTests
        src/AudioFileScanner.cpp
        src/AudioFileScanner.h
        src/PlaylistFile.cpp
        src/PlaylistFile.h
        tests/PlaylistFileTests.cpp
    )
    target_include_directories(PlaylistFileTests PRIVATE src)
    target_link_libraries(PlaylistFileTests PRIVATE Qt6::Core Qt6::Test)
    set_target_properties(PlaylistFileTests PROPERTIES AUTOMOC_COMPILER_PREDEFINES OFF)
    add_test(NAME PlaylistFileTests COMMAND PlaylistFileTests)

    qt_add_executable(PlaybackServiceTests
        src/PlaybackService.cpp
        src/PlaybackService.h
        tests/PlaybackServiceTests.cpp
    )
    target_include_directories(PlaybackServiceTests PRIVATE src)
    target_link_libraries(PlaybackServiceTests PRIVATE Qt6::Core Qt6::Multimedia Qt6::Test)
    add_test(NAME PlaybackServiceTests COMMAND PlaybackServiceTests)
    set_tests_properties(PlaybackServiceTests PROPERTIES TIMEOUT 20)

    qt_add_executable(WaveformAnalysisServiceTests
        src/AudioFeatureAnalyzer.cpp
        src/AudioFeatureAnalyzer.h
        src/AudioTagReader.cpp
        src/AudioTagReader.h
        src/WaveformAnalysisService.cpp
        src/WaveformAnalysisService.h
        tests/WaveformAnalysisServiceTests.cpp
    )
    target_include_directories(WaveformAnalysisServiceTests PRIVATE src)
    target_link_libraries(WaveformAnalysisServiceTests PRIVATE Qt6::Core Qt6::Concurrent Qt6::Multimedia Qt6::Test)
    add_test(NAME WaveformAnalysisServiceTests COMMAND WaveformAnalysisServiceTests)
    set_tests_properties(WaveformAnalysisServiceTests PROPERTIES TIMEOUT 30)

    qt_add_executable(WaveformWidgetTests
        src/ThemeTokens.h
        src/WaveformWidget.cpp
        src/WaveformWidget.h
        tests/WaveformWidgetTests.cpp
    )
    target_include_directories(WaveformWidgetTests PRIVATE src)
    target_link_libraries(WaveformWidgetTests PRIVATE Qt6::Widgets Qt6::Test)
    add_test(NAME WaveformWidgetTests COMMAND WaveformWidgetTests)

    qt_add_executable(ArtworkBlurServiceTests
        src/ArtworkBlurService.cpp
        src/ArtworkBlurService.h
        tests/ArtworkBlurServiceTests.cpp
    )
    target_include_directories(ArtworkBlurServiceTests PRIVATE src)
    target_link_libraries(ArtworkBlurServiceTests PRIVATE Qt6::Core Qt6::Gui Qt6::Concurrent Qt6::Test)
    add_test(NAME ArtworkBlurServiceTests COMMAND ArtworkBlurServiceTests)

    qt_add_executable(MainWindowTests
        src/AmbientStageWidget.cpp
        src/AmbientStageWidget.h
        src/AudioFeatureAnalyzer.cpp
        src/AudioFeatureAnalyzer.h
        src/AudioFileScanner.cpp
        src/AudioFileScanner.h
        src/AudioTagReader.cpp
        src/AudioTagReader.h
        src/ArtworkBlurService.cpp
        src/ArtworkBlurService.h
        src/MainWindow.cpp
        src/MainWindow.h
        src/PlaybackService.cpp
        src/PlaybackService.h
        src/PlaylistFile.cpp
        src/PlaylistFile.h
        src/ThemeTokens.h
        src/TitleBarWidget.cpp
        src/TitleBarWidget.h
        src/WaveformAnalysisService.cpp
        src/WaveformAnalysisService.h
        src/WaveformWidget.cpp
        src/WaveformWidget.h
        tests/MainWindowTests.cpp
    )
    target_include_directories(MainWindowTests PRIVATE src)
    target_link_libraries(MainWindowTests PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Multimedia Qt6::Test)
    if(WIN32)
        target_link_libraries(MainWindowTests PRIVATE shell32 ole32)
    endif()
    add_test(NAME MainWindowTests COMMAND MainWindowTests)
    set_tests_properties(MainWindowTests PROPERTIES TIMEOUT 30)

    qt_add_executable(SingleInstanceTests
        src/SingleInstance.cpp
        src/SingleInstance.h
        tests/SingleInstanceTests.cpp
    )
    target_include_directories(SingleInstanceTests PRIVATE src)
    target_link_libraries(SingleInstanceTests PRIVATE Qt6::Core Qt6::Network Qt6::Test)
    set_target_properties(SingleInstanceTests PROPERTIES AUTOMOC_COMPILER_PREDEFINES OFF)
    add_test(NAME SingleInstanceTests COMMAND SingleInstanceTests)
endif()

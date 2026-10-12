qt_add_executable(appSongbook main.cpp)

set_source_files_properties(qml/Theme.qml qml/Preferences.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appSongbook
    URI Songbook
    QML_FILES
        qml/Main.qml
        qml/SongListPage.qml
        qml/SongPage.qml
        qml/SettingsPage.qml
        qml/ChordSheet.qml
        qml/ChordDiagram.qml
        qml/StrummingPattern.qml
        qml/Theme.qml
        qml/Preferences.qml
        qml/PillButton.qml
        qml/FlatToolButton.qml
        qml/Icon.qml
        qml/SearchBox.qml
        qml/FilterChips.qml
        qml/SplashBackground.qml
    SOURCES
        config.h
        songlibrary.cpp
        songlibrary.h
        songsharer.cpp
        songsharer.h
)

if(IOS)
    target_sources(appSongbook PRIVATE songsharer_ios.mm)
    set_source_files_properties(songsharer_ios.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
endif()

file(GLOB CHORD_IMAGES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/resources/chords/*.png)
file(GLOB FONT_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/resources/fonts/*.ttf)
qt_add_resources(appSongbook "assets"
    PREFIX "/"
    BASE ${PROJECT_SOURCE_DIR}
    FILES
        ${PROJECT_SOURCE_DIR}/resources/data/songs.json
        ${CHORD_IMAGES}
        ${FONT_FILES}
)

set_target_properties(appSongbook PROPERTIES
    OUTPUT_NAME Songbook
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME Songbook
    MACOSX_BUNDLE_GUI_IDENTIFIER ${SONGBOOK_BUNDLE_ID}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    QT_ANDROID_PACKAGE_NAME ${SONGBOOK_BUNDLE_ID}
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appSongbook PRIVATE
    songbookcore
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

# App icon. The files are exported from design/icon-mockups by design/icon-tools/export-app-icons.sh.
if(IOS)
    # An asset catalog holding the 1024 px icon; Xcode generates the other sizes from it
    target_sources(appSongbook PRIVATE ios/Assets.xcassets)
    set_source_files_properties(ios/Assets.xcassets PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(appSongbook PROPERTIES XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon)
elseif(APPLE)
    target_sources(appSongbook PRIVATE macos/AppIcon.icns)
    set_source_files_properties(macos/AppIcon.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(appSongbook PROPERTIES MACOSX_BUNDLE_ICON_FILE AppIcon.icns)
endif()

if(ANDROID)
    # android/ holds only the icon resources: Qt merges it over its default Android package, so
    # the default manifest (and its FileProvider, used for sharing) is kept
    set_target_properties(appSongbook PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/android
        QT_ANDROID_APP_ICON "@mipmap/ic_launcher"
    )

    set(SONGBOOK_ANDROID_OPENSSL "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    if(EXISTS "${SONGBOOK_ANDROID_OPENSSL}")
        include("${SONGBOOK_ANDROID_OPENSSL}")
        add_android_openssl_libraries(appSongbook)
    else()
        message(WARNING "android_openssl not found at ${SONGBOOK_ANDROID_OPENSSL}; HTTPS sync will fail on Android")
    endif()
endif()

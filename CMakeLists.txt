cmake_minimum_required(VERSION 3.16)

project(FlexuraNote VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# for QtTest
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Test)

add_executable(my_test_executable
    test/fs/testfileutils.h
    test/fs/testfileutils.cpp
    src/fs/fileutils.h
    src/fs/fileutils.cpp
)

target_include_directories(my_test_executable PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/test
)

target_link_libraries(my_test_executable PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Test
)

set(PROJECT_SOURCES
        src/main.cpp
        src/mainwindow.cpp
        src/mainwindow.h
        src/mainwindow.ui
)

set(STYLES_SOURCES
    src/style/styleloader.h
    src/style/styleloader.cpp
)

set(DOCUMENTATION
    DOCUMENTATION/style/includeStyle.md
    DOCUMENTATION/style/mini-doc.txt
    DOCUMENTATION/tabs/includeHandleTabs.md
    DOCUMENTATION/tabs/mini-doc.txt
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(FlexuraNote
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        ${STYLES_SOURCES}
        ${DOCUMENTATION}
        resources.qrc
        src/tabs/handletabs.h src/tabs/handletabs.cpp
        src/fs/fs.h src/fs/fs.cpp
        src/alerts/alerts.h src/alerts/alerts.cpp

        src/fs/fileutils.h src/fs/fileutils.cpp
        src/log/log.h src/log/log.cpp

        src/infobar/infobar.h src/infobar/infobar.cpp
        src/json/json.h src/json/json.cpp
        src/time/time.h src/time/time.cpp
        src/text/textsearcher.h src/text/textsearcher.cpp
        src/text/textformatter.h src/text/textformatter.cpp
        src/link/addlinkdialog.h src/link/addlinkdialog.cpp src/link/addlinkdialog.ui
        src/cursor/cursor.h src/cursor/cursor.cpp
        src/text/textcolor.h src/text/textcolor.cpp


    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET FlexuraNote APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(FlexuraNote SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(FlexuraNote
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(FlexuraNote PRIVATE Qt${QT_VERSION_MAJOR}::Widgets dwmapi)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.FlexuraNote)
endif()
set_target_properties(FlexuraNote PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS FlexuraNote
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(FlexuraNote)
endif()

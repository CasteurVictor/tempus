cmake_minimum_required(VERSION 3.20)
project(tempus VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 Sql DBus)
find_package(KF6 6.0 REQUIRED COMPONENTS Config WindowSystem IdleTime StatusNotifierItem)

add_executable(tempus
    src/main.cpp
    src/database.cpp
    src/engine.cpp
    src/windowwatcher.cpp
    src/idlemonitor.cpp
    src/reportmodel.cpp
    src/trayicon.cpp
)

qt_add_resources(tempus "qml" PREFIX "/" BASE "src" FILES
    src/qml/Main.qml
    src/qml/TodayPage.qml
    src/qml/ReportsPage.qml
)
qt_add_resources(tempus "kwinscript" PREFIX "/" FILES
    kwinscript/tracker.js
)

target_link_libraries(tempus PRIVATE
    Qt6::Widgets
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Sql
    Qt6::DBus
    KF6::ConfigCore
    KF6::WindowSystem
    KF6::IdleTime
    KF6::StatusNotifierItem
)

install(TARGETS tempus ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES io.github.marvi.tempus.desktop DESTINATION ${KDE_INSTALL_APPDIR})

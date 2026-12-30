cmake_minimum_required(VERSION 3.21)
project(colai-app VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 6 roda em Windows, macOS, Linux, Android e iOS com o mesmo código.
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Sql Multimedia Network)
find_package(Qt6 QUIET COMPONENTS Bluetooth)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(colai-app WIN32 MACOSX_BUNDLE
    main.cpp
    accountstore.cpp
    accountstore.h
    discovery.cpp
    discovery.h
    updater.cpp
    updater.h
    crypto.h
    link.cpp
    link.h
    bluetooth.cpp
    bluetooth.h
)

qt_add_qml_module(colai-app
    URI ColaiApp
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/HomePage.qml
        qml/ChatPage.qml
        qml/ChatsPage.qml
)

target_link_libraries(colai-app PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Sql Qt6::Multimedia Qt6::Network)

# Empacotamento por plataforma (APK/AAB, .app, instalador) é gerado
# pelas ferramentas do Qt/CMake de cada sistema.

if(Qt6Bluetooth_FOUND)
    target_compile_definitions(colai-app PRIVATE COLAI_BLUETOOTH)
    target_link_libraries(colai-app PRIVATE Qt6::Bluetooth)
endif()

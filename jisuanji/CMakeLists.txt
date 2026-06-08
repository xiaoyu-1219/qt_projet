cmake_minimum_required(VERSION 3.16)

project(jisuanji VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(appjisuanji
    main.cpp
    app.rc
)

qt_add_qml_module(appjisuanji
    URI jisuanji
    QML_FILES
        Main.qml
    RESOURCES
        assets/app_icon.png
)

set_target_properties(appjisuanji PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appjisuanji
    PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
)

install(TARGETS appjisuanji
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

cmake_minimum_required(VERSION 3.19)
project(QT_AI LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Network Sql Widgets)

qt_standard_project_setup()

qt_add_executable(QT_AI
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    models.h
    databasemanager.cpp
    databasemanager.h
    aiclient.cpp
    aiclient.h
    promptbuilder.cpp
    promptbuilder.h
    questionservice.cpp
    questionservice.h
    practiceservice.cpp
    practiceservice.h
    diagnosisservice.cpp
    diagnosisservice.h
)

target_link_libraries(QT_AI
    PRIVATE
        Qt::Core
        Qt::Network
        Qt::Sql
        Qt::Widgets
)

install(TARGETS QT_AI
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET QT_AI
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

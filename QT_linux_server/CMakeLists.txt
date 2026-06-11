cmake_minimum_required(VERSION 3.16)

project(QT_linux_server LANGUAGES CXX)

# Use standard CMake settings instead of Qt6-only helper functions.
# This keeps the project compatible with older CMake versions and Qt5 SDKs
# commonly used by STM32MP157 Linux environments.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# This console server does not use Q_OBJECT, signals, slots, or Qt properties
# in its own classes, so moc is not required. Keeping AUTOMOC disabled avoids
# STM32MP1 SDK configuration errors such as missing Qt5::moc host tools.
set(CMAKE_AUTOMOC OFF)

# Provides CMAKE_INSTALL_BINDIR and CMAKE_INSTALL_LIBDIR.
include(GNUInstallDirs)

# OpenSTLinux Qt5Config.cmake expects this as a CMake variable, not only as a
# shell environment variable. The STM32MP1 SDK exposes the host-side Qt tools
# such as qmake and moc under OECORE_NATIVE_SYSROOT/usr/bin.
if(NOT DEFINED OE_QMAKE_PATH_EXTERNAL_HOST_BINS AND DEFINED ENV{OECORE_NATIVE_SYSROOT})
    set(OE_QMAKE_PATH_EXTERNAL_HOST_BINS
        "$ENV{OECORE_NATIVE_SYSROOT}/usr/bin"
        CACHE PATH "Host Qt tool directory for OpenEmbedded Qt5Config.cmake"
    )
endif()

if(NOT DEFINED OE_QMAKE_PATH_EXTERNAL_HOST_BINS AND DEFINED ENV{OE_QMAKE_PATH_EXTERNAL_HOST_BINS})
    set(OE_QMAKE_PATH_EXTERNAL_HOST_BINS
        "$ENV{OE_QMAKE_PATH_EXTERNAL_HOST_BINS}"
        CACHE PATH "Host Qt tool directory for OpenEmbedded Qt5Config.cmake"
    )
endif()

# Find Qt6 first on the Windows development PC, and fall back to Qt5 on the
# STM32MP157 SDK if the board image or cross-compilation environment uses Qt5.
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Network)

add_executable(QT_linux_server
    main.cpp
)

target_link_libraries(QT_linux_server
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Network
)

# Some STM32MP1 Qt5 SDK packages can find Qt libraries but do not always pass
# the Qt include directories to the target correctly. Add the package variables
# explicitly, then fall back to the standard OpenSTLinux sysroot include layout.
if(QT_VERSION_MAJOR EQUAL 5)
    target_include_directories(QT_linux_server
        PRIVATE
            ${Qt5Core_INCLUDE_DIRS}
            ${Qt5Network_INCLUDE_DIRS}
    )
elseif(QT_VERSION_MAJOR EQUAL 6)
    target_include_directories(QT_linux_server
        PRIVATE
            ${Qt6Core_INCLUDE_DIRS}
            ${Qt6Network_INCLUDE_DIRS}
    )
endif()

if(DEFINED ENV{SDKTARGETSYSROOT})
    set(STM32MP_SYSROOT "$ENV{SDKTARGETSYSROOT}")
    if(EXISTS "${STM32MP_SYSROOT}/usr/include/qt5")
        target_include_directories(QT_linux_server
            PRIVATE
                "${STM32MP_SYSROOT}/usr/include/qt5"
                "${STM32MP_SYSROOT}/usr/include/qt5/QtCore"
                "${STM32MP_SYSROOT}/usr/include/qt5/QtNetwork"
        )
    endif()
    if(EXISTS "${STM32MP_SYSROOT}/usr/include/QtCore")
        target_include_directories(QT_linux_server
            PRIVATE
                "${STM32MP_SYSROOT}/usr/include"
                "${STM32MP_SYSROOT}/usr/include/QtCore"
                "${STM32MP_SYSROOT}/usr/include/QtNetwork"
        )
    endif()
endif()

install(TARGETS QT_linux_server
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

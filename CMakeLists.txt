# SPDX-License-Identifier: LicenseRef-MITNC-1.0
cmake_minimum_required(VERSION 3.24)
project(Wenku8Reader VERSION 1.0.12 LANGUAGES C CXX)

option(WENKU8_BUILD_CLIENT "Build the Qt 5 reader application" OFF)
add_subdirectory(sdk)
if(WENKU8_BUILD_CLIENT)
    if(APPLE AND NOT IOS AND
       (CMAKE_OSX_ARCHITECTURES STREQUAL "arm64" OR
        (NOT CMAKE_OSX_ARCHITECTURES AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")))
        set(bMacArm64WebKit ON)
    endif()
    if(IOS OR bMacArm64WebKit)
        enable_language(OBJCXX)
    endif()
    add_subdirectory(app)
endif()

include(GNUInstallDirs)
install(DIRECTORY licenses/ DESTINATION ${CMAKE_INSTALL_DATADIR}/wenku8/licenses)
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/wenku8)

cmake_minimum_required(VERSION 3.16)

project(HK_Burn_Flash_Tool VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets SerialPort)

set(PROJECT_SOURCES
    main.cpp
    hk_burn_flash_tool.cpp
    hk_burn_flash_tool.h
    hk_burn_flash_tool.ui
    HK_Protocol.cpp
    HK_Protocol.h
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(HK_Burn_Flash_Tool
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )

    # ✅ target 已创建，才可以链接库
    target_link_libraries(HK_Burn_Flash_Tool PRIVATE Qt6::Widgets Qt6::SerialPort)

else()
    if(ANDROID)
        add_library(HK_Burn_Flash_Tool SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(HK_Burn_Flash_Tool
            ${PROJECT_SOURCES}
        )
    endif()

    # Qt5 情况
    target_link_libraries(HK_Burn_Flash_Tool PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
endif()

# 其他设置
if(${QT_VERSION} VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.HK_Burn_Flash_Tool)
endif()

set_target_properties(HK_Burn_Flash_Tool PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS HK_Burn_Flash_Tool
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(HK_Burn_Flash_Tool)
endif()

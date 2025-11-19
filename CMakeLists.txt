cmake_minimum_required(VERSION 3.19)
project(FileXORConverter LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets StateMachine Concurrent)
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Core)

qt_standard_project_setup()

qt_add_executable(FileXORConverter
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    filexorconvertion.h filexorconvertion.cpp
    xoroperandlineedit.h
    timecountlabel.h timecountlabel.cpp
)

target_link_libraries(FileXORConverter
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::StateMachine
        Qt::Concurrent
)
target_link_libraries(FileXORConverter PRIVATE Qt6::Core)
target_link_libraries(FileXORConverter PRIVATE Qt6::Core)

include(GNUInstallDirs)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

install(TARGETS FileXORConverter
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET FileXORConverter
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

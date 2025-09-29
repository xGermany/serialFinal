cmake_minimum_required(VERSION 3.19)
project(serial LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets SerialPort)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(serial
    main.cpp
    mainwindow.cpp
    mainwindow.h
    commandslistview.h commandslistview.cpp
    scriptparser.h scriptparser.cpp
    scriptcommand.h scriptcommand.cpp
    scriptvariable.h scriptvariable.cpp
)

target_link_libraries(serial
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::SerialPort
)
target_link_libraries(serial PRIVATE Qt6::Core Qt6::Widgets)

include(GNUInstallDirs)

install(TARGETS serial
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET serial
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

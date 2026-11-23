cmake_minimum_required(VERSION 3.16)
project(ApiPostgreSQLLauncher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Exportar compile_commands.json para LSP/IntelliSense (VS Code, clangd, etc.)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Qt6: Auto-moc, rcc, uic
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network)

add_executable(launcher launcher.cpp)

target_link_libraries(launcher PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
)
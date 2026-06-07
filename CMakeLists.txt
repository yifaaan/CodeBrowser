cmake_minimum_required(VERSION 3.25)

project(
    CodeBrowser
    VERSION 0.1.0
    DESCRIPTION "A C++23 semantic browser compatible with open-browser"
    LANGUAGES CXX
)


set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CLI11 CONFIG REQUIRED)
find_package(cpr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

add_library(codebrowser_options INTERFACE)
target_compile_features(codebrowser_options INTERFACE cxx_std_23)
if(MSVC)
    target_compile_options(codebrowser_options INTERFACE /W4 /permissive-)
else()
    target_compile_options(codebrowser_options INTERFACE -Wall -Wextra -Wpedantic)
endif()

add_library(codebrowser_debug STATIC
    Source/Debug/NetworkLog.cpp
)
target_include_directories(codebrowser_debug PUBLIC Source)
target_link_libraries(codebrowser_debug PUBLIC codebrowser_options spdlog::spdlog)

add_library(codebrowser_core STATIC
    Source/Core/Browser.cpp
    Source/Core/Formatters.cpp
    Source/Core/Json.cpp
    Source/Core/Models.cpp
    Source/Core/PageLoader.cpp
    Source/Core/SemanticExtractor.cpp
    Source/Core/UrlTools.cpp
)
target_include_directories(codebrowser_core PUBLIC Source)
target_link_libraries(codebrowser_core
    PUBLIC
        codebrowser_options
        codebrowser_debug
        cpr::cpr
        nlohmann_json::nlohmann_json
)

add_library(codebrowser_cdp STATIC
    Source/Cdp/CdpRouter.cpp
    Source/Cdp/CdpServer.cpp
)
target_link_libraries(codebrowser_cdp PUBLIC codebrowser_options codebrowser_core)

add_library(codebrowser_server STATIC
    Source/Server/RestServer.cpp
)
target_link_libraries(codebrowser_server PUBLIC codebrowser_options codebrowser_core nlohmann_json::nlohmann_json)

add_library(codebrowser_kg STATIC
    Source/Kg/KnowledgeGraph.cpp
)
target_link_libraries(codebrowser_kg PUBLIC codebrowser_options codebrowser_core nlohmann_json::nlohmann_json)

add_executable(codebrowser Source/Cli/CodeBrowserMain.cpp)
target_link_libraries(codebrowser PRIVATE codebrowser_core)

add_executable(open-browser Source/Cli/OpenBrowserMain.cpp)
target_link_libraries(open-browser PRIVATE codebrowser_core codebrowser_cdp codebrowser_server codebrowser_kg CLI11::CLI11)

add_executable(open-server Source/Cli/OpenServerMain.cpp)
target_link_libraries(open-server PRIVATE codebrowser_server CLI11::CLI11)

enable_testing()
add_executable(codebrowser_tests Tests/CoreSmokeTests.cpp)
target_link_libraries(codebrowser_tests PRIVATE codebrowser_core codebrowser_cdp codebrowser_server codebrowser_kg)
add_test(NAME CodeBrowser.CoreSmoke COMMAND codebrowser_tests)

# Builds the downloadable game (Windows .exe / Mac .app). Used by .github/workflows/release.yml.
# To work on the game, open the main folder in Visual Studio as before; this file is only for releases.
cmake_minimum_required(VERSION 3.20)
project(TowerDefense VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4 GIT_SHALLOW TRUE)
# only the headers of these two are needed
FetchContent_Declare(miniaudio GIT_REPOSITORY https://github.com/mackron/miniaudio.git GIT_TAG 0.11.22 GIT_SHALLOW TRUE SOURCE_SUBDIR none)
FetchContent_Declare(stb GIT_REPOSITORY https://github.com/nothings/stb.git GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7 SOURCE_SUBDIR none)
FetchContent_MakeAvailable(glfw miniaudio stb)

set(ICON ${CMAKE_CURRENT_SOURCE_DIR}/icon.icns)
add_executable(TowerDefense MACOSX_BUNDLE
    ${ROOT}/src/main.cpp ${ROOT}/libs/glad/src/glad.c platform.cpp audio.cpp)
target_include_directories(TowerDefense PRIVATE ${ROOT}/include ${ROOT}/libs/glad/include ${ROOT}/libs/glm
    ${miniaudio_SOURCE_DIR} ${stb_SOURCE_DIR})
target_compile_definitions(TowerDefense PRIVATE USE_MINIAUDIO ASSET_DIR="assets/")
target_link_libraries(TowerDefense PRIVATE glfw)

if(WIN32)
    enable_language(RC)
    target_sources(TowerDefense PRIVATE game.rc)
    set_target_properties(TowerDefense PROPERTIES WIN32_EXECUTABLE ON)
    target_link_options(TowerDefense PRIVATE -static -s)   # one .exe, no extra dlls
elseif(APPLE)
    target_sources(TowerDefense PRIVATE ${ICON})
    set_source_files_properties(${ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(TowerDefense PROPERTIES
        OUTPUT_NAME "Tower Defense"
        MACOSX_BUNDLE_BUNDLE_NAME "Tower Defense"
        MACOSX_BUNDLE_GUI_IDENTIFIER com.eyadzein.towerdefense
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_ICON_FILE icon.icns)
    target_link_libraries(TowerDefense PRIVATE "-framework CoreFoundation" "-framework CoreAudio" "-framework AudioToolbox")
endif()

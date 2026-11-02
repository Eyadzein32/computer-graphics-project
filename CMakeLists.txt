cmake_minimum_required(VERSION 3.16)
project(ComputerGraphicsProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# All libraries are stored inside libs/ so the project builds offline,
# without needing Git installed (no downloading at configure time).

# ---- GLFW 3.5.1 (window + input) ----
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
add_subdirectory(libs/glfw)

# ---- GLM (math: vectors and matrices, header-only, used like in learnopengl) ----
# lives in libs/glm, added to the include path below

# ---- GLAD (loads the modern OpenGL functions) ----
add_library(glad STATIC libs/glad/src/glad.c)
target_include_directories(glad PUBLIC libs/glad/include)

# ---- Our program ----
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE include libs/glm libs/irrKlang/include)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw glad)

# ---- irrKlang 1.6 (sound, like learnopengl: In Practice -> 2D Game -> Audio) ----
# link irrKlang.lib, and copy irrKlang.dll + ikpMP3.dll (MP3 support) next to the .exe
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        ${CMAKE_SOURCE_DIR}/libs/irrKlang/lib/Winx64-visualStudio/irrKlang.lib)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/libs/irrKlang/bin/winx64-visualStudio/irrKlang.dll
            ${CMAKE_SOURCE_DIR}/libs/irrKlang/bin/winx64-visualStudio/ikpMP3.dll
            $<TARGET_FILE_DIR:${PROJECT_NAME}>)
endif()

# Lets the code find shaders/ and assets/ no matter where the .exe is built
target_compile_definitions(${PROJECT_NAME} PRIVATE
    SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders/"
    ASSET_DIR="${CMAKE_SOURCE_DIR}/assets/")

# Make it the startup project in Visual Studio
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})

// gl_includes.h
// Includes GLAD + GLFW in a way that works with every setup we have:
//   * our team repo (CMake, GLAD "c" branch  -> <glad/glad.h>)
//   * the course Visual Studio template      -> <glad/glad.h> + src/glad.c
//   * the course VS Code / CMake template    -> <glad/gl.h> (header-only GLAD 2)
#pragma once

#if defined(__has_include)
#  if __has_include(<glad/gl.h>)
#    define GOR_GLAD2 1
#  endif
#endif

#ifdef GOR_GLAD2
#  ifndef GLAD_GL_IMPLEMENTATION
#    define GLAD_GL_IMPLEMENTATION   // GLAD 2 is header-only: implementation lives in this single TU
#  endif
#  include <glad/gl.h>
#else
#  include <glad/glad.h>
#endif

#include <GLFW/glfw3.h>

// Loads all modern OpenGL function pointers (call after glfwMakeContextCurrent).
inline bool gorLoadGL() {
#ifdef GOR_GLAD2
    return gladLoadGL((GLADloadfunc)glfwGetProcAddress) != 0;
#else
    return gladLoadGLLoader((GLADloadproc)glfwGetProcAddress) != 0;
#endif
}

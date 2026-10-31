// shader.h - small Shader class in the style of learnopengl.com "Shaders" chapter.
#pragma once
#include "gl_includes.h"
#include <cstdio>

class Shader {
public:
    GLuint ID = 0;

    bool create(const char* vertexSrc, const char* fragmentSrc) {
        GLuint vs = compile(GL_VERTEX_SHADER, vertexSrc);
        GLuint fs = compile(GL_FRAGMENT_SHADER, fragmentSrc);
        ID = glCreateProgram();
        glAttachShader(ID, vs);
        glAttachShader(ID, fs);
        glLinkProgram(ID);
        int ok = 0;
        glGetProgramiv(ID, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetProgramInfoLog(ID, 1024, nullptr, log);
            fprintf(stderr, "Shader link error:\n%s\n", log);
        }
        glDeleteShader(vs);
        glDeleteShader(fs);
        return ok != 0;
    }
    void use() const { glUseProgram(ID); }
    void setInt(const char* name, int v) const { glUniform1i(glGetUniformLocation(ID, name), v); }
    void setFloat(const char* name, float v) const { glUniform1f(glGetUniformLocation(ID, name), v); }
    void setMat4(const char* name, const float* m) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name), 1, GL_FALSE, m);
    }

private:
    static GLuint compile(GLenum type, const char* src) {
        GLuint s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        int ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetShaderInfoLog(s, 1024, nullptr, log);
            fprintf(stderr, "Shader compile error:\n%s\n", log);
        }
        return s;
    }
};

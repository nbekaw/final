#pragma once
#include <string>
#include <GL/glew.h>
#include <iostream>
#include <fstream>
#include <sstream>
class Shader {
public:
    unsigned int ID;
    Shader() {}
    Shader(const char* vertexPath, const char* fragmentPath) {
        std::string vertexCode, fragmentCode;
        std::ifstream vShaderFile, fShaderFile;
        vShaderFile.open(vertexPath);
        if (!vShaderFile.is_open()) {
            std::cout << "ERROR: Could not open vertex shader: " << vertexPath << std::endl;
            return;
        }
        fShaderFile.open(fragmentPath);
        if (!fShaderFile.is_open()) {
            std::cout << "ERROR: Could not open fragment shader: " << fragmentPath << std::endl;
            return;
        }
        std::stringstream vShaderStream, fShaderStream;
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
        const char* vShaderCode = vertexCode.c_str();
        const char* fShaderCode = fragmentCode.c_str();
        unsigned int vertex, fragment;
        int success;
        char infoLog[512];
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vShaderCode, NULL);
        glCompileShader(vertex);
        glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
        if(!success) { glGetShaderInfoLog(vertex, 512, NULL, infoLog); std::cout << "VERTEX SHADER ERROR:\n" << infoLog << std::endl; }
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fShaderCode, NULL);
        glCompileShader(fragment);
        glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
        if(!success) { glGetShaderInfoLog(fragment, 512, NULL, infoLog); std::cout << "FRAGMENT SHADER ERROR:\n" << infoLog << std::endl; }
        ID = glCreateProgram();
        glAttachShader(ID, vertex);
        glAttachShader(ID, fragment);
        glLinkProgram(ID);
        glGetProgramiv(ID, GL_LINK_STATUS, &success);
        if(!success) { glGetProgramInfoLog(ID, 512, NULL, infoLog); std::cout << "SHADER LINK ERROR:\n" << infoLog << std::endl; }
        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }
    void use() { glUseProgram(ID); }
    void setInt(const std::string &name, int value) const { glUniform1i(glGetUniformLocation(ID, name.c_str()), value); }
    void setFloat(const std::string &name, float value) const { glUniform1f(glGetUniformLocation(ID, name.c_str()), value); }
    void setVec3(const std::string &name, float x, float y, float z) const { glUniform3f(glGetUniformLocation(ID, name.c_str()), x, y, z); }
    void setMat4(const std::string &name, const float* mat) const { glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, mat); }
};
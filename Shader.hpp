#pragma once
#include <glad/glad.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <type_traits>
#include <glm/glm.hpp>

class Shader {
public:
    unsigned int ID; // Shader Program 的句柄

    Shader(const char* vertexPath, const char* fragmentPath) {
        // 1. 从文件路径读取源代码
        std::string vertexCode;
        std::string fragmentCode;
        std::ifstream vShaderFile;
        std::ifstream fShaderFile;

        // 确保 ifstream 可以抛出异常
        vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
        fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);

        try {
            vShaderFile.open(vertexPath);
            fShaderFile.open(fragmentPath);
            std::stringstream vShaderStream, fShaderStream;
            
            vShaderStream << vShaderFile.rdbuf();
            fShaderStream << fShaderFile.rdbuf();
            
            vShaderFile.close();
            fShaderFile.close();
            
            vertexCode = vShaderStream.str();
            fragmentCode = fShaderStream.str();
        }
        catch (std::ifstream::failure& e) {
            std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ" << std::endl;
        }

        const char* vShaderCode = vertexCode.c_str();
        const char* fShaderCode = fragmentCode.c_str();

        // 2. 编译 Shader
        unsigned int vertex, fragment;
        
        // --- 顶点着色器 ---
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vShaderCode, NULL);
        glCompileShader(vertex);
        CheckCompileErrors(vertex, "VERTEX");

        // --- 片元着色器 ---
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fShaderCode, NULL);
        glCompileShader(fragment);
        CheckCompileErrors(fragment, "FRAGMENT");

        // 3. 链接 Shader Program
        ID = glCreateProgram();
        glAttachShader(ID, vertex);
        glAttachShader(ID, fragment);
        glLinkProgram(ID);
        CheckCompileErrors(ID, "PROGRAM");

        // 链接完成后，单独的 shader 对象就不需要了
        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }

    // 激活 Shader
    void Use() { 
        glUseProgram(ID); 
    }
    
    // 后面章节会用到的 Uniform 工具函数
    // void SetMat4(const std::string &name, const float* value) const {
    //     glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, value);
    // }
    
    // SetFloat 重载版本
    void SetFloat(const std::string &name, float v0) const {
        glUniform1f(glGetUniformLocation(ID, name.c_str()), v0);
    }
    void SetFloat(const std::string &name, float v0, float v1) const {
        glUniform2f(glGetUniformLocation(ID, name.c_str()), v0, v1);
    }
    void SetFloat(const std::string &name, float v0, float v1, float v2) const {
        glUniform3f(glGetUniformLocation(ID, name.c_str()), v0, v1, v2);
    }
    void SetFloat(const std::string &name, float v0, float v1, float v2, float v3) const {
        glUniform4f(glGetUniformLocation(ID, name.c_str()), v0, v1, v2, v3);
    }
    
    // SetVec3 专用版本（用于光照）
    void SetVec3(const std::string &name, float x, float y, float z) const {
        glUniform3f(glGetUniformLocation(ID, name.c_str()), x, y, z);
    }
    void SetVec3(const std::string &name, const glm::vec3 &value) const {
        glUniform3f(glGetUniformLocation(ID, name.c_str()), value.x, value.y, value.z);
    }
    
    void SetMat4(const std::string &name, const glm::mat4 &mat) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
    }
    void SetMat4(const std::string &name, const float* value) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, value);
    }
    
    // SetInt 重载版本
    void SetInt(const std::string &name, int v0) const {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), v0);
    }
    void SetInt(const std::string &name, int v0, int v1) const {
        glUniform2i(glGetUniformLocation(ID, name.c_str()), v0, v1);
    }
    void SetInt(const std::string &name, int v0, int v1, int v2) const {
        glUniform3i(glGetUniformLocation(ID, name.c_str()), v0, v1, v2);
    }
    void SetInt(const std::string &name, int v0, int v1, int v2, int v3) const {
        glUniform4i(glGetUniformLocation(ID, name.c_str()), v0, v1, v2, v3);
    }

    private:
    // 错误检查工具：如果没有它，Shader 写错了就是黑屏，没有任何提示
    void CheckCompileErrors(unsigned int shader, std::string type) {
        int success;
        char infoLog[1024];
        if (type != "PROGRAM") {
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success) {
                glGetShaderInfoLog(shader, 1024, NULL, infoLog);
                std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << std::endl;
            }
        } else {
            glGetProgramiv(shader, GL_LINK_STATUS, &success);
            if (!success) {
                glGetProgramInfoLog(shader, 1024, NULL, infoLog);
                std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << std::endl;
            }
        }
    }
};
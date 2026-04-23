#pragma once

#include <array>

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.hpp"
#include "components/TransformComponent.hpp"

class DebugRenderer {
public:
    void initialize() {
        if (initialized) {
            return;
        }

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(kUnitCubeVertices), kUnitCubeVertices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 3, nullptr);
        glBindVertexArray(0);
        initialized = true;
    }

    void renderBox(Shader& shader,
                   const TransformComponent& transform,
                   const glm::mat4& view,
                   const glm::mat4& projection,
                   const glm::vec3& color) {
        if (!initialized) {
            initialize();
        }

        shader.Use();
        shader.SetMat4("view", view);
        shader.SetMat4("projection", projection);
        shader.SetMat4("model", transform.getModelMatrix());
        shader.SetVec3("lineColor", color);

        glBindVertexArray(vao);
        glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(kUnitCubeVertices.size() / 3));
        glBindVertexArray(0);
    }

    void cleanup() {
        if (!initialized) {
            return;
        }
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
        vao = 0;
        vbo = 0;
        initialized = false;
    }

private:
    static constexpr std::array<float, 72> kUnitCubeVertices = {
        -0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,
         0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f,
        -0.5f,  0.5f, -0.5f, -0.5f, -0.5f, -0.5f,

        -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f,  0.5f,  0.5f,  0.5f,
         0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f, -0.5f, -0.5f,  0.5f,

        -0.5f, -0.5f, -0.5f, -0.5f, -0.5f,  0.5f,
         0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,
         0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f, -0.5f, -0.5f,  0.5f,  0.5f,
    };

    bool initialized = false;
    GLuint vao = 0;
    GLuint vbo = 0;
};

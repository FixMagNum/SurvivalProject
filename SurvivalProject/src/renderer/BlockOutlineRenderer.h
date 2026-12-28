#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Camera.h"
#include "core/Shader.h"

class BlockOutlineRenderer
{
public:
    BlockOutlineRenderer();
    ~BlockOutlineRenderer();

    void Render(const glm::vec3& blockCenter, const Camera& camera) const;

private:
    Shader m_Shader;

    GLuint m_VAO = 0;
    GLuint m_VBO = 0;
    GLuint m_EBO = 0;
};
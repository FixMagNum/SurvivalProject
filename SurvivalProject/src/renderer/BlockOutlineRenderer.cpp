#include "BlockOutlineRenderer.h"

#include <glm/gtc/matrix_transform.hpp>

BlockOutlineRenderer::BlockOutlineRenderer()
    : m_Shader(
        "assets/shaders/block_outline.vert",
        "assets/shaders/block_outline.frag"
    )
{
    constexpr float s = 0.502f;

    const float vertices[] = {
        -s, -s, -s,  s, -s, -s,
         s,  s, -s, -s,  s, -s,
        -s, -s,  s,  s, -s,  s,
         s,  s,  s, -s,  s,  s
    };

    const GLuint indices[] = {
        0, 1, 1, 2, 2, 3, 3, 0,
        4, 5, 5, 6, 6, 7, 7, 4,
        0, 4, 1, 5, 2, 6, 3, 7
    };

    glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);
    glGenBuffers(1, &m_EBO);

    glBindVertexArray(m_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        3 * sizeof(float), nullptr
    );
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

void BlockOutlineRenderer::Render(
    const glm::vec3& blockCenter,
    const Camera& camera) const
{
    glm::mat4 model = glm::translate(
        glm::mat4(1.0f),
        blockCenter
    );

    m_Shader.Bind();

    m_Shader.SetMat4("model", model);
    m_Shader.SetMat4("view", camera.GetViewMatrix());
    m_Shader.SetMat4("projection", camera.GetProjectionMatrix());

    glDisable(GL_CULL_FACE);
    glLineWidth(2.0f);

    glBindVertexArray(m_VAO);
    glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);

    glEnable(GL_CULL_FACE);

    m_Shader.Unbind();
}

BlockOutlineRenderer::~BlockOutlineRenderer()
{
    glDeleteBuffers(1, &m_EBO);
    glDeleteBuffers(1, &m_VBO);
    glDeleteVertexArrays(1, &m_VAO);
}
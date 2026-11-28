#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <cstddef>

struct BillboardVertex
{
    glm::vec3 Position;
    glm::vec2 UV;
};

class QuadMesh
{
public:
    QuadMesh();
    ~QuadMesh();

    void Draw() const;
    void ConfigureInstanceAttributes(GLsizei stride, std::size_t positionOffset, std::size_t sizeOffset, std::size_t alphaOffset);
	void UpdateInstanceBuffer(const void* data, GLsizeiptr size) const;
	void DrawInstanced(GLsizei instanceCount) const;

private:
    GLuint m_VAO = 0;
    GLuint m_VBO = 0;
    GLuint m_EBO = 0;
    GLuint m_InstanceVBO = 0;
};
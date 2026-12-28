#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

struct SkyDomeVertex
{
    glm::vec3 Position;
};

class SkyDomeMesh
{
public:
    SkyDomeMesh(float radius, unsigned int longitudeSegments, unsigned int latitudeSegments);
    ~SkyDomeMesh();

    void Draw() const;

private:
    GLuint m_VAO = 0;
    GLuint m_VBO = 0;
    GLuint m_EBO = 0;

    GLsizei m_IndexCount = 0;
};
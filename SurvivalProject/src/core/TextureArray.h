#pragma once

#include "Texture.h"

#include <glad/glad.h>

#include <filesystem>

class TextureArray
{
public:
    TextureArray
    (
        const std::filesystem::path& path,
        unsigned int columns,
        unsigned int rows,
        const TextureSpecification& spec = {}
    );

    ~TextureArray();

    void Bind(unsigned int slot = 0) const;
    void Unbind() const;

private:
    GLuint m_Texture = 0;

    unsigned int m_LayerCount, m_LayerWidth, m_LayerHeight = 0;
};
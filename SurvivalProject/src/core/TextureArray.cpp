#include "TextureArray.h"

#include <stdexcept>
#include <vector>
#include <cstring>

TextureArray::TextureArray
(
    const std::filesystem::path& path,
    unsigned int columns,
    unsigned int rows,
    const TextureSpecification& spec
)
{
    if (columns == 0 || rows == 0)
        throw std::invalid_argument("Texture array dimensions must be greater than zero.");

    int atlasWidth, atlasHeight, nrChannels = 0;

    stbi_set_flip_vertically_on_load(spec.flipVertically);

    unsigned char* atlasData = stbi_load(path.string().c_str(), &atlasWidth, &atlasHeight, &nrChannels, 0);

    stbi_set_flip_vertically_on_load(true);

    if (!atlasData)
        throw std::runtime_error("Failed to load texture array atlas.");

    if (atlasWidth % static_cast<int>(columns) != 0 || atlasHeight % static_cast<int>(rows) != 0)
    {
        stbi_image_free(atlasData);
        throw std::runtime_error("Atlas dimensions are not divisible by the grid.");
    }

    GLenum format = GL_RGBA;

    if (nrChannels == 1)
        format = GL_RED;
    else if (nrChannels == 3)
        format = GL_RGB;
    else if (nrChannels != 4)
    {
        stbi_image_free(atlasData);
        throw std::runtime_error("Unsupported atlas channel count.");
    }

    GLenum internalFormat = Texture::GetInternalFormat(nrChannels, spec.colorSpace);

    m_LayerWidth = atlasWidth / columns;
    m_LayerHeight = atlasHeight / rows;
    m_LayerCount = columns * rows;

    glGenTextures(1, &m_Texture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, m_Texture);

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(spec.magFilter));
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(spec.minFilter));
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, static_cast<GLint>(spec.wrapS));
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, static_cast<GLint>(spec.wrapT));
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    if (spec.maxMipLevel.has_value())
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, spec.maxMipLevel.value());

    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, internalFormat, m_LayerWidth, m_LayerHeight, m_LayerCount, 0, format, GL_UNSIGNED_BYTE, nullptr);

    GLint previousAlignment = 0;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    std::vector<unsigned char> layerPixels(static_cast<size_t>(m_LayerWidth) * m_LayerHeight * nrChannels);

    for (unsigned int tileY = 0; tileY < rows; ++tileY)
    {
        for (unsigned int tileX = 0; tileX < columns; ++tileX)
        {
            unsigned int layer = tileY * columns + tileX;

            for (unsigned int y = 0; y < m_LayerHeight; ++y)
            {
                int sourceY = atlasHeight - 1 - (tileY * m_LayerHeight + y);

				int sourceX = tileX * m_LayerWidth;

				size_t sourceOffset = (static_cast<size_t>(sourceY) * atlasWidth + sourceX) * nrChannels;

				size_t destinationOffset = static_cast<size_t>(y) * m_LayerWidth * nrChannels;

				size_t rowSize = static_cast<size_t>(m_LayerWidth) * nrChannels;

				std::memcpy(layerPixels.data() + destinationOffset, atlasData + sourceOffset, rowSize);
            }

			glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, m_LayerWidth, m_LayerHeight, 1, format, GL_UNSIGNED_BYTE, layerPixels.data());
        }
    }

	stbi_image_free(atlasData);
    
	glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);

	glGenerateMipmap(GL_TEXTURE_2D_ARRAY);

	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}

void TextureArray::Bind(unsigned int slot) const
{
	glActiveTexture(GL_TEXTURE0 + slot);
	glBindTexture(GL_TEXTURE_2D_ARRAY, m_Texture);
}

void TextureArray::Unbind() const
{
	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}

TextureArray::~TextureArray()
{
	glDeleteTextures(1, &m_Texture);
}
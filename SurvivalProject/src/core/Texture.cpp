#include "Texture.h"

#include <iostream>
#include <stdexcept>

GLenum Texture::GetInternalFormat(int nrChannels, TextureColorSpace colorSpace)
{
	if (nrChannels == 1)
	{
		return GL_R8;
	}
	else if (nrChannels == 3)
	{
		return (colorSpace == TextureColorSpace::Linear) ? GL_RGB8 : GL_SRGB8;
	}
	else if (nrChannels == 4)
	{
		return (colorSpace == TextureColorSpace::Linear) ? GL_RGBA8 : GL_SRGB8_ALPHA8;
	}
	else
		throw std::runtime_error("Unsupported number of texture channels");
}

Texture::Texture(const std::filesystem::path& path, const TextureSpecification& spec)
{
    int width, height, nrChannels = 0;

    stbi_set_flip_vertically_on_load(spec.flipVertically);

    unsigned char* data = stbi_load(path.string().c_str(), &width, &height, &nrChannels, spec.forceRGBA ? 4 : 0);

    if (!data)
    {
        std::cerr << "Failed to load texture: " << path << '\n';
        return;
    }

    if (spec.forceRGBA == true)
    {
        nrChannels = 4;
    }

    m_Width = width;
    m_Height = height;

    GLenum format = GL_RGBA;

    if (nrChannels == 1)
        format = GL_RED;
    else if (nrChannels == 3)
        format = GL_RGB;
    else if (nrChannels != 4)
    {
        stbi_image_free(data);
        throw std::runtime_error("Unsupported texture format: " + path.string());
    }

    GLenum internalFormat = GetInternalFormat(nrChannels, spec.colorSpace);

    glGenTextures(1, &m_Texture);
    glBindTexture(GL_TEXTURE_2D, m_Texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLenum>(spec.magFilter));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLenum>(spec.minFilter));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLenum>(spec.wrapS));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLenum>(spec.wrapT));

    if (spec.maxMipLevel.has_value())
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, spec.maxMipLevel.value());

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
	
    glGenerateMipmap(GL_TEXTURE_2D);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    stbi_image_free(data);
}

Texture::~Texture()
{
	glDeleteTextures(1, &m_Texture);
}

void Texture::Bind(unsigned int slot) const
{
	glActiveTexture(GL_TEXTURE0 + slot);
	glBindTexture(GL_TEXTURE_2D, m_Texture);
}

void Texture::Unbind(unsigned int slot) const
{
    glActiveTexture(GL_TEXTURE0 + slot);
	glBindTexture(GL_TEXTURE_2D, 0);
}
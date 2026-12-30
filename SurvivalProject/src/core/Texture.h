#pragma once

#include <glad/glad.h>
#include <stb_image.h>

#include <filesystem>
#include <optional>

enum class TextureColorSpace
{
    Linear,
    SRGB
};

enum class TextureMagFilter : GLenum
{
    Nearest = GL_NEAREST,
    Linear = GL_LINEAR
};

enum class TextureMinFilter : GLenum
{
    Nearest = GL_NEAREST,
    Linear = GL_LINEAR,
    NearestMipmapNearest = GL_NEAREST_MIPMAP_NEAREST,
    LinearMipmapLinear = GL_LINEAR_MIPMAP_LINEAR
};

enum class TextureWrap : GLenum
{
    Repeat = GL_REPEAT,
    MirroredRepeat = GL_MIRRORED_REPEAT,
    ClampToEdge = GL_CLAMP_TO_EDGE,
    ClampToBorder = GL_CLAMP_TO_BORDER
};

struct TextureSpecification
{
    bool flipVertically = true;
    TextureColorSpace colorSpace = TextureColorSpace::SRGB;
    bool forceRGBA = false;
    TextureMagFilter magFilter = TextureMagFilter::Linear;
    TextureMinFilter minFilter = TextureMinFilter::LinearMipmapLinear;
    TextureWrap wrapS = TextureWrap::ClampToEdge;
    TextureWrap wrapT = TextureWrap::ClampToEdge;
    std::optional<GLint> maxMipLevel = std::nullopt;
};

class Texture
{
public:
    explicit Texture(const std::filesystem::path& path, const TextureSpecification& spec = {});
    ~Texture();

    void Bind(unsigned int slot = 0) const;
    void Unbind(unsigned int slot = 0) const;

    int GetWidth() const { return m_Width; };
    int GetHeight() const { return m_Height; };

    static GLenum GetInternalFormat(int nrChannels, TextureColorSpace colorSpace);

private:
    GLuint m_Texture = 0;

    int m_Width = 0;
    int m_Height = 0;
};
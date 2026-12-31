#include "TextRenderer.h"
#include "core/QuadMesh.h"

#include "core/Texture.h"
#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float4.hpp"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>

TextRenderer::TextRenderer():
    m_Shader("assets/shaders/text.vert", "assets/shaders/text.frag"),
    m_Texture("assets/textures/pericles.png", { .flipVertically = false, .colorSpace = TextureColorSpace::Linear, .forceRGBA = true})
{
    LoadDigitsFromLst("assets/textures/pericles.lst");

    m_Shader.Bind();
    m_Shader.SetInt("uFontTexture", 0);
    m_Shader.Unbind();
}

void TextRenderer::Begin(float screenWidth, float screenHeight)
{
    glGetIntegerv(GL_CURRENT_PROGRAM, &m_PrevProgram);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &m_PrevActiveUnit);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &m_PrevTexture);
    glActiveTexture(static_cast<GLenum>(m_PrevActiveUnit));
    m_Shader.Bind();
    m_Texture.Bind(0);
    m_Shader.SetVec2("uScreenSize", glm::vec2(screenWidth, screenHeight));
}

void TextRenderer::End()
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(m_PrevTexture));
    glActiveTexture(static_cast<GLenum>(m_PrevActiveUnit));
    glUseProgram(static_cast<GLuint>(m_PrevProgram));
}

void TextRenderer::DrawNumber(int value, float anchorX, float anchorY, float scale)
{
    if (value < 0) return;

    int digits[10];
    int count = 0;

    if (value == 0)
    {
        digits[count++] = 0;
    }
    else
    {
        while (value > 0)
        {
            digits[count++] = value % 10;
            value /= 10;
        }
        std::reverse(digits, digits + count);
    }

    float totalWidth = 0.0f;
    for (int i = 0; i < count; ++i)
    {
        totalWidth += m_Digits[digits[i]].xAdvance;
    }
    totalWidth *= scale;

    float cursorX = anchorX - totalWidth;
    float lineTopY = anchorY;

    for (int i = 0; i < count; ++i)
    {
        const Glyph& g = m_Digits[digits[i]];
        DrawGlyph(g, cursorX, lineTopY, scale);
        cursorX += g.xAdvance * scale;
    }
}

void TextRenderer::LoadDigitsFromLst(const std::string &path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open())
    {
        throw std::runtime_error("Failed to load lst.");
    }

    float atlasWidth = static_cast<float>(m_Texture.GetWidth());
    float atlasHeight = static_cast<float>(m_Texture.GetHeight());
    m_LineHeight = 0.0f;

    std::string line;
    int lineNum = 0;

    while (std::getline(file, line))
    {
        lineNum++;

        if (lineNum >= 19 && lineNum <= 28)
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();

            size_t tabPos = line.find('\t');
            if (tabPos == std::string::npos) continue;

            std::stringstream ss(line.substr(tabPos + 1));
            Glyph g{};
            ss >> g.u0 >> g.v0 >> g.u1 >> g.v1 >> g.xOffset >> g.yOffset >> g.xAdvance;

            g.width = (g.u1 - g.u0) * atlasWidth;
            g.height = (g.v1 - g.v0) * atlasHeight;

            m_LineHeight = std::max(m_LineHeight, g.yOffset + g.height);
            m_Digits[lineNum - 19] = g;
        }
        if (lineNum >= 28) break;
    }
}

void TextRenderer::DrawGlyph(const Glyph& g, float cursorX, float lineTopY, float scale)
{
    float width = g.width * scale;
    float height = g.height * scale;

    float leftX = cursorX + g.xOffset * scale;
    float topY = lineTopY - g.yOffset * scale;

    float centerX = leftX + width * 0.5f;
    float centerY = topY - height * 0.5f;

    m_Shader.SetVec4("uRect", glm::vec4(centerX, centerY, width, height));
    m_Shader.SetVec4("uUVRect", glm::vec4(g.u0, g.v0, g.u1, g.v1));

    m_Quad.Draw();
}
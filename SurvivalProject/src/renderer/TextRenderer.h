#pragma once

#include "core/QuadMesh.h"
#include "core/Shader.h"
#include "core/Texture.h"

#include <array>
#include <string>

struct Glyph
{
    float u0, v0;
    float u1, v1;
    float width;
    float height;
    float xOffset;
    float yOffset;
    float xAdvance;
};

class TextRenderer
{ 
public:
    TextRenderer();

    void Begin(float screenWidth, float screenHeight);
    void End();
    void DrawNumber(int value, float anchorX, float anchorY, float scale);

private:
    void LoadDigitsFromLst(const std::string& path);
    void DrawGlyph(const Glyph& g, float cursorX, float lineTopY, float scale);

    QuadMesh m_Quad;
    Shader m_Shader;
    Texture m_Texture;

    std::array<Glyph, 10> m_Digits{};
    float m_LineHeight = 0.0f;

    GLint m_PrevProgram = 0;
    GLint m_PrevActiveUnit = 0;
    GLint m_PrevTexture = 0;
};
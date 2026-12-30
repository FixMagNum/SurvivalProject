#include "HotbarRenderer.h"
#include "Block.h"
#include "Hotbar.h"
#include "TextRenderer.h"

HotbarRenderer::HotbarRenderer(const TextureArray& blockAtlasTextureArray, TextRenderer& textRenderer) :
    m_Shader("assets/shaders/hotbar_renderer.vert", "assets/shaders/hotbar_renderer.frag"),
    m_BlockAtlasTextureArray(blockAtlasTextureArray),
    m_TextRenderer(textRenderer)
{
    m_Shader.Bind();
    m_Shader.SetInt("uAtlas", 0);
    m_Shader.Unbind();
}

void HotbarRenderer::Render(float screenW, float screenH, const Hotbar& hotbar)
{
    float slotSize = 50.0f * hotbar.scaleFactor;
    float padding = 4.0f * hotbar.scaleFactor;
    float margin = 6.0f * hotbar.scaleFactor;
    float border = 2.0f * hotbar.scaleFactor;

    float totalW = Hotbar::SLOTS * slotSize + (Hotbar::SLOTS - 1) * padding;
    float startX = (-totalW / 2.0f) + (slotSize / 2.0f);
    float startY = (-screenH / 2.0f) + (slotSize / 2.0f) + 16.0f;

    m_Shader.Bind();
    m_BlockAtlasTextureArray.Bind(0);

    m_Shader.SetVec2("uScreenSize", glm::vec2(screenW, screenH));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Slot background
    m_Shader.SetInt("uUseTexture", 0);
    m_Shader.SetVec4("uColor", glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
    m_Shader.SetVec2("uSize", glm::vec2(slotSize, slotSize));

    for (int i = 0; i < Hotbar::SLOTS; i++)
    {
        m_Shader.SetVec2("uPosition", glm::vec2(startX + i * (slotSize + padding), startY));

        m_Quad.Draw();
    }

	// Icons
    m_Shader.SetInt("uUseTexture", 1);
    m_Shader.SetVec2("uSize", glm::vec2(slotSize - margin * 2, slotSize - margin * 2));

    for (int i = 0; i < Hotbar::SLOTS; i++)
    {
        if (hotbar.slots[i].type == AIR) continue;

		int tileId = GetTopTile(hotbar.slots[i].type);

		if (tileId < 0) continue;

		m_Shader.SetInt("uTileId", tileId);
        m_Shader.SetVec2("uPosition", glm::vec2(startX + i * (slotSize + padding), startY));

        m_Quad.Draw();
    }

	// Active slot highlight
	m_Shader.SetInt("uUseTexture", 0);
	m_Shader.SetVec4("uColor", glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    m_Shader.SetVec2("uSize", glm::vec2(slotSize + border * 2, border));
	m_Shader.SetVec2("uPosition", glm::vec2(startX + hotbar.activeSlot * (slotSize + padding), startY + (slotSize / 2.0f) + (border / 2.0f)));
    m_Quad.Draw();

    m_Shader.SetVec2("uPosition", glm::vec2(startX + hotbar.activeSlot * (slotSize + padding), startY - (slotSize / 2.0f) - (border / 2.0f)));
    m_Quad.Draw();

    m_Shader.SetVec2("uSize", glm::vec2(border, slotSize + border * 2));
    m_Shader.SetVec2("uPosition", glm::vec2(startX + hotbar.activeSlot * (slotSize + padding) - (slotSize / 2.0f) - (border / 2.0f), startY));
	m_Quad.Draw();

	m_Shader.SetVec2("uPosition", glm::vec2(startX + hotbar.activeSlot * (slotSize + padding) + (slotSize / 2.0f) + (border / 2.0f), startY));
    m_Quad.Draw();

    m_TextRenderer.Begin(screenW, screenH);
    for (int i = 0; i < Hotbar::SLOTS; i++)
    {
        if (hotbar.slots[i].type == AIR) continue;
        m_TextRenderer.DrawNumber(hotbar.slots[i].count, startX + i * (slotSize + padding) + (slotSize / 2), startY - padding, 0.4f * hotbar.scaleFactor);
    }
    m_TextRenderer.End();

    glDisable(GL_BLEND);

    m_BlockAtlasTextureArray.Unbind();
    m_Shader.Unbind();
}
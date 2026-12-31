#include "HotbarRenderer.h"
#include "Block.h"
#include "Hotbar.h"
#include "TextRenderer.h"
#include "utils/SlotLayout.h"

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
    float startX = StartX(GridWidth(Hotbar::size));
    float startY = HotbarStartY(screenH);

    m_Shader.Bind();
    m_BlockAtlasTextureArray.Bind(0);

    m_Shader.SetVec2("uScreenSize", glm::vec2(screenW, screenH));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Slot background
    m_Shader.SetInt("uUseTexture", 0);
    m_Shader.SetVec4("uColor", glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
    m_Shader.SetVec2("uSize", glm::vec2(slotSize, slotSize));

    for (int i = 0; i < Hotbar::size; i++)
    {
        m_Shader.SetVec2("uPosition", glm::vec2(startX + i * (slotSize + slotPadding), startY));

        m_Quad.Draw();
    }

	// Icons
    m_Shader.SetInt("uUseTexture", 1);
    m_Shader.SetVec2("uSize", glm::vec2(slotSize - slotMargin * 2, slotSize - slotMargin * 2));

    for (int i = 0; i < Hotbar::size; i++)
    {
        if (hotbar.slots[i].type == AIR) continue;

		int tileId = GetTopTile(hotbar.slots[i].type);

		if (tileId < 0) continue;

		m_Shader.SetInt("uTileId", tileId);
        m_Shader.SetVec2("uPosition", glm::vec2(startX + i * (slotSize + slotPadding), startY));

        m_Quad.Draw();
    }

	// Active slot highlight
	m_Shader.SetInt("uUseTexture", 0);
	m_Shader.SetVec4("uColor", glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

	float activeX = startX + hotbar.activeSlot * (slotSize + slotPadding);
	float borderOffset = (slotSize / 2.0f) + (slotHighlightBorder / 2.0f);

	m_Shader.SetVec2("uSize", glm::vec2(slotSize + slotHighlightBorder * 2, slotHighlightBorder));
	m_Shader.SetVec2("uPosition", glm::vec2(activeX, startY + borderOffset));
	m_Quad.Draw();

	m_Shader.SetVec2("uPosition", glm::vec2(activeX, startY - borderOffset));
	m_Quad.Draw();

	m_Shader.SetVec2("uSize", glm::vec2(slotHighlightBorder, slotSize + slotHighlightBorder * 2));
	m_Shader.SetVec2("uPosition", glm::vec2(activeX - borderOffset, startY));
	m_Quad.Draw();

	m_Shader.SetVec2("uPosition", glm::vec2(activeX + borderOffset, startY));
	m_Quad.Draw();

	m_TextRenderer.Begin(screenW, screenH);
	for (int i = 0; i < Hotbar::size; i++)
	{
		if (hotbar.slots[i].type == AIR) continue;
		float x = startX + i * (slotSize + slotPadding);
		m_TextRenderer.DrawNumber(hotbar.slots[i].count, x + (slotSize / 2.0f), startY - slotCountInsetY, slotNumberScale);
	}
	m_TextRenderer.End();

    glDisable(GL_BLEND);

    m_BlockAtlasTextureArray.Unbind();
    m_Shader.Unbind();
}
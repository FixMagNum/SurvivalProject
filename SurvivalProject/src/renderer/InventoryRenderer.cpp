#include "InventoryRenderer.h"
#include "utils/ScreenCoords.h"

InventoryRenderer::InventoryRenderer(const TextureArray& blockAtlasTextureArray, TextRenderer& textRenderer) :
	m_Shader("assets/shaders/inventory_renderer.vert", "assets/shaders/inventory_renderer.frag"),
	m_BlockAtlasTextureArray(blockAtlasTextureArray),
	m_TextRenderer(textRenderer)
{
	m_Shader.Bind();
	m_Shader.SetInt("uAtlas", 0);
	m_Shader.Unbind();
}

void InventoryRenderer::Render(float screenW, float screenH, float mouseX, float mouseY, const Inventory& inventory)
{
	if (!inventory.isOpen) return;

	float slotSize = 50.0f * inventory.scaleFactor;
	float padding = 4.0f * inventory.scaleFactor;
	float margin = 6.0f * inventory.scaleFactor;
	float countInsetY = 4.0f * inventory.scaleFactor;

	float totalW = Inventory::COLS * slotSize + (Inventory::COLS - 1) * padding;
	float totalH = Inventory::ROWS * slotSize + (Inventory::ROWS - 1) * padding;

	float startX = (-totalW / 2.0f) + (slotSize / 2.0f);
	float startY = (-totalH / 2.0f) + (slotSize / 2.0f);

	m_Shader.Bind();
	m_Shader.SetVec2("uScreenSize", glm::vec2(screenW, screenH));
	m_BlockAtlasTextureArray.Bind(0);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// Inventory background
	m_Shader.SetInt("uUseTexture", 0);
	m_Shader.SetVec4("uColor", glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
	m_Shader.SetVec2("uSize", glm::vec2(totalW + padding * 2, totalH + padding * 2));
	m_Shader.SetVec2("uPosition", glm::vec2(startX + (totalW / 2.0f) - (slotSize / 2.0f), startY + (totalH / 2.0f) - (slotSize / 2.0f)));
	m_Quad.Draw();

	// Slot background
	m_Shader.SetVec2("uSize", glm::vec2(slotSize, slotSize));

	for (int row = 0; row < Inventory::ROWS; row++)
	{
		for (int col = 0; col < Inventory::COLS; col++)
		{
			m_Shader.SetVec2("uPosition", glm::vec2(startX + col * (slotSize + padding), startY + row * (slotSize + padding)));

			int idx = row * Inventory::COLS + col;

			bool hovered = (inventory.GetSlotAt(mouseX, mouseY, screenW, screenH) == idx);

			if (hovered)
				m_Shader.SetVec4("uColor", glm::vec4(0.4f, 0.4f, 0.4f, 0.5f));
			else
				m_Shader.SetVec4("uColor", glm::vec4(0.2f, 0.2f, 0.2f, 0.5f));

			m_Quad.Draw();
		}
	}

	// Icons
	m_Shader.SetInt("uUseTexture", 1);
	m_Shader.SetVec2("uSize", glm::vec2(slotSize - margin * 2, slotSize - margin * 2));

	for (int i = 0; i < Inventory::SIZE; i++)
	{
		if (inventory.slots[i].type == AIR) continue;
		if (inventory.dragFromInventory && i == inventory.dragSlot) continue;

		int tileId = GetTopTile(inventory.slots[i].type);
		if (tileId < 0) continue;

		int row = i / Inventory::COLS;
		int col = i % Inventory::COLS;

		m_Shader.SetInt("uTileId", tileId);
		m_Shader.SetVec2("uPosition", glm::vec2(startX + col * (slotSize + padding), startY + row * (slotSize + padding)));
		m_Quad.Draw();
	}

	// Dragged item
	if (inventory.dragSlot >= 0 && inventory.dragItem.type != AIR)
	{
		int tileId = GetTopTile(inventory.dragItem.type);
		if (tileId >= 0)
		{
			m_Shader.SetInt("uTileId", tileId);
			m_Shader.SetVec2("uPosition", glm::vec2(MouseToCenteredPixelX(mouseX, screenW), MouseToCenteredPixelY(mouseY, screenH)));
			m_Quad.Draw();
		}
	}

	m_TextRenderer.Begin(screenW, screenH);
	for (int i = 0; i < Inventory::SIZE; i++)
	{
		if (inventory.slots[i].type == AIR) continue;
        if (inventory.dragFromInventory && i == inventory.dragSlot) continue;

		int row = i / Inventory::COLS;
		int col = i % Inventory::COLS;

		float x = startX + col * (slotSize + padding);
        float y = startY + row * (slotSize + padding);

		m_TextRenderer.DrawNumber(inventory.slots[i].count, x + (slotSize / 2), y - countInsetY, 0.4f * inventory.scaleFactor);
	}
	m_TextRenderer.End();

	glDisable(GL_BLEND);

	m_BlockAtlasTextureArray.Unbind();
	m_Shader.Unbind();
}
#include "Block.h"
#include "Inventory.h"
#include "ItemDragger.h"
#include "renderer/InventoryRenderer.h"
#include "ItemStack.h"
#include "utils/ScreenCoords.h"
#include "utils/SlotLayout.h"

InventoryRenderer::InventoryRenderer(const TextureArray& blockAtlasTextureArray, TextRenderer& textRenderer) :
	m_Shader("assets/shaders/inventory_renderer.vert", "assets/shaders/inventory_renderer.frag"),
	m_BlockAtlasTextureArray(blockAtlasTextureArray),
	m_TextRenderer(textRenderer)
{
	m_Shader.Bind();
	m_Shader.SetInt("uAtlas", 0);
	m_Shader.Unbind();
}

void InventoryRenderer::Render(float screenW, float screenH, float mouseX, float mouseY, const Inventory& inventory, const ItemDragger& itemDragger)
{
	if (!inventory.isOpen) return;

	float totalW = GridWidth(Inventory::cols);
	float totalH = GridHeight(Inventory::rows);

	float startX = StartX(totalW);
	float startY = StartY(totalH);

	int hoveredSlot = inventory.SlotAt(mouseX, mouseY);
	const ItemStack& held = itemDragger.Dragged();

	m_Shader.Bind();
	m_Shader.SetVec2("uScreenSize", glm::vec2(screenW, screenH));
	m_BlockAtlasTextureArray.Bind(0);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// Inventory background
	m_Shader.SetInt("uUseTexture", 0);
	m_Shader.SetVec4("uColor", glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
	m_Shader.SetVec2("uSize", glm::vec2(totalW + slotPadding * 2, totalH + slotPadding * 2));
	m_Shader.SetVec2("uPosition", glm::vec2(0.0f, 0.0f));
	m_Quad.Draw();

	// Slot background
	m_Shader.SetVec2("uSize", glm::vec2(slotSize, slotSize));

	for (int row = 0; row < Inventory::rows; row++)
	{
		for (int col = 0; col < Inventory::cols; col++)
		{
			m_Shader.SetVec2("uPosition", glm::vec2(startX + col * (slotSize + slotPadding), startY + row * (slotSize + slotPadding)));

			int idx = row * Inventory::cols + col;

			if (hoveredSlot == idx)
				m_Shader.SetVec4("uColor", glm::vec4(0.4f, 0.4f, 0.4f, 0.5f));
			else
				m_Shader.SetVec4("uColor", glm::vec4(0.2f, 0.2f, 0.2f, 0.5f));

			m_Quad.Draw();
		}
	}

	// Icons
	m_Shader.SetInt("uUseTexture", 1);
	m_Shader.SetVec2("uSize", glm::vec2(slotSize - slotMargin * 2, slotSize - slotMargin * 2));

	for (int i = 0; i < Inventory::size; i++)
	{
		if (inventory.slots[i].type == AIR) continue;

		int tileId = GetTopTile(inventory.slots[i].type);
		if (tileId < 0) continue;

		int row = i / Inventory::cols;
		int col = i % Inventory::cols;

		m_Shader.SetInt("uTileId", tileId);
		m_Shader.SetVec2("uPosition", glm::vec2(startX + col * (slotSize + slotPadding), startY + row * (slotSize + slotPadding)));
		m_Quad.Draw();
	}

	// Icons number
	m_TextRenderer.Begin(screenW, screenH);
	for (int i = 0; i < Inventory::size; i++)
	{
		if (inventory.slots[i].type == AIR) continue;

		int row = i / Inventory::cols;
		int col = i % Inventory::cols;

		float x = startX + col * (slotSize + slotPadding);
		float y = startY + row * (slotSize + slotPadding);

		m_TextRenderer.DrawNumber(inventory.slots[i].count, x + (slotSize / 2), y - slotCountInsetY, slotNumberScale);
	}
	m_TextRenderer.End();

	// Dragged item
	if (held.type != AIR)
	{
		int tileId = GetTopTile(held.type);
		if (tileId >= 0)
		{
			m_Shader.SetInt("uTileId", tileId);
			m_Shader.SetVec2("uPosition", glm::vec2(MouseToCenteredPixelX(mouseX, screenW), MouseToCenteredPixelY(mouseY, screenH)));
			m_Quad.Draw();
		}
	}

	// Dragged item number
	m_TextRenderer.Begin(screenW, screenH);
	if (held.type != AIR)
	{
		float dragX = MouseToCenteredPixelX(mouseX, screenW);
		float dragY = MouseToCenteredPixelY(mouseY, screenH);

		m_TextRenderer.DrawNumber(held.count, dragX + (slotSize / 2), dragY - slotCountInsetY, slotNumberScale);
	}
	m_TextRenderer.End();

	glDisable(GL_BLEND);

	m_BlockAtlasTextureArray.Unbind();
	m_Shader.Unbind();
}
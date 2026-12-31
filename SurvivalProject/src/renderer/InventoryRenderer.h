#pragma once

#include "Inventory.h"
#include "core/QuadMesh.h"
#include "core/Shader.h"
#include "core/TextureArray.h"
#include "renderer/TextRenderer.h"

class ItemDragger;

class InventoryRenderer
{
public:
	explicit InventoryRenderer(const TextureArray& blockAtlasTextureArray, TextRenderer& textRenderer);

	void Render(float screenW, float screenH, float mouseX, float mouseY, const Inventory& inventory, const ItemDragger& itemDragger);

private:
	QuadMesh m_Quad;

	Shader m_Shader;

	const TextureArray& m_BlockAtlasTextureArray;
	TextRenderer& m_TextRenderer;
};
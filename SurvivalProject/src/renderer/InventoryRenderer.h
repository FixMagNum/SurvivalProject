#pragma once

#include "Inventory.h"
#include "core/QuadMesh.h"
#include "core/Shader.h"
#include "core/TextureArray.h"

class InventoryRenderer
{
public:
	explicit InventoryRenderer(const TextureArray& blockAtlasTextureArray);

	void Render(float screenW, float screenH, float mouseX, float mouseY, const Inventory& inventory);

private:
	QuadMesh m_Quad;

	Shader m_Shader;

	const TextureArray& m_BlockAtlasTextureArray;
};
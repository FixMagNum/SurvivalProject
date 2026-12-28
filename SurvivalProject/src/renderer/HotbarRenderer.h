#pragma once

#include "Hotbar.h"
#include "core/QuadMesh.h"
#include "core/Shader.h"
#include "core/TextureArray.h"

class HotbarRenderer
{
public:
	explicit HotbarRenderer(const TextureArray& blockAtlasTextureArray);

	void Render(float screenW, float screenH, const Hotbar& hotbar);

private:
	QuadMesh m_Quad;

	Shader m_Shader;

	const TextureArray& m_BlockAtlasTextureArray;
};
#pragma once

#include "Camera.h"
#include "Frustum.h"
#include "core/Shader.h"
#include "core/TextureArray.h"

#include <glm/glm.hpp>

class World;

struct SkyPalette;

class WorldRenderer
{
public:
    explicit WorldRenderer(const TextureArray& blockAtlasTextureArray);

    void Render(World& world, const Camera& camera, const SkyPalette& skyPalette, const glm::vec3& lightTint, float ambient, bool underwater, float time);

private:
    Frustum m_Frustum;

    Shader m_Shader;
    
	const TextureArray& m_BlockAtlasTextureArray;
};
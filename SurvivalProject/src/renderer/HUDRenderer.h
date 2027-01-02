#pragma once

#include "core/QuadMesh.h"
#include "core/Shader.h"
#include "core/Texture.h"

#include <glm/ext/matrix_clip_space.hpp>

class HUDRenderer
{
public:
	HUDRenderer();

	void Render(float screenWidth, float screenHeight, int playerHealth, float deltaTime);

private:
	QuadMesh m_Quad;

	Shader m_Shader;

	Texture m_Texture;

	void DrawCrosshair(float atlasWidth, float atlasHeight);
	void DrawHealthBar(float atlasWidth, float atlasHeight, float screenHeight, int playerHealth);

	int m_LastHealth = -1;
	float m_BlinkTimer = 0.0f;
	float m_BlinkDuration = 0.0f;
};
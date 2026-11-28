#pragma once

#include "camera.h"
#include "core/QuadMesh.h"
#include "core/Shader.h"
#include "core/Texture.h"

#include <vector>

#include <glm/glm.hpp>

class SkyRenderer
{
	struct Star
	{
		glm::vec3 direction{ 0.0f };
		float size = 1.0f;
		float alpha = 1.0f;
		float twinkleSpeed = 1.0f;
		float twinklePhase = 0.0f;
	};

	struct StarInstance
	{
		glm::vec3 position;
		float size;
		float alpha;
	};

public:
	SkyRenderer();

	void Update(const Camera& camera, float timeOfDay, float deltaTime);
	void GenerateStars();
	void Render(const Camera& camera);

private:
	QuadMesh m_Quad;

	Shader m_Shader;
	Shader m_StarShader;

	Texture m_SunTexture;
	Texture m_MoonTexture;
	Texture m_GlowTexture;
	Texture m_StarTexture;

	glm::vec3 m_SunDirection{ 0.0f };
	glm::vec3 m_SunPosition{ 0.0f };
	glm::vec3 m_MoonDirection{ 0.0f };
	glm::vec3 m_MoonPosition{ 0.0f };

	static constexpr float OrbitTilt = 0.0f;
	static constexpr float SkyRadius = 500.0f;

	std::vector<Star> m_Stars;
	std::vector<StarInstance> m_StarInstances;

	float m_ElapsedTime = 0.0f;
};
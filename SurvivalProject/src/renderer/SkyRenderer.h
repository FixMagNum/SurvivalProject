#pragma once

#include "Camera.h"
#include "core/QuadMesh.h"
#include "core/Shader.h"
#include "core/SkyDomeMesh.h"
#include "core/Texture.h"

#include <vector>

#include <glm/glm.hpp>

struct SkyPalette
{
	glm::vec3 horizonColor;
	glm::vec3 zenithColor;
	glm::vec3 fogColor;
};

namespace SkyColors
{
	inline const glm::vec3 UnderwaterFog{ 0.12f, 0.28f, 0.45 };
}

namespace
{
	const SkyPalette DayPalette{
		glm::vec3(0.57f, 0.72f, 0.9f),
		glm::vec3(0.24f, 0.57f, 0.8f),
		glm::vec3(0.52f, 0.68f, 0.85f)
	};

	const SkyPalette SunsetPalette{
		glm::vec3(0.95f, 0.42f, 0.25f),
		glm::vec3(0.36f, 0.25f, 0.48f),
		glm::vec3(0.78f, 0.39f, 0.31f)
	};

	const SkyPalette NightPalette{
		glm::vec3(0.035f, 0.055f, 0.12f),
		glm::vec3(0.005f, 0.012f, 0.04f),
		glm::vec3(0.025f, 0.04f, 0.09f)
	};
}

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
	void Render(const Camera& camera, bool underwater);

	const SkyPalette& GetSkyPalette() const;

	static constexpr float SkyRadius = 500.0f;

	static constexpr float SunSize = 40.0f;
	static constexpr float MoonSize = 30.0f;

	static constexpr float SunGlowSize = 400.0f;
	static constexpr float MoonGlowSize = 90.0f;

	static constexpr float SunGlowAlpha = 0.3f;
	static constexpr float MoonGlowAlpha = 0.05f;

private:
	QuadMesh m_Quad;

	Shader m_Shader;
	Shader m_StarShader;
	Shader m_SkyDomeShader;

	SkyDomeMesh m_SkyDomeMesh;

	Texture m_SunTexture;
	Texture m_MoonTexture;
	Texture m_GlowTexture;
	Texture m_StarTexture;

	glm::vec3 m_SunDirection{ 0.0f };
	glm::vec3 m_SunPosition{ 0.0f };
	glm::vec3 m_MoonDirection{ 0.0f };
	glm::vec3 m_MoonPosition{ 0.0f };

	static constexpr float OrbitTilt = 0.0f;

	std::vector<Star> m_Stars;
	std::vector<StarInstance> m_StarInstances;

	float m_ElapsedTime = 0.0f;

	SkyPalette m_SkyPalette;
};
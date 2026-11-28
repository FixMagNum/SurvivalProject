#include "SkyRenderer.h"

#include <array>
#include <random>
#include <cmath>
#include <cstddef>

SkyRenderer::SkyRenderer():
	m_Shader("assets/shaders/sky_sprite.vert", "assets/shaders/sky_renderer.frag"),
	m_StarShader("assets/shaders/sky_renderer.vert", "assets/shaders/sky_stars.frag"),
	m_SunTexture("assets/textures/sun.png", TextureColorSpace::SRGB, TextureMagFilter::Linear),
	m_MoonTexture("assets/textures/moon2.png", TextureColorSpace::SRGB, TextureMagFilter::Linear),
	m_GlowTexture("assets/textures/sky_glow.png", TextureColorSpace::SRGB, TextureMagFilter::Linear),
	m_StarTexture("assets/textures/star.png", TextureColorSpace::SRGB, TextureMagFilter::Linear)
{
	GenerateStars();

	m_Quad.ConfigureInstanceAttributes(static_cast<GLsizei>(sizeof(StarInstance)), offsetof(StarInstance, position), offsetof(StarInstance, size), offsetof(StarInstance, alpha));
	
	m_Shader.Bind();
	m_Shader.SetInt("uSpriteTexture", 0);
	m_Shader.Unbind();

	m_StarShader.Bind();
	m_StarShader.SetInt("uSpriteTexture", 0);
	m_StarShader.Unbind();
}

void SkyRenderer::Update(const Camera& camera, float timeOfDay, float deltaTime)
{
	m_ElapsedTime += deltaTime;

	float sunAngle = timeOfDay * glm::two_pi<float>();

	m_SunDirection = glm::normalize(glm::vec3(
		std::cos(sunAngle),
		std::sin(sunAngle),
		OrbitTilt
	));

	m_SunPosition = camera.Position + m_SunDirection * SkyRadius;

	float moonAngle = sunAngle + glm::pi<float>();

	m_MoonDirection = glm::normalize(glm::vec3(
		std::cos(moonAngle),
		std::sin(moonAngle),
		OrbitTilt
	));

	m_MoonPosition = camera.Position + m_MoonDirection * SkyRadius;
}

void SkyRenderer::GenerateStars()
{
	std::random_device rd;
	std::mt19937 gen(rd());

	std::uniform_real_distribution<float> yDistribution(-1.0f, 1.0f);
	std::uniform_real_distribution<float> phiDistribution(0.0f, 2.0f * glm::pi<float>());
	std::uniform_real_distribution<float> sizeDistribution(2.0f, 6.0f);
	std::uniform_real_distribution<float> alphaDistribution(0.4f, 1.0f);
	std::uniform_real_distribution<float> twinkleSpeedDistribution(0.5f, 2.0f);
	std::uniform_real_distribution<float> twinklePhaseDistribution(0.0f, 2.0f * glm::pi<float>());

	m_Stars.clear();
	m_Stars.reserve(3000);

	for (int i = 0; i < 3000; ++i)
	{
		float randomY = yDistribution(gen);
		float randomPhi = phiDistribution(gen);
		float randomSize = sizeDistribution(gen);
		float randomAlpha = alphaDistribution(gen);
		float randomTwinkleSpeed = twinkleSpeedDistribution(gen);
		float randomTwinklePhase = twinklePhaseDistribution(gen);

		float r = std::sqrt(1.0f - randomY * randomY);
		float x = r * std::cos(randomPhi);
		float z = r * std::sin(randomPhi);
		
		glm::vec3 direction = glm::normalize(glm::vec3(x, randomY, z));

		m_Stars.push_back(Star{ .direction = direction, .size = randomSize, .alpha = randomAlpha, .twinkleSpeed = randomTwinkleSpeed, .twinklePhase = randomTwinklePhase });
	}

	m_StarInstances.reserve(m_Stars.size());
}

struct SkySprite
{
	const Texture* texture;
	glm::vec3 position;
	float size;
	float alpha = 1.0f;
};

static void RenderSprite(const SkySprite& sprite, const QuadMesh& quad, const Shader& shader)
{
	sprite.texture->Bind();

	shader.SetVec3("uSpritePosition", sprite.position);
	shader.SetFloat("uSize", sprite.size);
	shader.SetFloat("uAlpha", sprite.alpha);

	quad.Draw();

	sprite.texture->Unbind();
}

void SkyRenderer::Render(const Camera& camera)
{
	float moonVisibility = glm::smoothstep(-0.15f, 0.35f, m_MoonDirection.y);

	float starVisibility = 1.0f - glm::smoothstep(-0.15f, 0.35f, m_SunDirection.y);

	m_StarInstances.clear();

	for (const Star& star : m_Stars)
	{
		float starTwinkle = 0.75f + 0.25f * std::sin(m_ElapsedTime * star.twinkleSpeed + star.twinklePhase);

		float alpha = star.alpha * starVisibility * starTwinkle;

		if (alpha <= 0.0f) continue;

		glm::vec3 position = camera.Position + star.direction * SkyRadius;

		m_StarInstances.push_back(StarInstance{ .position = position, .size = star.size, .alpha = alpha });
	}

	const std::array<SkySprite, 4> sprites = {
		SkySprite{ .texture = &m_GlowTexture, .position = m_SunPosition,  .size = 240.0f, .alpha = 0.15f },
		SkySprite{ .texture = &m_SunTexture,  .position = m_SunPosition,  .size = 40.0f },
		SkySprite{ .texture = &m_GlowTexture, .position = m_MoonPosition, .size = 90.0f,  .alpha = 0.05f * moonVisibility },
		SkySprite{ .texture = &m_MoonTexture, .position = m_MoonPosition, .size = 30.0f,  .alpha = moonVisibility }
	};

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);

	if (!m_StarInstances.empty())
	{
		m_StarShader.Bind();

		m_StarShader.SetMat4("view", camera.GetViewMatrix());
		m_StarShader.SetMat4("projection", camera.GetProjectionMatrix());

		m_StarTexture.Bind();

		m_Quad.UpdateInstanceBuffer(m_StarInstances.data(), static_cast<GLsizeiptr>(m_StarInstances.size() * sizeof(StarInstance)));

		m_Quad.DrawInstanced(static_cast<GLsizei>(m_StarInstances.size()));

		m_StarTexture.Unbind();

		m_StarShader.Unbind();
	}

	m_Shader.Bind();

	m_Shader.SetMat4("view", camera.GetViewMatrix());
	m_Shader.SetMat4("projection", camera.GetProjectionMatrix());

	for (const SkySprite& sprite : sprites)
	{
		if (sprite.alpha > 0.0f)
		{
			RenderSprite(sprite, m_Quad, m_Shader);
		}
	}

	m_Shader.Unbind();

	glDisable(GL_BLEND);
}
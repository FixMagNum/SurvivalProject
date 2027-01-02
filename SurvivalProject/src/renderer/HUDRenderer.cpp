#include "renderer/HUDRenderer.h"
#include "utils/SlotLayout.h"
#include "utils/UIConfig.h"

HUDRenderer::HUDRenderer():
	m_Quad(),
	m_Shader("assets/shaders/hud_renderer.vert", "assets/shaders/hud_renderer.frag"),
	m_Texture("assets/textures/ui_atlas.png", { .magFilter = TextureMagFilter::Nearest, .minFilter = TextureMinFilter::Nearest })
{
	m_Shader.Bind();
	m_Shader.SetInt("uTexture", 0);
	m_Shader.Unbind();
}

void HUDRenderer::Render(float screenWidth, float screenHeight, int playerHealth, float deltaTime)
{
	if (m_LastHealth < 0)
	{
		m_LastHealth = playerHealth;
	}

	if (playerHealth < m_LastHealth)
	{
		int damageHalfHearts = m_LastHealth - playerHealth;
		const float singleBlinkTime = 0.25f;

		int blinks = std::min(damageHalfHearts, 10);
		m_BlinkDuration = blinks * singleBlinkTime;
		m_BlinkTimer = m_BlinkDuration;
	}
	m_LastHealth = playerHealth;

	if (m_BlinkTimer > 0.0f)
	{
		m_BlinkTimer = std::max(0.0f, m_BlinkTimer - deltaTime);
	}

	m_Shader.Bind();
	m_Texture.Bind(0);

	m_Shader.SetVec2("uScreenSize", glm::vec2(screenWidth, screenHeight));

	float atlasWidth = static_cast<float>(m_Texture.GetWidth());
	float atlasHeight = static_cast<float>(m_Texture.GetHeight());;
	
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	DrawCrosshair(atlasWidth, atlasHeight);
	DrawHealthBar(atlasWidth, atlasHeight, screenHeight, playerHealth);

	glDisable(GL_BLEND);

	m_Shader.Unbind();
	m_Texture.Unbind(0);
}

void HUDRenderer::DrawCrosshair(float atlasWidth, float atlasHeight)
{
	float width = 16.0f;
	float height = 16.0f;
	float x = 567.0f / atlasWidth;
	float y = (atlasHeight - 129.0f - 16.0f) / atlasHeight;

	glm::vec4 crosshairUV(x, y, width / atlasWidth, height / atlasHeight);

	float crosshairWidth = width * UIConfig().uiScale;
	float crosshairHeight = height * UIConfig().uiScale;

	m_Shader.SetVec2("uSize", glm::vec2(crosshairWidth, crosshairHeight));
	m_Shader.SetVec2("uPosition", glm::vec2(0.0f, 0.0f));
	m_Shader.SetVec4("uUV", crosshairUV);
	m_Shader.SetFloat("uAlpha", UIConfig().uiAlpha);
	m_Shader.SetVec3("uColor", glm::vec3(1.0f));
	m_Shader.SetVec3("uEmptyColor", glm::vec3(1.0f));
	m_Shader.SetFloat("uFillRatio", 1.0f);
	m_Quad.Draw();
}

void HUDRenderer::DrawHealthBar(float atlasWidth, float atlasHeight, float screenHeight, int playerHealth)
{
	float width = 15.0f;
	float height = 16.0f;
	float x = 567.0f / atlasWidth;
	float y = (atlasHeight - 201.0f - 16.0f) / atlasHeight;
	float healthInsetY = 6.0f;

	glm::vec4 healthUV(x, y, width / atlasWidth, height / atlasHeight);

	int count = 10;
	float heartWidth = width * UIConfig().uiScale;
	float heartHeight = height * UIConfig().uiScale;
	float totalWidth = count * heartWidth;

	float startX = (-totalWidth / 2.0f) + (heartWidth / 2.0f);
	float startY = HotbarStartY(screenHeight) + (slotSize / 2.0f) + (heartHeight / 2.0f) + healthInsetY;

	float baseAlpha = UIConfig().uiAlpha;
	float alphaMultiplier = 1.0f;

	if (m_BlinkTimer > 0.0f)
	{
		const float singleBlinkTime = 0.25f;
		float elapsed = m_BlinkDuration - m_BlinkTimer;

		alphaMultiplier = 0.5f + 0.5f * std::cos(2.0f * glm::pi<float>() * elapsed / singleBlinkTime);
	}

	glm::vec3 healthColor(224.0f / 255.0f, 24.0f / 255.0f, 0.0f);
	glm::vec3 emptyColor(48.0f / 255.0f, 48.0f / 255.0f, 48.0f / 255.0f);
	// glm::vec3 fluColor(0.0f, 158.0f / 255.0f, 1.0f);
	// glm::vec3 sickColor(166.0f / 255.0f, 175.0f / 255.0f, 103.0f / 255.0f);

	m_Shader.SetVec2("uSize", glm::vec2(heartWidth, heartHeight));
	m_Shader.SetVec4("uUV", healthUV);
	m_Shader.SetFloat("uAlpha", baseAlpha * alphaMultiplier);
	m_Shader.SetVec3("uColor", healthColor);
	m_Shader.SetVec3("uEmptyColor", emptyColor);

	for (int i = 0; i < count; i++)
	{
		int heartValue = (i + 1) * 2;
		float fillRatio = 0.0f;

		if (heartValue <= playerHealth)
		{
			fillRatio = 1.0f;
		}
		else if (playerHealth == heartValue - 1)
		{
			fillRatio = 0.5f;
		}

		m_Shader.SetFloat("uFillRatio", fillRatio);
		m_Shader.SetVec2("uPosition", glm::vec2(startX + i * heartWidth, startY));
		m_Quad.Draw();
	}
}
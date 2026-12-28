#include "renderer/HUDRenderer.h"

HUDRenderer::HUDRenderer():
	m_Quad(),
	m_Shader("assets/shaders/hud_renderer.vert", "assets/shaders/hud_renderer.frag"),
	m_CrosshairTexture("assets/textures/ui_atlas.png", { .magFilter = TextureMagFilter::Nearest, .minFilter = TextureMinFilter::Nearest })
{
	m_Shader.Bind();
	m_Shader.SetInt("uCrosshairTexture", 0);
	m_Shader.Unbind();
}

void HUDRenderer::Render(float screenWidth, float screenHeight)
{
	m_Shader.Bind();
	m_CrosshairTexture.Bind(0);

	m_Shader.SetVec2("uScreenSize", glm::vec2(screenWidth, screenHeight));
	m_Shader.SetVec2("uCrosshairSize", glm::vec2(32.0f, 32.0f));

	float atlasWidth = static_cast<float>(m_CrosshairTexture.GetWidth());
	float atlasHeight = static_cast<float>(m_CrosshairTexture.GetHeight());;
	
	glm::vec4 crosshairUV(
		567.0f / atlasWidth,
		(atlasHeight - 129.0f - 16.0f) / atlasHeight,
		16.0f / atlasWidth,
		16.0f / atlasHeight
	);

	m_Shader.SetVec4("uCrosshairUV", crosshairUV);

	m_Shader.SetFloat("uAlpha", 0.5f);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	m_Quad.Draw();

	glDisable(GL_BLEND);

	m_Shader.Unbind();
	m_CrosshairTexture.Unbind(0);
}
#include "World.h"
#include "SkyRenderer.h"
#include "WorldRenderer.h"

#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <mutex>
#include <algorithm>
#include <vector>
#include <memory>

WorldRenderer::WorldRenderer(const TextureArray& blockAtlasTextureArray) :
	m_Shader("assets/shaders/world_renderer.vert", "assets/shaders/world_renderer.frag"),
	m_BlockAtlasTextureArray(blockAtlasTextureArray)
{
	m_Shader.Bind();
	m_Shader.SetInt("textureArray", 0);
	m_Shader.Unbind();
}

void WorldRenderer::Render(World& world, const Camera& camera, const SkyPalette& skyPalette, const glm::vec3& lightTint, float ambient, bool underwater, float time)
{
	glm::mat4 view = camera.GetViewMatrix();
	glm::mat4 projection = camera.GetProjectionMatrix();

	m_Frustum.Update(projection * view);

	m_Shader.Bind();

	m_Shader.SetMat4("view", view);
	m_Shader.SetMat4("projection", projection);

	m_Shader.SetFloat("uAmbient", ambient);
	m_Shader.SetVec3("uLightTint", lightTint);

	m_Shader.SetVec3("uCameraPos", camera.Position);

    m_Shader.SetVec3("uSkyHorizonColor", skyPalette.horizonColor);
    m_Shader.SetVec3("uSkyZenithColor", skyPalette.zenithColor);

	m_Shader.SetInt("uUnderwater", underwater ? 1 : 0);

	m_Shader.SetVec3("uFogColor", underwater ? SkyColors::UnderwaterFog : skyPalette.fogColor);
	m_Shader.SetFloat("uFogStart", underwater ? 4.0f : 80.0f);
	m_Shader.SetFloat("uFogEnd", underwater ? 28.0f : 160.0f);

	m_Shader.SetFloat("uTime", time);

	m_Shader.SetVec2("uWaterBaseTile", glm::vec2(12.0f, 3.0f));

	static const std::array<RenderGroup, 4> renderOrder = { RenderGroup::Opaque, RenderGroup::Leaves, RenderGroup::Glass, RenderGroup::Water };

	m_BlockAtlasTextureArray.Bind(0);

    struct VisibleChunk
    {
        Chunk* chunk;
        float distanceSquared;
        float appearFade;
    };

	std::vector<VisibleChunk> visibleChunks;

    {
        std::lock_guard<std::mutex> chunkLock(world.chunkMapMutex);

        for (auto& [key, chunk] : world.chunkMap)
        {
            if (chunk->state.load() != ChunkState::Uploaded)
                continue;

            chunk->CheckFence();

            if (!chunk->gpuReady)
                continue;

            if (!m_Frustum.IsBoxVisible(chunk->bounds.min, chunk->bounds.max))
                continue;

            if (chunk->fadeInStartTime < 0.0f)
                chunk->fadeInStartTime = time;

            glm::vec3 center =
                (chunk->bounds.min + chunk->bounds.max) * 0.5f;

            glm::vec3 delta = center - camera.Position;
            float distanceSquared = glm::dot(delta, delta);

            constexpr float appearDuration = 0.6f;

            float appearT = glm::clamp(
                (time - chunk->fadeInStartTime) / appearDuration,
                0.0f,
                1.0f
            );

            float appearFade = appearT * appearT * (3.0f - 2.0f * appearT);

			visibleChunks.push_back({ chunk.get(), distanceSquared, appearFade });
        }

		std::sort(visibleChunks.begin(), visibleChunks.end(), [](const VisibleChunk& a, const VisibleChunk& b) { return a.distanceSquared > b.distanceSquared; });

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        m_Shader.SetInt("uUseFog", 1);


		for (RenderGroup group : renderOrder)
		{
			const bool isLeaves = group == RenderGroup::Leaves;
			const bool isGlass = group == RenderGroup::Glass;
			const bool isWater = group == RenderGroup::Water;

			m_Shader.SetInt("uAlphaClip", (isLeaves || isGlass) ? 1 : 0);

			m_Shader.SetInt("uAnimateWater", isWater ? 1 : 0);

			const bool isTransparent = isGlass || isWater;

			if (isTransparent)
			{
				glEnable(GL_BLEND);
				glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
				glDepthMask(GL_FALSE);
			}
			else
			{
				glDisable(GL_BLEND);
				glDepthMask(GL_TRUE);
			}

			if (isWater && underwater)
			{
				glDisable(GL_CULL_FACE);
			}
			else
			{
				glEnable(GL_CULL_FACE);
				glCullFace(GL_BACK);
			}

			auto drawChunk = [&](const VisibleChunk& visible)
				{
					glm::mat4 chunkModel = glm::translate(glm::mat4(1.0f), visible.chunk->bounds.min);

					m_Shader.SetMat4("model", chunkModel);
					m_Shader.SetFloat("uAppearFade", visible.appearFade);

					visible.chunk->DrawGroup(group, camera.Position);
				};

			for (const VisibleChunk& visible : visibleChunks)
				drawChunk(visible);
		}
    }

	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);

    m_Shader.SetInt("uAlphaClip", 0);
    m_Shader.SetInt("uAnimateWater", 0);
    m_Shader.SetInt("uUseFog", 0);

	m_BlockAtlasTextureArray.Unbind();
	m_Shader.Unbind();
}
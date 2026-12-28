#include "SkyDomeMesh.h"

#include <glm/gtc/constants.hpp>

#include <vector>
#include <cmath>
#include <stdexcept>
#include <cstddef>

SkyDomeMesh::SkyDomeMesh(float radius, unsigned int longitudeSegments, unsigned int latitudeSegments) 
{
	if (radius <= 0.0f || longitudeSegments == 0 || latitudeSegments == 0)
		throw std::invalid_argument("Invalid sky dome parameters.");

	std::vector<SkyDomeVertex> vertices;
	std::vector<unsigned int> indices;

	vertices.reserve((longitudeSegments + 1) * (latitudeSegments + 1));
	indices.reserve(longitudeSegments * latitudeSegments * 6);

	for (unsigned int lat = 0; lat <= latitudeSegments; ++lat)
	{
		float theta = glm::pi<float>() * static_cast<float>(lat) / latitudeSegments;

		for (unsigned int lon = 0; lon <= longitudeSegments; ++lon)
		{
			float phi = glm::two_pi<float>() * static_cast<float>(lon) / longitudeSegments;

			float x = radius * std::sin(theta) * std::cos(phi);
			float y = radius * std::cos(theta);
			float z = radius * std::sin(theta) * std::sin(phi);

			glm::vec3 position(x, y, z);

			vertices.push_back({ position });
		}
	}

	for (unsigned int lat = 0; lat < latitudeSegments; ++lat)
	{
		for (unsigned int lon = 0; lon < longitudeSegments; ++lon)
		{
			unsigned int a = lat * (longitudeSegments + 1) + lon;
			unsigned int b = a + longitudeSegments + 1;
			unsigned int c = b + 1;
			unsigned int d = a + 1;

			indices.insert(indices.end(), { a, b, c, a, c, d });
		}
	}

	m_IndexCount = static_cast<GLsizei>(indices.size());

	glGenVertexArrays(1, &m_VAO);
	glGenBuffers(1, &m_VBO);
	glGenBuffers(1, &m_EBO);

	glBindVertexArray(m_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(SkyDomeVertex), vertices.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SkyDomeVertex), reinterpret_cast<void*>(offsetof(SkyDomeVertex, Position)));
	glEnableVertexAttribArray(0);

	glBindVertexArray(0);
}

void SkyDomeMesh::Draw() const
{
	glBindVertexArray(m_VAO);
	glDrawElements(GL_TRIANGLES, m_IndexCount, GL_UNSIGNED_INT, nullptr);
	glBindVertexArray(0);
}

SkyDomeMesh::~SkyDomeMesh()
{
	glDeleteBuffers(1, &m_EBO);
	glDeleteBuffers(1, &m_VBO);
	glDeleteVertexArrays(1, &m_VAO);
}
module;

#include <glm/glm.hpp>

export module ParticleEmitterProperties;

export struct ParticleEmitterProperties
{
	ParticleEmitterProperties() = default;

	ParticleEmitterProperties(const glm::vec3& InGravity, const glm::vec2& InBillboardSize, const glm::vec4& InColor)
		: Gravity(InGravity), BillboardSize(InBillboardSize), Color(InColor)
	{
	}

    glm::vec3 Gravity = glm::vec3(0.0f);
    glm::vec2 BillboardSize = glm::vec2(1.0f);
    glm::vec4 Color = glm::vec4(1.0f);
};
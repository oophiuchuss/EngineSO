module;

#include <string>
#include <vector>
#include <glm/glm.hpp>

module ParticleData;

std::vector<ParticleEntry> ParticleData::MakeInitialParticles(const glm::vec3& OriginLocation) const
{
	std::vector<ParticleEntry> Result;

	int ParticleCount = GetParticleCount();
	glm::vec2 BillboardSize = GetBillboardSize();
	float Offset = glm::max(BillboardSize.x, BillboardSize.y) + 10.0f;

	Result.reserve(ParticleCount);

	for (int i = 0; i < ParticleCount; i++)
	{
		glm::vec3 FinalPosition = OriginLocation + glm::vec3(i * Offset, 0.0f, 0.0f);

		Result.emplace_back(FinalPosition, glm::vec3(0.0f, 0.0f, -1.0f));
	}

	return Result;
}

bool ParticleData::LoadResource(const std::string& FilePath)
{
	// Already populated via programmatic constructor
	if (ParticleCount > 0 && BillboardSize.x > 0.0f && BillboardSize.y > 0.0f)
	{
		return true;
	}

	// TODO: implement proper file parsing
	// Particle presets are currently created in code only
	return false;
}

void ParticleData::UnloadResource()
{
	ParticleCount = 0;
	Gravity = glm::vec3(0.0f);
	BillboardSize = glm::vec2(0.0f);
	Color = glm::vec4(0.0f);
}
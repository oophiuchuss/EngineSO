module;

#include <string>
#include <glm/glm.hpp>

export module ParticleData;

import ResourceBase;

export struct ParticleEntry
{
	ParticleEntry(const glm::vec3& InWorldPosition, const glm::vec3& InVelocity) : WorldPosition(glm::vec4(InWorldPosition, 1.0f)), Velocity(glm::vec4(InVelocity, 0.0f)) {}

	glm::vec4 WorldPosition = glm::vec4(0.0f);
	glm::vec4 Velocity = glm::vec4(0.0f);
};



export class ParticleData : public ResourceBase
{
public:
	explicit ParticleData(const std::string& InResourceID) : ResourceBase(InResourceID) {}

	ParticleData(
		const std::string& InResourceID, 
		int InParticleCount, 
		const glm::vec3& Gravity, 
		const glm::vec2& BillboardSize, 
		const glm::vec4& Color) : 
		ResourceBase(InResourceID),
		ParticleCount(InParticleCount),
		Gravity(Gravity),
		BillboardSize(BillboardSize),
		Color(Color)
	{}

	struct ParticleSpawnData
	{
		ParticleSpawnData() = default;

		ParticleSpawnData(const std::string& InEmitterID, const ParticleData* InParticleDataPreset, const glm::vec3& InInitialWorldPosition) :
			EmitterID(InEmitterID),
			ParticleDataPreset(InParticleDataPreset),
			InitialWorldPosition(InInitialWorldPosition)
		{
		}

		std::string EmitterID;
		const ParticleData* ParticleDataPreset = nullptr;
		glm::vec3 InitialWorldPosition;
	};

	int GetParticleCount() const { return ParticleCount; }
	const glm::vec3& GetGravity() const { return Gravity; }
	const glm::vec2& GetBillboardSize() const { return BillboardSize; }
	const glm::vec4& GetColor() const { return Color; }

	static std::string_view AssetFolder() { return "particles"; }

	std::vector<ParticleEntry> MakeInitialParticles(const glm::vec3& OriginLocation) const;

protected:
	virtual bool LoadResource(const std::string& FilePath);
	virtual void UnloadResource();

private:
	int ParticleCount = 0;
	glm::vec3 Gravity = glm::vec3(0.0f);
	glm::vec2 BillboardSize = glm::vec2(0.0f);
	glm::vec4 Color = glm::vec4(0.0f);
};
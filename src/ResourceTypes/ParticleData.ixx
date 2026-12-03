module;

#include <string>
#include <glm/glm.hpp>

export module ParticleData;

import ResourceBase;
import ParticleEmitterProperties;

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
		Properties(Gravity, BillboardSize, Color)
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
	const glm::vec3& GetGravity() const { return Properties.Gravity; }
	const glm::vec2& GetBillboardSize() const { return Properties.BillboardSize; }
	const glm::vec4& GetColor() const { return Properties.Color; }
	const ParticleEmitterProperties& GetProperties() const { return Properties; }

	static std::string_view AssetFolder() { return "particles"; }

	std::vector<ParticleEntry> MakeInitialParticles(const glm::vec3& OriginLocation) const;

protected:
	virtual bool LoadResource(const std::string& FilePath);
	virtual void UnloadResource();

private:
	int ParticleCount = 0;

	ParticleEmitterProperties Properties;
};
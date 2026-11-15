module;

#include <vector>
#include <string>
#include <glm/glm.hpp>

export module ParticleEmitterComponent;

import Component;
import ParticleData;
import ResourceHandle;

export class ParticleEmitterComponent : public ComponentBase
{
public:
	explicit ParticleEmitterComponent(ResourceHandle<ParticleData> InParticleHandle) : ParticleHandle(InParticleHandle)
	{
	}

	const ParticleData* GetParticleData() const { return ParticleHandle.Get(); }

	std::string GetEmitterID() const;

private:
	ResourceHandle<ParticleData> ParticleHandle;
};
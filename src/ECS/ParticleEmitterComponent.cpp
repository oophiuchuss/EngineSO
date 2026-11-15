module;

#include <string>

module ParticleEmitterComponent;

import Entity;

std::string ParticleEmitterComponent::GetEmitterID() const
{
    const ParticleData* PD = ParticleHandle.Get();
    const Entity* OwnerEntity = GetOwner();

    if (!PD || !OwnerEntity)
    {
        return {};
    }

    return PD->GetResourceID() + "_" + OwnerEntity->GetName();
}
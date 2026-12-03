module;

#include <cstdint>
#include <glm/glm.hpp>

export module PushConstants;

// All actual data (transform, material) lives in ObjectData/MaterialData SSBOs
export struct PushConstantData
{
    uint32_t ObjectIndex = 0;
};

export struct NormalMipPushConstants
{
	uint32_t SourceWidth;
	uint32_t SourceHeight;
	uint32_t DestinationWidth;
	uint32_t DestinationHeight;
	uint32_t AddressModeU;
	uint32_t AddressModeV;
};

export struct ParticlePushConstants
{
	uint32_t EmitterIndex = 0;
	alignas(16) glm::vec4 Color = glm::vec4(1.0f);
	alignas(16) glm::vec4 BillboardingSize = glm::vec4(0.0f); // xy = size, zw = unused
};

export struct ParticleUpdatePushConstants
{
	uint32_t EmitterIndex = 0;
	uint32_t ParticleCount = 0;
	float DeltaTime = 0.0f;
	alignas(16) glm::vec4 Gravity = glm::vec4(0.0f);
};
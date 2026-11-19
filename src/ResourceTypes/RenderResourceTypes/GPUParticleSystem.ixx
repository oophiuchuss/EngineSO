module;

#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <memory>

export module GPUParticleSystem;

import VulkanUploader;
import ParticleData;

export class GPUParticleSystem
{
public:
	GPUParticleSystem() = default;
	~GPUParticleSystem() = default;

	// Non-copyable and movable semantics to manage Vulkan resources safely
	GPUParticleSystem(const GPUParticleSystem&) = delete;
	GPUParticleSystem& operator=(const GPUParticleSystem&) = delete;
	GPUParticleSystem(GPUParticleSystem&&) noexcept = default;
	GPUParticleSystem& operator=(GPUParticleSystem&&) noexcept = default;

	static std::unique_ptr<GPUParticleSystem> CreateFromSpawnData(
		const vk::raii::Device& Device,
		VulkanUploader& Uploader,
		const ParticleData::ParticleSpawnData& SpawnData);

	static std::vector<std::unique_ptr<GPUParticleSystem>> CreateFromSpawnDataBatch(
		const vk::raii::Device& Device,
		VulkanUploader& Uploader,
		const std::vector<const ParticleData::ParticleSpawnData*>& SpawnDataList);

	bool IsReady(const VulkanUploader& Uploader) const;

	vk::Buffer GetBuffer() const { return *Resource->Buffer; }
	vk::DeviceSize GetBufferSize() const { return sizeof(ParticleEntry) * ParticleCount; }
	uint32_t GetParticleCount() const { return ParticleCount; }
private:
	// Private constructor to enforce creation through the factory method, ensuring proper Vulkan resource management
	GPUParticleSystem(
		const std::shared_ptr<VulkanUploader::UploadBufferResult>& InResource,
		uint64_t InUploadID,
		uint32_t InParticleCount) :
		Resource(InResource),
		UploadID(InUploadID),
		ParticleCount(InParticleCount)
	{
	};

	std::shared_ptr<VulkanUploader::UploadBufferResult> Resource;	// Shared pointer to manage the lifetime of the underlying Vulkan buffer and memory
	uint64_t UploadID = 0;											// Unique identifier for the upload operation
	uint32_t ParticleCount = 0;										// Number of particles stored in the buffer
};
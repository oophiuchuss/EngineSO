module;

#include <vulkan/vulkan_raii.hpp>

#include <vector>

export module ParticleDescriptorHeap;

export class ParticleDescriptorHeap
{
public:
	ParticleDescriptorHeap(
		const vk::raii::Device& InDevice,
		uint32_t InMaxEmitterCount);

	~ParticleDescriptorHeap() = default;

	int AllocateSlot();
	void FreeSlot(int Slot);

	void WriteSlot(uint32_t Slot, vk::Buffer Buffer, vk::DeviceSize BufferSize);

	const vk::raii::DescriptorSet& GetDescriptorSet() const { return DescriptorSet; }
	const vk::raii::DescriptorSetLayout& GetDescriptorSetLayout() const { return Layout; }

private:
	void CreateDescriptorLayout();
	void CreateDescriptorPool();
	void CreateDescriptorSet();

	const vk::raii::Device& Device;
	uint32_t MaxEmitterCount;

	vk::raii::DescriptorSetLayout Layout = nullptr;
	vk::raii::DescriptorPool Pool = nullptr;
	vk::raii::DescriptorSet DescriptorSet = nullptr;

	std::vector<int> FreeSlots;
};
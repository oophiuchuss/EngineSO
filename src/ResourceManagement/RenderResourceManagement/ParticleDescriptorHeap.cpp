module;

#include <vulkan/vulkan_raii.hpp>

module ParticleDescriptorHeap;

ParticleDescriptorHeap::ParticleDescriptorHeap(
	const vk::raii::Device& InDevice,
	uint32_t InMaxEmitterCount) :
	Device(InDevice),
	MaxEmitterCount(InMaxEmitterCount)
{
	CreateDescriptorLayout();
	CreateDescriptorPool();
	CreateDescriptorSet();

	FreeSlots.reserve(MaxEmitterCount);
	for (int Slot = static_cast<int>(MaxEmitterCount) - 1; Slot >= 0; Slot--)
	{
		FreeSlots.push_back(Slot);
	}
}

int ParticleDescriptorHeap::AllocateSlot()
{
	if (FreeSlots.empty())
	{
		return -1;
	}

	const int Slot = FreeSlots.back();
	FreeSlots.pop_back();

	return Slot;
}

void ParticleDescriptorHeap::FreeSlot(int Slot)
{
	if (Slot < 0 || Slot >= static_cast<int>(MaxEmitterCount))
	{
		throw std::out_of_range("ParticleDescriptorHeap::FreeSlot: index out of range");
	}

	// Ensure that the slot is not already in the free list before adding it back
	if(std::find(FreeSlots.begin(), FreeSlots.end(), Slot) != FreeSlots.end())
	{
		throw std::logic_error("ParticleDescriptorHeap::FreeSlot: slot is already free");
	}
	
	FreeSlots.push_back(Slot);
}

void ParticleDescriptorHeap::WriteSlot(uint32_t Slot, vk::Buffer Buffer, vk::DeviceSize BufferSize)
{
	if (Slot >= MaxEmitterCount)
	{
		throw std::out_of_range("ParticleDescriptorHeap::WriteSlot: index out of range");
	}

	vk::DescriptorBufferInfo ParticleBufferInfo(
		Buffer,
		0,
		BufferSize);

	vk::WriteDescriptorSet Write;
	Write.setDstSet(*DescriptorSet)
		.setDstBinding(0)
		.setDstArrayElement(Slot)
		.setDescriptorCount(1)
		.setDescriptorType(vk::DescriptorType::eStorageBuffer)
		.setBufferInfo(ParticleBufferInfo);

	Device.updateDescriptorSets(Write, {});
}

void ParticleDescriptorHeap::CreateDescriptorLayout()
{
	vk::DescriptorSetLayoutBinding Bindings(
		0,											// Binding 0 - emitter's entries data
		vk::DescriptorType::eStorageBuffer,
		MaxEmitterCount,
		vk::ShaderStageFlagBits::eVertex |
		vk::ShaderStageFlagBits::eCompute);
	
	const vk::DescriptorBindingFlags Flags = 
		vk::DescriptorBindingFlagBits::ePartiallyBound |
		vk::DescriptorBindingFlagBits::eUpdateUnusedWhilePending;

	vk::DescriptorSetLayoutBindingFlagsCreateInfo FlagsInfo(Flags);

	vk::DescriptorSetLayoutCreateInfo LayoutInfo({}, Bindings);

	LayoutInfo.setPNext(&FlagsInfo);

	Layout = Device.createDescriptorSetLayout(LayoutInfo);
}

void ParticleDescriptorHeap::CreateDescriptorPool()
{
	vk::DescriptorPoolSize PoolSize(
		vk::DescriptorType::eStorageBuffer,
		MaxEmitterCount);

	vk::DescriptorPoolCreateInfo PoolInfo(
		vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
		1, PoolSize);

	Pool = Device.createDescriptorPool(PoolInfo);
}

void ParticleDescriptorHeap::CreateDescriptorSet()
{
	vk::DescriptorSetAllocateInfo AllocInfo(Pool, *Layout);
	DescriptorSet = std::move(Device.allocateDescriptorSets(AllocInfo).front());
}

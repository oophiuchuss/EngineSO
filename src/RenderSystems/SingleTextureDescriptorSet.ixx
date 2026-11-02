module;

#include <cstdint>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

export module SingleTextureDescriptorSet;

// Potentialy make a parent for descriptor sets, like GBufferDescriptorSet and SingleTextureDescriptorSet
export class SingleTextureDescriptorSet
{
public:
    SingleTextureDescriptorSet(const vk::raii::Device& InDevice, uint32_t InFramesInFlight);

    void Initialize();

    void Update(uint32_t FrameIndex, vk::ImageView ImageView);

    void ResetDescriptorSet();

    const vk::raii::DescriptorSet& GetDescriptorSet(
        uint32_t FrameIndex) const
    {
        return DescriptorSets.at(FrameIndex);
    }

    const vk::raii::DescriptorSetLayout& GetDescriptorSetLayout() const
    {
        return DescriptorLayout;
    }

private:
    const vk::raii::Device& Device;
    uint32_t FramesInFlight = 0;

    vk::raii::Sampler Sampler = nullptr;
    vk::raii::DescriptorSetLayout DescriptorLayout = nullptr;
    vk::raii::DescriptorPool DescriptorPool = nullptr;
    std::vector<vk::raii::DescriptorSet> DescriptorSets;
};
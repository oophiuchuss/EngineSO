module;

#include <vulkan/vulkan_raii.hpp>
#include <vector>
#include <functional>
#include <span>
#include <memory>

export module VulkanUploader;

import Shader;
import PipelineCache;
import SamplerDesc;

export class VulkanUploader
{
public:
	VulkanUploader(
		const vk::raii::Device& Device,
		const vk::raii::PhysicalDevice& PhysicalDevice,
		uint32_t TransferQueueFamilyIndex,
		uint32_t GraphicsQueueFamilyIndex,
		const vk::raii::Queue& TransferQueue,
		const vk::raii::Queue& GraphicsQueue);

	~VulkanUploader() = default;


	// Upload raw bytes to a device-local GPU buffer
	// Returns the final device-local buffer ready for rendering
	// Handles staging, copy, and queue family ownership transfer internally
	struct UploadBufferResult
	{
		vk::raii::Buffer Buffer;
		vk::raii::DeviceMemory Memory;
	};

	struct AsyncUploadBufferResult
	{
		std::shared_ptr<UploadBufferResult> Destination;
		uint64_t UploadId;
	};


	// Upload raw pixels to a device‑local image (shader‑ready)
	struct UploadImageResult
	{
		vk::raii::Image Image;
		vk::raii::DeviceMemory Memory;

		uint32_t MipLevels = 1;
		uint32_t ArrayLayers = 1;
	};

	// Descriptor for a single buffer in a batch upload
	struct BufferUploadInfo
	{
		const void* Data = nullptr;
		vk::DeviceSize Size = 0;
		vk::BufferUsageFlags TargetUsage = {};
	};

	enum class ImageMipMode
	{
		None,
		GenerateLinear,
		GenerateNormalMap,
		Provided
	};

	struct ImageSubresourceUpload
	{
		vk::DeviceSize BufferOffset = 0;
		vk::DeviceSize ByteSize = 0;

		uint32_t MipLevel = 0;
		uint32_t BaseArrayLayer = 0;

		vk::Extent3D Extent = { 1, 1, 1 };
	};

	enum class MipAddressMode : uint32_t
	{
		Repeat = 0,
		Clamp = 1,
		Mirror = 2
	};

	struct ImageUploadInfo
	{
		const void* Data = nullptr;
		vk::DeviceSize DataSize = 0;

		uint32_t Width = 0;
		uint32_t Height = 0;
		uint32_t Depth = 1;

		uint32_t MipLevels = 1;
		uint32_t ArrayLayers = 1;

		vk::Format Format = vk::Format::eR8G8B8A8Unorm;
		vk::ImageCreateFlags CreateFlags = {};

		ImageMipMode MipMode = ImageMipMode::GenerateLinear;

		std::vector<ImageSubresourceUpload> Subresources;

		MipAddressMode AddressU = MipAddressMode::Repeat;
		MipAddressMode AddressV = MipAddressMode::Repeat;
	};

	UploadBufferResult UploadBuffer(
		const void* Data,
		vk::DeviceSize Size,
		vk::BufferUsageFlags TargetUsage);

	AsyncUploadBufferResult UploadBufferAsync(const void* Data, vk::DeviceSize Size, vk::BufferUsageFlags TargetUsage);

	UploadImageResult UploadImage(const ImageUploadInfo& Image);

	// Upload many buffers in a single command buffer — one submit, one fence wait.
	std::vector<UploadBufferResult> UploadBufferBatch(std::span<const BufferUploadInfo> Infos);

	std::vector<AsyncUploadBufferResult> UploadBufferBatchAsync(std::span<const BufferUploadInfo> Infos);

	// Upload many images in a single command buffer — one submit, one fence wait.
	std::vector<UploadImageResult> UploadImageBatch(std::span<const ImageUploadInfo> Images);

	void CollectCompletedUploads();

	bool IsUploadReady(uint64_t UploadID) const;

	// Initialize the compute pipeline for normal map mip generation
	void InitializeNormalMipGeneration(Shader& InShader, PipelineCache& InPipelineCache);

	static MipAddressMode ToMipAddressMode(WrapMode InMode);

private:
	struct StagingBuffer
	{
		vk::raii::Buffer Buffer;
		vk::raii::DeviceMemory Memory;
	};

	struct NormalMipResources
	{
		// Declaration order matters: destruction happens in reverse.
		// Sets are therefore destroyed before their pool.
		vk::raii::DescriptorPool DescriptorPool = nullptr;
		std::vector<vk::raii::ImageView> MipViews;
		std::vector<vk::raii::DescriptorSet> DescriptorSets;
	};

	struct PendingUpload
	{
		uint64_t UploadId;
		std::vector<StagingBuffer> Stagings;
		vk::raii::CommandBuffer SubmitCmdBuffer;
		vk::raii::Fence SubmitFence;
		std::vector<std::shared_ptr<UploadBufferResult>> Destinations;
	};

	void WaitForPendingUploads();

	bool IsUploadComplete(const vk::raii::Fence& Fence);

	StagingBuffer CreateStagingBuffer(const void* Data, vk::DeviceSize Size);

	UploadBufferResult CreateDeviceLocalBuffer(vk::DeviceSize Size, vk::BufferUsageFlags Usage);

	// Image helpers
	UploadImageResult CreateDeviceLocalImage(
		uint32_t Width,
		uint32_t Height,
		uint32_t Depth,
		vk::Format Format,
		uint32_t MipLevels,
		uint32_t ArrayLayers,
		vk::ImageCreateFlags CreateFlags,
		vk::ImageUsageFlags Usage);

	void GenerateMipChain(
		vk::raii::CommandBuffer& Cmd,
		vk::Image Image,
		uint32_t Width,
		uint32_t Height,
		uint32_t MipLevels,
		uint32_t ArrayLayers);

	void GenerateNormalMipChain(
		vk::raii::CommandBuffer& Cmd,
		vk::Image Image,
		uint32_t Width,
		uint32_t Height,
		uint32_t MipLevels,
		MipAddressMode AddressU,
		MipAddressMode AddressV,
		const NormalMipResources& Resources);

	// Submit a one‑time command buffer and wait for completion
	void SubmitCopy(std::function<void(vk::raii::CommandBuffer&)> RecordCommands);

	// Submit a one‑time command buffer for graphics work and wait for completion
	void SubmitGraphicsWork(std::function<void(vk::raii::CommandBuffer&)> RecordCommands);
	
	uint64_t SubmitBufferBatchedCopyAsync(std::vector<StagingBuffer> Stagings, std::vector<std::shared_ptr<UploadBufferResult>> Destinations, std::span<const vk::DeviceSize> Sizes);

	std::unique_ptr<NormalMipResources> CreateNormalMipResources(vk::Image Image, vk::Format Format, uint32_t MipLevels);

	void ValidateNormalMipUpload(const ImageUploadInfo& Info) const;

	void ValidateImageCreationSupport(
		uint32_t Width,
		uint32_t Height,
		uint32_t Depth,
		vk::Format Format,
		uint32_t MipLevels,
		uint32_t ArrayLayers,
		vk::ImageCreateFlags CreateFlags,
		vk::ImageUsageFlags Usage) const;

	const vk::raii::Device& Device;
	const vk::raii::PhysicalDevice& PhysicalDevice;
	const vk::raii::Queue& TransferQueue;
	const vk::raii::Queue& GraphicsQueue;
	uint32_t TransferQueueFamilyIndex;
	uint32_t GraphicsQueueFamilyIndex;
	bool bSameQueueFamily;

	vk::raii::CommandPool TransferCommandPool = nullptr;
	vk::raii::CommandPool GraphicsCommandPool = nullptr;
	vk::raii::Fence UploadFence = nullptr;

	// Normal map mip generation pipeline and layout
	inline static constexpr vk::Format NormalMipFormat = vk::Format::eR8G8B8A8Unorm;

	vk::raii::DescriptorSetLayout NormalMipDescriptorSetLayout = nullptr;
	vk::Pipeline NormalMipPipeline = nullptr;
	vk::PipelineLayout NormalMipPipelineLayout = nullptr;
	bool bNormalMipGenerationReady = false;

	std::vector<PendingUpload> PendingUploads;

	uint64_t LastUploadId = 0;

};

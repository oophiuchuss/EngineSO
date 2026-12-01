module;

#include <vulkan/vulkan_raii.hpp>
#include <imgui.h>
#include <glm/glm.hpp>

#include <vector>
#include <unordered_set>

export module Renderer;

import GPUProfiler;
import Rendergraph;
import CullingSystem;
import CameraComponent;
import Entity;
import FrameUniform;
import Scene;
import ResourceManager;
import RenderResourceCache;
import PipelineCache;
import EventListener;
import VulkanUploader;
import DescriptorHeap;
import GPUSceneBuffer;
import GBufferDescriptorSet;
import SingleTextureDescriptorSet;
import LightBuffer;
import TemporalAAHistory;
import TemporalAADescriptorSet;
import DirectionalShadowMap;
import DirectionalShadowDescriptorSet;
import ParticleDescriptorHeap;

import Shader;
import PostProcessSettings;
import PerformanceStats;
import FrameData;
import TemporalAAState;

import RenderDebugSettings;
import TemporalAASettings;
import DirectionalShadowSettings;

import MeshData;
import TextureData;
import ParticleData;

import EventBase;

export class Renderer : public EventListener
{
public:
	Renderer(vk::raii::Instance& Instance, vk::raii::SurfaceKHR&& Surface, ResourceManager* InResourceManagerPtr);
	~Renderer();

	void RenderFrame(Scene* SceneToRender, ImDrawData* InImGuiDrawData, float DeltaTime);

	PerformanceStats GetPerformanceStats(double CPUFrameSeconds) const;

private:
	void SetActiveCamera(CameraComponent* Camera);
	void RecreateSwapchain();
	void PickPhysicalDevice();
	void CreateLogicalDevice();
	void CreateSwapchain();
	void CreateSyncObjects();
	void SetupRenderPasses();

	void PreloadSceneResources(Scene& Scene);
	void PreloadEntityResources(Entity& Entity);
	void PreloadSceneEnvironment(Scene& Scene);
	
	EnvironmentUniformData ResolveSceneEnvironment(Scene& Scene);

	Shader* LoadShader(const std::string& Name);

	void CollectEntityResources(
		Entity& Entity,
		std::unordered_set<std::string>& SeenTextures,
		std::vector<std::string>& TextureIDs,
		std::vector<TextureData*>& TextureDataPtrs,
		std::unordered_set<std::string>& SeenMeshes,
		std::vector<std::string>& MeshIDs,
		std::vector<const MeshData*>& MeshDataPtrs,
		std::unordered_set<std::string>& SeenParticles,
		std::vector<ParticleData::ParticleSpawnData>& Particles);

	int ScorePhysicalDevice(const vk::raii::PhysicalDevice& Dev, const vk::raii::SurfaceKHR& Surface);

	bool IsFormatUsageSupported(vk::Format Format, vk::ImageUsageFlags Usage);

	static glm::mat4 ApplyProjectionJitter(const glm::mat4& Projection, const glm::vec2& JitterNDC);

	bool CanAcquireSwapchainImage() const;
	
	void InitializeImGuiVulkanBackend();
	void ShutdownImGuiVulkanBackend();

	void RecreateDirectionalShadowResources(uint32_t NewResolution);

	static void CheckImGuiVulkanResult(VkResult Result);

	EventReply OnEvent(const EventBase& Event) override;

	ResourceManager* ResourceManagerPtr;	// Non-owning resource manager

	vk::raii::Instance& Instance;			// Non-owning instance
	vk::raii::SurfaceKHR Surface;			// Owning surface, moved in

	vk::raii::PhysicalDevice PhysicalDevice = nullptr;
	vk::raii::Device Device = nullptr;

	// Queues
	vk::raii::Queue GraphicsQueue	= nullptr;
	vk::raii::Queue PresentQueue	= nullptr;
	vk::raii::Queue TransferQueue	= nullptr; // TODO: For future async 

	uint32_t GraphicsQueueFamilyIndex = 0;
	uint32_t TransferQueueFamilyIndex = 0;

	// Swapchain
	vk::raii::SwapchainKHR Swapchain = nullptr;
	std::vector<vk::Image> SwapchainImages;					// Should be non-raii as owned by swapchain
	std::vector<vk::raii::ImageView> SwapchainImageViews;	// Created ourselves therefore is raii
	vk::Format SwapchainImageFormat;
	vk::Extent2D SwapchainExtent;

	uint32_t SwapchainMinImageCount = 2;
	bool bImGuiVulkanBackendInitialized = false;

	// Synchronization (double buffered, but swapchain may have 3 images)
	static constexpr int MAX_FRAMES_IN_FLIGHT = 2;
	std::vector<vk::raii::Semaphore> ImageAvailableSemaphores;
	std::vector<vk::raii::Semaphore> RenderFinishedSemaphores;
	std::vector<vk::raii::Fence>     InFlightFences;
	int CurrentFrame = 0;

	TemporalAAState TemporalState;

	Scene* LastTemporalScene = nullptr;
	CameraComponent* LastTemporalCamera = nullptr;

	vk::raii::CommandPool CommandPool = nullptr;
	std::vector<vk::raii::CommandBuffer>  CommandBuffers;

	PostProcessSettings CurrentPostProcessSettings;
	RenderDebugSettings CurrentRenderDebugSettings;
	TemporalAASettings CurrentTemporalAASettings;
	DirectionalShadowSettings CurrentDirectionalShadowSettings;

	std::unique_ptr<GPUProfiler>					ProfilerInstance;
	std::unique_ptr<Rendergraph>					RendergraphInstance;
	std::unique_ptr<CullingSystem>					CullingSystemInstance;
	std::unique_ptr<FrameUniformBuffer>				FrameUniforms;
	std::unique_ptr<VulkanUploader>					UploaderInstance;
	std::unique_ptr<DescriptorHeap>					DescriptorHeapInstance;
	std::unique_ptr<GPUSceneBuffer>					GPUSceneInstance;
	std::unique_ptr<GBufferDescriptorSet>			GBufferDescSet;
	std::unique_ptr<SingleTextureDescriptorSet>		PostProcessDesc;
	std::unique_ptr<LightBuffer>					LightBufferInstance;
	std::unique_ptr<ParticleDescriptorHeap>			ParticleDescriptorHeapInstance;
	std::unique_ptr<TemporalAAHistory>				TemporalHistory;
	std::unique_ptr<TemporalAADescriptorSet>		TemporalAADesc;
	std::unique_ptr<DirectionalShadowMap>			DirectionalShadowMapInstance;
	std::unique_ptr<DirectionalShadowDescriptorSet>	DirectionalShadowDesc;
	std::unique_ptr<RenderResourceCache>			RenderCacheInstance;
	std::unique_ptr<PipelineCache>					PipelineCacheInstance;
};

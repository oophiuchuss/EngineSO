module;

#include <vulkan/vulkan_raii.hpp>
#include <string>

export module ParticleUpdatePass;

import GraphPassBase;
import Shader;
import PipelineCache;
import ParticleDescriptorHeap;

export class ParticleUpdatePass : public GraphPassBase
{
public:
	explicit ParticleUpdatePass(
		std::string InName,
		Shader* InComputeUpdateShader,
		PipelineCache* InPipelineCache,
		ParticleDescriptorHeap* InParticleDescriptorHeap);

protected:
	virtual void ExecuteMainLogic(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData) override;

private:
	Shader* ComputeUpdateShader = nullptr;
	PipelineCache* PipelineCachePtr = nullptr;
	ParticleDescriptorHeap* ParticleDescriptorHeapPtr = nullptr;
};
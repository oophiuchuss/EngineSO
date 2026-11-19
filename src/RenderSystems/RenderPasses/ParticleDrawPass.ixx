module;

#include <string>
#include <vulkan/vulkan_raii.hpp>
export module ParticleDrawPass;

import RenderPassBase;
import FrameUniform;
import PipelineCache;
import ParticleDescriptorHeap;

import Shader;

export class ParticleDrawPass : public RenderPassBase
{
public:
    explicit ParticleDrawPass(
        std::string InName,
        std::string InColorResourceName,
        std::string InDepthResourceName,
        Shader* InShader,
        PipelineCache* InPipelineCache,
        FrameUniformBuffer* InFrameUniforms,
        ParticleDescriptorHeap* InParticleDescriptorHeap);

protected:
    void BeginPass(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData) override;
    void ExecuteMainLogic(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData) override;
    void EndPass(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData) override;

private:
    std::string ColorResourceName;
    std::string DepthResourceName;

    Shader* ShaderPtr = nullptr;
    PipelineCache* PipelineCachePtr = nullptr;
    FrameUniformBuffer* FrameUniformsPtr = nullptr;
	ParticleDescriptorHeap* ParticleDescriptorHeapPtr = nullptr;
};
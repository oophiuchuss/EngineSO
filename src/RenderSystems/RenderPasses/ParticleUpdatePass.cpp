module;

#include <vulkan/vulkan_raii.hpp>
#include <string>

module ParticleUpdatePass;

import GraphPassBase;
import Shader;
import PipelineCache;
import ParticleDescriptorHeap;
import PushConstants;

ParticleUpdatePass::ParticleUpdatePass(
    std::string InName, 
    Shader* InComputeUpdateShader, 
    PipelineCache* InPipelineCache, 
    ParticleDescriptorHeap* InParticleDescriptorHeap) :
    GraphPassBase(InName),
    ComputeUpdateShader(InComputeUpdateShader),
    PipelineCachePtr(InPipelineCache),
    ParticleDescriptorHeapPtr(InParticleDescriptorHeap)
{
}

void ParticleUpdatePass::ExecuteMainLogic(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData)
{
    if (CurrentFrameData.ParticleRenderables.empty())
    {
        return; // nothing to update
    }

    ComputePipelineKey Key;
    Key.ShaderPtr = ComputeUpdateShader;
    Key.DescriptorSetLayouts = { *ParticleDescriptorHeapPtr->GetDescriptorSetLayout() };
    Key.PushConstantRange = vk::PushConstantRange(
        vk::ShaderStageFlagBits::eCompute,
        0,
        sizeof(ParticleUpdatePushConstants));

    PipelineHandles Handles = PipelineCachePtr->GetOrCreateCompute(Key);

    if (Handles.Pipeline == nullptr || Handles.Layout == nullptr)
    {
        throw std::runtime_error("ParticleUpdatePass: Failed to initialize particle update pipeline for: " + GetName());
    }

    Cmd.bindPipeline(vk::PipelineBindPoint::eCompute, Handles.Pipeline);

    Cmd.bindDescriptorSets(vk::PipelineBindPoint::eCompute, Handles.Layout, 0, { *ParticleDescriptorHeapPtr->GetDescriptorSet() }, {});

    for (const RenderableParticle& Renderable : CurrentFrameData.ParticleRenderables)
    {
        if (!Renderable.GPUParticle)
        {
            continue;
        }

		const uint32_t ParticleCount = Renderable.GPUParticle->GetParticleCount();

        ParticleUpdatePushConstants Push;
        Push.EmitterIndex = Renderable.DescriptorHeapSlot;
        Push.ParticleCount = ParticleCount;
		Push.DeltaTime = CurrentFrameData.DeltaTime;
		Push.Gravity = glm::vec4(Renderable.Properties.Gravity, 0.0f);

        Cmd.pushConstants<ParticleUpdatePushConstants>(
            Handles.Layout,
            vk::ShaderStageFlagBits::eCompute,
            0,
            Push);

        constexpr uint32_t GroupSize = 64;

        const uint32_t GroupCountX = (ParticleCount + GroupSize - 1) / GroupSize;

        Cmd.dispatch(GroupCountX, 1, 1);
    }
}

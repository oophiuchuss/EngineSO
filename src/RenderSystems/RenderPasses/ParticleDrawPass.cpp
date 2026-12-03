module;

#include <string>
#include <vulkan/vulkan_raii.hpp>

module ParticleDrawPass;

import GraphPassBase;
import Rendergraph;
import RenderDebugSettings;
import PushConstants;

ParticleDrawPass::ParticleDrawPass(
	std::string InName, 
	std::string InColorResourceName, 
	std::string InDepthResourceName, 
	Shader* InShader, 
	PipelineCache* InPipelineCache, 
	FrameUniformBuffer* InFrameUniforms,
	ParticleDescriptorHeap* InParticleDescriptorHeap) :
    GraphPassBase(InName),
    ColorResourceName(InColorResourceName),
    DepthResourceName(InDepthResourceName),
    ShaderPtr(InShader),
    PipelineCachePtr(InPipelineCache),
    FrameUniformsPtr(InFrameUniforms),
    ParticleDescriptorHeapPtr(InParticleDescriptorHeap)
{
    AddInput(ColorResourceName, vk::ImageLayout::eColorAttachmentOptimal);
    AddInput(DepthResourceName, vk::ImageLayout::eDepthStencilAttachmentOptimal);

    AddOutput(ColorResourceName, vk::ImageLayout::eColorAttachmentOptimal);
    AddOutput(DepthResourceName, vk::ImageLayout::eDepthStencilAttachmentOptimal);
}

void ParticleDrawPass::BeginPass(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData)
{
    Resource* ColorRes = Graph.GetResource(ColorResourceName);

    vk::RenderingAttachmentInfoKHR ColorAttachment;
    ColorAttachment.setImageView(Graph.GetResourceView(ColorResourceName))
        .setImageLayout(vk::ImageLayout::eColorAttachmentOptimal)
        .setLoadOp(vk::AttachmentLoadOp::eLoad)
        .setStoreOp(vk::AttachmentStoreOp::eStore);

    vk::RenderingAttachmentInfoKHR DepthAttachment;
    DepthAttachment.setImageView(Graph.GetResourceView(DepthResourceName))
        .setImageLayout(vk::ImageLayout::eDepthStencilAttachmentOptimal)
        .setLoadOp(vk::AttachmentLoadOp::eLoad)
        .setStoreOp(vk::AttachmentStoreOp::eStore);

    vk::RenderingInfoKHR RenderingInfo;
    RenderingInfo.setRenderArea(vk::Rect2D({ 0, 0 }, { ColorRes->Extent.width, ColorRes->Extent.height }))
        .setLayerCount(1)
        .setColorAttachmentCount(1)
        .setPColorAttachments(&ColorAttachment)
        .setPDepthAttachment(&DepthAttachment);

    Cmd.beginRendering(RenderingInfo);
}

void ParticleDrawPass::ExecuteMainLogic(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData)
{
    if (CurrentFrameData.DebugSettings.View != RenderDebugView::None)
    {
        return;
    }

    if (CurrentFrameData.ParticleRenderables.empty())
    {
        return; // nothing to draw
    }

    Resource* ColorRes = Graph.GetResource(ColorResourceName);
    Resource* DepthRes = Graph.GetResource(DepthResourceName);

    Cmd.setViewport(0, vk::Viewport(0.0f, 0.0f,
        static_cast<float>(ColorRes->Extent.width),
        static_cast<float>(ColorRes->Extent.height), 0.0f, 1.0f));

    Cmd.setScissor(0, vk::Rect2D({ 0, 0 }, ColorRes->Extent));
    
    GraphicsPipelineKey Key;
    Key.ShaderPtr = ShaderPtr;
    Key.ColorFormats = { ColorRes->Format };
    Key.DepthFormat = DepthRes->Format;
    Key.DescriptorSetLayouts = {
        *FrameUniformsPtr->GetDescriptorSetLayout(),
        *ParticleDescriptorHeapPtr->GetDescriptorSetLayout()
    };

    Key.PushConstantRange = vk::PushConstantRange(
        vk::ShaderStageFlagBits::eVertex |
        vk::ShaderStageFlagBits::eFragment,
        0,
        sizeof(ParticlePushConstants));

    Key.VertexInput = VertexInputMode::None;
    Key.bEnableBlending = false;
    Key.bDepthWriteEnable = true;

    auto [Pipeline, PipelineLayout] = PipelineCachePtr->GetOrCreateGraphics(Key);

    Cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, Pipeline);

    std::array<vk::DescriptorSet, 2> DescriptorSets = {
        *FrameUniformsPtr->GetDescriptorSet(CurrentFrameData.FrameIndex),
        *ParticleDescriptorHeapPtr->GetDescriptorSet()
    };

    Cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, PipelineLayout, 0, DescriptorSets, {});

    for (const RenderableParticle& Renderable : CurrentFrameData.ParticleRenderables)
    {
        if (!Renderable.GPUParticle)
        {
            continue;
        }

        ParticlePushConstants Push;
        Push.EmitterIndex = Renderable.DescriptorHeapSlot;
		Push.Color = Renderable.Properties.Color;
		Push.BillboardingSize = glm::vec4(Renderable.Properties.BillboardSize, 0.0f, 0.0f);

        Cmd.pushConstants<ParticlePushConstants>(
            PipelineLayout,
            vk::ShaderStageFlagBits::eVertex |
            vk::ShaderStageFlagBits::eFragment,
            0,
            Push);

		Cmd.draw(6, Renderable.GPUParticle->GetParticleCount(), 0, 0);
    }
}

void ParticleDrawPass::EndPass(vk::raii::CommandBuffer& Cmd, Rendergraph& Graph, FrameData& CurrentFrameData)
{
    Cmd.endRendering();
}

module;

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <memory>
#include <stdexcept>

#include <vulkan/vulkan_raii.hpp>

module Rendergraph;

import RenderPassBase;
import VulkanUtils;
import FrameData;
import VulkanUtils;
import GPUProfiler;

void Rendergraph::Compile()
{
    // Physical Resource Allocation and Creation (transforms to actual GPU resource)
    for (auto& [CurName, CurResource] : Resources)
    {
        if (ExternalImages.count(CurName) > 0)
        {
            continue;   // external image, don't create GPU resources
        }

        // Configure Image creation parameters
        vk::ImageCreateInfo ImageInfo;
        ImageInfo.setImageType(vk::ImageType::e2D)                                  // 2d texture/render target
            .setFormat(CurResource.Format)                                          // Pixel format from description
            .setExtent({ CurResource.Extent.width, CurResource.Extent.height, 1 })  // Dimensions
            .setMipLevels(1)                                                        // Single mip level for simplicity
            .setArrayLayers(1)                                                      // Single layer (not array texture)
            .setSamples(vk::SampleCountFlagBits::e1)                                // No multisampling
            .setTiling(vk::ImageTiling::eOptimal)                                   // GPU-optimal memory layout
            .setUsage(CurResource.Usage)                                            // Usage flags from registration
            .setSharingMode(vk::SharingMode::eExclusive)                            // Single queue family access
            .setInitialLayout(CurResource.InitialLayout);                           // Init layout
    
        CurResource.Image = Device.createImage(ImageInfo);

        // Alocate backing memory for the image
        vk::MemoryRequirements MemRequirements = CurResource.Image.getMemoryRequirements();

        vk::MemoryAllocateInfo AllocInfo;
        AllocInfo.setAllocationSize(MemRequirements.size) // Required memory size
            .setMemoryTypeIndex(VulkanUtils::FindMemoryType(PhysicalDevice, MemRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal)); // GPU-local memory

        CurResource.Memory = Device.allocateMemory(AllocInfo);  // Allocate GPU memory
        CurResource.Image.bindMemory(*CurResource.Memory, 0);   // Bind memory to image TODO: cannot do offsets for better memory management?

        // Create image view for shader access
        vk::ImageViewCreateInfo ViewInfo;
        ViewInfo.setImage(*CurResource.Image)                                       // Reference created image
            .setViewType(vk::ImageViewType::e2D)                                    // 2d View type
            .setFormat(CurResource.Format)                                          // Match image format
            .setSubresourceRange({ CurResource.Aspect, 0, 1, 0, 1 });               // Full Image access

        CurResource.View = Device.createImageView(ViewInfo);

        CurrentLayouts[CurName] = CurResource.InitialLayout;    // Initialize Layouts of Resources
    }

    if (bIsPassesDirty)
    {
        SortPasses();
        bIsPassesDirty = false;
    }
}

void Rendergraph::Reset()
{
	// RAII -based resource cleanup (automatic when objects go out of scope)
	Resources.clear();
	Passes.clear();
	PassRegistrationOrder.clear();
	SortedPasses.clear();
	PrerequisitePasses.clear();
	CurrentLayouts.clear();
    ExternalImages.clear();
    FrameExternalViews.clear();
    bIsPassesDirty = true;
}

void Rendergraph::Execute(
    vk::raii::CommandBuffer& CommandBuffer, 
    vk::Queue Queue, 
    FrameData& CurrentFrameData,
    GPUProfiler* Profiler/* = nullptr*/,
    uint32_t FrameIndex /*= 0*/)
{
    if (bIsPassesDirty)
    {
        SortPasses();
        bIsPassesDirty = false;
    }

    // Reset current layout for external resources
    for (const auto& [Name, Res] : Resources)
    {
        if (ExternalImages.count(Name))
        {
            CurrentLayouts[Name] = Res.InitialLayout;
        }
    }

    // Pass execution with dependency-sage order
    for (const auto& CurPass: SortedPasses)
    {
        // Same-layout attachment accesses still need synchronization between passes.
        // Replace this conservative dependency when resource-access tracking is added.
        const vk::MemoryBarrier Barrier(
            vk::AccessFlagBits::eMemoryWrite,
            vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite);

        CommandBuffer.pipelineBarrier(
            vk::PipelineStageFlagBits::eAllCommands,
            vk::PipelineStageFlagBits::eAllCommands,
            {}, Barrier, {}, {});

        // Transition input resources to shader-readable layouts
        for (const ResourceUsage& Usage : CurPass->GetInputs())
        {
            Resource& CurResource = Resources[Usage.Name];
            TransitionResourceImageLayout(CommandBuffer, &CurResource, CurrentLayouts[Usage.Name], Usage.RequiredLayout);
        }

        // Transition output resources to correct layouts based on the usage
        for (const ResourceUsage& Usage : CurPass->GetOutputs())
        {
            Resource& CurResource = Resources[Usage.Name];
            TransitionResourceImageLayout(CommandBuffer, &CurResource, CurrentLayouts[Usage.Name], Usage.RequiredLayout);
        }

        // Pass execution of actual rendering logic
        if (Profiler)
        {
            auto ProfileScope = Profiler->BeginScope(CommandBuffer, FrameIndex, CurPass->GetName());
            CurPass->Execute(CommandBuffer, *this, CurrentFrameData);
        }
        else
        {
            CurPass->Execute(CommandBuffer, *this, CurrentFrameData);
        }
    }

    // Final layout transition
    // Transition output resources to final reuired layouts 

    for (auto& [CurOutput, CurResource] : Resources)
    {
        vk::ImageLayout TargetLayout = CurResource.FinalLayout; // Layout required at frame end

        TransitionResourceImageLayout(CommandBuffer, &CurResource, CurrentLayouts[CurOutput], TargetLayout);
    }

    ExternalImages.clear();
    FrameExternalViews.clear();

    // Note: Removed per-pass submissions and semaphores because:
    // 1. Submitting one command buffer is more efficient (less driver overhead)
    // 2. Command buffers execute sequentially, so passes naturally run in order
    // 3. Barriers inside the command buffer handle all synchronization
}

void Rendergraph::TransitionResourceImageLayout(
    vk::raii::CommandBuffer& CommandBuffer,
    Resource* ResourcePtr,
    vk::ImageLayout OldLayout,
    vk::ImageLayout NewLayout)
{
    if (ResourcePtr == nullptr)
    {
        return;
    }

    if (CurrentLayouts[ResourcePtr->Name] == NewLayout)
    {
        return;
    }

    // Resolve the actual VkImage (external or internal)
    vk::Image Image;
    auto extIt = ExternalImages.find(ResourcePtr->Name);
    if (extIt != ExternalImages.end())
    {
        Image = extIt->second;
    }
    else
    {
        Image = *ResourcePtr->Image;
    }

    VulkanUtils::TransitionImageLayout(
        CommandBuffer,
        Image,
        ResourcePtr->Aspect,
        CurrentLayouts[ResourcePtr->Name],
        NewLayout);

    CurrentLayouts[ResourcePtr->Name] = NewLayout;
}

void Rendergraph::AddResource(const std::string& Name, vk::Format Format, vk::Extent2D Extent, vk::ImageUsageFlags Usage, vk::ImageAspectFlags Aspect, vk::ImageLayout InitLayout, vk::ImageLayout FinalLayout)
{
    Resources.try_emplace(Name, Name, Format, Extent, Usage, Aspect, InitLayout, FinalLayout);
}

void Rendergraph::ImportExternalImage(
    const std::string& Name,
    vk::Format Format,
    vk::Extent2D Extent,
    vk::ImageUsageFlags Usage,
    vk::ImageAspectFlags Aspect,
    vk::ImageLayout InitialLayout,
    vk::ImageLayout FinalLayout)
{
    // Create a metadata entry in Resources (no GPU allocation)
    Resource R;
    R.Name = Name;
    R.Format = Format;
    R.Extent = Extent;
    R.Usage = Usage;
    R.Aspect = Aspect;
    R.InitialLayout = InitialLayout;
    R.FinalLayout = FinalLayout;
    R.Image = nullptr;      // graph never owns this image
    R.View = nullptr;      // view provided per‑frame later

    ExternalImages[Name] = VK_NULL_HANDLE;

    Resources[Name] = std::move(R);

    // Track the initial layout
    CurrentLayouts[Name] = InitialLayout;
}

void Rendergraph::UpdateExternalImageExtent(const std::string& Name, vk::Extent2D NewExtent)
{
    if (NewExtent.width == 0 || NewExtent.height == 0)
    {
        throw std::invalid_argument("Rendergraph external image cannot have a zero-sized extent");
    }

    auto ResourceIt = Resources.find(Name);

    if (ResourceIt == Resources.end())
    {
        throw std::runtime_error("Rendergraph external resource not found: " + Name);
    }

    Resource& ExistingResource = ResourceIt->second;

    // Graph-owned resources contain an owned image after compilation.
    // Imported resources deliberately keep this field empty.
    if (ExistingResource.Image != nullptr)
    {
        throw std::runtime_error("Rendergraph resource is not external: " + Name);
    }

    ExistingResource.Extent = NewExtent;

    // Drop any per-frame handles that could refer to the old image.
    ExternalImages[Name] = VK_NULL_HANDLE;
    FrameExternalViews.erase(Name);

    CurrentLayouts[Name] = ExistingResource.InitialLayout;
}

void Rendergraph::SetFrameExternalImage(const std::string& Name, vk::Image Image, vk::ImageView View)
{
    ExternalImages[Name] = Image;
    FrameExternalViews[Name] = View;
}

vk::ImageView Rendergraph::GetResourceView(const std::string& Name) const
{
    // Per‑frame temporary view
    auto frameIt = FrameExternalViews.find(Name);
    if (frameIt != FrameExternalViews.end())
    {
        return frameIt->second;
    }

    // Graph‑owned resource view
    auto resIt = Resources.find(Name);
    if (resIt != Resources.end())
    {
        return resIt->second.View;
    }

    return nullptr;
}

void Rendergraph::RemoveRenderPass(const std::string& Name)
{
    auto it = Passes.find(Name);
    if (it != Passes.end())
    {
        Passes.erase(it);
        std::erase(PassRegistrationOrder, Name);
        
		PrerequisitePasses.erase(Name);
		for (auto PrerequisiteIt = PrerequisitePasses.begin(); PrerequisiteIt != PrerequisitePasses.end(); PrerequisiteIt++)
		{
			auto DepIt = std::find(PrerequisiteIt->second.begin(), PrerequisiteIt->second.end(), Name);
            if (DepIt != PrerequisiteIt->second.end())
            {
                PrerequisiteIt->second.erase(DepIt);
            }
		}

        bIsPassesDirty = true;
    }
}

void Rendergraph::AddPassDependency(const std::string& PassName, const std::string& PrerequisiteName)
{
	if (PassName == PrerequisiteName)
	{
		throw std::invalid_argument("Rendergraph cannot add a dependency from a pass to itself: " + PassName);
	}

	auto PassIt = Passes.find(PassName);
	if (PassIt == Passes.end())
	{
		throw std::runtime_error("Rendergraph cannot add dependency: pass not found: " + PassName);
	}

	auto PrerequisiteIt = Passes.find(PrerequisiteName);
	if (PrerequisiteIt == Passes.end())
	{
		throw std::runtime_error("Rendergraph cannot add dependency: prerequisite pass not found: " + PrerequisiteName);
	}

	if (std::find(PrerequisitePasses[PassName].begin(), PrerequisitePasses[PassName].end(), PrerequisiteName) != PrerequisitePasses[PassName].end())
	{
		return; // Dependency already exists, no need to add again
	}

	PrerequisitePasses[PassName].push_back(PrerequisiteName);

	bIsPassesDirty = true;
}

void Rendergraph::SortPasses()
{
    SortedPasses.clear();

    if (bUseRegistrationOrder)
    {
        for (const std::string& Name : PassRegistrationOrder)
        {
            SortedPasses.push_back(Passes.at(Name).get());
        }
        return;
    }

    // Build dependency graph: For each pass, list of passes it depends on (writers of its inputs)
    std::unordered_map<std::string, std::vector<std::string>> Dependencies = PrerequisitePasses;

    std::unordered_map<std::string, std::vector<std::string>> ResourceWriters;

    // Analyze each pass to determine data flow relationships
    for (const auto& [CurName, CurPass] : Passes)
    {
        for (const ResourceUsage& Output : CurPass->GetOutputs())
        {
            ResourceWriters[Output.Name].push_back(CurName);
        }
    }

    for (const auto& [CurName, CurPass] : Passes)
    {
        for (const ResourceUsage& Input : CurPass->GetInputs())
        {
            auto It = ResourceWriters.find(Input.Name);
            if (It != ResourceWriters.end())
            {
                if (It->second.size() == 1)
                {
                    const std::string& Writer = It->second[0];
                    if (Writer != CurName)
                    {
						auto DepIt = std::find(Dependencies[CurName].begin(), Dependencies[CurName].end(), Writer);
						if (DepIt == Dependencies[CurName].end())
						{
							Dependencies[CurName].push_back(Writer);
						}
                    }
                }
            }
        }
    }

    // Topological Sort for optimal execution order (depth-first algorithm)
    std::unordered_set<std::string> Visited;    // Tracks complited nodes
    std::unordered_set<std::string> Visiting;   // Tracks current recursion path

    for (const auto& [CurName, CurPass] : Passes)
    {
        if (Visited.find(CurName) == Visited.end())
        {
            TopologicalSort(CurName, Dependencies, Visited, Visiting);
        }
    }


    // Validate resources whose ordering cannot be inferred automatically
    for (const auto& [ResourceName, Writers] : ResourceWriters)
    {
        if (Writers.size() < 2)
        {
            continue;
        }

		for (const std::string& WriterName : Writers)
		{
			for (const auto& [AccessingPassName, AccessingPass] : Passes)
			{
				if (WriterName == AccessingPassName)
				{
					continue;
				}

                if (std::find_if(AccessingPass->GetInputs().begin(), AccessingPass->GetInputs().end(), [&ResourceName](const ResourceUsage& Input) { return Input.Name == ResourceName; }) == AccessingPass->GetInputs().end() &&
                    std::find_if(AccessingPass->GetOutputs().begin(), AccessingPass->GetOutputs().end(), [&ResourceName](const ResourceUsage& Output) { return Output.Name == ResourceName; }) == AccessingPass->GetOutputs().end())
                {
					continue;
                }

				if (HasDependencyPath(WriterName, AccessingPassName, Dependencies) == false && HasDependencyPath(AccessingPassName, WriterName, Dependencies) == false)
				{
                    throw std::runtime_error("Ambiguous ordering for resource '" + ResourceName + "' between passes '" + WriterName + "' and '" + AccessingPassName + "'");
				}
			}
		}
    }
}

void Rendergraph::TopologicalSort(const std::string& Name, const std::unordered_map<std::string, std::vector<std::string>>& Dependencies, std::unordered_set<std::string>& Visited, std::unordered_set<std::string>& Visiting)
{
    if (Visiting.count(Name))
    {
        throw std::runtime_error("Cycle detected in rendergraph");
    }

    if (Visited.count(Name))
    {
        return; // Was already processed
    }

    Visiting.insert(Name);

    const auto& CurDeps = Dependencies.find(Name);

    if (CurDeps != Dependencies.end())
    {
        for (const auto& Dep : CurDeps->second)
        {
            if (Visited.find(Dep) == Visited.end())
            {
                TopologicalSort(Dep, Dependencies, Visited, Visiting);
            }
        }
    }

    Visiting.erase(Name);
    Visited.insert(Name);

    SortedPasses.push_back(Passes[Name].get());
}

bool Rendergraph::HasDependencyPath(const std::string& PassName, const std::string& PrerequisiteName, const std::unordered_map<std::string, std::vector<std::string>>& Dependencies) const
{
	std::unordered_set<std::string> Visited;

	return HasDependencyPathRecursive(PassName, PrerequisiteName, Dependencies, Visited);
}

bool Rendergraph::HasDependencyPathRecursive(const std::string& PassName, const std::string& PrerequisiteName, const std::unordered_map<std::string, std::vector<std::string>>& Dependencies, std::unordered_set<std::string>& Visited) const
{
    auto It = Dependencies.find(PassName);
    if (It != Dependencies.end())
    {
        for (const auto& Dep : It->second)
        {
			if (Visited.count(Dep))
			{
				continue; // Already visited this node, skip to avoid cycles
			}

            if (Dep == PrerequisiteName)
            {
                return true;
            }

            Visited.insert(Dep);

            if (HasDependencyPathRecursive(Dep, PrerequisiteName, Dependencies, Visited))
            {
                return true;
            }
        }
    }

    return false;
}

module;

#include <memory>
#include <vector>

module GPUParticleSystem;

import VulkanUploader;
import ParticleData;

std::unique_ptr<GPUParticleSystem> GPUParticleSystem::CreateFromSpawnData(const vk::raii::Device& Device, VulkanUploader& Uploader, const ParticleData::ParticleSpawnData& SpawnData)
{
	if (SpawnData.EmitterID.empty() || !SpawnData.ParticleDataPreset || !SpawnData.ParticleDataPreset->IsLoaded())
	{
		return nullptr;
	}

	std::vector<ParticleEntry> Particles = SpawnData.ParticleDataPreset->MakeInitialParticles(SpawnData.InitialWorldPosition);
	if (Particles.empty())
	{
		return nullptr;
	}

	// Upload directly to device-local memory via staging buffer
	VulkanUploader::AsyncUploadBufferResult Result = Uploader.UploadBufferAsync(
		Particles.data(),
		Particles.size() * sizeof(ParticleEntry),
		vk::BufferUsageFlagBits::eStorageBuffer);

	return std::unique_ptr<GPUParticleSystem>(new GPUParticleSystem(Result.Destination, Result.UploadId, Particles.size()));
}

std::vector<std::unique_ptr<GPUParticleSystem>> GPUParticleSystem::CreateFromSpawnDataBatch(const vk::raii::Device& Device, VulkanUploader& Uploader, const std::vector<const ParticleData::ParticleSpawnData*>& SpawnDataList)
{
	std::vector<std::unique_ptr<GPUParticleSystem>> ParticleSystems(SpawnDataList.size());

	std::vector<std::pair<size_t, std::vector<ParticleEntry>>> UploadJobs;
	UploadJobs.reserve(SpawnDataList.size());

	for (size_t InputIndex = 0; InputIndex < SpawnDataList.size(); ++InputIndex)
	{
		const auto* SpawnData = SpawnDataList[InputIndex];
		if (!SpawnData || SpawnData->EmitterID.empty() || !SpawnData->ParticleDataPreset || !SpawnData->ParticleDataPreset->IsLoaded())
		{
			continue;
		}

		auto Particles = SpawnData->ParticleDataPreset->MakeInitialParticles(SpawnData->InitialWorldPosition);
		if (!Particles.empty())
		{
			UploadJobs.push_back({ InputIndex, std::move(Particles) });
		}
	}

	if (UploadJobs.empty())
	{
		return ParticleSystems;
	}

	std::vector<VulkanUploader::BufferUploadInfo> ParticleUploads;
	ParticleUploads.reserve(UploadJobs.size());
	for (const auto& Job : UploadJobs)
	{
		ParticleUploads.push_back({
			Job.second.data(),
			Job.second.size() * sizeof(ParticleEntry),
			vk::BufferUsageFlagBits::eStorageBuffer
		});
	}

	auto ParticleResults = Uploader.UploadBufferBatchAsync(ParticleUploads);

	// Keep results aligned with SpawnDataList even when uploads were skipped.
	for (size_t UploadIndex = 0; UploadIndex < UploadJobs.size(); UploadIndex++)
	{
		const auto& Job = UploadJobs[UploadIndex];
		const auto& Result = ParticleResults[UploadIndex];

		ParticleSystems[Job.first] = std::unique_ptr<GPUParticleSystem>(
			new GPUParticleSystem(
				Result.Destination,
				Result.UploadId,
				static_cast<uint32_t>(Job.second.size())));
	}

	return ParticleSystems;
}

bool GPUParticleSystem::IsReady(const VulkanUploader& Uploader) const
{
	if (!Resource.get())
	{
		return false;
	}

	if (UploadID == 0)
	{
		return true;
	}

	return Uploader.IsUploadReady(UploadID);
}

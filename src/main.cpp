
#include <iostream>
#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <glm/ext/quaternion_trigonometric.hpp>
#include <glm/gtc/quaternion.hpp>   // for quaternion multiplication and angleAxis

import VulkanEngine;
import HotReloadResourceManager;

import Shader;
import Entity;
import MeshComponent;
import TransformComponent;
import CameraComponent;
import DirectionalLightComponent;
import MeshData;
import Material;
import MaterialProperties;
import FlyCameraControllerComponent;
import ResourceHandle;
import GltfSceneData;
import LightComponentBase;

import TextureData;
import SceneEnvironment;
import SamplerDesc;

int main() {
    VulkanEngine Engine;

    Engine.GetTaskScheduler()->RunOnMainThread([&]()
        {
            auto* MainCamera = Engine.GetMainScene()->CreateCameraEntity("MainCamera");
            MainCamera->AddComponent<FlyCameraControllerComponent>(Engine.GetEventSystem());

            Engine.GetMainScene()->SetActiveCameraEntity(MainCamera);

            auto SceneDataHandle = Engine.GetResourceManager()->Load<GltfSceneData>("main_sponza/NewSponza_Main_glTF_003.gltf", *Engine.GetResourceManager(), GltfImportSettings(NormalGenerationSettings(NormalGenerationMode::RegenerateIfMissing)));

            if (SceneDataHandle.Get())
            {
                Engine.GetMainScene()->InstantiateSceneFromData(*(SceneDataHandle.Get()), *Engine.GetResourceManager());

				MeshReprocessOptions Options;
				Options.bRegenerateNormals = true;
				Options.Technique = NormalGenerationTechnique::AreaWeighted;
                
                const std::string& Mesh1ID = Engine.GetMainScene()->GetEntityByName("decals_1st_floor")->GetComponent<MeshComponent>()->GetMeshData()->GetResourceID();
                const std::string& Mesh2ID = Engine.GetMainScene()->GetEntityByName("decals_2nd_floor")->GetComponent<MeshComponent>()->GetMeshData()->GetResourceID();

                Engine.GetResourceManager()->Reprocess<MeshData>(Mesh1ID, Options);
                Engine.GetResourceManager()->Reprocess<MeshData>(Mesh2ID, Options);


               /* Entity* StoneEntity = Engine.GetMainScene()->GetEntityByName("walls_1stfloor_01_prim_1");

                if (StoneEntity)
                {
                    MeshComponent* StoneMesh = StoneEntity->GetComponent<MeshComponent>();

                    const Material* StoneMaterial = StoneMesh ? StoneMesh->GetMaterial() : nullptr;

                    if (StoneMaterial)
                    {
                        MaterialProperties Properties = StoneMaterial->GetMaterialProperties();

                        Properties.NormalLodBias = 0.45f;

                        MaterialReprocessOptions MaterialOptions(Properties);

                        Engine.GetResourceManager()->Reprocess<Material>(StoneMaterial->GetResourceID(), MaterialOptions);
                    }
                }*/

                Entity* SunEntity = Engine.GetMainScene()->GetEntityByName("SUN");

                if (SunEntity)
                {
					DirectionalLightComponent* SunLight = SunEntity->GetComponent<DirectionalLightComponent>();

					if (SunLight)
					{
						SunLight->SetCastsShadows(true);
					}
                }

                auto EnvironmentTexture = Engine.GetResourceManager()->Load<TextureData>("skyboxes/citrus_orchard_road_puresky_hdr.ktx2", TextureColorSpace::Linear, TextureMipMode::Provided, PresetSamplerDesc::SamplerLinearClamp);

                if (EnvironmentTexture)
                {
                    SceneEnvironment Environment;

                    Environment.Cubemap = EnvironmentTexture;

                    Environment.Intensity = 1.0f;

                    Environment.Orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

                    Engine.GetMainScene()->SetEnvironment(std::move(Environment));
                }

            }
        });

    Engine.Run();

    return 0;
}
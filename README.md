# EngineSO

A personal real-time rendering project built with C++20, Vulkan, and Slang. I use it to explore rendering techniques and the systems behind them: resource uploads, render-pass scheduling, synchronization, and GPU simulation.

This is a work in progress, not a general-purpose engine or a finished application. The current development setup is Windows with Visual Studio.

## Screenshot

![Sponza atrium rendered in EngineSO](docs/screenshots/sponza.png)

Scene and skybox: see [Asset credits](#asset-credits).

## Rendering

- Deferred physically based lighting with directional, point, and spot lights, plus a forward translucency pass.
- Directional shadow mapping with a camera-fitted shadow volume, comparison-sampler PCF, and adjustable bias. Currently uses a single shadow map, not cascades.
- Temporal anti-aliasing with projection jitter, camera/object motion vectors, history-depth validation, Catmull-Rom history reconstruction, neighborhood clamping, and adaptive history weighting.
- Normal-map mip generation and normal-variance-based roughness filtering to reduce specular aliasing.
- Exposure, tone mapping, gamma correction, and dithering controls.
- Experimental GPU particles: compute-driven movement and gravity, instanced camera-facing billboards, and per-emitter color and size.

## Supporting systems

- Entity/component scene hierarchy and glTF scene import.
- CPU frustum culling using world-space bounding boxes.
- GPU resource caching, descriptor arrays, and asynchronous batched buffer uploads with completion tracking.
- Render graph with inferred and explicit pass dependencies, cycle detection, and image-layout transitions.
- KTX2 texture loading, including Basis Universal transcoding, and cubemap environment backgrounds.
- Dear ImGui panels for render debugging, settings, and per-pass GPU timings.

### Camera controls

Hold the **right mouse button** to capture the cursor and enable fly-camera controls:

| Input | Action |
| --- | --- |
| Mouse movement | Look around |
| W / S | Move forward / backward |
| A / D | Move left / right |
| Q / E | Move down / up |
| Mouse wheel | Adjust movement speed |

The ImGui panels expose TAA, shadow, environment, post-processing, and debug-view settings, along with CPU frame time and GPU pass timings.

## Asset credits

The sample scene is rendered in EngineSO. The source assets are not included in this repository.

- **Sponza 2022** — [Intel Sample Library](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html), commissioned by Frank Meinl and sponsored by Anton Kaplanyan. Reference photography by Katica Putica (Princino.photo). [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). EngineSO regenerates normals on two decal meshes in the sample scene.
- **Colorful Curtains** — Sponza add-on from the [Intel Sample Library](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html), credited to Katica Putica, Cristiano Siqueira, Timothy Heath, Justin Prazen, Sebastian Herholz, Bruce Cherniak, and Anton Kaplanyan. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Environment cubemap** — adapted from Poly Haven's [Citrus Orchard Road (Pure Sky)](https://polyhaven.com/a/citrus_orchard_road_puresky) HDRI, photographed by Dimitrios Savva and processed by Jarod Guest. [CC0](https://polyhaven.com/license).

## License

The project code is available under the [MIT License](LICENSE). Third-party libraries and any separately downloaded models or textures remain subject to their own licenses.

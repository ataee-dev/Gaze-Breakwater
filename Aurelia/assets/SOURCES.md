# Aurelia asset register

## Player car

[Ferrari 458 by vicent091036](https://sketchfab.com/models/57bf6cc56931426e87494f554df1dab6), from the [archived glTF example asset](https://github.com/mrdoob/three.js/blob/6eec560494b0492cb72b6120ea2405bf4e4fe9c7/examples/models/gltf/ferrari.glb). The original listing is unavailable and redistribution rights for this model could not be verified. The mesh is excluded from Git. Check the original rights before redistributing it or using it commercially.

[Import458.cmake](../Import458.cmake) downloads the pinned binary, checks its SHA-256 and uses glTF Transform 4.5.1 to decode Draco into a local F458.glb. Only the model data is used. Gaze handles glTF loading, materials, animation and rendering. Mesh indices and wheel pivots are specific to this revision.

## Landscape and traffic

[Vesper Pass from Gaze Engine](https://github.com/ataee-dev/Gaze-engine/tree/da76dd851d683578c55fe6e104fdbb60fc80ead0) supplies Vesper.glb and the route adapted as Strada.track. Includes the existing terrain, water, track, guardrails, fixtures and traffic GT. The route and horizontal road extent are scaled by 1.68. The native driving, audio and GLSL code adapts the Gaze implementation at that revision.

See [upstream credits](https://github.com/ataee-dev/Gaze-engine/blob/da76dd851d683578c55fe6e104fdbb60fc80ead0/docs/Credits.md) for embedded assets including Fir Sapling Medium foliage cards, Pine Bark, Rock Moss Set 01, Aerial Rocks 02, Rock Ground 02 and Asphalt 02.

## Poly Haven imports

[CC0 license](https://polyhaven.com/license). Source glTFs were repacked as GLBs with 1K maps and selected meshes simplified for instancing.

| Imported file or directory | Source |
|---|---|
| lamp.glb | [Street Lamp 02](https://polyhaven.com/a/street_lamp_02) |
| median.glb and median-lod.glb | [Concrete Road Barrier](https://polyhaven.com/a/concrete_road_barrier) |
| shrub.glb | [Shrub 01](https://polyhaven.com/a/shrub_01) |
| grass.glb | [Grass Medium 01](https://polyhaven.com/a/grass_medium_01) |
| asphalt_03 | [Asphalt 03](https://polyhaven.com/a/asphalt_03) |
| brushed_concrete | [Brushed Concrete](https://polyhaven.com/a/brushed_concrete) |
| metal_plate | [Metal Plate](https://polyhaven.com/a/metal_plate) |
| grass_ground | [Grass Ground](https://polyhaven.com/a/grass_ground) |
| sky.hdr | [Belfast Sunset Pure Sky](https://polyhaven.com/a/belfast_sunset_puresky) |

Each surface uses 2K diffuse, OpenGL normal and packed occlusion/roughness/metallic maps. The 4K Radiance panorama drives the sky and specular lighting.

## Highway furniture

- Kenney [City Kit Roads 2.2](https://opengameart.org/sites/default/files/kenney_city-kit-roads_2.2.zip) and [City Kit Commercial 2.1](https://opengameart.org/sites/default/files/kenney_city-kit-commercial_2.1.zip), CC0. Signs, work barriers, four distant tower meshes and palette images adapted for Gaze.
- US MUTCD sign faces, public domain federal designs rendered to PNG from Wikimedia Commons [D2-2](https://commons.wikimedia.org/wiki/File:MUTCD_D2-2.svg), [E1-1](https://commons.wikimedia.org/wiki/File:MUTCD_E1-1.svg), [E1-5P](https://commons.wikimedia.org/wiki/File:MUTCD_E1-5P.svg) and [W1-2R](https://commons.wikimedia.org/wiki/File:MUTCD_W1-2R.svg).

## Sound

[Truck Town vehicle samples](https://github.com/godotengine/godot-demo-projects/tree/master/3d/truck_town/vehicles) engine.wav and impact_1.wav from the Godot demo projects, [MIT notice](Godot-LICENSE.md). The native mixer layers the samples with synthesized tire, engine and wind noise.

# loaders

Two small viewers of 3D models, one for each library that reads models: they load a file, upload its meshes to the GPU
and show them in one colour per mesh with simple diffuse light, to turn around with the mouse. No textures or
materials: they are a test of the loading, not a renderer.

| Target | What it is |
| --- | --- |
| `loaders_assimp` | Reads a model with [Assimp](https://github.com/assimp/assimp): glTF 2, FBX, OBJ, COLLADA, 3DS, Blender, STL and more. Turns the model the right way up from what the format, or the file's own metadata, says is up and front |
| `loaders_cgltf` | Reads a glTF 2 model (`.gltf`, `.glb`) with [cgltf](https://github.com/jkuhlmann/cgltf), a single header library, much smaller than Assimp |

Both open `data/model.glb` unless given another file:

```bash
build/ninja/loaders/loaders_assimp/Release/loaders_assimp --filename path/to/model.fbx --width 1280 --height 720
```

The model turns by itself until it is dragged; dragging rotates it, the wheel zooms and `R` turns the turning by itself
on and off.

`loaders_assimp` needs C++ exceptions, so it is not built for the browser when they are turned off. Neither is part of
the web gallery.

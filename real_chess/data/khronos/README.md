# A Beautiful Game (the pieces, made smaller)

The 3D chess set of the Khronos glTF sample assets,
<https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/ABeautifulGame>, simplified and with smaller
textures by [`../../tools/prepare_khronos_set.mjs`](../../tools/prepare_khronos_set.mjs).

- Original model: Moeen Sayed and Mujtaba Sayed.
- glTF conversion: Ed Mackey, for the MaterialX project of the Academy Software Foundation.
- License: [Creative Commons Attribution 4.0 International (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/).

Changes: the board removed; one color texture per piece (512 x 512 PNG), no normal or occlusion-roughness-metallic
maps, the glass tops of the pawns take the texture of their bodies; meshes simplified and quantized, the black pieces
share the shapes of the white ones.

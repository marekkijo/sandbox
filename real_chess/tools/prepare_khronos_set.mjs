// Makes the data of the 3D view of RealChess from "A Beautiful Game", the chess set of the Khronos glTF sample
// assets (CC BY 4.0): https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/ABeautifulGame
//
//   npm install @gltf-transform/core @gltf-transform/extensions @gltf-transform/functions meshoptimizer sharp
//   node prepare_khronos_set.mjs ABeautifulGame.glb ../data/khronos
//
// The original is 43 MB: 33 textures of 2048 x 2048 and 330 thousand triangles per side. The game needs much less, and
// a browser can't load that much, so this script simplifies the meshes, shrinks the textures and writes them as PNG
// (which SDL reads), next to a .gltf and its .bin. The transmission and volume of the glass tops of the pawns are
// dropped: the game draws them with its own shader.

import { NodeIO } from '@gltf-transform/core';
import { ALL_EXTENSIONS } from '@gltf-transform/extensions';
import { dedup, prune, quantize, simplify, weld } from '@gltf-transform/functions';
import { MeshoptSimplifier } from 'meshoptimizer';
import sharp from 'sharp';
import { mkdirSync } from 'node:fs';
import path from 'node:path';

const [input, output] = process.argv.slice(2);
if (!input || !output) {
  console.error('Usage: node prepare_khronos_set.mjs ABeautifulGame.glb OUTPUT_DIRECTORY');
  process.exit(1);
}

const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
const document = await io.read(input);
const root = document.getRoot();

for (const name of ['KHR_materials_transmission', 'KHR_materials_volume']) {
  root.listExtensionsUsed().filter((e) => e.extensionName === name).forEach((e) => e.dispose());
}

// Both sides use the same shapes: let the black pieces share the geometry of the white ones.
const primitiveOf = (materialName) => root.listMeshes().flatMap((m) => m.listPrimitives())
  .find((p) => p.getMaterial()?.getName() === materialName);
for (const piece of ['King', 'Queen', 'Castle', 'Knight', 'Bishop', 'Pawn_Top', 'Pawn_Body']) {
  const white = primitiveOf(`${piece}_White`);
  const black = primitiveOf(`${piece}_Black`);
  if (!white || !black) {
    continue;
  }
  black.setIndices(white.getIndices());
  for (const semantic of black.listSemantics()) {
    black.setAttribute(semantic, white.getAttribute(semantic));
  }
}

await MeshoptSimplifier.ready;
await document.transform(
  dedup(),
  weld(),
  simplify({ simplifier: MeshoptSimplifier, ratio: 0.1, error: 0.003 }),
  prune(),
  // 16-bit positions and texture coordinates, 8-bit normals and tangents (KHR_mesh_quantization, which cgltf reads).
  quantize(),
);

// The textures of the board are seen large, those of the pieces small; normal and occlusion-roughness-metallic maps
// matter less than the colors.
const boardMaterial = root.listMaterials().find((m) => m.getName() === 'Chessboard');
const sizeOf = (texture) => {
  const onBoard = boardMaterial && [boardMaterial.getBaseColorTexture(), boardMaterial.getNormalTexture(),
    boardMaterial.getMetallicRoughnessTexture()].includes(texture);
  const isColor = root.listMaterials().some((m) => m.getBaseColorTexture() === texture);
  if (onBoard) {
    return isColor ? 1024 : 512;
  }
  return isColor ? 512 : 256;
};

mkdirSync(output, { recursive: true });
let index = 0;
for (const texture of root.listTextures()) {
  const material = root.listMaterials().find((m) => [m.getBaseColorTexture(), m.getNormalTexture(),
    m.getMetallicRoughnessTexture(), m.getOcclusionTexture()].includes(texture));
  const slot = material.getBaseColorTexture() === texture ? 'color'
    : material.getNormalTexture() === texture ? 'normal' : 'orm';
  const name = `${material.getName().toLowerCase()}_${slot}.png`;
  const size = sizeOf(texture);
  const png = await sharp(Buffer.from(texture.getImage()))
    .resize(size, size)
    .png({ compressionLevel: 9, palette: slot !== 'normal', quality: 90 })
    .toBuffer();
  texture.setImage(new Uint8Array(png)).setMimeType('image/png').setURI(name);
  index++;
}

root.listBuffers().forEach((buffer, i) => buffer.setURI(i === 0 ? 'chess.bin' : `chess_${i}.bin`));
await io.write(path.join(output, 'chess.gltf'), document);

let triangles = 0;
for (const mesh of root.listMeshes()) {
  for (const primitive of mesh.listPrimitives()) {
    triangles += primitive.getIndices().getCount() / 3;
  }
}
console.log(`${index} textures, ${triangles} triangles in ${root.listMeshes().length} meshes`);

// Makes the data of the 3D view of RealChess from "A Beautiful Game", the chess set of the Khronos glTF sample
// assets (CC BY 4.0): https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/ABeautifulGame
//
//   npm install @gltf-transform/core @gltf-transform/extensions @gltf-transform/functions meshoptimizer
//   node prepare_khronos_set.mjs ABeautifulGame.glb ../data/khronos
//
// The original is 43 MB: 33 textures of 2048 x 2048 and 330 thousand triangles per side. The game needs much less, and
// a browser can't load that much, so this script keeps only the shapes of the pieces: no board and no textures (the
// game lays its own marble on them), simplified meshes, in a .gltf and its .bin.

import { NodeIO } from '@gltf-transform/core';
import { ALL_EXTENSIONS } from '@gltf-transform/extensions';
import { dedup, prune, quantize, simplify, weld } from '@gltf-transform/functions';
import { MeshoptSimplifier } from 'meshoptimizer';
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

// The game puts the pieces on the board of 2010, so the board of the set goes.
for (const node of root.listNodes().filter((n) => n.getName() === 'Chessboard')) {
  node.getMesh()?.dispose();
  node.dispose();
}

// No textures: the game lays its own marble on the pieces, with coordinates of its own, so the maps, the texture
// coordinates and the tangents go. The materials stay for their names.
for (const material of root.listMaterials()) {
  material.setBaseColorTexture(null).setNormalTexture(null).setMetallicRoughnessTexture(null)
    .setOcclusionTexture(null).setEmissiveTexture(null);
}
for (const primitive of root.listMeshes().flatMap((m) => m.listPrimitives())) {
  for (const semantic of primitive.listSemantics().filter((s) => s.startsWith('TEXCOORD_') || s === 'TANGENT')) {
    primitive.setAttribute(semantic, null);
  }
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
  // 16-bit positions, 8-bit normals (KHR_mesh_quantization, which cgltf reads).
  quantize(),
);

mkdirSync(output, { recursive: true });
root.listBuffers().forEach((buffer, i) => buffer.setURI(i === 0 ? 'chess.bin' : `chess_${i}.bin`));
await io.write(path.join(output, 'chess.gltf'), document);

let triangles = 0;
for (const mesh of root.listMeshes()) {
  for (const primitive of mesh.listPrimitives()) {
    triangles += primitive.getIndices().getCount() / 3;
  }
}
console.log(`${triangles} triangles in ${root.listMeshes().length} meshes`);

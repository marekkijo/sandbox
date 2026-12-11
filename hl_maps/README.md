# Half-Life maps

Levels I built for Half-Life in 2002 and 2003 in [QuArK](https://quark.sourceforge.io/) (the
Quake Army Knife). They were small experiments with what the engine could do: doors on hinges opened by buttons, a
rocket silo, soldiers and security guards set against each other, a scientist walking a scripted path, every weapon of
the game in one room.

`hl_maps` reads the original `.map` files and shows them in 3D:

- **The level**: every brush (a convex solid, written in the file as the planes of its faces) becomes polygons: each
  face plane starts as a large square and is cut by all the other planes of the brush. The faces are coloured by the
  name of their texture; the textures themselves belong to the game and are not here.
- **Entities**: doors blue, buttons cyan, triggers and ladders orange and see-through, characters red, weapons and
  ammunition yellow, the player start green, lights in the colour of their light (hidden at first).
- **What fires what**: a line from every entity to the entities whose name is its target, and from a `multi_manager`
  to everything it fires.
- **Looking around**: orbit around the map, cut it open from above to look into the rooms, pick an entity from the
  list or by tapping it, or fly through the level from where the player starts (`W` `A` `S` `D`, `Q` and `E` down and
  up).

The folder of my old QuArK has fourteen text `.map` files; eight are here, the others are earlier copies of these, a
Quake 2 map that is not mine, or (`c1a0`) a level of the game itself. The rest of the maps are in QuArK's own binary formats and would need QuArK on
Windows to export.

| Directory | What it is |
| --- | --- |
| [`hl_map`](hl_map) | Reading `.map` files (entities, brushes, faces), brushes to polygons, the kinds of entities and their links. Tested |
| [`hl_maps`](hl_maps) | The viewer, on [`demo_kit`](../demo_kit), with the eight maps in [`data/maps`](hl_maps/data/maps) |

It runs in the browser at <https://marekkijo.github.io/demos/play.html?d=hl_maps>.

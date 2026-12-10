#pragma once

#include "map_file.hpp"

#include <glm/vec3.hpp>

#include <string>
#include <utility>
#include <vector>

namespace hl_map {
/**
 * @brief What an entity is, roughly, for the colour it is drawn in and whether it can be hidden.
 */
enum class Category {
  World,       /**< worldspawn, func_wall, func_illusionary: solid parts of the level */
  Door,        /**< func_door, func_door_rotating, func_plat, func_train */
  Button,      /**< func_button, func_rot_button */
  Trigger,     /**< trigger_*: invisible volumes that fire their targets */
  Ladder,      /**< func_ladder */
  Breakable,   /**< func_breakable, func_pushable */
  Monster,     /**< monster_*: characters */
  Pickup,      /**< weapon_*, ammo_*, item_*, weaponbox */
  Light,       /**< light, light_spot, light_environment */
  PlayerStart, /**< info_player_start, info_player_deathmatch */
  Path,        /**< path_corner, path_track */
  Logic,       /**< multi_manager, scripted_sequence, ambient_generic and the rest */
};

Category category_of(const std::string &class_name);

/**
 * @brief The colour an entity of a category is drawn in.
 */
glm::vec3 color_of(Category category);

/**
 * @brief A short English description of what an entity of the class does in the game.
 */
std::string describe_class(const std::string &class_name);

/**
 * @brief The size of the box that stands for a point entity, in map units: the size of a character for monsters and
 * the player start, smaller for the rest.
 */
glm::vec3 marker_size(Category category);

/**
 * @brief A colour for a texture name: walls of one texture look alike, and names that say what they are ("WATER",
 * "WOOD", "GRASS") get a fitting colour. The textures themselves belong to the game and are not shipped.
 */
glm::vec3 texture_color(const std::string &texture);

/**
 * @brief Textures the game never draws: CLIP, ORIGIN, NULL, HINT, SKIP. AAATRIGGER is drawn as a trigger.
 */
bool texture_is_hidden(const std::string &texture);
bool texture_is_sky(const std::string &texture);

/**
 * @brief The entities an entity fires: those whose "targetname" is its "target" or "killtarget", and for a
 * multi_manager the names of its keys. Pairs of indices into the map's entity list.
 */
std::vector<std::pair<std::size_t, std::size_t>> links(const MapFile &map);

/**
 * @brief A one-line label for an entity, for a list: its class, its name and what it fires.
 */
std::string label_of(const Entity &entity);
} // namespace hl_map

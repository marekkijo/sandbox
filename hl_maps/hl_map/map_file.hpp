#pragma once

#include <glm/vec3.hpp>

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace hl_map {
/**
 * @brief One face of a brush as written in the file: three points on its plane and a texture.
 */
struct Face {
  glm::vec3 points[3]{};
  std::string texture{};
};

/**
 * @brief A convex solid: the space on the inner side of all its face planes.
 */
struct Brush {
  std::vector<Face> faces{};
};

/**
 * @brief An entity: key/value properties (the class in "classname") and, for brush entities, brushes.
 */
struct Entity {
  std::map<std::string, std::string> properties{};
  std::vector<Brush> brushes{};

  /**
   * @return The value of a key, or an empty string.
   */
  const std::string &get(const std::string &key) const;
  const std::string &class_name() const { return get("classname"); }
  /**
   * @return The "origin" of a point entity, in map units.
   */
  std::optional<glm::vec3> origin() const;
};

/**
 * @brief The contents of a .map file of Quake, Half-Life and the editors of their time (QuArK, Worldcraft): a list of
 * entities, the first of them the world ("worldspawn").
 */
struct MapFile {
  std::vector<Entity> entities{};
};

/**
 * @brief Reads the text of a .map file. Comments (`//`) are skipped; texture names may start with `{`, `!` or `+`.
 * @throws std::runtime_error with the line number when the text is not a map.
 */
MapFile parse(std::string_view text);

/**
 * @brief Reads a .map file from disk.
 */
MapFile load(const std::string &path);
} // namespace hl_map

#pragma once

#include "mesh.hpp"

#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>

#include <glm/glm.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace msc {
/**
 * @brief Loads a cube map from the images posx, negx, posy, negy, posz and negz (PNG or JPEG) in a directory.
 *
 * @param extension Extension of the images, with the dot.
 * @param bottom_up Uploads the rows from the bottom, the way the original demos uploaded raw BMP data, so the images
 * converted from them keep their orientation. Other maps follow the OpenGL cube map convention and are uploaded from
 * the top.
 */
std::unique_ptr<gp::gl::TextureObject>
load_cube_map(const std::string &directory, const std::string &extension = ".png", const bool bottom_up = true);

/**
 * @brief Fills a cube map by asking for the color seen in each direction (Y is up).
 */
std::unique_ptr<gp::gl::TextureObject> make_cube_map(const int size,
                                                     const std::function<glm::vec3(const glm::vec3 &)> &color);

/**
 * @brief The names of the backgrounds an EnvironmentMap can show, in the order of their indices: two photographed
 * cube maps from data/cubemaps (lake and church) and a few generated ones.
 */
const std::vector<std::string> &background_names();

/**
 * @brief A choice of cube maps together with a sky box that draws the selected one around the scene.
 *
 * A background is loaded or generated the first time it is selected and kept after that. On a web page a map that is
 * not packaged with the demo is fetched first; the previous background stays until it arrives.
 */
class EnvironmentMap {
public:
  /**
   * @param background Index into background_names().
   */
  explicit EnvironmentMap(const int background);

  void select(const int background);

  const gp::gl::TextureObject &texture() const;

  /**
   * @brief Draws the sky box. Only the rotation part of the view matrix is used.
   */
  /**
   * @param brightness Multiplies the colors of the map; a dark one can be lit up this way.
   */
  void draw(const glm::mat4 &projection, const glm::mat4 &view, const float brightness = 1.0f);

private:
  /**
   * @brief Loads or generates the requested background if it can, and shows it once it is there.
   */
  void prepare();

  std::vector<std::unique_ptr<gp::gl::TextureObject>> textures_{};
  std::unique_ptr<gp::gl::TextureObject> fallback_{};
  int requested_{};
  int selected_{};
  Mesh sky_box_{make_cube(1.0f)};
  std::unique_ptr<gp::gl::ShaderProgram> shader_program_{};
};
} // namespace msc

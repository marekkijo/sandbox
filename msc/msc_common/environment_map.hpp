#pragma once

#include "mesh.hpp"

#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <string>

namespace msc {
/**
 * @brief Loads a cube map from posx.png, negx.png, posy.png, negy.png, posz.png and negz.png in a directory.
 *
 * The faces are uploaded bottom-up, the same way the original demos uploaded raw BMP data, so the same images
 * keep the same orientation.
 */
std::unique_ptr<gp::gl::TextureObject> load_cube_map(const std::string &directory);

/**
 * @brief A cube map together with a sky box that draws it around the scene.
 */
class EnvironmentMap {
public:
  explicit EnvironmentMap(const std::string &directory);

  const gp::gl::TextureObject &texture() const;

  /**
   * @brief Draws the sky box. Only the rotation part of the view matrix is used.
   */
  /**
   * @param brightness Multiplies the colors of the map; a dark one can be lit up this way.
   */
  void draw(const glm::mat4 &projection, const glm::mat4 &view, const float brightness = 1.0f) const;

private:
  std::unique_ptr<gp::gl::TextureObject> texture_{};
  Mesh sky_box_{make_cube(1.0f)};
  std::unique_ptr<gp::gl::ShaderProgram> shader_program_{};
};
} // namespace msc

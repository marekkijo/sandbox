#pragma once

#include "shape.hpp"

#include <gp/gl/shader_program.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <optional>

namespace retro {
/**
 * @brief The one light of a scene, with the numbers the programs gave to glLight and glMaterial.
 */
struct Light {
  glm::vec4 position{0.0f, 0.0f, 1.0f, 0.0f}; /**< In eye coordinates; a direction when w is 0. */
  glm::vec3 ambient{0.0f};
  glm::vec3 diffuse{1.0f};
  glm::vec3 specular{0.0f}; /**< Light specular times material specular. */
  float shininess{1.0f};
};

struct Fog {
  float start{};
  float end{};
  glm::vec3 color{0.0f};
};

/**
 * @brief Draws shapes the way the fixed pipeline of OpenGL 1.1 did: a color, optionally one light computed per
 * vertex (flat or smooth shaded) and linear fog.
 *
 * The settings stay until they are changed, as the state of the old OpenGL did.
 */
class Painter {
public:
  Painter();

  /**
   * @brief Starts a frame (or a pass of it): selects the shader and sets the projection.
   */
  void begin(const glm::mat4 &projection);

  void set_model_view(const glm::mat4 &model_view);
  void set_color(const glm::vec3 &color);

  /**
   * @brief Turns lighting on with the given light, or off.
   */
  void set_light(const std::optional<Light> &light);

  /**
   * @brief Smooth shading blends the colors of the vertices of a triangle; flat shading uses the color of its last.
   */
  void set_smooth(const bool smooth);

  void set_fog(const std::optional<Fog> &fog);

  /**
   * @brief The size of points, in pixels.
   */
  void set_point_size(const float size);

  void draw(const Shape &shape, const GLenum mode = GL_TRIANGLES);
  void draw_instances(const Shape &shape, const GLenum mode = GL_TRIANGLES);

  /**
   * @brief Draws the edges of the triangles that face the viewer. A triangle faces the viewer when the normal of
   * its vertices does, so this is for shapes with one normal per face.
   */
  void draw_edges(Shape &shape);
  void draw_edges_of_instances(Shape &shape);

private:
  void set_edges(const bool edges);

  std::unique_ptr<gp::gl::ShaderProgram> program_{};
  bool edges_{};
};
} // namespace retro

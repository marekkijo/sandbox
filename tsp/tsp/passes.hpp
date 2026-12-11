#pragma once

#include <gp/gl/framebuffer.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <array>
#include <memory>
#include <optional>

namespace tsp {
/**
 * @brief The colours a trail goes through as it fades: from the first, when it is new, through the second and the
 * third to black. With own colours it keeps the colour it was drawn with and only darkens.
 */
struct Ramp {
  std::array<glm::vec3, 3> stops{};
  bool own_colors{};
};

/**
 * @brief Trails of what moves: the new lines and dots are drawn into an image that keeps the old ones, fading. The
 * image holds the colour (premultiplied) and in the alpha the heat, 1 when new and fading to 0. When the view turns,
 * the old trails are carried along with the plane or the sphere, so they stay where they were drawn on it.
 */
class Trails {
public:
  void setup();
  void teardown();

  /**
   * @brief Forgets the trails.
   */
  void clear();

  /**
   * @brief Fades the old trails by keep (the share of the heat that is left after this frame) and binds the image to
   * draw the new ones into, with the blending that keeps the brighter of the old and the new.
   */
  void begin(const int width,
             const int height,
             const float keep,
             const glm::mat4 &view_projection,
             const glm::mat4 &previous_view_projection,
             const bool sphere);

  /**
   * @brief Goes back to drawing into the window.
   */
  void end();

  /**
   * @brief Draws the trails into the window, through the colours of the ramp, with the blending that is set.
   */
  void draw(const Ramp &ramp, const float brightness) const;

private:
  void resize(const int width, const int height);

  std::unique_ptr<gp::gl::ShaderProgram> fade_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> draw_program_{};
  std::unique_ptr<gp::gl::VertexArrayObject> vao_{};
  std::array<std::optional<gp::gl::TextureObject>, 2> textures_{};
  std::array<std::unique_ptr<gp::gl::Framebuffer>, 2> framebuffers_{};
  int current_{};
  int width_{};
  int height_{};
  bool bytes_{};
  bool clear_{true};
};

/**
 * @brief What is drawn over the whole window behind the rest: the background and the globe.
 */
class Backdrop {
public:
  void setup();
  void teardown();

  /**
   * @brief 0 black, 1 a night blue gradient, 2 a violet glow in the middle.
   */
  void background(const int kind) const;

  /**
   * @brief The unit sphere as a solid, dark, lit globe with a bright rim.
   */
  void globe(const glm::mat4 &view_projection, const glm::vec3 &eye) const;

private:
  std::unique_ptr<gp::gl::ShaderProgram> background_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> globe_program_{};
  std::unique_ptr<gp::gl::VertexArrayObject> vao_{};
};
} // namespace tsp

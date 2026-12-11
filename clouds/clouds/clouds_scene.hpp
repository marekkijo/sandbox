#pragma once

#include "cloud.hpp"

#include <demo_kit/orbit_camera.hpp>
#include <demo_kit/scene.hpp>
#include <demo_kit/walk_input.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <cstdint>
#include <memory>

namespace clouds {
/**
 * @brief A cloud of blurred sprites, sorted from the back to the front and lit by a light that turns around it.
 */
class CloudsScene : public demo::Scene {
public:
  CloudsScene();
  ~CloudsScene() override;

  CloudsScene(const CloudsScene &) = delete;
  CloudsScene &operator=(const CloudsScene &) = delete;

private:
  void setup() override;
  void teardown() override;
  void update(const float seconds) override;
  void draw() override;
  void input(const gp::misc::Event &event) override;

  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_dragged_secondary(const glm::vec2 &delta) override;
  void pointer_dragged_both(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  void regenerate();
  void scene_changed();
  glm::vec3 light_position() const;
  glm::vec3 fly_forward() const;
  glm::mat4 view() const;

  Cloud cloud_{};
  Lighting lighting_{};
  demo::OrbitCamera camera_{};
  demo::WalkInput walk_{};

  // The cloudy sky is not turned: the eye flies through it, as in a first person game.
  glm::vec3 fly_eye_{};
  float fly_yaw_{};   /**< Degrees, 0 looks along -Z, positive to the right. */
  float fly_pitch_{}; /**< Degrees, positive up. */
  float fly_speed_{60.0f};

  int count_{6000};
  int scene_{};
  int distribution_{1};
  int sky_cover_{};
  glm::mat4 cloud_turn_{1.0f}; /**< How the cloud is turned in the scene, by the left button */
  std::uint32_t seed_{2007};
  int shading_{};
  float softness_{1.0f};
  bool sort_{true};
  bool billow_{true};
  float billow_amount_{0.5f};
  bool light_turns_{true};
  float light_speed_{20.0f};
  float light_azimuth_{40.0f};
  float light_elevation_{50.0f};
  bool show_light_{true};
  int light_color_{};
  int sky_{};
  float time_{};

  std::unique_ptr<gp::gl::ShaderProgram> sprite_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> sky_program_{};
  std::unique_ptr<gp::gl::VertexArrayObject> sprite_vao_{};
  std::unique_ptr<gp::gl::BufferObject> corners_{};
  std::unique_ptr<gp::gl::BufferObject> instances_{};
  std::unique_ptr<gp::gl::VertexArrayObject> empty_vao_{};
};
} // namespace clouds

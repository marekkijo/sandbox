#pragma once

#include "demo_scene.hpp"
#include "environment_map.hpp"

#include <gp/gl/shader_program.hpp>

#include <memory>
#include <string>

namespace msc {
/**
 * @brief Base of the environment mapping demos: a sky box and objects shaded with the same cube map.
 */
class EnvironmentDemo : public DemoScene {
protected:
  /**
   * @param fragment_shader Fragment shader of the objects, relative to the shaders directory.
   */
  EnvironmentDemo(std::string title, std::string fragment_shader);

  void setup() override;
  void teardown() override;
  void draw(const glm::mat4 &projection, const glm::mat4 &view) override;

  /**
   * @brief Called after the sky box with the object program in use; draw the objects with draw_object().
   */
  virtual void draw_objects(const glm::mat4 &projection, const glm::mat4 &view) = 0;

  /**
   * @brief Sets the matrix uniforms of the object program and draws a mesh.
   */
  void draw_object(const Mesh &mesh, const glm::mat4 &projection, const glm::mat4 &model_view);

  gp::gl::ShaderProgram &program();

private:
  std::string fragment_shader_{};
  std::unique_ptr<EnvironmentMap> environment_map_{};
  std::unique_ptr<gp::gl::ShaderProgram> program_{};
};
} // namespace msc

#pragma once

#include "demo_scene.hpp"
#include "environment_map.hpp"
#include "mesh.hpp"

#include <gp/gl/shader_program.hpp>

#include <memory>
#include <string>

namespace msc {
/**
 * @brief Base of the environment mapping demos: a sky box and objects shaded with the same cube map.
 *
 * The viewer picks the objects (a torus, glass balls, a knot...) and the background.
 */
class EnvironmentDemo : public DemoScene {
public:
  /**
   * @brief What the demo can show, in the order of the "Model" choice.
   */
  enum Model {
    Torus,
    Sphere,
    ThreeBalls,
    FourBalls,
    TorusKnot,
    RoundedCube
  };

protected:
  /**
   * @param fragment_shader Fragment shader of the objects, relative to the shaders directory. It gets the matrices,
   * the cube map (cube_decal) and the color of each object (color).
   * @param model The model shown first.
   */
  EnvironmentDemo(std::string title, std::string fragment_shader, const Model model);

  void setup() override;
  void teardown() override;
  void draw(const glm::mat4 &projection, const glm::mat4 &view) override;

  /**
   * @brief Called before the objects are drawn, with the object program in use; sets the uniforms of the effect.
   */
  virtual void set_uniforms() {}

  gp::gl::ShaderProgram &program();

private:
  void draw_object(const Mesh &mesh, const glm::mat4 &projection, const glm::mat4 &model_view);

  std::string fragment_shader_{};
  int model_{};
  int background_{};
  std::unique_ptr<EnvironmentMap> environment_map_{};
  std::unique_ptr<gp::gl::ShaderProgram> program_{};
  std::unique_ptr<Mesh> torus_{};
  std::unique_ptr<Mesh> sphere_{};
  std::unique_ptr<Mesh> torus_knot_{};
  std::unique_ptr<Mesh> cube_{};
};
} // namespace msc

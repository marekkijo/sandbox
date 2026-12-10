#include "environment_demo.hpp"

#include <gp/gl/misc.hpp>

#include <glm/gtc/matrix_inverse.hpp>

namespace msc {
EnvironmentDemo::EnvironmentDemo(std::string title, std::string fragment_shader)
    : DemoScene{std::move(title)}
    , fragment_shader_{std::move(fragment_shader)} {}

void EnvironmentDemo::setup() {
  environment_map_ = std::make_unique<EnvironmentMap>("data/cubemaps/lake");
  program_ = gp::gl::create_shader_program("shaders/common/environment_object.vs", "shaders/" + fragment_shader_);
}

void EnvironmentDemo::teardown() {
  program_.reset();
  environment_map_.reset();
}

void EnvironmentDemo::draw(const glm::mat4 &projection, const glm::mat4 &view) {
  environment_map_->draw(projection, view);

  program_->use();
  program_->set_uniform("cube_decal", 0);
  glActiveTexture(GL_TEXTURE0);
  environment_map_->texture().bind();
  draw_objects(projection, view);
}

void EnvironmentDemo::draw_object(const Mesh &mesh, const glm::mat4 &projection, const glm::mat4 &model_view) {
  program_->set_uniform("model_view_proj", projection * model_view);
  program_->set_uniform("model_view", model_view);
  program_->set_uniform("model_view_it", glm::inverseTranspose(model_view));
  program_->set_uniform("model_view_i", glm::inverse(model_view));
  mesh.draw();
}

gp::gl::ShaderProgram &EnvironmentDemo::program() { return *program_; }
} // namespace msc

#pragma once

#include "model.hpp"

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>
#include <gp/misc/event.hpp>
#include <gp/sdl/scene_3d.hpp>

#include <glm/glm.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace loaders {
class ModelScene : public gp::sdl::Scene3D {
public:
  explicit ModelScene(std::shared_ptr<const Model> model);

private:
  void loop(const gp::misc::Event &event) override;

  void initialize(const int width, const int height);
  void finalize();
  void resize(const int width, const int height);
  void animate(const std::uint64_t timestamp);
  void redraw();

  void upload_data();

  std::shared_ptr<const Model> model_{};

  std::uint64_t last_timestamp_ms_{};

  glm::mat4 projection_{};
  glm::vec3 camera_pos_{};
  glm::vec3 camera_rot_{};
  bool animate_{true};

  /**
   * @brief A mesh of the model uploaded to the GPU.
   */
  struct GpuMesh {
    gp::gl::VertexArrayObject vao{};
    gp::gl::BufferObject vertices{GL_ARRAY_BUFFER};
    gp::gl::BufferObject normals{GL_ARRAY_BUFFER};
    gp::gl::BufferObject indices{GL_ELEMENT_ARRAY_BUFFER};
    glm::vec4 color{};
    GLsizei size{};
  };

  std::vector<GpuMesh> meshes_{};

  std::unique_ptr<gp::gl::ShaderProgram> shader_program_{};
};
} // namespace loaders

#pragma once

#include "sprite_voxelizer.hpp"

#include <demo_kit/scene.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/gl.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <memory>

namespace wolf {
class VoxelScene : public demo::Scene {
public:
  explicit VoxelScene(std::shared_ptr<SpriteVoxelizer> sprite_voxelizer);

private:
  void setup() override;
  void teardown() override;
  void update(const float seconds) override;
  void draw() override;

  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  void voxelize_sprite();
  void upload_data();

  std::shared_ptr<SpriteVoxelizer> sprite_voxelizer_{};
  int sprite_number_{1}; // counted from one, as shown

  glm::vec3 camera_pos_{0.0f, 15.0f, 90.0f};
  glm::vec2 model_rot_{}; // degrees around the X and the Y axis
  bool turning_{true};

  std::unique_ptr<gp::gl::VertexArrayObject> vao_{};
  std::unique_ptr<gp::gl::BufferObject> vertex_buffer_{};
  std::unique_ptr<gp::gl::BufferObject> index_buffer_{};
  GLsizei size_{};

  std::unique_ptr<gp::gl::ShaderProgram> shader_program_{};
};
} // namespace wolf

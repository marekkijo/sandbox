#include "voxel_scene.hpp"

#include <gp/gl/misc.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

namespace wolf {
namespace {
using demo::Key;

constexpr auto turning_speed = 66.0f;    // degrees per second
constexpr auto degrees_per_unit = 0.25f; // of a drag
constexpr auto min_distance = 30.0f;
constexpr auto max_distance = 400.0f;
} // namespace

VoxelScene::VoxelScene(std::shared_ptr<SpriteVoxelizer> sprite_voxelizer)
    : demo::Scene{"Sprite voxelizer"}
    , sprite_voxelizer_(std::move(sprite_voxelizer)) {}

void VoxelScene::setup() {
  shader_program_ = gp::gl::create_shader_program("shaders/shader_program");

  controls().pointer(demo::PointerInput::Drag, "Rotate");
  controls().pointer(demo::PointerInput::Zoom, "Zoom");
  controls()
      .range("Sprite", sprite_number_, 1, static_cast<int>(sprite_voxelizer_->sprite_count()))
      .keys(Key::Left, Key::Right)
      .on_change([this]() { voxelize_sprite(); });
  controls().toggle("Turn by itself", turning_).keys(Key::Space);

  voxelize_sprite();
}

void VoxelScene::teardown() {
  shader_program_.reset();
  size_ = 0;
  index_buffer_.reset();
  vertex_buffer_.reset();
  vao_.reset();
}

void VoxelScene::pointer_dragged(const glm::vec2 &delta) {
  turning_ = false;
  model_rot_.x = std::clamp(model_rot_.x + delta.y * degrees_per_unit, -90.0f, 90.0f);
  model_rot_.y += delta.x * degrees_per_unit;
}

void VoxelScene::pointer_zoomed(const float factor) {
  const auto distance = std::clamp(glm::length(camera_pos_) / factor, min_distance, max_distance);
  camera_pos_ = glm::normalize(camera_pos_) * distance;
}

void VoxelScene::update(const float seconds) {
  if (turning_) {
    model_rot_.y += turning_speed * seconds;
  }
}

void VoxelScene::draw() {
  glEnable(GL_DEPTH_TEST);
  glFrontFace(GL_CCW);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  auto model_rot_mat = glm::rotate(glm::mat4(1.0f), glm::radians(model_rot_.x), glm::vec3(1.0f, 0.0f, 0.0f));
  model_rot_mat = glm::rotate(model_rot_mat, glm::radians(model_rot_.y), glm::vec3(0.0f, 1.0f, 0.0f));

  const auto aspect_ratio = static_cast<float>(width()) / static_cast<float>(std::max(height(), 1));
  const auto projection = glm::perspective(glm::radians(60.0f), aspect_ratio, 0.1f, 1000.0f);
  const auto view = glm::lookAt(camera_pos_, glm::vec3(0, -1, 0), glm::vec3(0, 1, 0));

  shader_program_->use();
  shader_program_->set_uniform("camera_rot", model_rot_mat);
  shader_program_->set_uniform("viewport", projection * view);

  if (vao_) {
    vao_->bind();
    glDrawElements(GL_TRIANGLES, size_, GL_UNSIGNED_INT, nullptr);
  }
}

void VoxelScene::voxelize_sprite() {
  sprite_voxelizer_->voxelize(static_cast<std::size_t>(sprite_number_ - 1), true);
  upload_data();
}

void VoxelScene::upload_data() {
  vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  vertex_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  index_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ELEMENT_ARRAY_BUFFER);

  vao_->bind();

  vertex_buffer_->bind();
  vertex_buffer_->set_data(sprite_voxelizer_->vertex_data().size() * sizeof(SpriteVoxelizer::VoxelVertexData),
                           sprite_voxelizer_->vertex_data().data(),
                           GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVoxelizer::VoxelVertexData), nullptr);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1,
                        3,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(SpriteVoxelizer::VoxelVertexData),
                        reinterpret_cast<void *>(sizeof(glm::vec3)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2,
                        4,
                        GL_UNSIGNED_BYTE,
                        GL_TRUE,
                        sizeof(SpriteVoxelizer::VoxelVertexData),
                        reinterpret_cast<void *>(sizeof(glm::vec3) * 2));
  glEnableVertexAttribArray(2);

  index_buffer_->bind();
  index_buffer_->set_data(sprite_voxelizer_->indices().size() * sizeof(GLuint),
                          sprite_voxelizer_->indices().data(),
                          GL_STATIC_DRAW);

  size_ = static_cast<GLsizei>(sprite_voxelizer_->indices().size());
}
} // namespace wolf

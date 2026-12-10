#include "vswap_file_viewer_scene.hpp"

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace wolf {
namespace {
constexpr auto picture_size = 64;
constexpr auto margin = 0.08f; // of the shorter side of the window
} // namespace

VswapFileViewerScene::VswapFileViewerScene(std::shared_ptr<const VswapFile> vswap_file)
    : demo::Scene{"Texture viewer"}
    , vswap_file_{std::move(vswap_file)} {}

void VswapFileViewerScene::setup() {
  using demo::Key;
  const auto wall_count = static_cast<int>(vswap_file_->walls().size());
  const auto sprite_count = static_cast<int>(vswap_file_->sprites().size());

  controls().choice("Show", kind_, {"Walls", "Sprites"}).keys(Key::V).on_change([this]() { upload(); });
  controls()
      .range("Wall", wall_number_, 1, std::max(wall_count, 1))
      .keys(Key::Left, Key::Right)
      .when([this]() { return kind_ == Walls; })
      .on_change([this]() { upload(); });
  controls()
      .range("Sprite", sprite_number_, 1, std::max(sprite_count, 1))
      .keys(Key::Left, Key::Right)
      .when([this]() { return kind_ == Sprites; })
      .on_change([this]() { upload(); });

  // A square with the picture upright: the first row of the picture is its top.
  constexpr auto vertices = std::array{
      -1.0f,
      -1.0f,
      0.0f,
      1.0f,
      1.0f,
      -1.0f,
      1.0f,
      1.0f,
      1.0f,
      1.0f,
      1.0f,
      0.0f,
      -1.0f,
      1.0f,
      0.0f,
      0.0f,
  };

  vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  vao_->bind();

  vertex_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  vertex_buffer_->bind();
  vertex_buffer_->set_data(static_cast<GLsizeiptr>(vertices.size() * sizeof(vertices[0])),
                           vertices.data(),
                           GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), nullptr);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), reinterpret_cast<void *>(2 * sizeof(GLfloat)));
  glEnableVertexAttribArray(1);
  gp::gl::VertexArrayObject::unbind();

  texture_ = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_2D);
  texture_->bind();
  texture_->set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  texture_->set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  texture_->set_parameter(GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  texture_->set_parameter(GL_TEXTURE_MAG_FILTER, GL_NEAREST);

  shader_program_ = gp::gl::create_shader_program("shaders/texture_screen");
  shader_program_->use();
  shader_program_->set_uniform("tex", 0);

  upload();
}

void VswapFileViewerScene::teardown() {
  shader_program_.reset();
  texture_.reset();
  vertex_buffer_.reset();
  vao_.reset();
}

void VswapFileViewerScene::draw() {
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glClearColor(0.11f, 0.12f, 0.15f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  // The picture is a square in the middle of the window. The parts of a sprite that are see-through show what is
  // behind it.
  const auto side = static_cast<int>(static_cast<float>(std::min(width(), height())) * (1.0f - 2.0f * margin));
  glViewport((width() - side) / 2, (height() - side) / 2, side, side);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  glActiveTexture(GL_TEXTURE0);
  shader_program_->use();
  texture_->bind();
  vao_->bind();
  glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

  glDisable(GL_BLEND);
  glViewport(0, 0, width(), height());
}

void VswapFileViewerScene::upload() {
  const auto &pictures = kind_ == Walls ? vswap_file_->walls() : vswap_file_->sprites();
  if (pictures.empty()) {
    return;
  }
  const auto number = kind_ == Walls ? wall_number_ : sprite_number_;
  const auto index = std::min(static_cast<std::size_t>(std::max(number, 1) - 1), pictures.size() - 1u);
  texture_->bind();
  texture_->set_image(0,
                      GL_RGBA,
                      picture_size,
                      picture_size,
                      0,
                      GL_RGBA,
                      GL_UNSIGNED_BYTE,
                      glm::value_ptr(pictures[index][0]));
}
} // namespace wolf

// Dynamic texture: a wire cube rendered into a 64 x 64 texture, which then covers a cube (MSc thesis, 2009).
//
// The original copied the back buffer into the texture with glCopyTexImage2D; here the inner scene is rendered
// straight into a framebuffer object.

#include <msc_common/demo_scene.hpp>
#include <msc_common/mesh.hpp>
#include <msc_common/render_target.hpp>
#include <msc_common/shader_utils.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <memory>
#include <string>

namespace {
constexpr auto texture_size = 64;
constexpr auto rotation_speed = 0.25f;      // degrees per pixel, as in the original demo
constexpr auto inner_auto_rotation = 20.0f; // degrees per second

class DynamicTextureDemo : public msc::DemoScene {
public:
  DynamicTextureDemo() {
    using gp::misc::Event;
    add_toggle({"smooth texture filtering", &smooth_, Event::ScanCode::F});
    set_rotation({20.0f, 30.0f});
    set_distance(4.0f);
  }

private:
  std::string mouse_help() const override {
    return "left mouse button: rotate the cube, right mouse button: rotate the wire cube in the texture, wheel: zoom";
  }

  void setup() override {
    cube_ = std::make_unique<msc::Mesh>(msc::make_cube(1.0f));

    // The 12 edges of a cube of size 2, as glutWireCube(2.0) drew them.
    std::array<glm::vec3, 24> edges{};
    auto count = std::size_t{};
    for (auto axis = 0; axis < 3; ++axis) {
      for (const auto a : {-1.0f, 1.0f}) {
        for (const auto b : {-1.0f, 1.0f}) {
          auto from = glm::vec3{};
          from[axis] = -1.0f;
          from[(axis + 1) % 3] = a;
          from[(axis + 2) % 3] = b;
          auto to = from;
          to[axis] = 1.0f;
          edges[count++] = from;
          edges[count++] = to;
        }
      }
    }
    wire_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
    wire_buffer_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
    wire_vao_->bind();
    wire_buffer_->bind();
    wire_buffer_->set_data(static_cast<GLsizeiptr>(sizeof(edges)), edges.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glEnableVertexAttribArray(0);
    gp::gl::VertexArrayObject::unbind();

    sharp_target_ = std::make_unique<msc::RenderTarget>(texture_size, texture_size, GL_NEAREST);
    smooth_target_ = std::make_unique<msc::RenderTarget>(texture_size, texture_size, GL_LINEAR);
    color_program_ = msc::create_program("shaders/common/color.vs", "shaders/common/color.fs");
    texture_program_ = msc::create_program("shaders/texture_mapping.vs", "shaders/texture_mapping.fs");
  }

  void teardown() override {
    texture_program_.reset();
    color_program_.reset();
    smooth_target_.reset();
    sharp_target_.reset();
    wire_buffer_.reset();
    wire_vao_.reset();
    cube_.reset();
  }

  bool on_mouse_drag(const gp::misc::Event::MouseButton button, const float dx, const float dy) override {
    if (button != gp::misc::Event::MouseButton::Right) {
      return false;
    }
    inner_auto_rotate_ = false;
    inner_rotation_.x += dy * rotation_speed;
    inner_rotation_.y += dx * rotation_speed;
    return true;
  }

  void animate(const float seconds) override {
    if (inner_auto_rotate_) {
      inner_rotation_ += glm::vec2{0.5f, 1.0f} * inner_auto_rotation * seconds;
    }
  }

  void draw(const glm::mat4 &projection, const glm::mat4 &view) override {
    // Pass 1: the wire cube on a dark blue background, into the texture.
    const auto &target = smooth_ ? *smooth_target_ : *sharp_target_;
    target.bind();
    glClearColor(0.0f, 0.0f, 0.5f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    auto inner_view = glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -4.0f});
    inner_view = glm::rotate(inner_view, glm::radians(inner_rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
    inner_view = glm::rotate(inner_view, glm::radians(inner_rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
    const auto inner_projection = glm::perspective(glm::radians(60.0f), 1.0f, 0.01f, 100.0f);
    color_program_->use();
    color_program_->set_uniform("model_view_proj", inner_projection * inner_view);
    color_program_->set_uniform("color", glm::vec4{1.0f, 0.5f, 0.0f, 1.0f});
    wire_vao_->bind();
    glDrawArrays(GL_LINES, 0, 24);
    msc::RenderTarget::unbind();

    // Pass 2: the cube covered with the texture.
    texture_program_->use();
    texture_program_->set_uniform("model_view_proj", projection * view);
    texture_program_->set_uniform("screen_tex", 0);
    target.bind_texture(0);
    cube_->draw();
  }

  bool smooth_{false};
  bool inner_auto_rotate_{true};
  glm::vec2 inner_rotation_{};

  std::unique_ptr<msc::Mesh> cube_{};
  std::unique_ptr<gp::gl::VertexArrayObject> wire_vao_{};
  std::unique_ptr<gp::gl::BufferObject> wire_buffer_{};
  std::unique_ptr<msc::RenderTarget> sharp_target_{};
  std::unique_ptr<msc::RenderTarget> smooth_target_{};
  std::unique_ptr<gp::gl::ShaderProgram> color_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> texture_program_{};
};
} // namespace

int main(int, char *[]) {
  DynamicTextureDemo demo;
  return demo.run("Dynamic Texture");
}

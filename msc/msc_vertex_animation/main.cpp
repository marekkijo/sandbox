// Vertex shader animation: 10,000 points flying between a random cloud and three text images (MSc thesis, 2009).
//
// Each point set is uploaded once; the vertex shader moves every point from set A to set B along an S-curve, and
// after each transition the sets shift by one, as in the original program.

#include <msc_common/demo_scene.hpp>
#include <msc_common/image.hpp>
#include <msc_common/shader_utils.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace {
constexpr auto point_count = 10000;
constexpr auto set_count = 4;
constexpr auto anim_start = -10.0f;
constexpr auto anim_end = 10.0f;
constexpr auto anim_speed = 5.0f; // anim_pos units per second (0.125 every 25 ms in the original)

struct Point {
  glm::vec3 position{};
  glm::vec3 color{};
};

class VertexAnimationDemo : public msc::DemoScene {
public:
  VertexAnimationDemo()
      : DemoScene{"Vertex animation"} {
    controls().range("Point size", point_size_, 1.0f, 30.0f).keys(demo::Key::N, demo::Key::M).rate(10.0);
    camera_.rotation = {-30.0f, 10.0f};
    camera_.distance = 1.4f;
    clear_color_ = glm::vec4{1.0f};
  }

private:
  void setup() override {
    std::array<std::vector<Point>, set_count> sets;
    sets[0] = random_cloud();
    for (auto i = 1; i < set_count; ++i) {
      sets[static_cast<std::size_t>(i)] = sample_image("data/textures/anim_" + std::to_string(i) + ".png");
    }

    for (std::size_t i = 0; i < sets.size(); ++i) {
      buffers_[i] = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
      buffers_[i]->bind();
      buffers_[i]->set_data(static_cast<GLsizeiptr>(sets[i].size() * sizeof(Point)), sets[i].data(), GL_STATIC_DRAW);
    }

    // One VAO per transition: set i (attributes 0, 1) to set i + 1 (attributes 2, 3).
    for (std::size_t i = 0; i < vaos_.size(); ++i) {
      vaos_[i] = std::make_unique<gp::gl::VertexArrayObject>();
      vaos_[i]->bind();
      bind_set(*buffers_[i], 0);
      bind_set(*buffers_[(i + 1) % set_count], 2);
    }
    gp::gl::VertexArrayObject::unbind();

    program_ = msc::create_program("shaders/vertex_animation.vs", "shaders/vertex_animation.fs");
  }

  void teardown() override {
    program_.reset();
    for (auto &vao : vaos_) {
      vao.reset();
    }
    for (auto &buffer : buffers_) {
      buffer.reset();
    }
  }

  void animate(const float seconds) override {
    anim_pos_ += anim_speed * seconds;
    if (anim_pos_ > anim_end) {
      anim_pos_ = anim_start;
      transition_ = (transition_ + 1) % set_count;
    }
  }

  void draw(const glm::mat4 &projection, const glm::mat4 &view) override {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
#ifndef __EMSCRIPTEN__
    glEnable(GL_PROGRAM_POINT_SIZE);
#endif
    program_->use();
    program_->set_uniform("model_view_proj", projection * view);
    program_->set_uniform("anim_pos", anim_pos_);
    program_->set_uniform("point_size", point_size_);
    vaos_[transition_]->bind();
    glDrawArrays(GL_POINTS, 0, point_count);
    glDisable(GL_BLEND);
  }

  static void bind_set(const gp::gl::BufferObject &buffer, const GLuint first_attribute) {
    buffer.bind();
    glVertexAttribPointer(first_attribute,
                          3,
                          GL_FLOAT,
                          GL_FALSE,
                          sizeof(Point),
                          reinterpret_cast<void *>(offsetof(Point, position)));
    glEnableVertexAttribArray(first_attribute);
    glVertexAttribPointer(first_attribute + 1,
                          3,
                          GL_FLOAT,
                          GL_FALSE,
                          sizeof(Point),
                          reinterpret_cast<void *>(offsetof(Point, color)));
    glEnableVertexAttribArray(first_attribute + 1);
  }

  std::vector<Point> random_cloud() {
    std::uniform_real_distribution<float> coord{-10.0f, 10.0f};
    std::vector<Point> points(point_count);
    for (auto &point : points) {
      point.position = {coord(random_), coord(random_), coord(random_)};
    }
    return points;
  }

  // The original drew the image on a 500 x 500 viewport (quad from y = -0.25 to 0.25) and picked random pixels that
  // were not black. Sampling the image directly gives the same points without a read back.
  std::vector<Point> sample_image(const std::string &path) {
    constexpr auto gen_size = 500.0f;
    const auto image = msc::load_image(path);

    std::uniform_real_distribution<float> random_x{0.0f, gen_size};
    std::uniform_real_distribution<float> random_y{gen_size / 8.0f * 3.0f, gen_size / 8.0f * 5.0f};
    std::uniform_real_distribution<float> random_z{-0.05f, 0.05f};

    std::vector<Point> points(point_count);
    for (auto &point : points) {
      int x{};
      int y{};
      const std::uint8_t *pixel{};
      do {
        x = static_cast<int>(random_x(random_));
        y = static_cast<int>(random_y(random_));
        const auto u = static_cast<float>(x) / gen_size;
        const auto v = (static_cast<float>(y) - gen_size / 8.0f * 3.0f) / (gen_size / 4.0f);
        const auto image_x = std::min(static_cast<int>(u * static_cast<float>(image.width)), image.width - 1);
        const auto image_y = std::min(static_cast<int>(v * static_cast<float>(image.height)), image.height - 1);
        pixel = image.pixel(image_x, image.height - 1 - image_y);
      } while (pixel[0] == 0 && pixel[1] == 0 && pixel[2] == 0);

      point.position = {static_cast<float>(x) / (gen_size / 2.0f) - 1.0f,
                        static_cast<float>(y) / (gen_size / 2.0f) - 1.0f,
                        random_z(random_)};
      point.color = glm::vec3{pixel[0], pixel[1], pixel[2]} / 255.0f;
    }
    return points;
  }

  std::mt19937 random_{std::random_device{}()};
  float anim_pos_{anim_start};
  float point_size_{10.0f};
  std::size_t transition_{};

  std::array<std::unique_ptr<gp::gl::BufferObject>, set_count> buffers_{};
  std::array<std::unique_ptr<gp::gl::VertexArrayObject>, set_count> vaos_{};
  std::unique_ptr<gp::gl::ShaderProgram> program_{};
};
} // namespace

int main(int, char *[]) {
  VertexAnimationDemo demo;
  return demo.run();
}

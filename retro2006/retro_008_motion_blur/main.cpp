// Motion blur (2006): a block of 512 spinning cubes whose frames are blended into the ones before them.

#include <retro_common/scene.hpp>
#include <retro_common/solids.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <memory>
#include <vector>

namespace {
constexpr auto cubes_per_side = 8;
constexpr auto cube_size = 10.0f;
constexpr auto dark = glm::vec4{120.0f / 255.0f, 75.0f / 255.0f, 75.0f / 255.0f, 1.0f};
constexpr auto bright = glm::vec4{215.0f / 255.0f, 190.0f / 255.0f, 190.0f / 255.0f, 1.0f};

class MotionBlurScene : public retro::Scene {
public:
  MotionBlurScene()
      : Scene{"Motion blur"} {
    distance_ = 150.0f;
    min_distance_ = 60.0f;
    max_distance_ = 800.0f;
    far_plane_ = 5000.0f;
    turning_ = {true, true, true};
    blur_ = true;
    blur_frames_ = 8.0f;

    add_turn_controls(true, true, true);
    add_blur_controls();
    controls().toggle("Wireframe", wireframe_).keys(demo::Key::W);
  }

private:
  void create() override {
    // A checkerboard in three dimensions.
    auto instances = std::vector<retro::Instance>{};
    const auto first = -cube_size * static_cast<float>(cubes_per_side - 1) / 2.0f;
    for (auto k = 0; k < cubes_per_side; ++k) {
      for (auto i = 0; i < cubes_per_side; ++i) {
        for (auto j = 0; j < cubes_per_side; ++j) {
          const auto position = glm::vec3{first} + glm::vec3{i, j, k} * cube_size;
          instances.push_back({glm::translate(glm::mat4{1.0f}, position), (i + j + k) % 2 == 0 ? dark : bright});
        }
      }
    }
    cubes_ = std::make_unique<retro::Shape>(retro::make_box(cube_size));
    cubes_->set_instances(instances);
  }

  void destroy() override { cubes_.reset(); }

  void paint(retro::Painter &painter, const glm::mat4 &view) override {
    painter.set_model_view(view);
    painter.set_color(glm::vec3{1.0f});
    painter.set_smooth(false);
    painter.set_light(retro::Light{
        .position = {1.0f, 1.0f, 1.0f, 0.0f},
        .ambient = glm::vec3{0.5f},
        .diffuse = glm::vec3{0.7f},
        .specular = glm::vec3{1.0f},
        .shininess = 128.0f
    });
    if (wireframe_) {
      painter.draw_edges_of_instances(*cubes_);
    } else {
      painter.draw_instances(*cubes_);
    }
  }

  bool wireframe_{true};
  std::unique_ptr<retro::Shape> cubes_{};
};
} // namespace

int main(int, char *[]) {
  MotionBlurScene scene;
  return scene.run();
}

// Light and shading (2006): four solids built triangle by triangle with their normals, lit by one light with a
// sharp highlight, flat or smooth shaded.

#include <retro_common/scene.hpp>
#include <retro_common/solids.hpp>

#include <array>
#include <memory>

namespace {
constexpr auto quality = 50;

class LightScene : public retro::Scene {
public:
  LightScene()
      : Scene{"Light and shading"} {
    distance_ = 150.0f;
    min_distance_ = 60.0f;
    max_distance_ = 800.0f;
    far_plane_ = 5000.0f;
    rotation_ = {20.0f, 0.0f, 0.0f};
    turning_.y = true;
    blur_frames_ = 3.0f;
    max_blur_frames_ = 30.0f;

    controls().choice("Solid", solid_, {"Sphere", "Cone", "Box", "Cylinder"}).keys(demo::Key::Left, demo::Key::Right);
    add_turn_controls(true, true, true);
    controls().toggle("Smooth shading", smooth_).keys(demo::Key::S);
    add_blur_controls();
  }

private:
  void create() override {
    solids_[0] = std::make_unique<retro::Shape>(retro::make_sphere(40.0f, quality));
    solids_[1] = std::make_unique<retro::Shape>(retro::make_cone(30.0f, 80.0f, quality));
    solids_[2] = std::make_unique<retro::Shape>(retro::make_box(60.0f));
    solids_[3] = std::make_unique<retro::Shape>(retro::make_cylinder(30.0f, 80.0f, quality));
  }

  void destroy() override {
    for (auto &solid : solids_) {
      solid.reset();
    }
  }

  void paint(retro::Painter &painter, const glm::mat4 &view) override {
    constexpr auto colors = std::array{
        glm::vec3{1.0f, 0.5f, 0.0f},
        glm::vec3{0.5f, 1.0f, 0.0f},
        glm::vec3{0.0f, 0.5f, 1.0f},
        glm::vec3{0.0f, 1.0f, 0.5f}
    };
    const auto index = static_cast<std::size_t>(solid_);
    painter.set_model_view(view);
    painter.set_color(colors[index]);
    painter.set_smooth(smooth_);
    painter.set_light(retro::Light{
        .position = {1.0f, 1.0f, 1.0f, 0.0f},
        .ambient = glm::vec3{0.5f},
        .diffuse = glm::vec3{0.7f},
        .specular = glm::vec3{1.0f},
        .shininess = 128.0f
    });
    painter.draw(*solids_[index]);
  }

  int solid_{0};
  bool smooth_{};
  std::array<std::unique_ptr<retro::Shape>, 4> solids_{};
};
} // namespace

int main(int, char *[]) {
  LightScene scene;
  return scene.run();
}

// STL viewer (2006): reads the triangles of a binary STL file and shows the model lit, solid or as a wireframe.

#include "file_loader.hpp"
#include "stl.hpp"

#include <retro_common/scene.hpp>

#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {
struct Model {
  const char *name{};
  const char *file{};
};

constexpr auto models = std::array{
    Model{      "Box",      "box"},
    Model{     "Boat",     "boat"},
    Model{ "Creature", "creature"},
    Model{"Crazy guy", "crazyguy"},
    Model{     "Fish",     "fish"},
    Model{   "Goblet",   "goblet"},
    Model{     "Head",     "head"},
    Model{   "Insect",   "insect"},
    Model{"Mountains",    "mount"},
    Model{     "Rock",     "rock"},
    Model{     "Rose",     "rose"},
    Model{    "Shark",    "shark"},
    Model{   "Sphere",   "sphere"},
    Model{ "Cylinder",      "cyl"},
};

constexpr auto fit_radius = 100.0f;
constexpr auto first_model = 11;

class StlScene : public retro::Scene {
public:
  StlScene()
      : Scene{"STL viewer"} {
    distance_ = 250.0f;
    min_distance_ = 120.0f;
    max_distance_ = 2000.0f;
    far_plane_ = 10000.0f;
    // The models stand on the XY plane: tip them up and turn them around their own vertical axis.
    rotation_ = {-70.0f, 0.0f, 0.0f};
    turning_.z = true;

    auto names = std::vector<std::string>{};
    for (const auto &model : models) {
      names.emplace_back(model.name);
    }
    controls().choice("Model", model_, std::move(names)).keys(demo::Key::Left, demo::Key::Right).on_change([this]() {
      load_model();
    });
    add_turn_controls(true, true, true);
    controls().toggle("Wireframe", wireframe_).keys(demo::Key::W);
    add_blur_controls();
  }

private:
  void create() override {
    shape_ = std::make_unique<retro::Shape>();
    load_model();
  }

  void destroy() override {
    *alive_ = false;
    shape_.reset();
  }

  void load_model() {
    const auto wanted = model_;
    const auto path = std::string{"models/"} + models[static_cast<std::size_t>(wanted)].file + ".stl";
    // A download may arrive after another model was chosen, or after the program has ended.
    load_file(path, [this, wanted, alive = alive_](const std::vector<std::byte> bytes) {
      if (*alive && wanted == model_) {
        shape_->set(read_stl(bytes, fit_radius));
      }
    });
  }

  void paint(retro::Painter &painter, const glm::mat4 &view) override {
    painter.set_model_view(view);
    painter.set_color(glm::vec3{127.0f / 255.0f});
    painter.set_smooth(false);
    painter.set_light(retro::Light{
        .position = {1.0f, 1.0f, 1.0f, 0.0f},
        .ambient = glm::vec3{0.5f},
        .diffuse = glm::vec3{0.7f},
        .specular = glm::vec3{1.0f},
        .shininess = 64.0f
    });
    if (wireframe_) {
      painter.draw_edges(*shape_);
    } else {
      painter.draw(*shape_);
    }
  }

  int model_{first_model};
  bool wireframe_{};
  std::unique_ptr<retro::Shape> shape_{};
  std::shared_ptr<bool> alive_{std::make_shared<bool>(true)};
};
} // namespace

int main(int, char *[]) {
  StlScene scene;
  return scene.run();
}

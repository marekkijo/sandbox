// Solids and a surface drawn as clouds of points and rings of lines (2006): the first program, from before
// triangles and light.

#include <retro_common/scene.hpp>
#include <retro_common/shape.hpp>

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <memory>

namespace {
class ShapesScene : public retro::Scene {
public:
  ShapesScene()
      : Scene{"Shapes from points"} {
    distance_ = 250.0f;
    min_distance_ = 30.0f;
    max_distance_ = 1500.0f;
    near_plane_ = 1.0f;
    far_plane_ = 5000.0f;
    rotation_ = {-65.0f, 0.0f, 0.0f};
    turning_.z = true;

    const auto changed = [this]() { changed_ = true; };
    const auto shown = [this](const int kind) { return [this, kind]() { return kind_ == kind; }; };
    using demo::Key;

    controls()
        .choice("Shape", kind_, {"Box", "Sphere", "Cylinder", "Vase", "Function"})
        .keys(Key::Left, Key::Right)
        .on_change(changed);
    add_turn_controls(true, true, true);
    controls().range("Density", density_, 2, 60).keys(Key::LeftBracket, Key::RightBracket).on_change(changed);
    controls()
        .range("Density around", density_around_, 3, 60)
        .keys(Key::Minus, Key::Equals)
        .on_change(changed)
        .when([this]() { return kind_ != Function; });

    controls().range("Size", box_size_, 10.0f, 200.0f).keys(Key::K, Key::L).on_change(changed).when(shown(Box));
    controls().range("Width", sphere_width_, 5.0f, 150.0f).keys(Key::K, Key::L).on_change(changed).when(shown(Sphere));
    controls()
        .range("Height", sphere_height_, 5.0f, 150.0f)
        .keys(Key::N, Key::M)
        .on_change(changed)
        .when(shown(Sphere));
    controls()
        .range("Radius", cylinder_radius_, 5.0f, 150.0f)
        .keys(Key::K, Key::L)
        .on_change(changed)
        .when(shown(Cylinder));
    controls()
        .range("Height", cylinder_height_, 5.0f, 300.0f)
        .keys(Key::N, Key::M)
        .on_change(changed)
        .when(shown(Cylinder));
    controls().range("Radius", vase_radius_, 5.0f, 150.0f).keys(Key::K, Key::L).on_change(changed).when(shown(Vase));
    controls().range("Height", vase_height_, 5.0f, 300.0f).keys(Key::N, Key::M).on_change(changed).when(shown(Vase));

    // z = (a x^2 + b x + c y^2 + d y) / 25 + e
    controls().range("a (x squared)", a_, -1.0f, 1.0f).keys(Key::A, Key::Q).on_change(changed).when(shown(Function));
    controls().range("b (x)", b_, -50.0f, 50.0f).keys(Key::S, Key::W).on_change(changed).when(shown(Function));
    controls().range("c (y squared)", c_, -1.0f, 1.0f).keys(Key::D, Key::E).on_change(changed).when(shown(Function));
    controls().range("d (y)", d_, -50.0f, 50.0f).keys(Key::F, Key::R).on_change(changed).when(shown(Function));
    controls().range("e", e_, -200.0f, 200.0f).keys(Key::G, Key::T).on_change(changed).when(shown(Function));
  }

private:
  enum Kind {
    Box,
    Sphere,
    Cylinder,
    Vase,
    Function
  };

  void create() override { shape_ = std::make_unique<retro::Shape>(); }

  void destroy() override { shape_.reset(); }

  void animate(const float /*seconds*/) override {
    if (!changed_) {
      return;
    }
    changed_ = false;
    points_.clear();
    switch (kind_) {
    case Box:
      add_box();
      break;
    case Sphere:
      add_sphere();
      break;
    case Cylinder:
      add_tube(cylinder_height_ / 2.0f, density_, [this](const float) { return cylinder_radius_; });
      add_lids(cylinder_radius_, cylinder_height_ / 2.0f);
      break;
    case Vase:
      // Two waves of a cosine along the height.
      add_tube(vase_height_ / 2.0f, density_ * 4, [this](const float part) {
        return (std::cos(part * 4.0f * glm::pi<float>()) + 3.0f) / 4.0f * vase_radius_;
      });
      add_lids(vase_radius_, vase_height_ / 2.0f);
      break;
    default:
      add_function();
      break;
    }
    shape_->set(points_);
  }

  void paint(retro::Painter &painter, const glm::mat4 &view) override {
    painter.set_model_view(view);
    painter.set_color(glm::vec3{1.0f});
    painter.set_light(std::nullopt);
    painter.set_point_size(std::max(1.0f, pixel_density()));
    painter.draw(*shape_, kind_ == Sphere ? GL_LINES : GL_POINTS);
  }

  void add(const float x, const float y, const float z) { points_.push_back({glm::vec3{x, y, z}}); }

  /** A value from -half to half, at the given step of the given number of steps. */
  static float along(const float half, const int step, const int steps) {
    return -half + 2.0f * half * static_cast<float>(step) / static_cast<float>(steps);
  }

  static glm::vec2 on_circle(const float radius, const int step, const int steps) {
    const auto angle = glm::two_pi<float>() * static_cast<float>(step) / static_cast<float>(steps);
    return glm::vec2{std::sin(angle), std::cos(angle)} * radius;
  }

  /** The six faces as grids of points. */
  void add_box() {
    const auto half = box_size_ / 2.0f;
    for (auto i = 0; i <= density_; ++i) {
      const auto u = along(half, i, density_);
      for (auto j = 0; j <= density_around_; ++j) {
        const auto z = along(half, j, density_around_);
        add(-half, u, z);
        add(half, u, z);
        add(u, -half, z);
        add(u, half, z);
      }
      for (auto j = 0; j <= density_; ++j) {
        const auto v = along(half, j, density_);
        add(u, v, -half);
        add(u, v, half);
      }
    }
  }

  /** Rings of lines from pole to pole. */
  void add_sphere() {
    for (auto ring = 0; ring <= density_; ++ring) {
      const auto latitude = glm::pi<float>() * static_cast<float>(ring) / static_cast<float>(density_);
      const auto radius = std::sin(latitude) * sphere_width_;
      const auto z = std::cos(latitude) * sphere_height_;
      for (auto step = 0; step < density_around_; ++step) {
        const auto from = on_circle(radius, step, density_around_);
        const auto to = on_circle(radius, step + 1, density_around_);
        add(from.x, from.y, z);
        add(to.x, to.y, z);
      }
    }
  }

  /** Rings of points along the Z axis; the radius of a ring depends on how far along it is (0 to 1). */
  template<typename Radius>
  void add_tube(const float half_height, const int rings, const Radius &radius) {
    for (auto ring = 0; ring <= rings; ++ring) {
      const auto part = static_cast<float>(ring) / static_cast<float>(rings);
      for (auto step = 0; step < density_around_; ++step) {
        const auto point = on_circle(radius(part), step, density_around_);
        add(point.x, point.y, along(half_height, ring, rings));
      }
    }
  }

  /** Rings of points that close both ends of a tube. */
  void add_lids(const float radius, const float half_height) {
    for (auto ring = 0; ring <= density_; ++ring) {
      const auto ring_radius = radius * static_cast<float>(ring) / static_cast<float>(density_);
      for (auto step = 0; step < density_around_; ++step) {
        const auto point = on_circle(ring_radius, step, density_around_);
        add(point.x, point.y, -half_height);
        add(point.x, point.y, half_height);
      }
    }
  }

  /** The graph of a function of x and y over a square. */
  void add_function() {
    constexpr auto half = 300.0f;
    const auto steps = density_ * 2;
    for (auto i = 0; i <= steps; ++i) {
      const auto x = along(half, i, steps);
      for (auto j = 0; j <= steps; ++j) {
        const auto y = along(half, j, steps);
        add(x, y, (a_ * x * x + b_ * x + c_ * y * y + d_ * y) / 25.0f + e_);
      }
    }
  }

  int kind_{Vase};
  int density_{25};
  int density_around_{25};
  float box_size_{100.0f};
  float sphere_width_{50.0f};
  float sphere_height_{50.0f};
  float cylinder_radius_{50.0f};
  float cylinder_height_{100.0f};
  float vase_radius_{50.0f};
  float vase_height_{100.0f};
  float a_{0.5f};
  float b_{0.0f};
  float c_{0.5f};
  float d_{0.0f};
  float e_{-50.0f};

  bool changed_{true};
  retro::Vertices points_{};
  std::unique_ptr<retro::Shape> shape_{};
};
} // namespace

int main(int, char *[]) {
  ShapesScene scene;
  return scene.run();
}

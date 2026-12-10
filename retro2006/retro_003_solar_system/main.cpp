// The solar system (2006): the Sun, nine planets and 23 moons as lit spheres on tilted circular orbits. The sizes,
// distances and speeds are made up to look good, not to scale.

#include <retro_common/scene.hpp>
#include <retro_common/solids.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace {
struct Planet {
  float inclination{}; // of the orbit, in degrees
  float radius{};
  float orbit_radius{};
  float speed{}; // degrees per tick at full speed
  glm::vec3 color{};
  int first_moon{};
  int moon_count{};
};

struct Moon {
  float inclination{};
  float radius{};
  float orbit_height{}; // above the surface of the planet
  float speed{};
};

constexpr auto rgb(const int red, const int green, const int blue) {
  return glm::vec3{static_cast<float>(red), static_cast<float>(green), static_cast<float>(blue)} / 255.0f;
}

constexpr auto planets = std::array{
    Planet{  0.0f, 500.0f,     0.0f,   0.0f,  rgb(255, 191, 63),  0, 0}, // Sun
    Planet{7.006f,  60.0f,   700.0f, 3.525f, rgb(127, 127, 127),  0, 0}, // Mercury
    Planet{3.395f, 120.0f,  1200.0f, 1.993f,   rgb(215, 150, 5),  0, 0}, // Venus
    Planet{0.001f, 130.0f,  1650.0f, 1.328f,     rgb(0, 0, 150),  0, 1}, // Earth
    Planet{1.850f,  66.0f,  2220.0f, 0.885f,    rgb(135, 15, 0),  1, 2}, // Mars
    Planet{1.305f, 330.0f,  3220.0f, 0.492f, rgb(255, 170, 120),  3, 6}, // Jupiter
    Planet{2.487f, 300.0f,  4370.0f, 0.328f, rgb(200, 200, 180),  9, 5}, // Saturn
    Planet{0.772f, 280.0f,  6370.0f, 0.197f, rgb(127, 127, 255), 14, 4}, // Uranus
    Planet{1.771f, 250.0f,  8470.0f, 0.131f,   rgb(70, 70, 255), 18, 3}, // Neptune
    Planet{17.752f, 50.0f, 10270.0f, 0.100f, rgb(115, 100, 100), 21, 2}, // Pluto
};

constexpr auto moons = std::array{
    Moon{   5.145f, 20.0f, 100.0f,  12.0f}, // Luna
    Moon{   26.04f,  6.0f,  10.0f,  50.0f}, // Phobos
    Moon{   27.58f,  5.0f,  23.0f,  35.0f}, // Deimos
    Moon{    2.21f, 30.0f, 190.0f,  21.5f}, // Ganymede
    Moon{    2.02f, 27.0f, 230.0f,  15.0f}, // Callisto
    Moon{    2.21f, 22.0f, 110.0f,  33.0f}, // Io
    Moon{    1.79f, 19.0f, 140.0f,  24.5f}, // Europa
    Moon{    2.45f,  9.5f,  50.0f,  48.0f}, // Amalthea
    Moon{   29.88f,  9.0f, 350.0f,   3.5f}, // Himalia
    Moon{     0.0f, 30.0f, 200.0f,  15.5f}, // Titan
    Moon{     0.0f, 14.0f, 120.0f,  22.5f}, // Rhea
    Moon{     0.0f, 13.0f, 300.0f,   9.0f}, // Iapetus
    Moon{     0.0f, 11.5f, 100.0f,  27.0f}, // Dione
    Moon{     0.0f, 11.0f,  80.0f,  32.0f}, // Tethys
    Moon{     0.0f, 13.5f, 120.0f,  20.5f}, // Titania
    Moon{     0.0f, 13.0f, 150.0f,  18.0f}, // Oberon
    Moon{     0.0f, 11.5f,  90.0f,  23.0f}, // Umbriel
    Moon{     0.0f, 11.0f,  75.0f,  28.0f}, // Ariel
    Moon{130.267f, 15.0f, 120.0f, -22.0f}, // Triton
    Moon{     0.0f, 12.0f,  80.0f,  36.0f}, // Proteus
    Moon{    5.07f, 10.0f, 300.0f,   1.0f}, // Nereid
    Moon{  112.78f, 12.0f, 250.0f,  25.0f}, // Charon
    Moon{     0.0f,  7.5f, 350.0f,  11.5f}, // Nix
};

constexpr auto planet_orbit_color = glm::vec4{rgb(83, 83, 127), 1.0f};
constexpr auto moon_orbit_color = glm::vec4{rgb(83, 127, 83), 1.0f};
constexpr auto moon_color = glm::vec4{rgb(127, 127, 127), 1.0f};
constexpr auto start_ticks = 4000.0f; // the planets start where they would be after this long, not all in a row

glm::mat4 turned(const glm::mat4 &matrix, const float degrees, const glm::vec3 &axis) {
  return glm::rotate(matrix, glm::radians(degrees), axis);
}

glm::mat4 scaled(const glm::mat4 &matrix, const float factor) { return glm::scale(matrix, glm::vec3{factor}); }

constexpr auto x_axis = glm::vec3{1.0f, 0.0f, 0.0f};
constexpr auto y_axis = glm::vec3{0.0f, 1.0f, 0.0f};
constexpr auto z_axis = glm::vec3{0.0f, 0.0f, 1.0f};

class SolarSystemScene : public retro::Scene {
public:
  SolarSystemScene()
      : Scene{"Solar system"} {
    rotation_ = {15.0f, 0.0f, -10.0f};
    distance_ = 10000.0f;
    min_distance_ = 800.0f;
    max_distance_ = 40000.0f;
    near_plane_ = 10.0f;
    far_plane_ = 100000.0f;

    controls().toggle("Planets move", running_).keys(demo::Key::Space);
    controls().range("Speed", speed_, 0.0f, 1.0f).keys(demo::Key::Minus, demo::Key::Equals).rate(0.25);
    controls().toggle("Orbits of the planets", planet_orbits_).keys(demo::Key::P);
    controls().toggle("Orbits of the moons", moon_orbits_).keys(demo::Key::M);
    add_blur_controls();

    time_ticks_ = start_ticks;
  }

private:
  void create() override {
    sun_ = std::make_unique<retro::Shape>(retro::make_sphere(1.0f, 15));
    planet_ = std::make_unique<retro::Shape>(retro::make_sphere(1.0f, 25));
    moon_ = std::make_unique<retro::Shape>(retro::make_sphere(1.0f, 10));
    planet_orbit_ = std::make_unique<retro::Shape>(retro::make_circle(1.0f, 50));
    moon_orbit_ = std::make_unique<retro::Shape>(retro::make_circle(1.0f, 50));
  }

  void destroy() override {
    moon_orbit_.reset();
    planet_orbit_.reset();
    moon_.reset();
    planet_.reset();
    sun_.reset();
  }

  void animate(const float seconds) override {
    if (running_) {
      time_ticks_ += seconds / retro::tick_seconds * speed_;
    }

    planet_instances_.clear();
    moon_instances_.clear();
    planet_orbit_instances_.clear();
    moon_orbit_instances_.clear();
    for (auto index = std::size_t{0}; index < planets.size(); ++index) {
      const auto &planet = planets[index];
      const auto orbit_plane = turned(glm::mat4{1.0f}, planet.inclination, z_axis);
      const auto center = glm::translate(turned(orbit_plane, position(planet.speed), y_axis),
                                         glm::vec3{planet.orbit_radius, 0.0f, 0.0f});
      const auto body = retro::Instance{scaled(center, planet.radius), glm::vec4{planet.color, 1.0f}};
      if (index == 0) {
        sun_->set_instances({&body, 1});
      } else {
        planet_instances_.push_back(body);
        planet_orbit_instances_.push_back({scaled(orbit_plane, planet.orbit_radius), planet_orbit_color});
      }

      for (auto offset = 0; offset < planet.moon_count; ++offset) {
        const auto &moon = moons[static_cast<std::size_t>(planet.first_moon + offset)];
        const auto moon_orbit_radius = planet.radius + moon.orbit_height;
        const auto moon_orbit_plane = turned(center, moon.inclination, x_axis);
        const auto moon_center = glm::translate(turned(moon_orbit_plane, position(moon.speed), y_axis),
                                                glm::vec3{moon_orbit_radius, 0.0f, 0.0f});
        moon_instances_.push_back({scaled(moon_center, moon.radius), moon_color});
        moon_orbit_instances_.push_back({scaled(moon_orbit_plane, moon_orbit_radius), moon_orbit_color});
      }
    }
    planet_->set_instances(planet_instances_);
    moon_->set_instances(moon_instances_);
    planet_orbit_->set_instances(planet_orbit_instances_);
    moon_orbit_->set_instances(moon_orbit_instances_);
  }

  void paint(retro::Painter &painter, const glm::mat4 &view) override {
    painter.set_model_view(view);
    painter.set_color(glm::vec3{1.0f});
    painter.set_smooth(true);

    // The Sun shines by itself, and so do the lines of the orbits.
    painter.set_light(std::nullopt);
    painter.draw_instances(*sun_);
    if (planet_orbits_) {
      painter.draw_instances(*planet_orbit_, GL_LINE_STRIP);
    }
    if (moon_orbits_) {
      painter.draw_instances(*moon_orbit_, GL_LINE_STRIP);
    }

    // Everything else is lit from the middle of the Sun.
    painter.set_light(retro::Light{
        .position = view * glm::vec4{0.0f, 0.0f, 0.0f, 1.0f},
        .ambient = glm::vec3{0.35f},
        .diffuse = glm::vec3{1.0f}
    });
    painter.draw_instances(*planet_);
    painter.draw_instances(*moon_);
  }

  /** Where on its orbit a body is, in degrees. */
  float position(const float speed) const { return std::fmod(time_ticks_ * speed, 360.0f); }

  bool running_{true};
  float speed_{0.1f};
  bool planet_orbits_{true};
  bool moon_orbits_{};
  float time_ticks_{};

  std::unique_ptr<retro::Shape> sun_{};
  std::unique_ptr<retro::Shape> planet_{};
  std::unique_ptr<retro::Shape> moon_{};
  std::unique_ptr<retro::Shape> planet_orbit_{};
  std::unique_ptr<retro::Shape> moon_orbit_{};
  std::vector<retro::Instance> planet_instances_{};
  std::vector<retro::Instance> moon_instances_{};
  std::vector<retro::Instance> planet_orbit_instances_{};
  std::vector<retro::Instance> moon_orbit_instances_{};
};
} // namespace

int main(int, char *[]) {
  SolarSystemScene scene;
  return scene.run();
}

#pragma once

#include <tweener/tweener.h>

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace glow {
enum class Motion {
  Orbits,
  Spiral,
  Vortex,
  Lissajous,
  Swarm,
  Fountain,
  Fireworks,
  Pointer,
  Shapes
};

enum class SizeMode {
  Random,
  MinToMax, /**< Grows over its life, as "Min to Max" of 2007 */
  PingPong, /**< Grows and shrinks, as "Ping - Pong" of 2007 */
  Max       /**< All at the largest size, as "Set on Max" of 2007 */
};

enum class ColorMode {
  TwoColors, /**< Between the base and the second color, as in 2007 */
  Life,
  Speed,
  Distance,
  Rainbow
};

enum class Palette {
  BaseToSecond,
  Fire,
  Ice,
  Neon,
  Rainbow
};

enum class Shape {
  Sphere,
  Cube,
  Torus,
  Helix,
  Ring,
  Text
};

/**
 * @brief What the particles do: everything the controls change that the simulation reads.
 */
struct Settings {
  int count{2000};
  Motion motion{Motion::Orbits};
  float speed{1.0f};
  float spread{60.0f};
  float gravity{1.0f};

  float min_size{2.0f};
  float max_size{8.0f};
  SizeMode size_mode{SizeMode::Random};

  ColorMode color_mode{ColorMode::TwoColors};
  Palette palette{Palette::BaseToSecond};
  glm::vec3 base_color{0.9f, 0.45f, 0.35f};
  glm::vec3 second_color{0.35f, 0.9f, 0.7f};
  glm::bvec3 animate_second{true, true, false};

  int easing{tweener::INOUT_CUBIC};
  float morph_seconds{2.0f};
  float stagger{0.5f};

  glm::vec3 pointer{};
  bool pointer_active{};
};

/**
 * @brief One particle as the renderer draws it.
 */
struct Instance {
  glm::vec3 position;
  float size;
  glm::vec4 color;
};

/**
 * @brief The particle system. Some ways of moving place every particle by a formula of time, the others integrate
 * velocities; the shapes are morphed with tweener, the animation library of RealChess.
 */
class Particles {
public:
  Particles();
  ~Particles();

  Particles(const Particles &) = delete;
  Particles &operator=(const Particles &) = delete;

  /**
   * @brief Starts the current way of moving again from the beginning.
   */
  void reset(const Settings &settings);

  /**
   * @brief Called after the way of moving changed: integrated motions go on from where the particles are.
   */
  void motion_changed(const Settings &settings);

  /**
   * @brief Sends the particles from where they are to a shape.
   */
  void morph_to(const Shape shape, const Settings &settings);

  /**
   * @brief True when no part of the last morph is still moving.
   */
  bool morph_finished() const;

  void update(const float seconds, const Settings &settings);

  const std::vector<Instance> &instances() const;

private:
  struct Particle {
    glm::vec3 position{};
    glm::vec3 previous{};
    glm::vec3 velocity{};
    glm::vec3 axis{};
    glm::vec3 u{};
    glm::vec3 v{};
    glm::vec3 from{};
    glm::vec3 to{};
    float radius{};
    float phase{};
    float angular_speed{};
    float age{};
    float life{1.0f};
    float seed{};
    float size_seed{};
    int group{};
  };

  static constexpr int morph_groups = 48;
  static constexpr int firework_groups = 6;
  static constexpr int swarm_leaders = 5;

  void resize(const Settings &settings);
  void init_particle(Particle &particle, const Settings &settings);
  void respawn(Particle &particle, const Settings &settings);
  void burst(const int group, const Settings &settings);
  void place_analytic(Particle &particle, const Settings &settings) const;
  void integrate(Particle &particle, const float dt, const Settings &settings);
  glm::vec3 leader(const int index, const Settings &settings) const;
  std::vector<glm::vec3> shape_points(const Shape shape, const std::size_t count, const Settings &settings);
  float life_fraction(const Particle &particle, const Settings &settings) const;
  glm::vec3 color_of(const Particle &particle, const float life, const float speed, const Settings &settings) const;

  float random();
  float random(const float min, const float max);
  float gaussian();
  glm::vec3 random_unit();

  std::vector<Particle> particles_{};
  std::vector<Instance> instances_{};
  float time_{};
  std::uint32_t random_state_{0x9e3779b9u};

  std::unique_ptr<tweener::TWEENER> tweener_{};
  std::array<float, morph_groups> morph_progress_{};
  Shape shape_{Shape::Sphere};

  std::array<float, firework_groups> burst_timers_{};
};
} // namespace glow

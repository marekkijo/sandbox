#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace clouds {
enum class Distribution {
  Uniform,  /**< Evenly inside a sphere */
  Centered, /**< Denser near the center (a gaussian) */
  Cumulus,  /**< Several overlapping blobs on a flat base */
  Noise,    /**< Where a 3D noise is high enough, inside a sphere */
  Shell,    /**< Near the surface of a sphere */
  Flat      /**< A flattened ellipsoid, like a stratus */
};

/**
 * @brief Ways to cover a sky with clouds.
 */
enum class SkyCover {
  Scattered, /**< Cumulus clouds here and there */
  Streets,   /**< Cumulus clouds in rows, as the wind lines them up */
  Mackerel,  /**< Small puffs in a loose grid (altocumulus) */
  Broken,    /**< A layer with large gaps, where a noise is high enough */
  Overcast,  /**< A layer over the whole sky, with only a few gaps */
  Cirrus     /**< Long, thin, curved streaks high up */
};

enum class Shading {
  Normals,   /**< By the normal of every sprite, as in the original */
  LightPath, /**< By how much cloud the light passes on its way to the sprite */
  Both
};

struct Sprite {
  glm::vec3 position;
  float size;
  glm::vec4 color;
};

struct Lighting {
  Shading shading{Shading::Normals};
  glm::vec3 light{}; /**< Where the light is */
  glm::vec3 light_color{1.0f};
  glm::vec3 shadow_color{0.25f, 0.28f, 0.36f};
  float ambient{0.1f};
  float normal_jitter{0.3f}; /**< How far the normals tilt away from the direction out of the center */
  float density{1.0f};       /**< How much the cloud darkens the light passing it */
  float opacity{0.35f};
  float min_size{6.0f};
  float max_size{14.0f};
};

/**
 * @brief The points of the cloud with their normals, and their colors from the light.
 */
class Cloud {
public:
  /**
   * @brief Places the points anew.
   */
  void generate(const Distribution distribution, const int count, const float radius, const std::uint32_t seed);

  /**
   * @brief Places the points of many clouds over a sky, about eight radiuses across.
   */
  void generate_sky(const SkyCover cover, const int count, const float radius, const std::uint32_t seed);

  /**
   * @brief Moves the points a little around where they were placed, so the cloud billows.
   */
  void billow(const float time, const float amount);

  /**
   * @brief Colors the points and sorts them from the back to the front for the camera at eye.
   */
  const std::vector<Sprite> &light(const Lighting &lighting, const glm::vec3 &eye, const bool sort);

  float radius() const;

  /**
   * @brief How far the points can reach from the center.
   */
  float extent() const;

private:
  struct Point {
    glm::vec3 home;
    glm::vec3 center; /**< The middle of the cloud the point belongs to: the normal points away from it */
    glm::vec3 position;
    glm::vec3 jitter;
    float size_seed;
    float phase;
  };

  void build_density();
  float density_at(const glm::vec3 &position) const;

  std::vector<Point> points_{};
  std::vector<Sprite> sprites_{};
  std::vector<float> transmittance_{};
  float radius_{60.0f};
  float extent_{96.0f};

  static constexpr int grid_size = 32;
  std::vector<float> grid_{};
  glm::vec3 grid_min_{};
  float grid_cell_{1.0f};
  bool density_dirty_{true};
};
} // namespace clouds

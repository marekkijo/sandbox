#pragma once

#include "wolf_common/player_state.hpp"
#include "wolf_common/raw_map.hpp"

#include <demo_kit/scene_2d.hpp>
#include <demo_kit/walk_input.hpp>

#include <glm/mat4x4.hpp>

#include <memory>
#include <vector>

namespace wolf {
/**
 * @brief A map seen from above with the walls a ray from the player can reach: tinted when they are looked for, and
 * lit when the ray hits them. Made to try out the order in which the raycaster searches the blocks of a map.
 */
class GeometryTestScene : public demo::Scene2D {
public:
  explicit GeometryTestScene(std::vector<std::unique_ptr<const RawMap>> maps);

private:
  void setup() override;
  void teardown() override;
  void input(const gp::misc::Event &event) override;
  void update(const float seconds) override;
  void draw() override;

  void enter_level();

  void draw_grid(const glm::mat4 &map_mat) const;
  void draw_walls(const glm::mat4 &map_mat) const;
  void draw_colliding_walls(const glm::mat4 &map_mat) const;
  void draw_player(const glm::mat4 &map_mat) const;

  void draw_colored_wall_at(const glm::mat4 &map_mat, const int x, const int y) const;
  void draw_wall_at(const glm::mat4 &map_mat, const int x, const int y) const;

  bool ray_collide(const int wall_x, const int wall_y, const glm::vec2 &player_pos, const glm::vec2 &player_dir) const;

  const std::vector<std::unique_ptr<const RawMap>> maps_{};
  int map_index_{};
  const RawMap *raw_map_{};
  std::unique_ptr<PlayerState> player_state_{};
  demo::WalkInput walk_{};
  float map_scale_{0.9f}; // percent of min(width, height)
};
} // namespace wolf

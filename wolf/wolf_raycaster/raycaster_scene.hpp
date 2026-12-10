#pragma once

#include "raycaster.hpp"

#include "wolf_common/map_renderer.hpp"
#include "wolf_common/player_state.hpp"
#include "wolf_common/raw_map.hpp"
#include "wolf_common/vector_map.hpp"
#include "wolf_common/vswap_file.hpp"

#include <demo_kit/scene_2d.hpp>
#include <demo_kit/walk_input.hpp>

#include <gp/sdl/sdl.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace wolf {
class RaycasterScene : public demo::Scene2D {
public:
  RaycasterScene(std::vector<std::unique_ptr<const RawMap>> maps,
                 std::shared_ptr<const VswapFile> vswap_file,
                 const int fov_in_degrees,
                 const int map_index);

private:
  /** Everything that belongs to the map being walked. */
  struct Level {
    Level(const RawMap &raw_map, const int fov_in_degrees);

    PlayerState player;
    VectorMap vector_map;
    Raycaster raycaster;
    MapRenderer map_renderer;
  };

  void setup() override;
  void teardown() override;
  void resized(const int width, const int height) override;
  void input(const gp::misc::Event &event) override;
  void update(const float seconds) override;
  void draw() override;

  void enter_level();
  void rebuild_vscreen();
  void draw_virtual_screen();

  /** The size of the picture before the resolution levels are applied; a dense display does not make it finer. */
  int base_width() const;
  int base_height() const;

  const std::vector<std::unique_ptr<const RawMap>> maps_;
  const std::shared_ptr<const VswapFile> vswap_file_;
  const int fov_in_degrees_;
  std::unique_ptr<Level> level_{};
  demo::WalkInput walk_{};

  int map_index_{};
  bool show_textures_{true};
  bool show_proximity_shading_{true};
  bool show_orientation_shading_{true};
  bool show_map_{true};
  bool map_player_oriented_{false};
  bool noclip_{false};
  int rays_level_{};
  int rows_level_{};

  SDL_Renderer *sdl_r_{};
  std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> vscreen_tex_{nullptr, SDL_DestroyTexture};
  int vscreen_width_{};
  int vscreen_height_{};
  std::vector<std::uint32_t> pixel_buf_{};
};
} // namespace wolf

#include "raycaster_scene.hpp"

#include "wolf_common/map_utils.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>

#include <glm/vec3.hpp>

namespace wolf {
namespace {
using demo::Key;

/** A share of the window's columns or rows that the picture is made of. */
struct Resolution {
  int num;
  int den;
  const char *label;
};

constexpr auto resolutions = std::array{
    Resolution{1, 64, "1/64"},
    Resolution{1, 32, "1/32"},
    Resolution{1, 16, "1/16"},
    Resolution{1,  8,  "1/8"},
    Resolution{3, 16, "3/16"},
    Resolution{1,  4,  "1/4"},
    Resolution{3,  8,  "3/8"},
    Resolution{1,  2,  "1/2"},
    Resolution{3,  4,  "3/4"},
    Resolution{1,  1, "Full"},
};
constexpr auto default_resolution = 5;

int scaled(const int size, const int resolution) {
  const auto &share = resolutions[static_cast<std::size_t>(resolution)];
  return std::max(1, static_cast<int>(static_cast<std::int64_t>(size) * share.num / share.den));
}

std::vector<std::string> resolution_labels() {
  auto labels = std::vector<std::string>{};
  for (const auto &resolution : resolutions) {
    labels.emplace_back(resolution.label);
  }
  return labels;
}

constexpr std::uint32_t rgb(const std::uint32_t r, const std::uint32_t g, const std::uint32_t b) {
  return r | (g << 8u) | (b << 16u) | (0xFFu << 24u);
}

constexpr auto ceiling_color = rgb(57u, 57u, 57u);
constexpr auto floor_color = rgb(115u, 115u, 115u);
} // namespace

RaycasterScene::Level::Level(const RawMap &raw_map, const int fov_in_degrees)
    : player{raw_map}
    , vector_map{raw_map}
    , raycaster{raw_map, player, fov_in_degrees, 1}
    , map_renderer{vector_map, player, static_cast<std::uint32_t>(fov_in_degrees)} {}

RaycasterScene::RaycasterScene(std::vector<std::unique_ptr<const RawMap>> maps,
                               std::shared_ptr<const VswapFile> vswap_file,
                               const int fov_in_degrees,
                               const int map_index)
    : demo::Scene2D{"Raycaster"}
    , maps_{std::move(maps)}
    , vswap_file_{std::move(vswap_file)}
    , fov_in_degrees_{fov_in_degrees}
    , map_index_{map_index}
    , rays_level_{default_resolution}
    , rows_level_{default_resolution} {
  if (!vswap_file_) {
    throw std::invalid_argument("vswap_file must not be null");
  }
  if (map_index_ < 0 || map_index_ >= static_cast<int>(maps_.size())) {
    throw std::invalid_argument("there is no map of this index");
  }
}

void RaycasterScene::setup() {
  sdl_r_ = renderer()->sdl_renderer();

  controls().pointer(demo::PointerInput::Walk, "Walk");
  controls().toggle("Textures", show_textures_).keys(Key::T);
  controls().toggle("Darker with distance", show_proximity_shading_).keys(Key::G);
  controls().toggle("Darker side walls", show_orientation_shading_).keys(Key::L);
  controls()
      .choice("Columns", rays_level_, resolution_labels())
      .keys(Key::LeftBracket, Key::RightBracket)
      .on_change([this]() { rebuild_vscreen(); });
  controls().choice("Rows", rows_level_, resolution_labels()).keys(Key::Minus, Key::Equals).on_change([this]() {
    rebuild_vscreen();
  });
  controls().toggle("Map", show_map_).keys(Key::M);
  controls()
      .toggle("Map turns with the view", map_player_oriented_)
      .keys(Key::O)
      .when([this]() { return show_map_; })
      .on_change([this]() { level_->map_renderer.set_player_oriented(map_player_oriented_); });
  controls().toggle("Walk through walls", noclip_).keys(Key::N).on_change([this]() {
    level_->player.set_noclip(noclip_);
  });
  if (maps_.size() > 1u) {
    auto names = std::vector<std::string>{};
    for (auto index = std::size_t{1}; index <= maps_.size(); ++index) {
      names.push_back(std::to_string(index));
    }
    controls().choice("Level", map_index_, std::move(names)).keys(Key::Comma, Key::Period).on_change([this]() {
      enter_level();
    });
  }

  enter_level();
}

void RaycasterScene::teardown() {
  level_.reset();
  vscreen_tex_.reset();
}

void RaycasterScene::enter_level() {
  level_ = std::make_unique<Level>(*maps_[static_cast<std::size_t>(map_index_)], fov_in_degrees_);
  level_->player.set_noclip(noclip_);
  level_->map_renderer.set_renderer(renderer());
  level_->map_renderer.set_player_oriented(map_player_oriented_);
  if (width() > 0 && height() > 0) {
    resized(width(), height());
  }
}

void RaycasterScene::resized(const int width, const int height) {
  level_->map_renderer.resize(width, height);
  rebuild_vscreen();
}

int RaycasterScene::base_width() const { return std::max(1, static_cast<int>(width() / pixel_density())); }

int RaycasterScene::base_height() const { return std::max(1, static_cast<int>(height() / pixel_density())); }

void RaycasterScene::rebuild_vscreen() {
  vscreen_width_ = scaled(base_width(), rays_level_);
  vscreen_height_ = scaled(base_height(), rows_level_);
  level_->raycaster.set_num_rays(vscreen_width_);
  pixel_buf_.assign(static_cast<std::size_t>(vscreen_width_) * static_cast<std::size_t>(vscreen_height_), 0u);
  auto *tex =
      SDL_CreateTexture(sdl_r_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, vscreen_width_, vscreen_height_);
  if (!tex) {
    throw std::runtime_error(std::string("SDL_CreateTexture failed: ") + SDL_GetError());
  }
  SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
  vscreen_tex_.reset(tex);
}

void RaycasterScene::input(const gp::misc::Event &event) {
  walk_.handle(event, {static_cast<float>(base_width()), static_cast<float>(base_height())});
}

void RaycasterScene::update(const float seconds) {
  const auto axes = walk_.axes(*keyboard_state());
  level_->player.walk(seconds, axes.forward, axes.strafe, axes.turn, walk_.take_turn());
  level_->raycaster.cast_rays();
}

void RaycasterScene::draw() {
  r().set_color(0, 0, 0);
  r().clear();
  draw_virtual_screen();
  if (show_map_) {
    level_->map_renderer.redraw();
  }
}

void RaycasterScene::draw_virtual_screen() {
  constexpr auto num_steps = 8;
  constexpr auto max_proximity_shadow = 0.75f;
  constexpr auto step_size = max_proximity_shadow / num_steps;
  constexpr auto texture_size = 64;

  const auto vw = vscreen_width_;
  const auto vh = vscreen_height_;
  // The walls are measured in window pixels and sampled at the centre of every row of the picture.
  const auto screen_height = static_cast<float>(height());
  const auto row_height = screen_height / static_cast<float>(vh);

  for (auto vy = 0; vy < vh; ++vy) {
    std::fill_n(pixel_buf_.begin() + static_cast<std::ptrdiff_t>(vy) * vw,
                vw,
                vy < vh / 2 ? ceiling_color : floor_color);
  }

  const auto &rays = level_->raycaster.rays();
  const auto &textures = vswap_file_->walls();
  const auto columns = std::min(vw, static_cast<int>(rays.size()));
  for (auto column = 0; column < columns; ++column) {
    const auto &ray = rays[static_cast<std::size_t>(column)];
    if (ray.wall == Map::Walls::nothing) {
      continue;
    }

    const auto height_mult = ray.dist > 0.0f ? 1.0f / ray.dist : 1.0f;
    const auto wall_height = height_mult * screen_height;
    const auto wall_top = (screen_height - wall_height) / 2.0f;
    const auto wall_bottom = wall_top + wall_height;
    // The rows whose centres are on the wall.
    const auto first_row = std::max(0, static_cast<int>(std::ceil(wall_top / row_height - 0.5f)));
    const auto last_row = std::min(vh - 1, static_cast<int>(std::ceil(wall_bottom / row_height - 0.5f)) - 1);
    if (first_row > last_row) {
      continue;
    }

    // Walls get darker with the distance, in a few visible steps.
    auto brightness = 1.0f;
    if (show_proximity_shading_) {
      const auto raw = 1.0f - std::min(max_proximity_shadow, height_mult);
      brightness = static_cast<float>(static_cast<int>(raw / step_size)) * step_size;
    }
    const auto shade = static_cast<std::uint32_t>(std::round(brightness * 255.0f));
    auto *pixel = pixel_buf_.data() + static_cast<std::size_t>(first_row) * static_cast<std::size_t>(vw) + column;

    if (show_textures_) {
      // VSWAP stores the wall textures in pairs: the first for the faces looking north and south, the second,
      // darker one for the faces looking east and west.
      const auto side = show_orientation_shading_ && ray.x_facing ? 1u : 0u;
      const auto texture_index = (static_cast<std::size_t>(ray.wall) - 1u) * 2u + side;
      if (texture_index >= textures.size()) {
        const auto grey = rgb(shade, shade, shade);
        for (auto row = first_row; row <= last_row; ++row, pixel += vw) {
          *pixel = grey;
        }
        continue;
      }
      const auto &texture = textures[texture_index];
      const auto texture_column = std::clamp(static_cast<int>(ray.tex_u * texture_size), 0, texture_size - 1);
      for (auto row = first_row; row <= last_row; ++row, pixel += vw) {
        const auto along = ((static_cast<float>(row) + 0.5f) * row_height - wall_top) / wall_height;
        const auto texture_row = std::clamp(static_cast<int>(along * texture_size), 0, texture_size - 1);
        const auto &texel = texture[static_cast<std::size_t>(texture_row * texture_size + texture_column)];
        *pixel = rgb(texel.r * shade / 255u, texel.g * shade / 255u, texel.b * shade / 255u);
      }
    } else {
      const auto base_color = MapUtils::wall_color(ray.wall);
      const auto shadow =
          brightness * (show_orientation_shading_ && ray.x_facing ? MapUtils::orientation_shadow_factor : 1.0f);
      const auto color = rgb(static_cast<std::uint32_t>(std::round(static_cast<float>(base_color.r) * shadow)),
                             static_cast<std::uint32_t>(std::round(static_cast<float>(base_color.g) * shadow)),
                             static_cast<std::uint32_t>(std::round(static_cast<float>(base_color.b) * shadow)));
      for (auto row = first_row; row <= last_row; ++row, pixel += vw) {
        *pixel = color;
      }
    }
  }

  void *tex_pixels = nullptr;
  auto pitch = 0;
  if (!SDL_LockTexture(vscreen_tex_.get(), nullptr, &tex_pixels, &pitch)) {
    return;
  }
  for (auto y = 0; y < vh; ++y) {
    std::copy_n(pixel_buf_.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(vw),
                vw,
                reinterpret_cast<std::uint32_t *>(static_cast<std::uint8_t *>(tex_pixels) + y * pitch));
  }
  SDL_UnlockTexture(vscreen_tex_.get());
  SDL_RenderTexture(sdl_r_, vscreen_tex_.get(), nullptr, nullptr);
}
} // namespace wolf

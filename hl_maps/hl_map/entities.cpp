#include "entities.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>

namespace hl_map {
namespace {
bool starts_with(const std::string &text, const std::string_view prefix) { return text.starts_with(prefix); }

std::string upper(std::string text) {
  for (auto &c : text) {
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  }
  return text;
}

glm::vec3 hsv(const float h, const float s, const float v) {
  const auto f = [&](const float n) {
    const auto k = std::fmod(n + h * 6.0f, 6.0f);
    return v - v * s * std::max(0.0f, std::min({k, 4.0f - k, 1.0f}));
  };
  return {f(5.0f), f(3.0f), f(1.0f)};
}
} // namespace

Category category_of(const std::string &c) {
  if (c == "worldspawn" || c == "func_wall" || c == "func_illusionary" || c == "func_wall_toggle") {
    return Category::World;
  }
  if (starts_with(c, "func_door") || c == "func_plat" || c == "func_train" || c == "func_rotating" ||
      c == "momentary_door") {
    return Category::Door;
  }
  if (c == "func_button" || c == "func_rot_button" || c == "momentary_rot_button" || c == "func_healthcharger" ||
      c == "func_recharge") {
    return Category::Button;
  }
  if (starts_with(c, "trigger_")) {
    return Category::Trigger;
  }
  if (c == "func_ladder") {
    return Category::Ladder;
  }
  if (c == "func_breakable" || c == "func_pushable") {
    return Category::Breakable;
  }
  if (starts_with(c, "monster_")) {
    return Category::Monster;
  }
  if (starts_with(c, "weapon") || starts_with(c, "ammo_") || starts_with(c, "item_")) {
    return Category::Pickup;
  }
  if (starts_with(c, "light")) {
    return Category::Light;
  }
  if (starts_with(c, "info_player")) {
    return Category::PlayerStart;
  }
  if (starts_with(c, "path_")) {
    return Category::Path;
  }
  return Category::Logic;
}

glm::vec3 color_of(const Category category) {
  switch (category) {
  case Category::World:
    return {0.7f, 0.7f, 0.7f};
  case Category::Door:
    return {0.3f, 0.55f, 1.0f};
  case Category::Button:
    return {0.2f, 0.95f, 0.9f};
  case Category::Trigger:
    return {1.0f, 0.55f, 0.1f};
  case Category::Ladder:
    return {0.75f, 0.5f, 0.25f};
  case Category::Breakable:
    return {0.8f, 0.4f, 1.0f};
  case Category::Monster:
    return {1.0f, 0.25f, 0.25f};
  case Category::Pickup:
    return {1.0f, 0.9f, 0.2f};
  case Category::Light:
    return {1.0f, 1.0f, 0.8f};
  case Category::PlayerStart:
    return {0.3f, 1.0f, 0.35f};
  case Category::Path:
    return {0.3f, 0.9f, 1.0f};
  case Category::Logic:
    return {0.95f, 0.95f, 0.95f};
  }
  return {1.0f, 1.0f, 1.0f};
}

std::string describe_class(const std::string &c) {
  static const auto descriptions = std::map<std::string, std::string, std::less<>>{
      {"worldspawn", "the level itself"},
      {"func_wall", "a wall that can be switched or tinted"},
      {"func_illusionary", "a wall you can walk through"},
      {"func_door", "a sliding door"},
      {"func_door_rotating", "a door on hinges"},
      {"func_button", "a button: fires its target when pressed"},
      {"func_rot_button", "a turning button"},
      {"func_ladder", "a ladder volume"},
      {"func_breakable", "glass or crates that break"},
      {"func_pushable", "a crate the player can push"},
      {"func_healthcharger", "a wall health charger"},
      {"func_rotating", "a spinning part, a fan"},
      {"trigger_once", "fires its target once, when the player walks in"},
      {"trigger_multiple", "fires its target every time the player walks in"},
      {"trigger_cdaudio", "plays a CD track when the player walks in"},
      {"trigger_changelevel", "loads the next level"},
      {"trigger_auto", "fires when the level starts"},
      {"trigger_relay", "passes a signal on"},
      {"multi_manager", "fires several targets, each after a delay"},
      {"scripted_sequence", "makes a character walk somewhere and act"},
      {"ambient_generic", "a sound"},
      {"monster_barney", "a security guard, friendly"},
      {"monster_scientist", "a scientist, friendly"},
      {"monster_human_grunt", "a soldier, hostile"},
      {"monster_recruit", "a recruit"},
      {"info_player_start", "where the player starts"},
      {"path_corner", "a point on the path of a moving object"},
      {"light", "a light source"},
  };
  if (const auto it = descriptions.find(c); it != descriptions.end()) {
    return it->second;
  }
  if (starts_with(c, "weapon")) {
    return "a weapon to pick up";
  }
  if (starts_with(c, "ammo_")) {
    return "ammunition";
  }
  if (starts_with(c, "item_")) {
    return "an item to pick up";
  }
  if (starts_with(c, "monster_")) {
    return "a character";
  }
  return {};
}

glm::vec3 marker_size(const Category category) {
  switch (category) {
  case Category::Monster:
  case Category::PlayerStart:
    return {32.0f, 32.0f, 72.0f};
  case Category::Pickup:
    return {16.0f, 16.0f, 16.0f};
  case Category::Light:
    return {8.0f, 8.0f, 8.0f};
  default:
    return {12.0f, 12.0f, 12.0f};
  }
}

glm::vec3 texture_color(const std::string &texture) {
  const auto name = upper(texture);
  // FNV-1a, for a stable small variation of the colour per texture.
  auto hash = std::uint32_t{2166136261u};
  for (const auto c : name) {
    hash = (hash ^ static_cast<std::uint8_t>(c)) * 16777619u;
  }
  const auto jitter = static_cast<float>(hash % 1000u) / 1000.0f;
  const auto jitter2 = static_cast<float>((hash / 1000u) % 1000u) / 1000.0f;
  struct Hint {
    const char *word;
    float hue;
    float saturation;
  };
  static constexpr Hint hints[] = {
      {"WATER", 0.57f, 0.55f},
      {"GRASS", 0.28f, 0.45f},
      {"GRS", 0.28f, 0.45f},
      {"WOOD", 0.08f, 0.45f},
      {"CRATE", 0.09f, 0.4f},
      {"DIRT", 0.07f, 0.35f},
      {"SAND", 0.11f, 0.3f},
      {"BRICK", 0.03f, 0.4f},
      {"ROCK", 0.08f, 0.15f},
      {"METAL", 0.6f, 0.1f},
      {"LIGHT", 0.14f, 0.2f},
      {"LAB", 0.55f, 0.08f},
      {"GLASS", 0.52f, 0.3f},
      {"RED", 0.0f, 0.5f},
      {"BLUE", 0.62f, 0.45f},
      {"GREEN", 0.33f, 0.4f},
  };
  for (const auto &hint : hints) {
    if (name.find(hint.word) != std::string::npos) {
      return hsv(hint.hue + (jitter - 0.5f) * 0.03f, hint.saturation, 0.55f + jitter2 * 0.25f);
    }
  }
  // Anything else: a muted colour of its own, like the grey and beige of the game.
  return hsv(jitter, 0.08f + jitter2 * 0.12f, 0.5f + jitter2 * 0.25f);
}

bool texture_is_hidden(const std::string &texture) {
  const auto name = upper(texture);
  return name == "CLIP" || name == "ORIGIN" || name == "NULL" || name == "HINT" || name == "SKIP" ||
         name == "BEVEL";
}

bool texture_is_sky(const std::string &texture) { return upper(texture) == "SKY"; }

std::vector<std::pair<std::size_t, std::size_t>> links(const MapFile &map) {
  auto by_name = std::multimap<std::string, std::size_t>{};
  for (std::size_t i = 0; i < map.entities.size(); ++i) {
    const auto &name = map.entities[i].get("targetname");
    if (!name.empty()) {
      by_name.emplace(name, i);
    }
  }
  auto result = std::set<std::pair<std::size_t, std::size_t>>{};
  for (std::size_t i = 0; i < map.entities.size(); ++i) {
    const auto &entity = map.entities[i];
    auto targets = std::vector<std::string>{entity.get("target"), entity.get("killtarget")};
    if (entity.class_name() == "multi_manager") {
      for (const auto &[key, value] : entity.properties) {
        if (key != "classname" && key != "targetname" && key != "origin" && key != "spawnflags") {
          // Keys may carry a "#2" suffix to fire the same target twice.
          targets.push_back(key.substr(0, key.find('#')));
        }
      }
    }
    for (const auto &target : targets) {
      if (target.empty()) {
        continue;
      }
      const auto [first, last] = by_name.equal_range(target);
      for (auto it = first; it != last; ++it) {
        if (it->second != i) {
          result.emplace(i, it->second);
        }
      }
    }
  }
  return {result.begin(), result.end()};
}

std::string label_of(const Entity &entity) {
  auto label = entity.class_name();
  if (const auto &name = entity.get("targetname"); !name.empty()) {
    label += " \"" + name + "\"";
  }
  if (const auto &target = entity.get("target"); !target.empty()) {
    label += " -> " + target;
  }
  return label;
}
} // namespace hl_map

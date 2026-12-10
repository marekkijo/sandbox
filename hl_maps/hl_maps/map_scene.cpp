#include "map_scene.hpp"

#include <hl_map/brush.hpp>
#include <hl_map/entities.hpp>

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>
#include <gp/utils/utils.hpp>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace hl_maps {
namespace {
using demo::Key;
using hl_map::Category;

constexpr auto tap_travel = 6.0f;   // points a press may move and still be a tap
constexpr auto near_plane = 4.0f;   // map units
constexpr auto far_plane = 30000.0f;
constexpr auto field_of_view = 60.0f;

struct MapInfo {
  const char *file;
  const char *title;
};

// Titles say what is in each map; the years are those of the files.
constexpr MapInfo map_infos[] = {
    {"new1.map", "Buttons and doors on hinges (2002)"},
    {"rakieta.map", "Rakieta: the rocket silo (2002)"},
    {"newmap.map", "The big one: 1600 brushes, 256 lights (2002)"},
    {"newmap1.map", "Every weapon, a scientist and a script (2002)"},
    {"tommap01.map", "Two armies behind doors (2003)"},
    {"newmap2.map", "Guards against soldiers (2003)"},
    {"school02.map", "School (2003)"},
    {"n1.map", "Crossbow range (2002)"},
    {"knife.map", "The first room (2002)"},
};

// Quake and Half-Life have Z up; the view has Y up.
glm::vec3 to_view(const glm::vec3 &p) { return {p.x, p.z, -p.y}; }

constexpr auto mesh_vertex_shader = R"glsl(
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 color;
layout(location = 3) in float layer;
layout(location = 4) in float entity;

uniform mat4 view_projection;
uniform vec4 visible_a; // layers 0..3
uniform float visible_b; // layer 4
uniform float selected;

out vec3 v_position;
out vec3 v_normal;
out vec4 v_color;
out float v_sky;
out float v_selected;

float shown(float l) {
  if (l < 0.5) return visible_a.x; // the sky is part of the world
  if (l < 1.5) return visible_a.y;
  if (l < 2.5) return visible_a.z;
  if (l < 3.5) return visible_a.w;
  return visible_b;
}

void main() {
  v_selected = abs(entity - selected) < 0.5 ? 1.0 : 0.0;
  float l = max(layer, 0.0);
  if (shown(l) < 0.5 && v_selected < 0.5) {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0); // outside the view: the triangle is dropped
    return;
  }
  v_position = position;
  v_normal = normal;
  v_color = color;
  v_sky = layer < 0.0 ? 1.0 : 0.0;
  gl_Position = view_projection * vec4(position, 1.0);
}
)glsl";

constexpr auto mesh_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec3 camera;
uniform float grid;
uniform float pulse;
uniform float cut;

in vec3 v_position;
in vec3 v_normal;
in vec4 v_color;
in float v_sky;
in float v_selected;

out vec4 frag_color;

void main() {
  if (v_position.y > cut && v_selected < 0.5) {
    discard; // the level is cut open from above, so that the rooms can be seen
  }
  if (v_sky > 0.5) {
    frag_color = vec4(v_color.rgb, 1.0);
    return;
  }
  vec3 n = normalize(v_normal);
  vec3 light = normalize(vec3(0.35, 0.85, 0.4));
  float lit = 0.45 + 0.4 * max(dot(n, light), 0.0) + 0.15 * abs(n.x);
  vec3 c = v_color.rgb * lit;

  // Lines every 64 units, as on the grid of the editor, fading with distance.
  if (grid > 0.5) {
    vec3 cell = v_position / 64.0;
    vec3 w = fwidth(cell);
    vec3 d = abs(fract(cell - 0.5) - 0.5) / max(w, vec3(1e-4));
    vec3 a = abs(n);
    float line = 1e3;
    if (a.x < 0.9) line = min(line, d.x);
    if (a.y < 0.9) line = min(line, d.y);
    if (a.z < 0.9) line = min(line, d.z);
    float fade = clamp(1.0 - length(camera - v_position) / 6000.0, 0.0, 1.0);
    c = mix(c, c * 0.62, (1.0 - clamp(line, 0.0, 1.0)) * fade);
  }

  // Fog, so that the far end of a big level reads as far.
  float fog = clamp(length(camera - v_position) / 12000.0, 0.0, 0.6);
  c = mix(c, vec3(0.05, 0.06, 0.09), fog);

  float alpha = v_color.a;
  if (v_selected > 0.5) {
    c = mix(c, vec3(1.0, 1.0, 1.0), 0.25 + 0.25 * pulse);
    alpha = max(alpha, 0.55);
  }
  frag_color = vec4(c, alpha);
}
)glsl";

constexpr auto line_vertex_shader = R"glsl(
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 color;

uniform mat4 view_projection;

out vec4 v_color;

void main() {
  v_color = color;
  gl_Position = view_projection * vec4(position, 1.0);
}
)glsl";

constexpr auto line_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform float alpha;

in vec4 v_color;

out vec4 frag_color;

void main() { frag_color = vec4(v_color.rgb, v_color.a * alpha); }
)glsl";

glm::vec3 light_color(const hl_map::Entity &entity) {
  auto stream = std::istringstream{entity.get("_light")};
  auto c = glm::vec3{255.0f};
  if (!(stream >> c.r >> c.g >> c.b)) {
    return {1.0f, 1.0f, 0.85f};
  }
  return glm::clamp(c / 255.0f, 0.0f, 1.0f);
}

// A box from min to max, two triangles per side, normals out.
void add_box(std::vector<MapScene::Vertex> &out,
             const glm::vec3 &min,
             const glm::vec3 &max,
             const glm::vec4 &color,
             const float layer,
             const float entity) {
  const glm::vec3 c[8] = {{min.x, min.y, min.z},
                          {max.x, min.y, min.z},
                          {max.x, max.y, min.z},
                          {min.x, max.y, min.z},
                          {min.x, min.y, max.z},
                          {max.x, min.y, max.z},
                          {max.x, max.y, max.z},
                          {min.x, max.y, max.z}};
  struct Side {
    int a, b, c, d;
    glm::vec3 normal;
  };
  static constexpr Side sides[6] = {{0, 3, 2, 1, {0, 0, -1}},
                                    {4, 5, 6, 7, {0, 0, 1}},
                                    {0, 1, 5, 4, {0, -1, 0}},
                                    {2, 3, 7, 6, {0, 1, 0}},
                                    {1, 2, 6, 5, {1, 0, 0}},
                                    {0, 4, 7, 3, {-1, 0, 0}}};
  for (const auto &s : sides) {
    for (const auto k : {s.a, s.b, s.c, s.a, s.c, s.d}) {
      out.push_back({c[k], s.normal, color, layer, entity});
    }
  }
}

void add_polygon(std::vector<MapScene::Vertex> &out,
                 const hl_map::Polygon &polygon,
                 const glm::vec4 &color,
                 const float layer,
                 const float entity) {
  const auto normal = to_view(polygon.normal);
  for (std::size_t i = 1; i + 1 < polygon.corners.size(); ++i) {
    for (const auto k : {std::size_t{0}, i, i + 1}) {
      out.push_back({to_view(polygon.corners[k]), normal, color, layer, entity});
    }
  }
}
} // namespace


void MapScene::Mesh::set(const std::vector<Vertex> &data) {
  count = static_cast<GLsizei>(data.size());
  vao.bind();
  vertices.bind();
  vertices.set_data(static_cast<GLsizeiptr>(data.size() * sizeof(Vertex)), data.data(), GL_STATIC_DRAW);
  const auto stride = static_cast<GLsizei>(sizeof(Vertex));
  const auto at = [](const std::size_t offset) { return reinterpret_cast<const void *>(offset); }; // NOLINT
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, at(offsetof(Vertex, position)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, at(offsetof(Vertex, normal)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, at(offsetof(Vertex, color)));
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, at(offsetof(Vertex, layer)));
  glEnableVertexAttribArray(4);
  glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, stride, at(offsetof(Vertex, entity)));
  gp::gl::VertexArrayObject::unbind();
}

void MapScene::Mesh::draw() const {
  if (count == 0) {
    return;
  }
  vao.bind();
  glDrawArrays(GL_TRIANGLES, 0, count);
}

MapScene::MapScene()
    : Scene{"Half-Life maps"} {
  gp::utils::set_working_directory();
  auto titles = std::vector<std::string>{};
  for (const auto &info : map_infos) {
    auto loaded = LoadedMap{};
    loaded.file = info.file;
    loaded.title = info.title;
    try {
      loaded.map = hl_map::load(std::string{"data/maps/"} + info.file);
    } catch (const std::exception &error) {
      std::fprintf(stderr, "%s\n", error.what());
      continue;
    }
    const auto &entities = loaded.map.entities;
    loaded.min.assign(entities.size(), glm::vec3{1e30f});
    loaded.max.assign(entities.size(), glm::vec3{-1e30f});
    for (std::size_t i = 0; i < entities.size(); ++i) {
      const auto &entity = entities[i];
      const auto category = hl_map::category_of(entity.class_name());
      auto bounds = hl_map::Bounds{};
      for (const auto &brush : entity.brushes) {
        for (const auto &polygon : hl_map::polygons_of(brush)) {
          for (const auto &corner : polygon.corners) {
            bounds.add(to_view(corner));
          }
        }
      }
      if (bounds.empty()) {
        if (const auto origin = entity.origin()) {
          const auto half = hl_map::marker_size(category) * 0.5f;
          const auto o = to_view(*origin);
          const auto h = glm::vec3{half.x, half.z, half.y};
          bounds.add(o - h);
          bounds.add(o + h);
        }
      }
      if (!bounds.empty()) {
        loaded.min[i] = bounds.min;
        loaded.max[i] = bounds.max;
      }
      if (category == Category::World && entity.class_name() == "worldspawn") {
        loaded.bounds_min = bounds.min;
        loaded.bounds_max = bounds.max;
        continue;
      }
      if (category != Category::Light && !bounds.empty()) {
        loaded.listed.push_back(i);
      }
    }
    titles.push_back(loaded.title);
    maps_.push_back(std::move(loaded));
  }

  auto &c = controls();
  c.choice("Map", map_index_, titles).keys(Key::M).on_change([this]() { load_map(); });
  for (std::size_t m = 0; m < maps_.size(); ++m) {
    auto options = std::vector<std::string>{"Whole map"};
    for (const auto index : maps_[m].listed) {
      const auto &entity = maps_[m].map.entities[index];
      auto label = hl_map::label_of(entity);
      if (const auto what = hl_map::describe_class(entity.class_name()); !what.empty()) {
        label += ": " + what;
      }
      options.push_back(label);
    }
    c.choice("Entity", maps_[m].selected, options)
        .keys(Key::B, Key::N)
        .when([this, m]() { return map_index_ == static_cast<int>(m); })
        .on_change([this]() { select_listed(); });
  }
  c.choice("Camera", camera_mode_, {"Orbit", "Fly"}).keys(Key::C).on_change([this]() {
    if (camera_mode_ == 1) {
      fly_to_start();
    }
  });
  c.range("Fly speed", fly_speed_, 100.0f, 1500.0f).keys(Key::Minus, Key::Equals).when([this]() {
    return camera_mode_ == 1;
  });
  c.range("Cut from above", cut_, 0.0f, 100.0f).keys(Key::Comma, Key::Period);
  c.toggle("Level", show_[World]).keys(Key::Number1);
  c.toggle("Doors, buttons, walls", show_[BrushEntities]).keys(Key::Number2);
  c.toggle("Triggers and ladders", show_[Triggers]).keys(Key::Number3);
  c.toggle("Characters and items", show_[PointEntities]).keys(Key::Number4);
  c.toggle("Lights", show_[Lights]).keys(Key::Number5);
  c.toggle("What fires what", show_links_).keys(Key::L);
  c.toggle("Grid", show_grid_).keys(Key::G);
  c.action("Whole map", [this]() {
     maps_[static_cast<std::size_t>(map_index_)].selected = 0;
     camera_mode_ = 0;
     overview();
   }).keys(Key::R);
  c.pointer(demo::PointerInput::Drag, "Turn (orbit) / look (fly)");
  c.pointer(demo::PointerInput::DragSecondary, "Move sideways");
  c.pointer(demo::PointerInput::Zoom, "Closer / further");
  c.pointer(demo::PointerInput::Tap, "Pick an entity");
  c.pointer(demo::PointerInput::Walk, "Fly");
  c.keys_help({Key::Q, Key::E}, "Down / up (fly)");
}

MapScene::~MapScene() = default;

void MapScene::setup() {
  program_ = gp::gl::create_shader_program_from_source(mesh_vertex_shader, mesh_fragment_shader);
  line_program_ = gp::gl::create_shader_program_from_source(line_vertex_shader, line_fragment_shader);
  solid_ = std::make_unique<Mesh>();
  translucent_ = std::make_unique<Mesh>();
  links_ = std::make_unique<Mesh>();
  glClearColor(0.05f, 0.06f, 0.09f, 1.0f);
  load_map();
}

void MapScene::teardown() {
  links_.reset();
  translucent_.reset();
  solid_.reset();
  line_program_.reset();
  program_.reset();
}

void MapScene::resized(const int width, const int height) {
  width_ = std::max(width, 1);
  height_ = std::max(height, 1);
}

void MapScene::load_map() {
  if (maps_.empty()) {
    return;
  }
  map_index_ = std::clamp(map_index_, 0, static_cast<int>(maps_.size()) - 1);
  auto &loaded = maps_[static_cast<std::size_t>(map_index_)];
  const auto &entities = loaded.map.entities;
  auto solid = std::vector<Vertex>{};
  auto translucent = std::vector<Vertex>{};
  constexpr auto sky = glm::vec4{0.42f, 0.58f, 0.85f, 1.0f};

  for (std::size_t i = 0; i < entities.size(); ++i) {
    const auto &entity = entities[i];
    const auto entity_index = static_cast<float>(i);
    const auto category = hl_map::category_of(entity.class_name());
    const auto is_world = entity.class_name() == "worldspawn";
    for (const auto &brush : entity.brushes) {
      for (const auto &polygon : hl_map::polygons_of(brush)) {
        const auto &texture = polygon.texture;
        if (hl_map::texture_is_hidden(texture)) {
          continue;
        }
        if (hl_map::texture_is_sky(texture)) {
          add_polygon(solid, polygon, sky, -1.0f, entity_index);
          continue;
        }
        const auto water = !texture.empty() && (texture[0] == '!' || texture.find("WATER") != std::string::npos);
        if (is_world || entity.class_name() == "func_wall" || entity.class_name() == "func_illusionary") {
          const auto color = glm::vec4{hl_map::texture_color(texture), water ? 0.55f : 1.0f};
          add_polygon(water ? translucent : solid,
                      polygon,
                      color,
                      static_cast<float>(is_world ? World : BrushEntities),
                      entity_index);
        } else if (category == Category::Trigger || category == Category::Ladder) {
          add_polygon(translucent, polygon, glm::vec4{hl_map::color_of(category), 0.35f}, Triggers, entity_index);
        } else {
          // Doors, buttons and the rest: the texture colour tinted by the kind of entity.
          const auto tint = hl_map::color_of(category);
          const auto color = glm::mix(hl_map::texture_color(texture), tint, 0.6f);
          add_polygon(solid, polygon, glm::vec4{color, 1.0f}, BrushEntities, entity_index);
        }
      }
    }
    if (entity.brushes.empty() && !is_world && loaded.min[i].x <= loaded.max[i].x) {
      const auto light = category == Category::Light;
      const auto color = light ? light_color(entity) : hl_map::color_of(category);
      add_box(solid,
              loaded.min[i],
              loaded.max[i],
              glm::vec4{color, 1.0f},
              static_cast<float>(light ? Lights : PointEntities),
              entity_index);
    }
  }

  auto lines = std::vector<Vertex>{};
  for (const auto &[from, to] : hl_map::links(loaded.map)) {
    const auto a = (loaded.min[from] + loaded.max[from]) * 0.5f;
    const auto b = (loaded.min[to] + loaded.max[to]) * 0.5f;
    if (loaded.min[from].x > loaded.max[from].x || loaded.min[to].x > loaded.max[to].x) {
      continue;
    }
    lines.push_back({a, {}, {1.0f, 0.95f, 0.3f, 1.0f}, 0.0f, 0.0f});
    lines.push_back({b, {}, {1.0f, 0.4f, 0.2f, 1.0f}, 0.0f, 0.0f});
  }

  solid_->set(solid);
  translucent_->set(translucent);
  links_->set(lines);
  camera_mode_ = 0;
  if (loaded.selected != 0) {
    select_listed();
  } else {
    overview();
  }
  eased_target_ = target_;
  eased_distance_ = distance_;
}

void MapScene::overview() {
  const auto &loaded = maps_[static_cast<std::size_t>(map_index_)];
  target_ = (loaded.bounds_min + loaded.bounds_max) * 0.5f;
  const auto size = loaded.bounds_max - loaded.bounds_min;
  distance_ = std::max(glm::length(size) * 0.8f, 300.0f);
  pitch_ = 35.0f;
}

void MapScene::select_listed() {
  const auto &loaded = maps_[static_cast<std::size_t>(map_index_)];
  const auto entity = selected_entity();
  if (entity < 0) {
    overview();
    return;
  }
  const auto i = static_cast<std::size_t>(entity);
  target_ = (loaded.min[i] + loaded.max[i]) * 0.5f;
  distance_ = std::clamp(glm::length(loaded.max[i] - loaded.min[i]) * 2.5f, 400.0f, 2500.0f);
  camera_mode_ = 0;
}

int MapScene::selected_entity() const {
  if (maps_.empty()) {
    return -1;
  }
  const auto &loaded = maps_[static_cast<std::size_t>(map_index_)];
  if (loaded.selected <= 0 || loaded.selected > static_cast<int>(loaded.listed.size())) {
    return -1;
  }
  return static_cast<int>(loaded.listed[static_cast<std::size_t>(loaded.selected - 1)]);
}

void MapScene::fly_to_start() {
  const auto &loaded = maps_[static_cast<std::size_t>(map_index_)];
  eye_ = camera_position();
  fly_yaw_ = yaw_;
  fly_pitch_ = -pitch_;
  for (const auto &entity : loaded.map.entities) {
    if (entity.class_name() == "info_player_start") {
      if (const auto origin = entity.origin()) {
        eye_ = to_view(*origin) + glm::vec3{0.0f, 48.0f, 0.0f}; // above the marker of the start
        // "angle" turns from +X towards +Y in the map, which is -Z in the view.
        const auto angle = std::strtof(entity.get("angle").c_str(), nullptr);
        fly_yaw_ = 90.0f - angle;
        fly_pitch_ = -10.0f;
      }
      break;
    }
  }
}

glm::vec3 MapScene::camera_position() const {
  if (camera_mode_ == 1) {
    return eye_;
  }
  const auto yaw = glm::radians(yaw_);
  const auto pitch = glm::radians(pitch_);
  const auto direction = glm::vec3{std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw)};
  return eased_target_ + direction * eased_distance_;
}

glm::mat4 MapScene::view_matrix() const {
  if (camera_mode_ == 1) {
    const auto yaw = glm::radians(fly_yaw_);
    const auto pitch = glm::radians(fly_pitch_);
    const auto forward =
        glm::vec3{std::cos(pitch) * std::sin(yaw), std::sin(pitch), -std::cos(pitch) * std::cos(yaw)};
    return glm::lookAt(eye_, eye_ + forward, glm::vec3{0.0f, 1.0f, 0.0f});
  }
  return glm::lookAt(camera_position(), eased_target_, glm::vec3{0.0f, 1.0f, 0.0f});
}

glm::mat4 MapScene::projection_matrix() const {
  return glm::perspective(glm::radians(field_of_view),
                          static_cast<float>(width_) / static_cast<float>(height_),
                          near_plane,
                          far_plane);
}

void MapScene::input(const gp::misc::Event &event) {
  walk_.handle(event, glm::vec2{width(), height()} / pixel_density());
}

void MapScene::update(const float seconds) {
  time_ += seconds;
  const auto ease = 1.0f - std::exp(-seconds * 6.0f);
  eased_target_ += (target_ - eased_target_) * ease;
  eased_distance_ += (distance_ - eased_distance_) * ease;

  const auto axes = walk_.axes(*keyboard_state());
  const auto turn = walk_.take_turn();
  if (camera_mode_ != 1) {
    return;
  }
  fly_yaw_ += glm::degrees(turn) + axes.turn * 90.0f * seconds;
  const auto yaw = glm::radians(fly_yaw_);
  const auto pitch = glm::radians(fly_pitch_);
  const auto forward = glm::vec3{std::cos(pitch) * std::sin(yaw), std::sin(pitch), -std::cos(pitch) * std::cos(yaw)};
  const auto right = glm::normalize(glm::cross(forward, glm::vec3{0.0f, 1.0f, 0.0f}));
  auto up = 0.0f;
  const auto &keyboard = *keyboard_state();
  up += keyboard.is_down(Key::E) ? 1.0f : 0.0f;
  up -= keyboard.is_down(Key::Q) ? 1.0f : 0.0f;
  eye_ += (forward * axes.forward + right * axes.strafe + glm::vec3{0.0f, up, 0.0f}) * fly_speed_ * seconds;
}

void MapScene::draw() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  if (maps_.empty()) {
    return;
  }
  const auto view_projection = projection_matrix() * view_matrix();
  const auto camera = camera_position();
  const auto selected = static_cast<float>(selected_entity());
  const auto pulse = 0.5f + 0.5f * std::sin(time_ * 5.0f);
  const auto on = [](const bool value) { return value ? 1.0f : 0.0f; };

  glEnable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  program_->use();
  program_->set_uniform("view_projection", view_projection);
  program_->set_uniform("visible_a",
                        glm::vec4{on(show_[World]), on(show_[BrushEntities]), on(show_[Triggers]), on(show_[PointEntities])});
  program_->set_uniform("visible_b", on(show_[Lights]));
  program_->set_uniform("selected", selected);
  program_->set_uniform("camera", camera);
  program_->set_uniform("grid", on(show_grid_));
  program_->set_uniform("pulse", pulse);
  {
    const auto &loaded = maps_[static_cast<std::size_t>(map_index_)];
    const auto top = loaded.bounds_max.y + 1.0f;
    const auto height = loaded.bounds_max.y - loaded.bounds_min.y;
    program_->set_uniform("cut", camera_mode_ == 1 ? 1e30f : top - height * cut_ / 100.0f);
  }
  glDisable(GL_BLEND);
  solid_->draw();

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);
  translucent_->draw();

  if (show_links_) {
    line_program_->use();
    line_program_->set_uniform("view_projection", view_projection);
    line_program_->set_uniform("alpha", 1.0f);
    links_->vao.bind();
    glDrawArrays(GL_LINES, 0, links_->count);
    // Through walls too, faintly.
    glDisable(GL_DEPTH_TEST);
    line_program_->set_uniform("alpha", 0.3f);
    glDrawArrays(GL_LINES, 0, links_->count);
    glEnable(GL_DEPTH_TEST);
  }
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
  gp::gl::VertexArrayObject::unbind();
}

void MapScene::pointer_pressed(const glm::vec2 &position) {
  press_position_ = position;
  travel_ = 0.0f;
}

void MapScene::pointer_released(const glm::vec2 &position) {
  if (travel_ > tap_travel || maps_.empty()) {
    return;
  }
  // A tap: the nearest entity box along the ray through the point.
  const auto size = glm::vec2{width(), height()} / pixel_density();
  const auto ndc = glm::vec2{position.x / size.x * 2.0f - 1.0f, 1.0f - position.y / size.y * 2.0f};
  const auto inverse = glm::inverse(projection_matrix() * view_matrix());
  auto near_point = inverse * glm::vec4{ndc, -1.0f, 1.0f};
  auto far_point = inverse * glm::vec4{ndc, 1.0f, 1.0f};
  const auto origin = glm::vec3{near_point} / near_point.w;
  const auto direction = glm::normalize(glm::vec3{far_point} / far_point.w - origin);
  auto &loaded = maps_[static_cast<std::size_t>(map_index_)];
  auto best = -1;
  auto best_t = 1e30f;
  for (std::size_t k = 0; k < loaded.listed.size(); ++k) {
    const auto i = loaded.listed[k];
    const auto category = hl_map::category_of(loaded.map.entities[i].class_name());
    const auto layer = category == Category::Trigger || category == Category::Ladder ? Triggers
                       : loaded.map.entities[i].brushes.empty()                    ? PointEntities
                                                                                    : BrushEntities;
    if (!show_[layer]) {
      continue;
    }
    // Slab test.
    const auto inv = 1.0f / direction;
    const auto t0 = (loaded.min[i] - origin) * inv;
    const auto t1 = (loaded.max[i] - origin) * inv;
    const auto t_near = glm::max(glm::min(t0, t1), glm::vec3{-1e30f});
    const auto t_far = glm::min(glm::max(t0, t1), glm::vec3{1e30f});
    const auto enter = std::max({t_near.x, t_near.y, t_near.z});
    const auto exit = std::min({t_far.x, t_far.y, t_far.z});
    if (exit >= std::max(enter, 0.0f) && enter < best_t) {
      best_t = enter;
      best = static_cast<int>(k);
    }
  }
  if (best >= 0) {
    loaded.selected = best + 1;
    select_listed();
  }
}

void MapScene::pointer_dragged(const glm::vec2 &delta) {
  travel_ += glm::length(delta);
  if (camera_mode_ == 1) {
    fly_pitch_ = std::clamp(fly_pitch_ - delta.y * 0.3f, -89.0f, 89.0f);
    return; // turning left and right comes from the walk input
  }
  yaw_ -= delta.x * 0.4f;
  pitch_ = std::clamp(pitch_ + delta.y * 0.4f, -89.0f, 89.0f);
}

void MapScene::pointer_dragged_secondary(const glm::vec2 &delta) {
  travel_ += glm::length(delta);
  const auto view = view_matrix();
  const auto right = glm::vec3{view[0][0], view[1][0], view[2][0]};
  const auto up = glm::vec3{view[0][1], view[1][1], view[2][1]};
  const auto units = (camera_mode_ == 1 ? 300.0f : eased_distance_) / static_cast<float>(height_) * pixel_density() *
                     2.0f * std::tan(glm::radians(field_of_view) * 0.5f);
  const auto move = (-right * delta.x + up * delta.y) * units;
  if (camera_mode_ == 1) {
    eye_ += move;
  } else {
    target_ += move;
    eased_target_ += move;
  }
}

void MapScene::pointer_zoomed(const float factor) {
  if (factor <= 0.0f) {
    return;
  }
  if (camera_mode_ == 1) {
    const auto yaw = glm::radians(fly_yaw_);
    const auto pitch = glm::radians(fly_pitch_);
    const auto forward =
        glm::vec3{std::cos(pitch) * std::sin(yaw), std::sin(pitch), -std::cos(pitch) * std::cos(yaw)};
    eye_ += forward * std::log(factor) * 400.0f;
    return;
  }
  distance_ = std::clamp(distance_ / factor, 40.0f, 20000.0f);
}
} // namespace hl_maps

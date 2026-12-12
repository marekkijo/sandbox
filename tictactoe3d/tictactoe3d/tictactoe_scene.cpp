#include "tictactoe_scene.hpp"

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>

#include <SDL3/SDL.h>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace tictactoe3d {
namespace {
using demo::Key;

// The colors of the original.
constexpr auto brown = glm::vec3{0.52f, 0.27f, 0.04f};
constexpr auto x_color = glm::vec3{0.1f, 0.78f, 0.1f};
constexpr auto o_color = glm::vec3{0.82f, 0.04f, 0.04f};
constexpr auto blue = glm::vec4{0.22f, 0.22f, 1.0f, 1.0f};
constexpr auto boards_background = glm::vec4{0.02f, 0.02f, 0.09f, 1.0f};
constexpr auto board_hover_background = glm::vec4{0.06f, 0.06f, 0.22f, 1.0f};
constexpr auto hint_color = glm::vec4{0.55f, 0.55f, 0.62f, 1.0f};

constexpr auto tap_travel = 6.0f;      // points a press may move and still be a tap
constexpr auto computer_pause = 0.45f; // seconds before the computer moves, so the last mark is seen first
constexpr auto board_gap = 0.35f;      // between the small boards, in boards

enum Font {
  Small,
  Medium,
  Big,
  Status,
  FontCount
};

// The kinds of quads the shape shader draws.
constexpr auto Fill = 0.0f;
constexpr auto Cross = 1.0f;
constexpr auto Ring = 2.0f;
constexpr auto Bar = 3.0f;
constexpr auto Streaks = 4.0f;
constexpr auto Circle = 5.0f;

constexpr auto lit_vertex_shader = R"glsl(
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 model;
uniform mat4 view_projection;

out vec3 world_position;
out vec3 world_normal;

void main() {
  vec4 world = model * vec4(position, 1.0);
  world_position = world.xyz;
  world_normal = mat3(model) * normal;
  gl_Position = view_projection * world;
}
)glsl";

constexpr auto lit_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec3 color;
uniform vec3 camera;
uniform float glow;
uniform float shininess;

in vec3 world_position;
in vec3 world_normal;

out vec4 frag_color;

void main() {
  vec3 n = normalize(world_normal);
  vec3 to_camera = normalize(camera - world_position);
  if (dot(n, to_camera) < 0.0) {
    n = -n;
  }
  vec3 light = normalize(vec3(0.3, 0.8, 0.6));
  float diffuse = max(dot(n, light), 0.0);
  float specular = pow(max(dot(n, normalize(light + to_camera)), 0.0), shininess);
  vec3 c = color * (0.2 + 0.85 * diffuse) + vec3(0.7) * specular;
  frag_color = vec4(c + color * glow, 1.0);
}
)glsl";

constexpr auto flat_vertex_shader = R"glsl(
layout(location = 0) in vec3 position;

uniform mat4 model;
uniform mat4 view_projection;

void main() { gl_Position = view_projection * model * vec4(position, 1.0); }
)glsl";

constexpr auto flat_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec4 color;

out vec4 frag_color;

void main() { frag_color = color; }
)glsl";

// The walls of a lit cell: a mosaic of small tiles, each a little lighter or darker and more or less see-through,
// with clear seams between them, as in the original.
constexpr auto mosaic_vertex_shader = R"glsl(
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 model;
uniform mat4 view_projection;

out vec3 local;
out vec3 local_normal;

void main() {
  local = position;
  local_normal = normal;
  gl_Position = view_projection * model * vec4(position, 1.0);
}
)glsl";

constexpr auto mosaic_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec4 color;
uniform float seed;

in vec3 local;
in vec3 local_normal;

out vec4 frag_color;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

void main() {
  vec3 n = local_normal;
  vec2 uv = abs(n.x) > 0.5 ? local.yz : (abs(n.y) > 0.5 ? local.zx : local.xy);
  float face = dot(n, vec3(1.0, 3.0, 9.0));
  vec2 g = (uv + 0.5) * 6.0;
  vec2 id = floor(g);
  vec2 f = fract(g);
  float h = hash(id + vec2(seed * 7.13 + face * 3.7, seed * 1.91 - face));
  float edge = min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y));
  float tile = smoothstep(0.03, 0.1, edge);
  vec3 rgb = color.rgb * mix(0.55, 1.35, h);
  frag_color = vec4(rgb, color.a * tile * mix(0.45, 1.0, h));
}
)glsl";

// Quads in pixels of the window; each one draws a shape found by its distance in pixels from the center.
constexpr auto shape_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 rect;
layout(location = 2) in vec4 color;
layout(location = 3) in vec2 kind_width;

uniform vec2 viewport;

out vec2 local;
out vec2 half_size;
out vec4 quad_color;
out float quad_width;
flat out int quad_kind;

void main() {
  vec2 pixel = rect.xy + corner * rect.zw;
  gl_Position = vec4(pixel.x / viewport.x * 2.0 - 1.0, 1.0 - pixel.y / viewport.y * 2.0, 0.0, 1.0);
  local = (corner - 0.5) * rect.zw;
  half_size = rect.zw * 0.5;
  quad_color = color;
  quad_kind = int(kind_width.x + 0.5);
  quad_width = kind_width.y;
}
)glsl";

constexpr auto shape_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

in vec2 local;
in vec2 half_size;
in vec4 quad_color;
in float quad_width;
flat in int quad_kind;

out vec4 frag_color;

float segment(vec2 p, vec2 a, vec2 b) {
  vec2 pa = p - a;
  vec2 ba = b - a;
  return length(pa - ba * clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0));
}

float box(vec2 p, vec2 b) {
  vec2 q = abs(p) - b;
  return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0);
}

void main() {
  vec2 p = local;
  float s = min(half_size.x, half_size.y);
  vec3 rgb = quad_color.rgb;
  float d;
  if (quad_kind == 0) {        // filled
    d = -1.0;
  } else if (quad_kind == 1) { // a cross of two rounded bars
    float l = s * 0.62;
    d = min(segment(p, vec2(-l), vec2(l)), segment(p, vec2(-l, l), vec2(l, -l))) - s * quad_width;
  } else if (quad_kind == 2) { // a ring
    d = abs(length(p) - s * 0.66) - s * quad_width;
  } else if (quad_kind == 3) { // a bar with round ends, along the longer side
    vec2 a = half_size.x > half_size.y ? vec2(half_size.x - s, 0.0) : vec2(0.0, half_size.y - s);
    d = segment(p, -a, a) - s;
  } else if (quad_kind == 4) { // the cell under the pointer: dark streaks in a frame, of the player's color
    d = box(p, half_size - 1.0);
    float u = (p.x - p.y) / s;
    float wave = sin(u * 9.0 + 2.5 * sin(p.x / s * 4.0 + p.y / s * 1.7) + 1.3 * sin(p.y / s * 9.0));
    float streak = pow(0.5 + 0.5 * wave, 3.0);
    rgb = quad_color.rgb * mix(0.35, 0.9, streak);
    if (d > -max(1.5, s * 0.025)) {
      rgb = quad_color.rgb * 1.1;
    }
  } else {                     // a thin circle, quad_width pixels wide
    d = abs(length(p) - (s - quad_width)) - quad_width * 0.5;
  }
  float alpha = clamp(0.5 - d, 0.0, 1.0);
  if (alpha <= 0.0) {
    discard;
  }
  frag_color = vec4(rgb, quad_color.a * alpha);
}
)glsl";

constexpr auto text_vertex_shader = R"glsl(
uniform vec4 rect;
uniform vec2 viewport;

out vec2 uv;

void main() {
  vec2 corner = vec2(float(gl_VertexID & 1), float(gl_VertexID >> 1));
  vec2 pixel = rect.xy + corner * rect.zw;
  gl_Position = vec4(pixel.x / viewport.x * 2.0 - 1.0, 1.0 - pixel.y / viewport.y * 2.0, 0.0, 1.0);
  uv = corner;
}
)glsl";

constexpr auto text_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform sampler2D glyphs;
uniform vec4 color;

in vec2 uv;

out vec4 frag_color;

void main() { frag_color = vec4(color.rgb, color.a * texture(glyphs, uv).a); }
)glsl";

float ease_out_back(const float t) {
  constexpr auto s = 1.70158f;
  const auto u = t - 1.0f;
  return u * u * ((s + 1.0f) * u + s) + 1.0f;
}

glm::vec4 rect_of(const float x, const float y, const float width, const float height) { return {x, y, width, height}; }
} // namespace

TicTacToeScene::TicTacToeScene()
    : Scene{"TicTacToe 3D"} {
  camera_.distance = 8.0f;
  camera_.min_distance = 2.0f;
  camera_.max_distance = 25.0f;
  camera_.rotation = {22.0f, -32.0f};

  auto &c = controls();
  c.action("New game", [this]() { new_game(); }).keys(Key::N);
  c.action("Take back", [this]() { undo(); }).keys(Key::U);
  c.action("All boards", [this]() { open_plane_ = -1; }).keys(Key::B).when([this]() { return open_plane_ >= 0; });
  c.choice("Size", size_choice_, {"3 x 3 x 3", "4 x 4 x 4", "5 x 5 x 5"}).keys(Key::S).on_change([this]() {
    new_game();
  });
  c.choice("Players",
           players_,
           {"You (X) against the computer", "The computer against you (O)", "Two players", "Computer against computer"})
      .keys(Key::P)
      .on_change([this]() { new_game(); });
  c.choice("Computer", level_, {"Easy", "Normal", "Hard"}).keys(Key::L).when([this]() { return players_ != 2; });
  c.toggle("No center as the first move", center_rule_)
      .keys(Key::C)
      .when([this]() { return size_choice_ == 0; })
      .on_change([this]() { new_game(); });
  c.toggle("Score panel", show_info_).keys(Key::I).on_change([this]() { layout(); });
  c.action("Reset the score", [this]() { score_ = {}; }).keys(Key::Z);
  c.pointer(demo::PointerInput::Drag, "Turn the cube");
  c.pointer(demo::PointerInput::Zoom, "Zoom");
  c.pointer(demo::PointerInput::Tap, "Open a board, place a mark");
}

TicTacToeScene::~TicTacToeScene() = default;

void TicTacToeScene::setup() {
  if (!TTF_Init()) {
    throw std::runtime_error{"Couldn't initialize TTF: " + std::string{SDL_GetError()}};
  }
  lit_program_ = gp::gl::create_shader_program_from_source(lit_vertex_shader, lit_fragment_shader);
  flat_program_ = gp::gl::create_shader_program_from_source(flat_vertex_shader, flat_fragment_shader);
  shape_program_ = gp::gl::create_shader_program_from_source(shape_vertex_shader, shape_fragment_shader);
  text_program_ = gp::gl::create_shader_program_from_source(text_vertex_shader, text_fragment_shader);
  mosaic_program_ = gp::gl::create_shader_program_from_source(mosaic_vertex_shader, mosaic_fragment_shader);
  torus_ = std::make_unique<Mesh>(make_torus(0.3f, 0.055f));
  capsule_ = std::make_unique<Mesh>(make_capsule(0.8f, 0.06f));
  box_ = std::make_unique<Mesh>(make_box());

  shape_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  shape_corners_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  shape_quads_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  constexpr auto corners = std::array<float, 8>{0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
  shape_vao_->bind();
  shape_corners_->bind();
  shape_corners_->set_data(sizeof(corners), corners.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  shape_quads_->bind();
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Quad), nullptr);
  glVertexAttribDivisor(1, 1);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2,
                        4,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Quad),
                        reinterpret_cast<const void *>(offsetof(Quad, color))); // NOLINT
  glVertexAttribDivisor(2, 1);
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3,
                        2,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Quad),
                        reinterpret_cast<const void *>(offsetof(Quad, kind))); // NOLINT
  glVertexAttribDivisor(3, 1);
  gp::gl::VertexArrayObject::unbind();
  text_vao_ = std::make_unique<gp::gl::VertexArrayObject>();

  new_game();
}

void TicTacToeScene::teardown() {
  labels_.clear();
  fonts_.clear();
  font_sizes_.clear();
  text_vao_.reset();
  shape_quads_.reset();
  shape_corners_.reset();
  shape_vao_.reset();
  box_.reset();
  capsule_.reset();
  torus_.reset();
  rod_.reset();
  mosaic_program_.reset();
  text_program_.reset();
  shape_program_.reset();
  flat_program_.reset();
  lit_program_.reset();
  TTF_Quit();
}

void TicTacToeScene::resized(const int /*width*/, const int /*height*/) { layout(); }

void TicTacToeScene::new_game() {
  game_ = Game{size_choice_ + 3, center_rule_};
  counted_ = false;
  placed_at_.assign(static_cast<std::size_t>(game_.cell_count()), -100.0f);
  hovered_cell_ = -1;
  hovered_plane_ = -1;
  open_plane_ = -1;
  // A new tweener: the animations still running point into the old vectors.
  tweener_ = std::make_unique<tweener::TWEENER>();
  plane_light_.assign(static_cast<std::size_t>(game_.cell_count()), 0.0f);
  cell_light_.assign(static_cast<std::size_t>(game_.cell_count()), 0.0f);
  cell_tint_.assign(static_cast<std::size_t>(game_.cell_count()), glm::vec3{0.0f});
  lit_plane_ = -1;
  lit_cell_ = -1;
  computer_delay_ = computer_pause;
  camera_.distance = 0.8f + 1.15f * static_cast<float>(game_.size());
  make_planes();
  if (lit_program_) {
    // The rods of the grid run across the whole cube and a little out of it.
    rod_ = std::make_unique<Mesh>(make_capsule(static_cast<float>(game_.size()) + 0.3f, 0.09f));
  }
  layout();
}

void TicTacToeScene::make_planes() {
  // Every plane that holds a line: the slices across each of the three axes, then the two diagonal planes along each
  // axis. Three columns, as in the original: one for each axis, and the diagonal planes in the last two rows.
  const auto n = game_.size();
  const auto last = n - 1;
  const auto plane = [&](auto &&cell) {
    auto p = Plane{};
    for (auto row = 0; row < n; ++row) {
      for (auto column = 0; column < n; ++column) {
        p.cells.push_back(cell(row, column));
      }
    }
    return p;
  };
  planes_.clear();
  for (auto slice = 0; slice < n; ++slice) {
    planes_.push_back(plane([&](int row, int column) { return game_.index(column, slice, row); }));
    planes_.push_back(plane([&](int row, int column) { return game_.index(column, row, slice); }));
    planes_.push_back(plane([&](int row, int column) { return game_.index(slice, row, column); }));
  }
  planes_.push_back(plane([&](int row, int column) { return game_.index(column, row, column); }));
  planes_.push_back(plane([&](int row, int column) { return game_.index(column, row, row); }));
  planes_.push_back(plane([&](int row, int column) { return game_.index(row, row, column); }));
  planes_.push_back(plane([&](int row, int column) { return game_.index(column, row, last - column); }));
  planes_.push_back(plane([&](int row, int column) { return game_.index(column, row, last - row); }));
  planes_.push_back(plane([&](int row, int column) { return game_.index(last - row, row, column); }));
}

void TicTacToeScene::undo() {
  if (game_.moves_made() == 0) {
    return;
  }
  // Against the computer, back to the last move of the person.
  game_.undo();
  if ((players_ == 0 || players_ == 1) && game_.moves_made() > 0 && computer_to_move()) {
    game_.undo();
  }
  computer_delay_ = computer_pause;
}

bool TicTacToeScene::computer_to_move() const {
  switch (players_) {
  case 0:
    return game_.turn() == Mark::O;
  case 1:
    return game_.turn() == Mark::X;
  case 2:
    return false;
  default:
    return true;
  }
}

void TicTacToeScene::place(const int cell) {
  if (game_.play(cell)) {
    placed_at_[static_cast<std::size_t>(cell)] = time_;
    computer_delay_ = computer_pause;
  }
}

glm::vec3 TicTacToeScene::hover_color() const {
  if (hovered_cell_ < 0 || !game_.can_play(hovered_cell_) || computer_to_move()) {
    return {0.35f, 0.35f, 0.38f};
  }
  return game_.turn() == Mark::X ? x_color : o_color;
}

void TicTacToeScene::update_highlights() {
  if (lit_cell_ >= 0) {
    // The cell under the pointer follows the player to move, also when it stays under the pointer.
    cell_tint_[static_cast<std::size_t>(lit_cell_)] = hover_color();
  }
  const auto plane = open_plane_ >= 0 ? open_plane_ : hovered_plane_;
  const auto cell = hovered_cell_;
  if (plane == lit_plane_ && cell == lit_cell_) {
    return;
  }
  // What comes grows from nothing, past its size and back (OUT_BACK), while what is left shrinks to nothing.
  // Both take as long: a later one then also ends later, and wins over an earlier one on the same value.
  auto grow = tweener::TWEEN(350, tweener::OUT_BACK);
  auto shrink = tweener::TWEEN(350, tweener::IN_QUAD);
  auto in_old = std::vector<bool>(static_cast<std::size_t>(game_.cell_count()), false);
  auto in_new = in_old;
  if (lit_plane_ >= 0) {
    for (const auto c : planes_[static_cast<std::size_t>(lit_plane_)].cells) {
      in_old[static_cast<std::size_t>(c)] = true;
    }
  }
  if (plane >= 0) {
    for (const auto c : planes_[static_cast<std::size_t>(plane)].cells) {
      in_new[static_cast<std::size_t>(c)] = true;
    }
  }
  for (auto c = std::size_t{}; c < in_new.size(); ++c) {
    if (in_old[c] != in_new[c]) {
      (in_new[c] ? grow : shrink).addParam(&plane_light_[c], in_new[c] ? 1.0f : 0.0f);
    }
  }
  if (cell != lit_cell_) {
    if (lit_cell_ >= 0) {
      shrink.addParam(&cell_light_[static_cast<std::size_t>(lit_cell_)], 0.0f);
    }
    if (cell >= 0) {
      cell_tint_[static_cast<std::size_t>(cell)] = hover_color();
      grow.addParam(&cell_light_[static_cast<std::size_t>(cell)], 1.0f);
    }
  }
  tweener_->addTween(shrink);
  tweener_->addTween(grow);
  lit_plane_ = plane;
  lit_cell_ = cell;
}

void TicTacToeScene::update(const float seconds) {
  time_ += seconds;
  update_highlights();
  tweener_->makeStep();
  count_result();
  if (game_.over() || !computer_to_move()) {
    return;
  }
  computer_delay_ -= seconds;
  if (computer_delay_ > 0.0f) {
    return;
  }
  if (const auto move = computer_.choose(game_, static_cast<Computer::Level>(level_))) {
    place(*move);
  }
  if (players_ == 3) {
    computer_delay_ = 0.8f;
  }
}

void TicTacToeScene::layout() {
  const auto w = static_cast<float>(width());
  const auto h = static_cast<float>(height());
  if (w <= 0.0f || h <= 0.0f) {
    return;
  }
  const auto line = std::max(2.0f, std::round(3.0f * pixel_density()));
  separators_.clear();
  if (h > w) {
    // Portrait: the cube on top, the boards under it.
    cube_rect_ = {0.0f, 0.0f, w, std::round(h * 0.42f)};
    separators_.push_back({0.0f, cube_rect_.height, w, line});
    boards_rect_ = {0.0f, cube_rect_.height + line, w, h - cube_rect_.height - line};
    info_rect_ = {};
  } else {
    // As the original: the boards on the left, the cube and the score on the right, between blue lines.
    const auto left = std::round(w * 0.59f);
    boards_rect_ = {0.0f, 0.0f, left, h};
    separators_.push_back({left, 0.0f, line, h});
    const auto right = Rect{left + line, 0.0f, w - left - line, h};
    if (show_info_) {
      cube_rect_ = {right.x, 0.0f, right.width, std::round(h * 0.56f)};
      separators_.push_back({right.x, cube_rect_.height, right.width, line});
      info_rect_ = {right.x, cube_rect_.height + line, right.width, h - cube_rect_.height - line};
    } else {
      cube_rect_ = right;
      info_rect_ = {};
    }
  }

  open_fonts();

  // The small boards: three columns, a row for each slice and two for the diagonal planes.
  const auto n = game_.size();
  const auto rows = static_cast<float>(n + 2);
  const auto text = font_sizes_[Status] * 1.8f;
  const auto margin = std::min(boards_rect_.width, boards_rect_.height) * 0.04f;
  const auto area = Rect{boards_rect_.x + margin,
                         boards_rect_.y + text + margin,
                         boards_rect_.width - 2.0f * margin,
                         boards_rect_.height - 2.0f * text - 2.0f * margin};
  board_size_ =
      std::max(1.0f,
               std::min(area.width / (3.0f + 2.0f * board_gap), area.height / (rows + (rows - 1.0f) * board_gap)));
  board_pitch_ = board_size_ * (1.0f + board_gap);
  const auto used = glm::vec2{board_size_ + board_pitch_ * 2.0f, board_size_ + board_pitch_ * (rows - 1.0f)};
  boards_origin_ = {area.x + (area.width - used.x) / 2.0f, area.y + (area.height - used.y) / 2.0f};
}

void TicTacToeScene::open_fonts() {
  // Sizes for the score panel, from the room it has, and for the status line.
  const auto pw = info_rect_.width;
  const auto ph = info_rect_.height;
  auto sizes = std::vector<float>(FontCount, 0.0f);
  sizes[Small] = std::max(6.0f, std::min(ph * 0.04f, pw * 0.036f));
  sizes[Medium] = std::max(7.0f, std::min(ph * 0.055f, pw * 0.05f));
  sizes[Big] = std::max(9.0f, std::min(ph * 0.11f, pw * 0.1f));
  sizes[Status] = std::round(std::max(10.0f, std::min(15.0f * pixel_density(), boards_rect_.width * 0.035f)));
  for (auto &size : sizes) {
    size = std::round(size);
  }
  if (sizes == font_sizes_) {
    return;
  }
  labels_.clear();
  fonts_.clear();
  for (auto i = 0; i < FontCount; ++i) {
    auto font =
        FontPtr{TTF_OpenFont("data/JetBrainsMono-Regular.ttf", sizes[static_cast<std::size_t>(i)]), &TTF_CloseFont};
    if (!font) {
      throw std::runtime_error{"Couldn't load the font: " + std::string{SDL_GetError()}};
    }
    if (i == Big || i == Medium) {
      TTF_SetFontStyle(font.get(), TTF_STYLE_BOLD);
    }
    fonts_.push_back(std::move(font));
  }
  font_sizes_ = sizes;
}

TicTacToeScene::Rect TicTacToeScene::board_rect(const int plane) const {
  if (plane == open_plane_) {
    // The open board, large, in the middle of the left side.
    const auto text = font_sizes_[Status] * 1.8f;
    const auto room = std::min(boards_rect_.width, boards_rect_.height - 2.0f * text);
    const auto size = room * 0.82f;
    return {boards_rect_.x + (boards_rect_.width - size) / 2.0f,
            boards_rect_.y + text + (boards_rect_.height - 2.0f * text - size) / 2.0f,
            size,
            size};
  }
  const auto column = plane % 3;
  const auto row = plane / 3;
  return {boards_origin_.x + static_cast<float>(column) * board_pitch_,
          boards_origin_.y + static_cast<float>(row) * board_pitch_,
          board_size_,
          board_size_};
}

int TicTacToeScene::plane_at(const glm::vec2 &point) const {
  if (open_plane_ >= 0) {
    return -1;
  }
  for (auto plane = 0; plane < static_cast<int>(planes_.size()); ++plane) {
    auto rect = board_rect(plane);
    const auto pad = board_size_ * board_gap / 2.0f;
    rect = {rect.x - pad, rect.y - pad, rect.width + 2.0f * pad, rect.height + 2.0f * pad};
    if (rect.contains(point)) {
      return plane;
    }
  }
  return -1;
}

int TicTacToeScene::cell_at(const glm::vec2 &point) const {
  if (open_plane_ < 0) {
    return -1;
  }
  const auto rect = board_rect(open_plane_);
  if (!rect.contains(point)) {
    return -1;
  }
  const auto n = game_.size();
  const auto cell = rect.width / static_cast<float>(n);
  const auto column = std::clamp(static_cast<int>((point.x - rect.x) / cell), 0, n - 1);
  const auto row = std::clamp(static_cast<int>((point.y - rect.y) / cell), 0, n - 1);
  return planes_[static_cast<std::size_t>(open_plane_)].cells[static_cast<std::size_t>(row * n + column)];
}

glm::vec3 TicTacToeScene::cell_center(const int cell) const {
  // y grows downwards in the game (layer 0 is the top one), z towards the viewer.
  const auto [x, y, z] = game_.coordinates(cell);
  const auto half = static_cast<float>(game_.size() - 1) / 2.0f;
  return {static_cast<float>(x) - half, half - static_cast<float>(y), static_cast<float>(z) - half};
}

void TicTacToeScene::pointer_pressed(const glm::vec2 &position) {
  pressed_ = true;
  press_position_ = position;
  cube_press_ = cube_rect_.contains(position);
  pointer_hovered(position);
}

void TicTacToeScene::pointer_released(const glm::vec2 &position) {
  dragging_cube_ = false;
  // A tap is a release near the press. The movement in between does not count: the first event after the pointer
  // jumps somewhere can arrive as a drag.
  if (pressed_ && glm::length(position - press_position_) < tap_travel * pixel_density() &&
      boards_rect_.contains(position)) {
    if (open_plane_ < 0) {
      open_plane_ = plane_at(position);
    } else if (const auto cell = cell_at(position); cell >= 0) {
      if (!computer_to_move() && game_.can_play(cell)) {
        place(cell);
        open_plane_ = -1;
      }
    } else {
      open_plane_ = -1; // beside the board: back to all of them
    }
  }
  pressed_ = false;
  pointer_hovered(position);
}

void TicTacToeScene::pointer_hovered(const glm::vec2 &position) {
  pointer_ = position;
  hovered_plane_ = plane_at(position);
  hovered_cell_ = cell_at(position);
}

void TicTacToeScene::pointer_dragged(const glm::vec2 &delta) {
  if (cube_press_) {
    dragging_cube_ = true;
    camera_.rotate(delta);
  }
}

void TicTacToeScene::pointer_zoomed(const float factor) { camera_.zoom(factor); }

void TicTacToeScene::draw() {
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  draw_cube();

  auto quads = std::vector<Quad>{};
  for (const auto &separator : separators_) {
    quads.push_back({rect_of(separator.x, separator.y, separator.width, separator.height), blue, Fill, 0.0f});
  }
  if (dragging_cube_) {
    // The trackball of the original, while the cube turns.
    const auto r = std::min(cube_rect_.width, cube_rect_.height) * 0.47f;
    const auto cx = cube_rect_.x + cube_rect_.width / 2.0f;
    const auto cy = cube_rect_.y + cube_rect_.height / 2.0f;
    quads.push_back({
        rect_of(cx - r, cy - r, 2.0f * r, 2.0f * r),
        glm::vec4{0.6f, 0.6f, 0.6f, 0.7f},
        Circle,
        std::max(1.0f, pixel_density())
    });
  }
  draw_boards(quads);
  draw_quads(quads);

  // The status line above the boards and a hint under them.
  const auto margin = std::min(boards_rect_.width, boards_rect_.height) * 0.04f;
  auto status = std::string{};
  if (game_.over()) {
    status = game_.winner() == Mark::None ? "Draw" : (game_.winner() == Mark::X ? "X wins" : "O wins");
  } else {
    status =
        std::string{game_.turn() == Mark::X ? "X" : "O"} + (computer_to_move() ? ": the computer thinks" : " to move");
  }
  draw_text(status,
            Status,
            {boards_rect_.x + margin, boards_rect_.y + margin * 0.6f},
            glm::vec4{0.9f, 0.9f, 0.9f, 1.0f});
  // The hint in two lines when one is too wide for the left side.
  auto hints = std::vector<std::string>{};
  if (open_plane_ < 0) {
    hints.emplace_back("Click a board to open it");
  } else if (label("Click a cell to place the mark, beside the board to go back", Status).size.x <
             boards_rect_.width - 2.0f * margin) {
    hints.emplace_back("Click a cell to place the mark, beside the board to go back");
  } else {
    hints.emplace_back("Click a cell to place the mark,");
    hints.emplace_back("beside the board to go back");
  }
  auto hint_y = boards_rect_.y + boards_rect_.height - margin * 0.4f -
                font_sizes_[Status] * 1.6f * static_cast<float>(hints.size());
  for (const auto &hint : hints) {
    draw_text(hint, Status, {boards_rect_.x + margin, hint_y}, hint_color);
    hint_y += font_sizes_[Status] * 1.6f;
  }

  draw_info();
}

void TicTacToeScene::draw_mark(const Mark mark, const glm::mat4 &model, const float glow) {
  lit_program_->set_uniform("glow", glow);
  lit_program_->set_uniform("shininess", 40.0f);
  if (mark == Mark::O) {
    // Three rings: seen from the front, from above and from the side.
    lit_program_->set_uniform("color", o_color);
    lit_program_->set_uniform("model", model);
    torus_->draw();
    lit_program_->set_uniform("model", model * glm::rotate(glm::mat4{1.0f}, glm::half_pi<float>(), {1, 0, 0}));
    torus_->draw();
    lit_program_->set_uniform("model", model * glm::rotate(glm::mat4{1.0f}, glm::half_pi<float>(), {0, 1, 0}));
    torus_->draw();
  } else {
    // A cross in each of the three planes: six bars along the diagonals of the faces.
    lit_program_->set_uniform("color", x_color);
    const auto quarter = glm::quarter_pi<float>();
    const auto bars = std::array<glm::mat4, 6>{
        glm::rotate(glm::mat4{1.0f}, quarter, {0, 0, 1}),
        glm::rotate(glm::mat4{1.0f}, -quarter, {0, 0, 1}),
        glm::rotate(glm::mat4{1.0f}, quarter, {1, 0, 0}),
        glm::rotate(glm::mat4{1.0f}, -quarter, {1, 0, 0}),
        glm::rotate(glm::rotate(glm::mat4{1.0f}, glm::half_pi<float>(), {0, 0, 1}), quarter, {1, 0, 0}),
        glm::rotate(glm::rotate(glm::mat4{1.0f}, glm::half_pi<float>(), {0, 0, 1}), -quarter, {1, 0, 0}),
    };
    for (const auto &bar : bars) {
      lit_program_->set_uniform("model", model * bar);
      capsule_->draw();
    }
  }
}

void TicTacToeScene::draw_cube() {
  const auto &viewport = cube_rect_;
  const auto pixel_height = static_cast<float>(height());
  glViewport(static_cast<GLint>(viewport.x),
             static_cast<GLint>(pixel_height - viewport.y - viewport.height),
             static_cast<GLsizei>(viewport.width),
             static_cast<GLsizei>(viewport.height));
  const auto view = camera_.view();
  const auto projection = camera_.projection(viewport.width / std::max(viewport.height, 1.0f), 0.1f, 100.0f);
  const auto view_projection = projection * view;
  const auto camera_position = glm::vec3{
      glm::inverse(view) * glm::vec4{0.0f, 0.0f, 0.0f, 1.0f}
  };

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  lit_program_->use();
  lit_program_->set_uniform("view_projection", view_projection);
  lit_program_->set_uniform("camera", camera_position);

  // The rods of the grid: between the cells, along each of the three axes.
  const auto n = game_.size();
  const auto half = static_cast<float>(n) / 2.0f;
  lit_program_->set_uniform("color", brown);
  lit_program_->set_uniform("glow", 0.0f);
  lit_program_->set_uniform("shininess", 24.0f);
  const auto turns = std::array<glm::mat4, 3>{
      glm::rotate(glm::mat4{1.0f}, -glm::half_pi<float>(), {0, 0, 1}), // the rod along x
      glm::mat4{1.0f},                                                 // along y
      glm::rotate(glm::mat4{1.0f}, glm::half_pi<float>(), {1, 0, 0}),  // along z
  };
  for (auto axis = 0; axis < 3; ++axis) {
    for (auto i = 1; i < n; ++i) {
      for (auto j = 1; j < n; ++j) {
        auto position = glm::vec3{0.0f};
        position[(axis + 1) % 3] = static_cast<float>(i) - half;
        position[(axis + 2) % 3] = static_cast<float>(j) - half;
        lit_program_->set_uniform("model",
                                  glm::translate(glm::mat4{1.0f}, position) * turns[static_cast<std::size_t>(axis)]);
        rod_->draw();
      }
    }
  }

  // The marks: three rings for O, three crosses for X.
  const auto &winning = game_.winning_line();
  for (auto cell = 0; cell < game_.cell_count(); ++cell) {
    const auto mark = game_.at(cell);
    if (mark == Mark::None) {
      continue;
    }
    const auto age = std::clamp((time_ - placed_at_[static_cast<std::size_t>(cell)]) / 0.35f, 0.0f, 1.0f);
    const auto wins = std::ranges::find(winning, cell) != winning.end();
    const auto glow = wins ? 0.3f + 0.3f * std::sin(time_ * 6.0f) : 0.0f;
    draw_mark(mark,
              glm::scale(glm::translate(glm::mat4{1.0f}, cell_center(cell)), glm::vec3{ease_out_back(age)}),
              glow);
  }

  // The cells of the board under the pointer (or the open one) as blue wire cubes, the cell under the pointer red.
  // The edges are thin boxes: lines of WebGL are one pixel wide.
  glDisable(GL_CULL_FACE);
  flat_program_->use();
  flat_program_->set_uniform("view_projection", view_projection);
  const auto wire_cube = [&](const int cell, const glm::vec4 &color, const float scale) {
    const auto size = 0.86f * scale;
    constexpr auto thickness = 0.025f;
    flat_program_->set_uniform("color", color);
    const auto center = cell_center(cell);
    for (auto axis = 0; axis < 3; ++axis) {
      for (const auto u : {-0.5f, 0.5f}) {
        for (const auto v : {-0.5f, 0.5f}) {
          auto offset = glm::vec3{0.0f};
          offset[(axis + 1) % 3] = u * size;
          offset[(axis + 2) % 3] = v * size;
          auto edge = glm::vec3{thickness};
          edge[axis] = size + thickness;
          flat_program_->set_uniform("model", glm::scale(glm::translate(glm::mat4{1.0f}, center + offset), edge));
          box_->draw();
        }
      }
    }
  };

  // Every lit cell: blue in the board, in the color of the player under the pointer, growing and shrinking.
  struct Lit {
    int cell;
    glm::vec4 color;
    float scale;
    float distance;
  };

  auto lit = std::vector<Lit>{};
  for (auto cell = 0; cell < game_.cell_count(); ++cell) {
    const auto c = static_cast<std::size_t>(cell);
    const auto light = std::max(plane_light_[c], cell_light_[c]);
    if (light < 0.004f) {
      continue;
    }
    const auto rgb = glm::mix(glm::vec3{blue}, cell_tint_[c], std::clamp(cell_light_[c], 0.0f, 1.0f));
    lit.push_back({
        cell,
        glm::vec4{rgb, 1.0f},
        light,
        glm::distance(camera_position, cell_center(cell))
    });
  }
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
  for (const auto &l : lit) {
    wire_cube(l.cell, l.color, l.scale);
  }
  // The walls, see-through mosaic: from the farthest cell to the nearest, the back walls of each before its front.
  std::ranges::sort(lit, [](const Lit &a, const Lit &b) { return a.distance > b.distance; });
  glDepthMask(GL_FALSE);
  glEnable(GL_CULL_FACE);
  mosaic_program_->use();
  mosaic_program_->set_uniform("view_projection", view_projection);
  for (const auto &l : lit) {
    const auto size = 0.86f * l.scale;
    mosaic_program_->set_uniform("model",
                                 glm::scale(glm::translate(glm::mat4{1.0f}, cell_center(l.cell)), glm::vec3{size}));
    mosaic_program_->set_uniform("color", glm::vec4{glm::vec3{l.color}, l.color.a * 0.3f});
    mosaic_program_->set_uniform("seed", static_cast<float>(l.cell));
    for (const auto face : {GL_FRONT, GL_BACK}) {
      glCullFace(face);
      box_->draw();
    }
  }
  glCullFace(GL_BACK);
  glDisable(GL_CULL_FACE);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);

  glDisable(GL_DEPTH_TEST);
  gp::gl::VertexArrayObject::unbind();
  glViewport(0, 0, width(), height());
}

void TicTacToeScene::draw_board(std::vector<Quad> &quads, const int plane, const Rect &rect, const bool large) {
  const auto n = game_.size();
  const auto cell = rect.width / static_cast<float>(n);
  const auto bar = std::max(1.5f, cell * (large ? 0.16f : 0.12f));
  const auto pulse = 0.5f + 0.5f * std::sin(time_ * 6.0f);
  const auto &winning = game_.winning_line();
  const auto &cells = planes_[static_cast<std::size_t>(plane)].cells;

  // The cell under the pointer, under the grid.
  // It grows when the pointer comes and shrinks when it leaves, in the color of the player to move.
  if (large) {
    for (auto i = 0; i < n * n; ++i) {
      const auto c = static_cast<std::size_t>(cells[static_cast<std::size_t>(i)]);
      if (cell_light_[c] < 0.004f) {
        continue;
      }
      const auto size = (cell - bar) * cell_light_[c];
      const auto cx = rect.x + (static_cast<float>(i % n) + 0.5f) * cell;
      const auto cy = rect.y + (static_cast<float>(i / n) + 0.5f) * cell;
      quads.push_back({
          rect_of(cx - size / 2.0f, cy - size / 2.0f, size, size),
          glm::vec4{cell_tint_[c], 1.0f},
          Streaks,
          0.0f
      });
    }
  }

  // The grid: bars between the cells, across the whole board.
  for (auto i = 1; i < n; ++i) {
    const auto at = static_cast<float>(i) * cell;
    quads.push_back({
        rect_of(rect.x + at - bar / 2.0f, rect.y, bar, rect.height),
        glm::vec4{brown, 1.0f},
        Bar,
        0.0f
    });
    quads.push_back({
        rect_of(rect.x, rect.y + at - bar / 2.0f, rect.width, bar),
        glm::vec4{brown, 1.0f},
        Bar,
        0.0f
    });
  }

  // The marks: a green cross, a red ring.
  for (auto i = 0; i < n * n; ++i) {
    const auto index = cells[static_cast<std::size_t>(i)];
    const auto mark = game_.at(index);
    if (mark == Mark::None) {
      continue;
    }
    const auto age = std::clamp((time_ - placed_at_[static_cast<std::size_t>(index)]) / 0.35f, 0.0f, 1.0f);
    const auto size = cell * (large ? 0.9f : 1.0f) * ease_out_back(age);
    const auto cx = rect.x + (static_cast<float>(i % n) + 0.5f) * cell;
    const auto cy = rect.y + (static_cast<float>(i / n) + 0.5f) * cell;
    auto color = mark == Mark::X ? x_color : o_color;
    if (std::ranges::find(winning, index) != winning.end()) {
      color = glm::mix(color, glm::vec3{1.0f}, pulse * 0.45f);
    }
    const auto thickness = large ? 0.075f : std::max(0.09f, 1.0f / size);
    quads.push_back({
        rect_of(cx - size / 2.0f, cy - size / 2.0f, size, size),
        glm::vec4{color, 1.0f},
        mark == Mark::X ? Cross : Ring,
        thickness
    });
  }
}

void TicTacToeScene::draw_boards(std::vector<Quad> &quads) {
  if (open_plane_ >= 0) {
    draw_board(quads, open_plane_, board_rect(open_plane_), true);
    return;
  }
  // A dark blue ground under the small boards, lighter under the one the pointer is on.
  const auto first = board_rect(0);
  const auto last = board_rect(static_cast<int>(planes_.size()) - 1);
  const auto pad = board_size_ * board_gap / 2.0f;
  quads.push_back({rect_of(first.x - pad,
                           first.y - pad,
                           last.x + last.width - first.x + 2.0f * pad,
                           last.y + last.height - first.y + 2.0f * pad),
                   boards_background,
                   Fill,
                   0.0f});
  if (hovered_plane_ >= 0) {
    const auto r = board_rect(hovered_plane_);
    quads.push_back({rect_of(r.x - pad, r.y - pad, r.width + 2.0f * pad, r.height + 2.0f * pad),
                     board_hover_background,
                     Fill,
                     0.0f});
  }
  for (auto plane = 0; plane < static_cast<int>(planes_.size()); ++plane) {
    draw_board(quads, plane, board_rect(plane), false);
  }
}

void TicTacToeScene::count_result() {
  // A game counts once when it ends; taking a move back out of the end takes its result back out of the score.
  const auto add = [this](const Mark winner, const int sign) {
    auto &count = winner == Mark::X ? score_.x_wins : (winner == Mark::O ? score_.o_wins : score_.draws);
    count = std::max(count + sign, 0);
  };
  if (game_.over() && !counted_) {
    counted_winner_ = game_.winner();
    add(counted_winner_, 1);
    counted_ = true;
  } else if (!game_.over() && counted_) {
    add(counted_winner_, -1);
    counted_ = false;
  }
}

void TicTacToeScene::draw_info() {
  if (info_rect_.width <= 0.0f || info_rect_.height <= 0.0f) {
    return;
  }
  const auto &r = info_rect_;
  const auto white = glm::vec4{1.0f};
  const auto grey = glm::vec4{0.65f, 0.65f, 0.7f, 1.0f};
  const auto green = glm::vec4{x_color, 1.0f};
  const auto red = glm::vec4{glm::min(o_color * 1.2f, glm::vec3{1.0f}), 1.0f};
  const auto x = r.x + r.width * 0.1f;
  const auto column = r.width * 0.27f;
  auto y = r.y + r.height * 0.07f;

  // The score of the games played since the demo started.
  draw_text("SCORE", Medium, {x, y}, grey);
  y += font_sizes_[Medium] * 1.3f;
  draw_text("X " + std::to_string(score_.x_wins), Big, {x, y}, green);
  draw_text("O " + std::to_string(score_.o_wins), Big, {x + column, y}, red);
  draw_text("= " + std::to_string(score_.draws), Big, {x + 2.0f * column, y}, grey);
  y += font_sizes_[Big] * 1.6f;

  // This game: the cells taken and the lines each player can still win.
  const auto games = score_.x_wins + score_.o_wins + score_.draws + (game_.over() ? 0 : 1);
  draw_text("Game " + std::to_string(games) + ", cells taken " + std::to_string(game_.moves_made()) + " of " +
                std::to_string(game_.cell_count()),
            Small,
            {x, y},
            white);
  y += font_sizes_[Small] * 1.9f;
  auto open_x = 0;
  auto open_o = 0;
  for (const auto &line : game_.lines()) {
    auto has_x = false;
    auto has_o = false;
    for (const auto cell : line) {
      has_x = has_x || game_.at(cell) == Mark::X;
      has_o = has_o || game_.at(cell) == Mark::O;
    }
    open_x += has_o ? 0 : 1;
    open_o += has_x ? 0 : 1;
  }
  draw_text("Lines still open, of " + std::to_string(game_.lines().size()), Small, {x, y}, grey);
  y += font_sizes_[Small] * 1.4f;
  draw_text("X " + std::to_string(open_x), Medium, {x, y}, green);
  draw_text("O " + std::to_string(open_o), Medium, {x + column, y}, red);
  y += font_sizes_[Medium] * 1.8f;

  // Who plays.
  static constexpr auto players = std::array<const char *, 4>{"X: you, O: the computer",
                                                              "X: the computer, O: you",
                                                              "Two players",
                                                              "The computer against itself"};
  static constexpr auto levels = std::array<const char *, 3>{"easy", "normal", "hard"};
  auto who = std::string{players[static_cast<std::size_t>(players_)]};
  if (players_ != 2) {
    who += std::string{" ("} + levels[static_cast<std::size_t>(level_)] + ")";
  }
  draw_text(who, Small, {x, y}, grey);
}

void TicTacToeScene::draw_quads(const std::vector<Quad> &quads) {
  glViewport(0, 0, width(), height());
  glEnable(GL_BLEND);
  // The alpha of the window stays 1: in the browser the page would show through it.
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
  shape_program_->use();
  shape_program_->set_uniform("viewport", glm::vec2{static_cast<float>(width()), static_cast<float>(height())});
  shape_vao_->bind();
  shape_quads_->bind();
  shape_quads_->set_data(static_cast<GLsizeiptr>(quads.size() * sizeof(Quad)), quads.data(), GL_STREAM_DRAW);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(quads.size()));
  glDisable(GL_BLEND);
  gp::gl::VertexArrayObject::unbind();
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

const TicTacToeScene::Label &TicTacToeScene::label(const std::string &text, const int font) {
  auto key = std::make_pair(font, text);
  if (const auto it = labels_.find(key); it != labels_.end()) {
    return it->second;
  }
  auto result = Label{};
  const auto rendered = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>{
      TTF_RenderText_Blended(fonts_[static_cast<std::size_t>(font)].get(),
                             text.c_str(),
                             0u,
                             SDL_Color{255, 255, 255, 255}),
      &SDL_DestroySurface};
  if (rendered) {
    // Bytes in the order red, green, blue, alpha, as GL_RGBA reads them.
    const auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>{
        SDL_ConvertSurface(rendered.get(), SDL_PIXELFORMAT_RGBA32),
        &SDL_DestroySurface};
    if (surface) {
      result.texture = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_2D);
      result.texture->bind();
      glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
      glPixelStorei(GL_UNPACK_ROW_LENGTH, surface->pitch / 4);
      result.texture->set_image(0, GL_RGBA, surface->w, surface->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, surface->pixels);
      glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      result.size = {static_cast<float>(surface->w), static_cast<float>(surface->h)};
    }
  }
  return labels_.emplace(std::move(key), std::move(result)).first->second;
}

void TicTacToeScene::draw_text(const std::string &text,
                               const int font,
                               const glm::vec2 &position,
                               const glm::vec4 &color) {
  const auto &l = label(text, font);
  if (!l.texture) {
    return;
  }
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
  text_program_->use();
  text_program_->set_uniform("viewport", glm::vec2{static_cast<float>(width()), static_cast<float>(height())});
  text_program_->set_uniform("rect", glm::vec4{std::round(position.x), std::round(position.y), l.size.x, l.size.y});
  text_program_->set_uniform("color", color);
  text_program_->set_uniform("glyphs", 0);
  glActiveTexture(GL_TEXTURE0);
  l.texture->bind();
  text_vao_->bind();
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  gp::gl::VertexArrayObject::unbind();
  glBindTexture(GL_TEXTURE_2D, 0);
  glDisable(GL_BLEND);
}
} // namespace tictactoe3d

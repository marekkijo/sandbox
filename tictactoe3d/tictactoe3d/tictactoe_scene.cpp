#include "tictactoe_scene.hpp"

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace tictactoe3d {
namespace {
using demo::Key;

constexpr auto x_color = glm::vec3{0.25f, 0.9f, 0.3f};
constexpr auto o_color = glm::vec3{0.95f, 0.25f, 0.2f};
constexpr auto lattice_color = glm::vec4{0.25f, 0.4f, 1.0f, 0.35f};
constexpr auto tap_travel = 6.0f;      // points a press may move and still be a tap
constexpr auto computer_pause = 0.45f; // seconds before the computer moves, so the last mark is seen first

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

in vec3 world_position;
in vec3 world_normal;

out vec4 frag_color;

void main() {
  vec3 n = normalize(world_normal);
  vec3 to_camera = normalize(camera - world_position);
  vec3 light = normalize(vec3(0.4, 0.8, 0.6));
  vec3 fill = normalize(vec3(-0.6, -0.2, -0.5));
  float diffuse = max(dot(n, light), 0.0) + 0.3 * max(dot(n, fill), 0.0);
  float specular = pow(max(dot(n, normalize(light + to_camera)), 0.0), 48.0);
  float rim = pow(1.0 - max(dot(n, to_camera), 0.0), 3.0);
  vec3 c = color * (0.18 + 0.85 * diffuse) + vec3(0.6) * specular + color * rim * 0.5;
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

constexpr auto helper_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 rect;
layout(location = 2) in vec4 color;
layout(location = 3) in float kind;

uniform vec2 viewport;

out vec2 local;
out vec4 quad_color;
flat out int quad_kind;

void main() {
  vec2 pixel = rect.xy + corner * rect.zw;
  gl_Position = vec4(pixel.x / viewport.x * 2.0 - 1.0, 1.0 - pixel.y / viewport.y * 2.0, 0.0, 1.0);
  local = corner * 2.0 - 1.0;
  quad_color = color;
  quad_kind = int(kind + 0.5);
}
)glsl";

constexpr auto helper_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

in vec2 local;
in vec4 quad_color;
flat in int quad_kind;

out vec4 frag_color;

float segment(vec2 p, vec2 a, vec2 b) {
  vec2 pa = p - a;
  vec2 ba = b - a;
  return length(pa - ba * clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0));
}

void main() {
  float edge = fwidth(local.x) * 1.5;
  float d;
  if (quad_kind == 0) {        // filled, with rounded corners
    vec2 q = abs(local) - vec2(0.84);
    d = length(max(q, 0.0)) - 0.12;
  } else if (quad_kind == 1) { // a cross
    d = min(segment(local, vec2(-0.55), vec2(0.55)), segment(local, vec2(-0.55, 0.55), vec2(0.55, -0.55))) - 0.13;
  } else {                     // a ring
    d = abs(length(local) - 0.52) - 0.12;
  }
  float alpha = 1.0 - smoothstep(-edge, edge, d);
  if (alpha <= 0.0) {
    discard;
  }
  frag_color = vec4(quad_color.rgb, quad_color.a * alpha);
}
)glsl";

float ease_out_back(const float t) {
  constexpr auto s = 1.70158f;
  const auto u = t - 1.0f;
  return u * u * ((s + 1.0f) * u + s) + 1.0f;
}
} // namespace

TicTacToeScene::TicTacToeScene()
    : Scene{"TicTacToe 3D"} {
  camera_.distance = 7.0f;
  camera_.min_distance = 3.0f;
  camera_.max_distance = 25.0f;
  camera_.rotation = {25.0f, -35.0f};

  auto &c = controls();
  c.action("New game", [this]() { new_game(); }).keys(Key::N);
  c.action("Take back", [this]() { undo(); }).keys(Key::U);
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
  c.choice("Slices", slice_axis_, {"Layers from the top", "From the back", "From the left"})
      .keys(Key::A)
      .on_change([this]() { layout(); });
  c.toggle("Lines through the cell", show_lines_).keys(Key::I);
  c.pointer(demo::PointerInput::Drag, "Rotate the cube");
  c.pointer(demo::PointerInput::Zoom, "Zoom");
  c.pointer(demo::PointerInput::Tap, "Place a mark (in the slices)");
}

TicTacToeScene::~TicTacToeScene() = default;

void TicTacToeScene::setup() {
  lit_program_ = gp::gl::create_shader_program_from_source(lit_vertex_shader, lit_fragment_shader);
  flat_program_ = gp::gl::create_shader_program_from_source(flat_vertex_shader, flat_fragment_shader);
  helper_program_ = gp::gl::create_shader_program_from_source(helper_vertex_shader, helper_fragment_shader);
  torus_ = std::make_unique<Mesh>(make_torus(0.3f, 0.055f));
  capsule_ = std::make_unique<Mesh>(make_capsule(0.8f, 0.06f));
  box_ = std::make_unique<Mesh>(make_box());
  lattice_ = std::make_unique<Lines>();
  highlight_lines_ = std::make_unique<Lines>();

  helper_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  helper_corners_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  helper_quads_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  constexpr auto corners = std::array<float, 8>{0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
  helper_vao_->bind();
  helper_corners_->bind();
  helper_corners_->set_data(sizeof(corners), corners.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  helper_quads_->bind();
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
                        1,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Quad),
                        reinterpret_cast<const void *>(offsetof(Quad, kind))); // NOLINT
  glVertexAttribDivisor(3, 1);
  gp::gl::VertexArrayObject::unbind();

  new_game();
}

void TicTacToeScene::teardown() {
  helper_quads_.reset();
  helper_corners_.reset();
  helper_vao_.reset();
  highlight_lines_.reset();
  lattice_.reset();
  box_.reset();
  capsule_.reset();
  torus_.reset();
  helper_program_.reset();
  flat_program_.reset();
  lit_program_.reset();
}

void TicTacToeScene::resized(const int /*width*/, const int /*height*/) { layout(); }

void TicTacToeScene::new_game() {
  game_ = Game{size_choice_ + 3, center_rule_};
  placed_at_.assign(static_cast<std::size_t>(game_.cell_count()), -100.0f);
  hovered_cell_ = -1;
  hovered_slice_ = -1;
  computer_delay_ = computer_pause;
  camera_.distance = 3.0f + 1.6f * static_cast<float>(game_.size());

  // The edges of every cell: lines across the whole cube in the three directions.
  if (lattice_) {
    const auto n = game_.size();
    const auto half = static_cast<float>(n) / 2.0f;
    auto points = std::vector<glm::vec3>{};
    for (auto i = 0; i <= n; ++i) {
      for (auto j = 0; j <= n; ++j) {
        const auto a = static_cast<float>(i) - half;
        const auto b = static_cast<float>(j) - half;
        points.insert(points.end(),
                      {
                          {-half, a, b},
                          { half, a, b}
        });
        points.insert(points.end(),
                      {
                          {a, -half, b},
                          {a,  half, b}
        });
        points.insert(points.end(),
                      {
                          {a, b, -half},
                          {a, b,  half}
        });
      }
    }
    lattice_->set(points);
  }
  layout();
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

void TicTacToeScene::update(const float seconds) {
  time_ += seconds;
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
  const auto n = game_.size();
  const auto portrait = h > w;
  const auto margin = 12.0f * pixel_density();

  if (portrait) {
    cube_rect_ = {0.0f, 0.0f, w, h * 0.55f};
    helper_rect_ = {margin, h * 0.55f, w - 2.0f * margin, h * 0.45f - margin};
  } else {
    cube_rect_ = {0.0f, 0.0f, w * 0.62f, h};
    helper_rect_ = {w * 0.62f, margin, w * 0.38f - margin, h - 2.0f * margin};
  }

  // The status line on top, the slices under it: as many columns as fill the space best.
  const auto status_height = std::min(helper_rect_.height * 0.12f, 64.0f * pixel_density());
  status_rect_ = {helper_rect_.x, helper_rect_.y, helper_rect_.width, status_height};
  const auto area =
      Rect{helper_rect_.x, helper_rect_.y + status_height, helper_rect_.width, helper_rect_.height - status_height};
  const auto gap = 0.6f; // between slices, in cells
  auto best = 0.0f;
  for (auto columns = 1; columns <= n; ++columns) {
    const auto rows = (n + columns - 1) / columns;
    const auto cell = std::min(area.width / (static_cast<float>(columns * n) + gap * static_cast<float>(columns)),
                               area.height / (static_cast<float>(rows * n) + gap * static_cast<float>(rows)));
    if (cell > best) {
      best = cell;
      slice_columns_ = columns;
    }
  }
  cell_pixels_ = best;
  const auto rows = (n + slice_columns_ - 1) / slice_columns_;
  const auto slice_size = cell_pixels_ * static_cast<float>(n);
  const auto pitch = slice_size + cell_pixels_ * gap;
  const auto used = glm::vec2{pitch * static_cast<float>(slice_columns_), pitch * static_cast<float>(rows)};
  const auto origin = glm::vec2{area.x + (area.width - used.x) / 2.0f + cell_pixels_ * gap / 2.0f,
                                area.y + (area.height - used.y) / 2.0f + cell_pixels_ * gap / 2.0f};
  slice_rects_.clear();
  for (auto slice = 0; slice < n; ++slice) {
    const auto column = slice % slice_columns_;
    const auto row = slice / slice_columns_;
    slice_rects_.push_back(Rect{origin.x + static_cast<float>(column) * pitch,
                                origin.y + static_cast<float>(row) * pitch,
                                slice_size,
                                slice_size});
  }
}

int TicTacToeScene::cell_of(const int slice, const int row, const int column) const {
  switch (slice_axis_) {
  case 0: // layers from the top: rows go from the back to the front
    return game_.index(column, slice, row);
  case 1: // from the back: rows go from the top down
    return game_.index(column, row, slice);
  default: // from the left: rows from the top, columns from the back
    return game_.index(slice, row, column);
  }
}

int TicTacToeScene::slice_of(const int cell) const {
  const auto [x, y, z] = game_.coordinates(cell);
  return slice_axis_ == 0 ? y : (slice_axis_ == 1 ? z : x);
}

int TicTacToeScene::cell_at(const glm::vec2 &point) const {
  const auto n = game_.size();
  for (auto slice = 0; slice < static_cast<int>(slice_rects_.size()); ++slice) {
    const auto &rect = slice_rects_[static_cast<std::size_t>(slice)];
    if (!rect.contains(point)) {
      continue;
    }
    const auto column = std::clamp(static_cast<int>((point.x - rect.x) / cell_pixels_), 0, n - 1);
    const auto row = std::clamp(static_cast<int>((point.y - rect.y) / cell_pixels_), 0, n - 1);
    return cell_of(slice, row, column);
  }
  return -1;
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
  press_travel_ = 0.0f;
  pointer_hovered(position);
}

void TicTacToeScene::pointer_released(const glm::vec2 &position) {
  // A tap is a release near the press. The movement in between does not count: the first event after the pointer
  // jumps somewhere can arrive as a drag.
  if (pressed_ && glm::length(position - press_position_) < tap_travel * pixel_density()) {
    const auto cell = cell_at(position);
    if (cell >= 0 && !computer_to_move() && game_.can_play(cell)) {
      place(cell);
    }
  }
  pressed_ = false;
}

void TicTacToeScene::pointer_hovered(const glm::vec2 &position) {
  pointer_ = position;
  hovered_cell_ = cell_at(position);
  hovered_slice_ = -1;
  for (auto slice = 0; slice < static_cast<int>(slice_rects_.size()); ++slice) {
    auto rect = slice_rects_[static_cast<std::size_t>(slice)];
    // The space around a slice counts as the slice too, so it stays lit between its cells and the next slice.
    const auto pad = cell_pixels_ * 0.3f;
    rect = {rect.x - pad, rect.y - pad, rect.width + 2.0f * pad, rect.height + 2.0f * pad};
    if (rect.contains(position)) {
      hovered_slice_ = slice;
    }
  }
}

void TicTacToeScene::pointer_dragged(const glm::vec2 &delta) {
  press_travel_ += glm::length(delta);
  if (press_travel_ >= tap_travel || !helper_rect_.contains(press_position_)) {
    camera_.rotate(delta);
  }
}

void TicTacToeScene::pointer_zoomed(const float factor) { camera_.zoom(factor); }

void TicTacToeScene::draw() {
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  draw_cube(cube_rect_);
  draw_helper();
}

void TicTacToeScene::draw_mark(const Mark mark, const glm::mat4 &model, const glm::vec3 &color, const float glow) {
  lit_program_->set_uniform("color", color);
  lit_program_->set_uniform("glow", glow);
  if (mark == Mark::O) {
    // Three rings: seen from the front, from above and from the side.
    lit_program_->set_uniform("model", model);
    torus_->draw();
    lit_program_->set_uniform("model", model * glm::rotate(glm::mat4{1.0f}, glm::half_pi<float>(), {1, 0, 0}));
    torus_->draw();
    lit_program_->set_uniform("model", model * glm::rotate(glm::mat4{1.0f}, glm::half_pi<float>(), {0, 1, 0}));
    torus_->draw();
  } else {
    // A cross in each of the three planes: six bars along the diagonals of the faces.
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

void TicTacToeScene::draw_cube(const Rect &viewport) {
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

  // The marks.
  lit_program_->use();
  lit_program_->set_uniform("view_projection", view_projection);
  lit_program_->set_uniform("camera", camera_position);
  const auto &winning = game_.winning_line();
  for (auto cell = 0; cell < game_.cell_count(); ++cell) {
    const auto mark = game_.at(cell);
    if (mark == Mark::None) {
      continue;
    }
    const auto age = std::clamp((time_ - placed_at_[static_cast<std::size_t>(cell)]) / 0.35f, 0.0f, 1.0f);
    const auto scale = ease_out_back(age);
    const auto wins = std::ranges::find(winning, cell) != winning.end();
    const auto glow = wins ? 0.35f + 0.35f * std::sin(time_ * 6.0f) : (cell == game_.last_move() ? 0.15f : 0.0f);
    const auto model = glm::scale(glm::translate(glm::mat4{1.0f}, cell_center(cell)), glm::vec3{scale});
    draw_mark(mark, model, mark == Mark::X ? x_color : o_color, glow);
  }

  // The winning line, as a bar through its cells.
  if (!winning.empty()) {
    const auto a = cell_center(winning.front());
    const auto b = cell_center(winning.back());
    const auto direction = b - a;
    const auto length = glm::length(direction);
    const auto up = glm::vec3{0.0f, 1.0f, 0.0f};
    const auto axis = glm::cross(up, direction / length);
    auto model = glm::translate(glm::mat4{1.0f}, (a + b) / 2.0f);
    if (glm::length(axis) > 1e-4f) {
      model = glm::rotate(model,
                          std::acos(std::clamp(glm::dot(up, direction / length), -1.0f, 1.0f)),
                          glm::normalize(axis));
    } else if (glm::dot(up, direction) < 0.0f) {
      model = glm::rotate(model, glm::pi<float>(), {1, 0, 0});
    }
    model = glm::scale(model, glm::vec3{0.35f, (length + 0.9f) / 0.8f, 0.35f});
    lit_program_->set_uniform("model", model);
    lit_program_->set_uniform("color", glm::vec3{1.0f, 0.9f, 0.4f});
    lit_program_->set_uniform("glow", 0.6f);
    capsule_->draw();
  }

  // The lattice and the highlights: transparent, over the marks.
  glDisable(GL_CULL_FACE);
  glEnable(GL_BLEND);
  // The alpha of the window stays 1: in the browser the page would show through it.
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
  glDepthMask(GL_FALSE);
  flat_program_->use();
  flat_program_->set_uniform("view_projection", view_projection);
  flat_program_->set_uniform("model", glm::mat4{1.0f});
  flat_program_->set_uniform("color", lattice_color);
  lattice_->draw();

  if (hovered_slice_ >= 0) {
    // The slab of the slice under the pointer.
    const auto n = static_cast<float>(game_.size());
    auto first = -1;
    for (auto cell = 0; cell < game_.cell_count() && first < 0; ++cell) {
      if (slice_of(cell) == hovered_slice_) {
        first = cell;
      }
    }
    const auto center = cell_center(first);
    auto position = glm::vec3{0.0f};
    auto size = glm::vec3{n};
    const auto axis = slice_axis_ == 0 ? 1 : (slice_axis_ == 1 ? 2 : 0);
    position[axis] = center[axis];
    size[axis] = 1.0f;
    flat_program_->set_uniform("model", glm::scale(glm::translate(glm::mat4{1.0f}, position), size * 1.001f));
    flat_program_->set_uniform("color", glm::vec4{0.35f, 0.55f, 1.0f, 0.12f});
    box_->draw();
  }
  if (hovered_cell_ >= 0) {
    const auto free = game_.can_play(hovered_cell_) && !computer_to_move();
    flat_program_->set_uniform("model", glm::translate(glm::mat4{1.0f}, cell_center(hovered_cell_)));
    flat_program_->set_uniform("color", free ? glm::vec4{1.0f, 1.0f, 0.4f, 0.35f} : glm::vec4{1.0f, 0.3f, 0.3f, 0.25f});
    box_->draw();

    if (show_lines_) {
      // The lines through the cell that can still be won by someone.
      auto points = std::vector<glm::vec3>{};
      for (const auto &line : game_.lines()) {
        if (std::ranges::find(line, hovered_cell_) == line.end()) {
          continue;
        }
        auto has_x = false;
        auto has_o = false;
        for (const auto c : line) {
          has_x = has_x || game_.at(c) == Mark::X;
          has_o = has_o || game_.at(c) == Mark::O;
        }
        if (!(has_x && has_o)) {
          points.push_back(cell_center(line.front()));
          points.push_back(cell_center(line.back()));
        }
      }
      highlight_lines_->set(points);
      flat_program_->set_uniform("model", glm::mat4{1.0f});
      flat_program_->set_uniform("color", glm::vec4{1.0f, 1.0f, 0.5f, 0.6f});
      highlight_lines_->draw();
    }
  }

  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
  glDisable(GL_DEPTH_TEST);
  gp::gl::VertexArrayObject::unbind();
}

void TicTacToeScene::draw_helper() {
  const auto n = game_.size();
  auto quads = std::vector<Quad>{};
  const auto mark_quad = [](const Mark mark, const glm::vec4 &rect, const float alpha) {
    const auto color = mark == Mark::X ? x_color : o_color;
    return Quad{
        rect,
        glm::vec4{color, alpha},
        mark == Mark::X ? 1.0f : 2.0f
    };
  };

  // The status: whose move it is, or who won, as a large mark (both marks for a draw).
  {
    const auto s = status_rect_.height * 0.8f;
    const auto y = status_rect_.y + (status_rect_.height - s) / 2.0f;
    const auto cx = status_rect_.x + status_rect_.width / 2.0f;
    if (game_.over() && game_.winner() == Mark::None) {
      quads.push_back(mark_quad(Mark::X, {cx - s * 1.1f, y, s, s}, 0.5f));
      quads.push_back(mark_quad(Mark::O, {cx + s * 0.1f, y, s, s}, 0.5f));
    } else {
      const auto mark = game_.over() ? game_.winner() : game_.turn();
      const auto pulse = game_.over() ? 0.65f + 0.35f * std::sin(time_ * 6.0f) : 1.0f;
      quads.push_back(Quad{
          {cx - s * 0.65f, y - s * 0.1f, s * 1.3f, s * 1.2f},
          {          1.0f,         1.0f,     1.0f,    0.08f},
          0.0f
      });
      quads.push_back(mark_quad(mark, {cx - s / 2.0f, y, s, s}, pulse));
    }
  }

  const auto &winning = game_.winning_line();
  for (auto slice = 0; slice < n; ++slice) {
    const auto &rect = slice_rects_[static_cast<std::size_t>(slice)];
    const auto lit = slice == hovered_slice_;
    for (auto row = 0; row < n; ++row) {
      for (auto column = 0; column < n; ++column) {
        const auto cell = cell_of(slice, row, column);
        const auto r = glm::vec4{rect.x + static_cast<float>(column) * cell_pixels_,
                                 rect.y + static_cast<float>(row) * cell_pixels_,
                                 cell_pixels_,
                                 cell_pixels_};
        auto background = lit ? glm::vec4{0.2f, 0.3f, 0.6f, 1.0f} : glm::vec4{0.12f, 0.15f, 0.3f, 1.0f};
        if (cell == hovered_cell_) {
          background = game_.can_play(cell) && !computer_to_move() ? glm::vec4{0.7f, 0.65f, 0.25f, 1.0f}
                                                                   : glm::vec4{0.5f, 0.2f, 0.2f, 1.0f};
        } else if (!game_.over() && game_.at(cell) == Mark::None && !game_.can_play(cell)) {
          background = glm::vec4{0.08f, 0.08f, 0.1f, 1.0f}; // the forbidden center
        }
        if (std::ranges::find(winning, cell) != winning.end()) {
          background = glm::vec4{0.6f, 0.5f, 0.15f, 1.0f};
        }
        quads.push_back(Quad{r, background, 0.0f});
        if (const auto mark = game_.at(cell); mark != Mark::None) {
          quads.push_back(mark_quad(mark, r, 1.0f));
        }
      }
    }
  }

  glViewport(0, 0, width(), height());
  glEnable(GL_BLEND);
  // The alpha of the window stays 1: in the browser the page would show through it.
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
  helper_program_->use();
  helper_program_->set_uniform("viewport", glm::vec2{static_cast<float>(width()), static_cast<float>(height())});
  helper_vao_->bind();
  helper_quads_->bind();
  helper_quads_->set_data(static_cast<GLsizeiptr>(quads.size() * sizeof(Quad)), quads.data(), GL_STREAM_DRAW);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(quads.size()));
  glDisable(GL_BLEND);
  gp::gl::VertexArrayObject::unbind();
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}
} // namespace tictactoe3d

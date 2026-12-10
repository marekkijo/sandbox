#include "scene.hpp"

#include <gp/gl/gl.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace retro {
namespace {
constexpr auto field_of_view = 45.0f;
constexpr auto degrees_per_unit = 0.3f; // of a drag, as in the programs
} // namespace

Scene::Scene(std::string title)
    : demo::Scene{std::move(title)} {
  controls().pointer(demo::PointerInput::Drag, "Rotate");
  controls().pointer(demo::PointerInput::DragSecondary, "Move");
  controls().pointer(demo::PointerInput::Zoom, "Zoom");
}

void Scene::render() { paint(*painter_, view()); }

void Scene::add_turn_controls(const bool x, const bool y, const bool z) {
  if (x) {
    controls().toggle("Rotate X", turning_.x).keys(demo::Key::X);
  }
  if (y) {
    controls().toggle("Rotate Y", turning_.y).keys(demo::Key::Y);
  }
  if (z) {
    controls().toggle("Rotate Z", turning_.z).keys(demo::Key::Z);
  }
}

void Scene::add_blur_controls() {
  controls().toggle("Motion blur", blur_).keys(demo::Key::B).on_change([this]() {
    if (motion_blur_) {
      motion_blur_->clear();
    }
  });
  controls()
      .range("Blur length", blur_frames_, 1.0f, max_blur_frames_)
      .keys(demo::Key::LeftBracket, demo::Key::RightBracket)
      .when([this]() { return blur_; });
}

glm::mat4 Scene::view() const {
  auto result = glm::translate(glm::mat4{1.0f}, glm::vec3{offset_, -distance_});
  result = glm::rotate(result, glm::radians(rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
  result = glm::rotate(result, glm::radians(rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
  result = glm::rotate(result, glm::radians(rotation_.z), glm::vec3{0.0f, 0.0f, 1.0f});
  return result;
}

glm::mat4 Scene::projection() const {
  const auto aspect_ratio = static_cast<float>(width()) / static_cast<float>(std::max(height(), 1));
  return glm::perspective(glm::radians(field_of_view), aspect_ratio, near_plane_, far_plane_);
}

Painter &Scene::painter() { return *painter_; }

void Scene::pointer_dragged(const glm::vec2 &delta) {
  turning_ = glm::bvec3{false}; // turned by hand: it stays where it was put until a "Rotate" switch is turned on again
  rotation_.y += delta.x * degrees_per_unit;
  rotation_.x += delta.y * degrees_per_unit;
}

void Scene::pointer_dragged_secondary(const glm::vec2 &delta) {
  // The scene follows the pointer at the distance of its center.
  const auto window_height = static_cast<float>(std::max(height(), 1)) / pixel_density();
  const auto units = 2.0f * distance_ * std::tan(glm::radians(field_of_view) / 2.0f) / window_height;
  offset_ += glm::vec2{delta.x, -delta.y} * units;
}

void Scene::pointer_zoomed(const float factor) {
  distance_ = std::clamp(distance_ / factor, min_distance_, max_distance_);
}

void Scene::setup() {
  painter_ = std::make_unique<Painter>();
  motion_blur_ = std::make_unique<MotionBlur>();
  create();
}

void Scene::teardown() {
  destroy();
  motion_blur_.reset();
  painter_.reset();
}

void Scene::update(const float seconds) {
  frame_seconds_ = seconds;
  const auto degrees = turn_speed_ * seconds / tick_seconds;
  for (auto axis = 0; axis < 3; ++axis) {
    if (turning_[axis]) {
      rotation_[axis] = std::fmod(rotation_[axis] + degrees, 360.0f);
    }
  }
  animate(seconds);
}

void Scene::draw() {
  if (blur_) {
    motion_blur_->begin(width(), height());
  }

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  painter_->begin(projection());
  render();

  if (blur_) {
    // The programs mixed in 1/n of a frame per tick; the same fading, whatever the frame rate.
    const auto kept = std::pow(1.0f - 1.0f / std::max(blur_frames_, 1.0f), frame_seconds_ / tick_seconds);
    motion_blur_->end(1.0f - kept);
  }
}
} // namespace retro

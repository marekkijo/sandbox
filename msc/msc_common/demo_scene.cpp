#include "demo_scene.hpp"

#include <gp/gl/gl.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace msc {
namespace {
constexpr auto auto_rotation_speed = 6.0f; // degrees per second
} // namespace

DemoScene::DemoScene(std::string title, const bool auto_rotate)
    : Scene{std::move(title)}
    , auto_rotate_{auto_rotate} {
  if (auto_rotate) {
    controls().toggle("Auto-rotate", auto_rotate_).keys(demo::Key::R);
  }
  controls().pointer(demo::PointerInput::Drag, "Rotate");
  controls().pointer(demo::PointerInput::Zoom, "Zoom");
}

void DemoScene::pointer_dragged(const glm::vec2 &delta) {
  auto_rotate_ = false;
  camera_.rotate(delta);
}

void DemoScene::pointer_zoomed(const float factor) { camera_.zoom(factor); }

void DemoScene::update(const float seconds) {
  if (auto_rotate_) {
    camera_.rotation.y = std::fmod(camera_.rotation.y + auto_rotation_speed * seconds, 360.0f);
  }
  animate(seconds);
}

void DemoScene::draw() {
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glClearColor(clear_color_.r, clear_color_.g, clear_color_.b, clear_color_.a);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  const auto aspect_ratio = static_cast<float>(width()) / static_cast<float>(std::max(height(), 1));
  draw(camera_.projection(aspect_ratio, 0.01f, 100.0f), camera_.view());
}
} // namespace msc

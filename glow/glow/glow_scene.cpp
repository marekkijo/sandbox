#include "glow_scene.hpp"

#include <gp/gl/gl.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace glow {
namespace {
using demo::Key;

constexpr auto field_of_view = 45.0f;
constexpr auto degrees_per_unit = 0.3f;
constexpr auto min_distance = 40.0f;
constexpr auto max_distance = 1200.0f;

const std::vector<std::string> easing_names = {
    "Linear",      "In quad",     "Out quad",      "In-out quad",    "In cubic",    "Out cubic",    "In-out cubic",
    "In quart",    "Out quart",   "In-out quart",  "In quint",       "Out quint",   "In-out quint", "In sine",
    "Out sine",    "In-out sine", "In expo",       "Out expo",       "In-out expo", "In circ",      "Out circ",
    "In-out circ", "In elastic",  "Out elastic",   "In-out elastic", "In back",     "Out back",     "In-out back",
    "In bounce",   "Out bounce",  "In-out bounce",
};

const std::vector<glm::vec3> backgrounds = {
    { 0.0f,  0.0f,  0.0f},
    {0.02f, 0.03f, 0.09f},
    { 1.0f,  1.0f,  1.0f},
};
} // namespace

GlowScene::GlowScene()
    : Scene{"Glow"} {
  declare_controls();
  apply_preset();
}

void GlowScene::declare_controls() {
  auto &c = controls();
  const auto is_motion = [this](const Motion motion) {
    return [this, motion]() { return settings_.motion == motion; };
  };

  c.choice("Preset",
           preset_,
           {"Glow 2007", "Fireflies", "Galaxy", "Fireworks", "Neon tornado", "Shapes", "Bokeh", "Ink"})
      .keys(Key::P)
      .on_change([this]() { apply_preset(); });
  c.toggle("Pause", paused_).keys(Key::Space);
  c.action("Start again", [this]() {
     particles_->reset(settings_);
     renderer_->clear();
   }).keys(Key::R);
  c.range("Particles", settings_.count, 10, 100000).keys(Key::Minus, Key::Equals).step(250);
  c.toggle("Frame rate", show_fps_).keys(Key::F);

  // Moving.
  c.choice("Motion",
           motion_,
           {"Orbits", "Spiral", "Vortex", "Lissajous", "Swarm", "Fountain", "Fireworks", "Follow pointer", "Shapes"})
      .keys(Key::M)
      .on_change([this]() {
        settings_.motion = static_cast<Motion>(motion_);
        particles_->motion_changed(settings_);
        if (settings_.motion == Motion::Shapes) {
          particles_->morph_to(static_cast<Shape>(shape_), settings_);
          hold_left_ = hold_seconds_;
        }
        if (settings_.motion == Motion::Pointer) {
          controls().pointer(demo::PointerInput::Drag, "Move the point they follow");
          controls().pointer(demo::PointerInput::DragSecondary, "Rotate");
        } else {
          controls().pointer(demo::PointerInput::Drag, "Rotate");
          controls().pointer(demo::PointerInput::DragSecondary, "Rotate");
        }
      });
  c.range("Speed", settings_.speed, 0.0f, 4.0f).keys(Key::LeftBracket, Key::RightBracket);
  c.range("Spread", settings_.spread, 10.0f, 150.0f).keys(Key::Semicolon, Key::Apostrophe);
  c.range("Gravity", settings_.gravity, 0.0f, 3.0f).when([this]() {
    return settings_.motion == Motion::Fountain || settings_.motion == Motion::Fireworks;
  });

  // Shapes, morphed with tweener.
  c.choice("Shape", shape_, {"Sphere", "Cube", "Torus", "Helix", "Ring", "Text"})
      .keys(Key::H)
      .when(is_motion(Motion::Shapes))
      .on_change([this]() {
        particles_->morph_to(static_cast<Shape>(shape_), settings_);
        hold_left_ = hold_seconds_;
      });
  c.choice("Easing", settings_.easing, easing_names).keys(Key::E).when(is_motion(Motion::Shapes));
  c.range("Morph time", settings_.morph_seconds, 0.2f, 6.0f).when(is_motion(Motion::Shapes));
  c.range("Stagger", settings_.stagger, 0.0f, 1.0f).when(is_motion(Motion::Shapes));
  c.toggle("Next shape by itself", cycle_shapes_).keys(Key::C).when(is_motion(Motion::Shapes));
  c.range("Hold time", hold_seconds_, 0.5f, 10.0f).when([this]() {
    return settings_.motion == Motion::Shapes && cycle_shapes_;
  });

  // Sizes, as in the settings of 2007.
  c.range("Smallest size", settings_.min_size, 0.2f, 40.0f).on_change([this]() {
    settings_.max_size = std::max(settings_.max_size, settings_.min_size);
  });
  c.range("Largest size", settings_.max_size, 0.5f, 80.0f).on_change([this]() {
    settings_.min_size = std::min(settings_.min_size, settings_.max_size);
  });
  c.choice("Size", size_mode_, {"Random", "Min to max", "Ping-pong", "Set on max"}).keys(Key::N).on_change([this]() {
    settings_.size_mode = static_cast<SizeMode>(size_mode_);
  });

  // The sprite and how it is added.
  c.choice("Sprite", sprite_, {"Gaussian", "Soft ring", "Star", "Bokeh", "Dot"}).keys(Key::S);
  c.range("Sharpness", sharpness_, 0.3f, 4.0f);
  c.choice("Blending", blending_, {"Additive", "Screen", "Alpha", "Multiply", "HDR, tone mapped"})
      .keys(Key::B)
      .on_change([this]() {
        // Multiplying darkens: it needs a light background, and nothing else does.
        if (static_cast<Blending>(blending_) == Blending::Multiply) {
          background_ = 2;
        } else if (background_ == 2) {
          background_ = 0;
        }
      });
  c.range("Exposure", exposure_, 0.1f, 5.0f).when([this]() {
    return static_cast<Blending>(blending_) == Blending::Hdr;
  });
  c.range("Brightness", intensity_, 0.05f, 3.0f).keys(Key::Comma, Key::Period);
  c.choice("Background", background_, {"Black", "Night blue", "White"}).keys(Key::G);

  // Colors.
  c.choice("Colors", color_mode_, {"Two colors", "By life", "By speed", "By distance", "Rainbow"})
      .keys(Key::O)
      .on_change([this]() { settings_.color_mode = static_cast<ColorMode>(color_mode_); });
  c.choice("Palette", palette_, {"Base to second", "Fire", "Ice", "Neon", "Rainbow"})
      .keys(Key::L)
      .when([this]() {
        const auto mode = settings_.color_mode;
        return mode == ColorMode::Life || mode == ColorMode::Speed || mode == ColorMode::Distance;
      })
      .on_change([this]() { settings_.palette = static_cast<Palette>(palette_); });
  const auto uses_colors = [this]() {
    return settings_.color_mode == ColorMode::TwoColors ||
           (settings_.color_mode != ColorMode::Rainbow && settings_.palette == Palette::BaseToSecond);
  };
  c.range("Base red", settings_.base_color.r, 0.0f, 1.0f).when(uses_colors);
  c.range("Base green", settings_.base_color.g, 0.0f, 1.0f).when(uses_colors);
  c.range("Base blue", settings_.base_color.b, 0.0f, 1.0f).when(uses_colors);
  c.range("Second red", settings_.second_color.r, 0.0f, 1.0f).when(uses_colors);
  c.range("Second green", settings_.second_color.g, 0.0f, 1.0f).when(uses_colors);
  c.range("Second blue", settings_.second_color.b, 0.0f, 1.0f).when(uses_colors);
  c.toggle("Animate second red", settings_.animate_second.r).when(uses_colors);
  c.toggle("Animate second green", settings_.animate_second.g).when(uses_colors);
  c.toggle("Animate second blue", settings_.animate_second.b).when(uses_colors);

  // Trails and bloom.
  c.toggle("Trails", trails_).keys(Key::T).on_change([this]() { renderer_->clear(); });
  c.range("Trail length", trail_frames_, 2.0f, 60.0f).when([this]() { return trails_; });
  c.toggle("Bloom", bloom_).keys(Key::K);
  c.range("Bloom strength", bloom_strength_, 0.0f, 3.0f).when([this]() { return bloom_; });
  c.range("Bloom radius", bloom_radius_, 0.5f, 4.0f).when([this]() { return bloom_; });
  c.range("Bloom threshold", bloom_threshold_, 0.0f, 2.0f).when([this]() { return bloom_; });

  // Rotations, as in the settings of 2007.
  c.toggle("Rotate X", turning_.x).keys(Key::X);
  c.range("Rotation X", turn_speed_.x, -90.0f, 90.0f).when([this]() { return turning_.x; });
  c.toggle("Rotate Y", turning_.y).keys(Key::Y);
  c.range("Rotation Y", turn_speed_.y, -90.0f, 90.0f).when([this]() { return turning_.y; });
  c.toggle("Rotate Z", turning_.z).keys(Key::Z);
  c.range("Rotation Z", turn_speed_.z, -90.0f, 90.0f).when([this]() { return turning_.z; });

  c.pointer(demo::PointerInput::Drag, "Rotate");
  c.pointer(demo::PointerInput::DragSecondary, "Rotate");
  c.pointer(demo::PointerInput::Zoom, "Zoom");
}

void GlowScene::apply_preset() {
  // Everything a preset does not name goes back to these.
  settings_ = Settings{};
  motion_ = 0;
  shape_ = 0;
  size_mode_ = 0;
  color_mode_ = 0;
  palette_ = 0;
  sprite_ = 0;
  sharpness_ = 1.0f;
  blending_ = 0;
  intensity_ = 1.0f;
  exposure_ = 1.0f;
  background_ = 0;
  trails_ = false;
  trail_frames_ = 12.0f;
  bloom_ = false;
  bloom_strength_ = 1.0f;
  bloom_radius_ = 1.5f;
  bloom_threshold_ = 0.6f;
  cycle_shapes_ = true;

  switch (preset_) {
  case 0: // Glow 2007: the default settings of the screensaver.
    settings_.count = 50;
    settings_.min_size = 12.0f;
    settings_.max_size = 40.0f;
    size_mode_ = 3;
    intensity_ = 0.8f;
    break;
  case 1: // Fireflies
    settings_.count = 400;
    motion_ = static_cast<int>(Motion::Swarm);
    settings_.spread = 80.0f;
    settings_.speed = 0.6f;
    settings_.min_size = 0.5f;
    settings_.max_size = 5.0f;
    size_mode_ = 2;
    settings_.base_color = {0.75f, 1.0f, 0.3f};
    settings_.second_color = {1.0f, 0.8f, 0.2f};
    settings_.animate_second = glm::bvec3{false};
    background_ = 1;
    trails_ = true;
    trail_frames_ = 8.0f;
    bloom_ = true;
    bloom_strength_ = 0.8f;
    break;
  case 2: // Galaxy
    settings_.count = 40000;
    motion_ = static_cast<int>(Motion::Spiral);
    settings_.spread = 100.0f;
    settings_.min_size = 0.4f;
    settings_.max_size = 2.0f;
    color_mode_ = static_cast<int>(ColorMode::Distance);
    palette_ = static_cast<int>(Palette::Neon);
    blending_ = static_cast<int>(Blending::Hdr);
    intensity_ = 0.35f;
    exposure_ = 1.5f;
    bloom_ = true;
    break;
  case 3: // Fireworks
    settings_.count = 24000;
    motion_ = static_cast<int>(Motion::Fireworks);
    settings_.spread = 90.0f;
    settings_.min_size = 0.6f;
    settings_.max_size = 2.4f;
    color_mode_ = static_cast<int>(ColorMode::Rainbow);
    // A burst starts as thousands of particles in one point: HDR keeps it from turning into a white blob.
    blending_ = static_cast<int>(Blending::Hdr);
    intensity_ = 0.25f;
    exposure_ = 1.2f;
    trails_ = true;
    trail_frames_ = 18.0f;
    bloom_ = true;
    break;
  case 4: // Neon tornado
    settings_.count = 20000;
    motion_ = static_cast<int>(Motion::Vortex);
    settings_.spread = 80.0f;
    settings_.min_size = 0.5f;
    settings_.max_size = 2.0f;
    color_mode_ = static_cast<int>(ColorMode::Speed);
    palette_ = static_cast<int>(Palette::Neon);
    blending_ = static_cast<int>(Blending::Screen);
    intensity_ = 0.6f;
    bloom_ = true;
    break;
  case 5: // Shapes
    settings_.count = 20000;
    motion_ = static_cast<int>(Motion::Shapes);
    settings_.spread = 70.0f;
    settings_.min_size = 0.6f;
    settings_.max_size = 2.0f;
    settings_.easing = tweener::INOUT_BACK;
    color_mode_ = static_cast<int>(ColorMode::Distance);
    palette_ = static_cast<int>(Palette::Rainbow);
    blending_ = static_cast<int>(Blending::Hdr);
    intensity_ = 0.5f;
    bloom_ = true;
    bloom_strength_ = 0.6f;
    break;
  case 6: // Bokeh
    settings_.count = 250;
    motion_ = static_cast<int>(Motion::Lissajous);
    settings_.speed = 0.4f;
    settings_.spread = 90.0f;
    settings_.min_size = 6.0f;
    settings_.max_size = 22.0f;
    sprite_ = static_cast<int>(Sprite::Bokeh);
    sharpness_ = 1.5f;
    intensity_ = 0.35f;
    settings_.base_color = {1.0f, 0.6f, 0.25f};
    settings_.second_color = {0.3f, 0.5f, 1.0f};
    settings_.animate_second = glm::bvec3{false};
    break;
  default: // Ink
    settings_.count = 3000;
    settings_.spread = 80.0f;
    settings_.min_size = 2.0f;
    settings_.max_size = 9.0f;
    color_mode_ = static_cast<int>(ColorMode::Distance);
    palette_ = static_cast<int>(Palette::Neon);
    blending_ = static_cast<int>(Blending::Multiply);
    background_ = 2;
    intensity_ = 0.6f;
    break;
  }

  settings_.motion = static_cast<Motion>(motion_);
  settings_.size_mode = static_cast<SizeMode>(size_mode_);
  settings_.color_mode = static_cast<ColorMode>(color_mode_);
  settings_.palette = static_cast<Palette>(palette_);
  hold_left_ = hold_seconds_;
  if (particles_) {
    particles_->reset(settings_);
    renderer_->clear();
  }
}

void GlowScene::setup() {
  particles_ = std::make_unique<Particles>();
  particles_->reset(settings_);
  renderer_ = std::make_unique<Renderer>();
}

void GlowScene::teardown() {
  renderer_.reset();
  particles_.reset();
}

void GlowScene::update(const float seconds) {
  frame_seconds_ = seconds;

  fps_time_ += seconds;
  ++fps_frames_;
  if (fps_time_ >= 0.5f) {
    fps_ = static_cast<float>(fps_frames_) / fps_time_;
    fps_time_ = 0.0f;
    fps_frames_ = 0;
  }

  for (auto axis = 0; axis < 3; ++axis) {
    if (turning_[axis]) {
      rotation_[axis] = std::fmod(rotation_[axis] + turn_speed_[axis] * seconds, 360.0f);
    }
  }

  if (paused_) {
    return;
  }

  if (settings_.motion == Motion::Shapes && cycle_shapes_ && particles_->morph_finished()) {
    hold_left_ -= seconds;
    if (hold_left_ <= 0.0f) {
      shape_ = (shape_ + 1) % 6;
      particles_->morph_to(static_cast<Shape>(shape_), settings_);
      hold_left_ = hold_seconds_;
    }
  }

  particles_->update(seconds, settings_);
}

void GlowScene::draw() {
  renderer_->draw(particles_->instances(), view(), projection(), look(), frame_seconds_, width(), height());
  if (show_fps_) {
    const auto text = std::to_string(static_cast<int>(std::lround(fps_))) + " FPS  " +
                      std::to_string(particles_->instances().size()) + " P";
    renderer_->draw_text(text, width(), height(), pixel_density(), background_ == 2);
  }
}

void GlowScene::pointer_pressed(const glm::vec2 &position) {
  pointer_position_ = position;
  set_pointer(position);
}

void GlowScene::pointer_hovered(const glm::vec2 &position) {
  pointer_position_ = position;
  set_pointer(position);
}

void GlowScene::pointer_dragged(const glm::vec2 &delta) {
  if (settings_.motion == Motion::Pointer) {
    pointer_position_ += delta * pixel_density();
    set_pointer(pointer_position_);
    return;
  }
  pointer_dragged_secondary(delta);
}

void GlowScene::pointer_dragged_secondary(const glm::vec2 &delta) {
  turning_ = glm::bvec3{false}; // turned by hand: it stays where it was put until a "Rotate" switch is turned on again
  rotation_.y += delta.x * degrees_per_unit;
  rotation_.x += delta.y * degrees_per_unit;
}

void GlowScene::pointer_zoomed(const float factor) {
  distance_ = std::clamp(distance_ / factor, min_distance, max_distance);
}

void GlowScene::set_pointer(const glm::vec2 &position) {
  // The point under the pointer on the plane through the center that faces the camera.
  const auto w = static_cast<float>(std::max(width(), 1));
  const auto h = static_cast<float>(std::max(height(), 1));
  const auto ndc = glm::vec2{position.x / w * 2.0f - 1.0f, 1.0f - position.y / h * 2.0f};
  const auto tan_half = std::tan(glm::radians(field_of_view) / 2.0f);
  const auto eye = glm::vec4{ndc.x * tan_half * (w / h) * distance_, ndc.y * tan_half * distance_, -distance_, 1.0f};
  settings_.pointer = glm::vec3{glm::inverse(view()) * eye};
  settings_.pointer_active = true;
}

Look GlowScene::look() const {
  return Look{
      .sprite = static_cast<Sprite>(sprite_),
      .sharpness = sharpness_,
      .blending = static_cast<Blending>(blending_),
      .intensity = intensity_,
      .exposure = exposure_,
      .background = backgrounds[static_cast<std::size_t>(std::clamp(background_, 0, 2))],
      .trails = trails_,
      .trail_frames = trail_frames_,
      .bloom = bloom_,
      .bloom_strength = bloom_strength_,
      .bloom_radius = bloom_radius_,
      .bloom_threshold = bloom_threshold_,
  };
}

glm::mat4 GlowScene::view() const {
  auto result = glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -distance_});
  result = glm::rotate(result, glm::radians(rotation_.x), glm::vec3{1.0f, 0.0f, 0.0f});
  result = glm::rotate(result, glm::radians(rotation_.y), glm::vec3{0.0f, 1.0f, 0.0f});
  result = glm::rotate(result, glm::radians(rotation_.z), glm::vec3{0.0f, 0.0f, 1.0f});
  return result;
}

glm::mat4 GlowScene::projection() const {
  const auto aspect_ratio = static_cast<float>(width()) / static_cast<float>(std::max(height(), 1));
  return glm::perspective(glm::radians(field_of_view), aspect_ratio, 1.0f, 5000.0f);
}
} // namespace glow

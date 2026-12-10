#include "koch_snow_scene.hpp"

#include <gp/gl/gl.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <utility>

namespace retro {
namespace {
constexpr auto max_steps = 4;
constexpr auto warm_up_ticks = 1200; // the snow has been falling for a while when the program starts
constexpr auto eye_shift = 2.0f;
constexpr auto eye_turn_degrees = 0.3f;
} // namespace

KochSnowScene::KochSnowScene(std::string title, const bool with_red_green_3d)
    : Scene{std::move(title)}
    , with_red_green_3d_{with_red_green_3d}
    , red_green_3d_{with_red_green_3d} {
  near_plane_ = 1.0f;
  far_plane_ = 5000.0f;
  min_distance_ = 20.0f;
  max_distance_ = 800.0f;
  turn_speed_ = 0.25f;
  turning_.y = true;
  blur_frames_ = with_red_green_3d ? 10.0f : 4.0f;

  const auto snow_shown = [this]() { return subject_ == Snow; };
  const auto changed = [this]() { snowflake_changed_ = true; };

  controls().choice("Show", subject_, {"Snowfall", "One snowflake"}).keys(demo::Key::V).on_change([this]() {
    show_subject();
  });
  controls().toggle("Snow falls", falling_).keys(demo::Key::Space).when(snow_shown);
  if (with_red_green_3d_) {
    controls().toggle("Red and green 3D", red_green_3d_).keys(demo::Key::Number3);
  }
  add_turn_controls(false, true, false);
  controls().toggle("Light", light_).keys(demo::Key::L);
  controls().toggle("Fog", fog_).keys(demo::Key::F).when(snow_shown);
  add_blur_controls();
  controls().range("Corners", koch_.corners, 2, 10).keys(demo::Key::Minus, demo::Key::Equals).on_change(changed);
  controls().range("Steps", koch_.steps, 0, max_steps).keys(demo::Key::Comma, demo::Key::Period).on_change(changed);
  controls().toggle("Random spikes", random_spikes_).keys(demo::Key::R).on_change([this]() {
    random_heights_ = random_spike_heights(max_steps);
    snowflake_changed_ = true;
  });
  controls()
      .action("Other random spikes",
              [this]() {
                random_heights_ = random_spike_heights(max_steps);
                snowflake_changed_ = true;
              })
      .keys(demo::Key::T)
      .when([this]() { return random_spikes_; });
  controls().action("Clear the snow", [this]() { snowfall_.clear(); }).keys(demo::Key::C).when(snow_shown);

  show_subject();
}

void KochSnowScene::create() {
  snowflake_ = std::make_unique<Shape>();
  snowfall_.run_ticks(warm_up_ticks, true);
}

void KochSnowScene::destroy() { snowflake_.reset(); }

void KochSnowScene::animate(const float seconds) {
  snowfall_.advance(seconds, falling_ && subject_ == Snow);
  if (snowflake_changed_) {
    rebuild_snowflake();
  }
  if (subject_ == Snow) {
    snowfall_.instances(instances_, snowflake_size_);
  } else {
    instances_.assign(1, Instance{glm::scale(glm::mat4{1.0f}, glm::vec3{snowflake_size_}), glm::vec4{1.0f}});
  }
  snowflake_->set_instances(instances_);
}

void KochSnowScene::paint(Painter &painter, const glm::mat4 &view) {
  painter.set_model_view(view);
  painter.set_color(glm::vec3{1.0f});
  painter.set_smooth(false);
  if (light_) {
    painter.set_light(Light{
        .position = {1.0f, 1.0f, 1.0f, 0.0f},
        .ambient = glm::vec3{0.5f},
        .diffuse = glm::vec3{0.7f},
        .specular = glm::vec3{1.0f},
        .shininess = 128.0f
    });
  } else {
    painter.set_light(std::nullopt);
  }
  if (fog_ && subject_ == Snow) {
    painter.set_fog(Fog{.start = 150.0f, .end = 400.0f});
  } else {
    painter.set_fog(std::nullopt);
  }
  painter.draw_instances(*snowflake_);
}

void KochSnowScene::render() {
  if (!red_green_3d_) {
    Scene::render();
    return;
  }
  // Once for each eye, a little apart: green for one, then red for the other on top.
  const auto eye_view = [this](const float side) {
    auto eye = glm::translate(glm::mat4{1.0f}, glm::vec3{side * eye_shift, 0.0f, 0.0f});
    eye = glm::rotate(eye, glm::radians(side * eye_turn_degrees), glm::vec3{0.0f, 1.0f, 0.0f});
    return eye * view();
  };
  glColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_TRUE);
  paint(painter(), eye_view(1.0f));
  glClear(GL_DEPTH_BUFFER_BIT);
  glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_TRUE);
  paint(painter(), eye_view(-1.0f));
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

void KochSnowScene::show_subject() {
  rotation_ = glm::vec3{0.0f};
  offset_ = glm::vec2{0.0f};
  koch_.corners = 3;
  if (subject_ == Snow) {
    koch_.steps = 2;
    snowflake_size_ = 1.0f;
    distance_ = 250.0f;
  } else {
    koch_.steps = 3;
    snowflake_size_ = 50.0f;
    distance_ = 150.0f;
  }
  snowflake_changed_ = true;
}

void KochSnowScene::rebuild_snowflake() {
  koch_.spike_heights = random_spikes_ ? random_heights_ : std::vector<float>{};
  snowflake_->set(make_koch_snowflake(koch_, true));
  snowflake_changed_ = false;
}
} // namespace retro

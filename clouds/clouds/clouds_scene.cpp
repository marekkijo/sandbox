#include "clouds_scene.hpp"

#include <gp/gl/gl.hpp>
#include <gp/gl/misc.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace clouds {
namespace {
using demo::Key;

constexpr auto cloud_radius = 60.0f;

constexpr auto sprite_vertex_shader = R"glsl(
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 position_size;
layout(location = 2) in vec4 color;

uniform mat4 view;
uniform mat4 projection;
uniform float near_fade;

out vec2 sprite_coord;
out vec4 sprite_color;

void main() {
  vec4 eye = view * vec4(position_size.xyz, 1.0);
  eye.xy += corner * position_size.w;
  gl_Position = projection * eye;
  sprite_coord = corner;
  sprite_color = color;
  // Flying through the sky, a sprite fades out as the eye comes to it instead of filling the screen.
  if (near_fade > 0.0) {
    sprite_color.a *= clamp((-eye.z - 0.5 * position_size.w) / (near_fade * position_size.w), 0.0, 1.0);
  }
}
)glsl";

constexpr auto sprite_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform float softness;

in vec2 sprite_coord;
in vec4 sprite_color;

out vec4 frag_color;

void main() {
  // A gaussian blob, the sprite of the original.
  float r2 = dot(sprite_coord, sprite_coord);
  float a = exp(-r2 * 4.0 / softness) * (1.0 - smoothstep(0.85, 1.0, sqrt(r2))) * sprite_color.a;
  if (a < 0.003) {
    discard;
  }
  frag_color = vec4(sprite_color.rgb, a);
}
)glsl";

constexpr auto sky_vertex_shader = R"glsl(
uniform mat4 inverse_view_projection;

out vec2 tex_coord;
out vec3 direction;

void main() {
  vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
  tex_coord = corner;
  gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
  vec4 far = inverse_view_projection * vec4(gl_Position.xy, 1.0, 1.0);
  direction = far.xyz / far.w;
}
)glsl";

constexpr auto sky_fragment_shader = R"glsl(
#ifdef GL_ES
precision highp float;
#endif

uniform vec3 top;
uniform vec3 bottom;
uniform bool world;

in vec2 tex_coord;
in vec3 direction;

out vec4 frag_color;

void main() {
  // On the screen for one cloud; in the cloudy sky by the height of the direction looked in, so that the horizon stays
  // where it is when the eye looks up or down.
  float t = world ? clamp(0.5 + normalize(direction).y, 0.0, 1.0) : tex_coord.y;
  frag_color = vec4(mix(bottom, top, t), 1.0);
}
)glsl";

struct Sky {
  glm::vec3 top;
  glm::vec3 bottom;
};

// The turquoise of the video first.
constexpr std::array<Sky, 4> skies = {
    {
     {{0.0f, 0.95f, 0.95f}, {0.0f, 0.95f, 0.95f}},
     {{0.2f, 0.45f, 0.85f}, {0.65f, 0.8f, 0.95f}},
     {{0.25f, 0.2f, 0.45f}, {0.95f, 0.55f, 0.35f}},
     {{0.01f, 0.02f, 0.06f}, {0.05f, 0.07f, 0.15f}},
     }
};

struct LightColors {
  glm::vec3 light;
  glm::vec3 shadow;
};

constexpr std::array<LightColors, 3> light_colors = {
    {
     {{1.0f, 1.0f, 1.0f}, {0.22f, 0.25f, 0.33f}},
     {{1.0f, 0.75f, 0.5f}, {0.35f, 0.25f, 0.4f}},
     {{0.8f, 0.9f, 1.0f}, {0.12f, 0.15f, 0.25f}},
     }
};
} // namespace

CloudsScene::CloudsScene()
    : Scene{"Clouds"} {
  camera_.distance = 220.0f;
  camera_.min_distance = 60.0f;
  camera_.max_distance = 1600.0f;
  camera_.rotation = {10.0f, 0.0f};

  auto &c = controls();
  c.choice("Scene", scene_, {"One cloud", "Cloudy sky"}).keys(Key::K).on_change([this]() { scene_changed(); });
  c.choice("Points", distribution_, {"Random", "Denser in the middle", "Cumulus", "Noise", "Shell", "Flat"})
      .keys(Key::D)
      .when([this]() { return scene_ == 0; })
      .on_change([this]() { regenerate(); });
  c.choice("Sky cover",
           sky_cover_,
           {"Scattered cumulus", "Cloud streets", "Mackerel sky", "Broken layer", "Overcast", "Cirrus"})
      .keys(Key::G)
      .when([this]() { return scene_ == 1; })
      .on_change([this]() { regenerate(); });
  c.range("Count", count_, 200, 30000).keys(Key::Minus, Key::Equals).step(200).on_change([this]() { regenerate(); });
  c.action("New cloud", [this]() {
     ++seed_;
     regenerate();
   }).keys(Key::R);
  c.choice("Shading", shading_, {"By the normals", "By the path of the light", "Both"})
      .keys(Key::H)
      .on_change([this]() { lighting_.shading = static_cast<Shading>(shading_); });
  c.range("Normal tilt", lighting_.normal_jitter, 0.0f, 1.0f).when([this]() { return shading_ != 1; });
  c.range("Density", lighting_.density, 0.0f, 4.0f).when([this]() { return shading_ != 0; });
  c.range("Ambient light", lighting_.ambient, 0.0f, 1.0f);
  c.range("Opacity", lighting_.opacity, 0.02f, 1.0f).keys(Key::Comma, Key::Period);
  c.range("Smallest sprite", lighting_.min_size, 1.0f, 40.0f).on_change([this]() {
    lighting_.max_size = std::max(lighting_.max_size, lighting_.min_size);
  });
  c.range("Largest sprite", lighting_.max_size, 1.0f, 60.0f).on_change([this]() {
    lighting_.min_size = std::min(lighting_.min_size, lighting_.max_size);
  });
  c.range("Softness", softness_, 0.3f, 3.0f);
  c.toggle("Sort from the back", sort_).keys(Key::O);
  c.toggle("Billow", billow_).keys(Key::B);
  c.range("Billowing", billow_amount_, 0.0f, 2.0f).when([this]() { return billow_; });
  c.toggle("Light turns by itself", light_turns_).keys(Key::L);
  c.range("Light speed", light_speed_, -90.0f, 90.0f).when([this]() { return light_turns_; });
  c.range("Light height", light_elevation_, -89.0f, 89.0f);
  c.toggle("Show the light", show_light_).keys(Key::V);
  c.choice("Light", light_color_, {"White", "Sunset", "Cold"}).keys(Key::C);
  c.choice("Sky", sky_, {"Turquoise", "Day", "Sunset", "Night"}).keys(Key::Y);
  c.range("Flying speed", fly_speed_, 10.0f, 400.0f).when([this]() { return scene_ == 1; });
  c.action("Reset the view", [this]() {
     cloud_turn_ = glm::mat4{1.0f};
     scene_changed();
   }).keys(Key::Number0);
  c.pointer(demo::PointerInput::Drag, "Turn the cloud / look around (cloudy sky)");
  c.pointer(demo::PointerInput::DragSecondary, "Move the light around");
  c.pointer(demo::PointerInput::DragBoth, "Turn the whole scene (one cloud)");
  c.pointer(demo::PointerInput::Zoom, "Zoom / fly forward (cloudy sky)");
  c.pointer(demo::PointerInput::Walk, "Fly (cloudy sky)");
  c.keys_help({Key::Q, Key::E}, "Down / up (cloudy sky)");

  regenerate();
}

CloudsScene::~CloudsScene() = default;

void CloudsScene::regenerate() {
  if (scene_ == 0) {
    cloud_.generate(static_cast<Distribution>(distribution_), count_, cloud_radius, seed_);
  } else {
    cloud_.generate_sky(static_cast<SkyCover>(sky_cover_), count_, cloud_radius, seed_);
  }
}

void CloudsScene::scene_changed() {
  // A sky is wider than one cloud: the camera steps back and takes more points.
  if (scene_ == 0) {
    camera_.distance = 220.0f;
    camera_.rotation = {10.0f, 0.0f};
  } else {
    count_ = std::max(count_, 16000);
    // Below the layer, looking up at it from where the turned camera used to be.
    fly_eye_ = {0.0f, -155.0f, 291.0f};
    fly_yaw_ = 0.0f;
    fly_pitch_ = 28.0f;
    cloud_turn_ = glm::mat4{1.0f};
  }
  regenerate();
}

glm::vec3 CloudsScene::light_position() const {
  const auto azimuth = glm::radians(light_azimuth_);
  const auto elevation = glm::radians(light_elevation_);
  const auto distance = cloud_.extent() * 1.4f;
  return distance * glm::vec3{std::cos(elevation) * std::sin(azimuth),
                              std::sin(elevation),
                              std::cos(elevation) * std::cos(azimuth)};
}

glm::vec3 CloudsScene::fly_forward() const {
  const auto yaw = glm::radians(fly_yaw_);
  const auto pitch = glm::radians(fly_pitch_);
  return {std::cos(pitch) * std::sin(yaw), std::sin(pitch), -std::cos(pitch) * std::cos(yaw)};
}

glm::mat4 CloudsScene::view() const {
  if (scene_ == 0) {
    return camera_.view();
  }
  return glm::lookAt(fly_eye_, fly_eye_ + fly_forward(), glm::vec3{0.0f, 1.0f, 0.0f});
}

void CloudsScene::setup() {
  sprite_program_ = gp::gl::create_shader_program_from_source(sprite_vertex_shader, sprite_fragment_shader);
  sky_program_ = gp::gl::create_shader_program_from_source(sky_vertex_shader, sky_fragment_shader);
  sprite_vao_ = std::make_unique<gp::gl::VertexArrayObject>();
  corners_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  instances_ = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  empty_vao_ = std::make_unique<gp::gl::VertexArrayObject>();

  constexpr auto corners = std::array<float, 8>{-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
  sprite_vao_->bind();
  corners_->bind();
  corners_->set_data(sizeof(corners), corners.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
  instances_->bind();
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Sprite), nullptr);
  glVertexAttribDivisor(1, 1);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2,
                        4,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Sprite),
                        reinterpret_cast<const void *>(offsetof(Sprite, color))); // NOLINT
  glVertexAttribDivisor(2, 1);
  gp::gl::VertexArrayObject::unbind();
}

void CloudsScene::teardown() {
  empty_vao_.reset();
  instances_.reset();
  corners_.reset();
  sprite_vao_.reset();
  sky_program_.reset();
  sprite_program_.reset();
}

void CloudsScene::update(const float seconds) {
  time_ += seconds;
  if (light_turns_) {
    light_azimuth_ = std::fmod(light_azimuth_ + light_speed_ * seconds, 360.0f);
  }
  if (billow_) {
    cloud_.billow(time_, billow_amount_);
  }

  const auto axes = walk_.axes(*keyboard_state());
  const auto turn = walk_.take_turn();
  if (scene_ != 1) {
    return;
  }
  fly_yaw_ = std::fmod(fly_yaw_ + glm::degrees(turn) + axes.turn * 90.0f * seconds, 360.0f);
  const auto forward = fly_forward();
  const auto right = glm::normalize(glm::cross(forward, glm::vec3{0.0f, 1.0f, 0.0f}));
  const auto &keyboard = *keyboard_state();
  const auto up = (keyboard.is_down(Key::E) ? 1.0f : 0.0f) - (keyboard.is_down(Key::Q) ? 1.0f : 0.0f);
  fly_eye_ += (forward * axes.forward + right * axes.strafe + glm::vec3{0.0f, up, 0.0f}) * fly_speed_ * seconds;
}

void CloudsScene::input(const gp::misc::Event &event) {
  if (scene_ == 1) {
    walk_.handle(event, glm::vec2{width(), height()} / pixel_density());
  }
}

void CloudsScene::draw() {
  const auto w = static_cast<float>(width());
  const auto h = static_cast<float>(std::max(height(), 1));
  const auto view = this->view();
  const auto projection = camera_.projection(w / h, 1.0f, 5000.0f);
  const auto eye = glm::vec3{
      glm::inverse(view) * glm::vec4{0.0f, 0.0f, 0.0f, 1.0f}
  };

  glViewport(0, 0, width(), height());
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  const auto &sky = skies[static_cast<std::size_t>(sky_)];
  sky_program_->use();
  sky_program_->set_uniform("top", sky.top);
  sky_program_->set_uniform("bottom", sky.bottom);
  sky_program_->set_uniform("world", scene_ == 1 ? 1 : 0);
  sky_program_->set_uniform("inverse_view_projection",
                            glm::inverse(projection * glm::mat4{glm::mat3{view}}));
  empty_vao_->bind();
  glDrawArrays(GL_TRIANGLES, 0, 3);

  // The points stay where they are in the cloud; the light and the eye are moved into the space of the turned cloud
  // instead, and the cloud is drawn turned.
  const auto into_cloud = glm::transpose(glm::mat3{cloud_turn_});
  const auto cloud_eye = into_cloud * eye;
  lighting_.shading = static_cast<Shading>(shading_);
  lighting_.light = into_cloud * light_position();
  lighting_.light_color = light_colors[static_cast<std::size_t>(light_color_)].light;
  lighting_.shadow_color = light_colors[static_cast<std::size_t>(light_color_)].shadow;
  auto sprites = cloud_.light(lighting_, cloud_eye, sort_);

  // The light as a small bright sprite, in its place in the order.
  if (show_light_) {
    const auto light = Sprite{
        lighting_.light,
        8.0f,
        glm::vec4{1.0f, 1.0f, 0.85f, 1.0f}
    };
    const auto distance = glm::length(lighting_.light - cloud_eye);
    auto where = sprites.begin();
    if (sort_) {
      where = std::ranges::find_if(sprites,
                                   [&](const Sprite &s) { return glm::length(s.position - cloud_eye) < distance; });
    }
    sprites.insert(where, light);
  }

  glEnable(GL_BLEND);
  // The alpha of the window stays 1: in the browser the page would show through the cloud.
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
  sprite_program_->use();
  sprite_program_->set_uniform("view", view * cloud_turn_);
  sprite_program_->set_uniform("projection", projection);
  sprite_program_->set_uniform("softness", softness_);
  sprite_program_->set_uniform("near_fade", scene_ == 1 ? 1.5f : 0.0f);
  sprite_vao_->bind();
  instances_->bind();
  instances_->set_data(static_cast<GLsizeiptr>(sprites.size() * sizeof(Sprite)), sprites.data(), GL_STREAM_DRAW);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(sprites.size()));
  glDisable(GL_BLEND);
  gp::gl::VertexArrayObject::unbind();
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void CloudsScene::pointer_dragged(const glm::vec2 &delta) {
  if (scene_ == 1) {
    // Looking up and down; turning left and right comes from the walk input, as it does for the thumbs.
    fly_pitch_ = std::clamp(fly_pitch_ - delta.y * 0.3f, -89.0f, 89.0f);
    return;
  }
  // The clouds turn about the axes of the screen, whatever way the camera looks: across for a sideways drag,
  // about the horizontal axis of the screen for an upward one.
  const auto camera_to_world = glm::mat3{glm::inverse(camera_.view())};
  const auto up = camera_to_world * glm::vec3{0.0f, 1.0f, 0.0f};
  const auto right = camera_to_world * glm::vec3{1.0f, 0.0f, 0.0f};
  constexpr auto degrees_per_point = 0.4f;
  auto turn = glm::rotate(glm::mat4{1.0f}, glm::radians(delta.x * degrees_per_point), up);
  turn = glm::rotate(turn, glm::radians(delta.y * degrees_per_point), right);
  cloud_turn_ = turn * cloud_turn_;
}

void CloudsScene::pointer_dragged_both(const glm::vec2 &delta) {
  if (scene_ == 1) {
    pointer_dragged(delta);
    return;
  }
  camera_.rotate(delta);
}

void CloudsScene::pointer_dragged_secondary(const glm::vec2 &delta) {
  light_azimuth_ += delta.x * 0.4f;
  light_elevation_ = std::clamp(light_elevation_ - delta.y * 0.4f, -89.0f, 89.0f);
}

void CloudsScene::pointer_zoomed(const float factor) {
  if (scene_ == 1) {
    if (factor > 0.0f) {
      fly_eye_ += fly_forward() * std::log(factor) * 150.0f;
    }
    return;
  }
  camera_.zoom(factor);
}
} // namespace clouds

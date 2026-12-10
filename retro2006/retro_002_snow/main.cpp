// Falling snow (2006): every snowflake is a small Koch snowflake that drifts and tumbles at random.

#include <retro_common/koch.hpp>
#include <retro_common/scene.hpp>
#include <retro_common/snowfall.hpp>

#include <memory>
#include <vector>

namespace {
constexpr auto warm_up_ticks = 1500; // the snow has been falling for a while when the program starts

class SnowScene : public retro::Scene {
public:
  SnowScene()
      : Scene{"Snow"} {
    distance_ = 200.0f;
    min_distance_ = 20.0f;
    max_distance_ = 800.0f;
    far_plane_ = 2000.0f;
    turn_speed_ = 0.25f;
    turning_.y = true;

    controls().toggle("Snow falls", falling_).keys(demo::Key::Space);
    add_turn_controls(false, true, false);
    controls().action("Clear the snow", [this]() { snowfall_.clear(); }).keys(demo::Key::C);
  }

private:
  void create() override {
    snowflake_ = std::make_unique<retro::Shape>(retro::make_koch_snowflake({.corners = 3, .steps = 2}, true));
    snowfall_.run_ticks(warm_up_ticks, true);
  }

  void destroy() override { snowflake_.reset(); }

  void animate(const float seconds) override {
    snowfall_.advance(seconds, falling_);
    snowfall_.instances(instances_, 1.0f);
    snowflake_->set_instances(instances_);
  }

  void paint(retro::Painter &painter, const glm::mat4 &view) override {
    painter.set_model_view(view);
    painter.set_color(glm::vec3{1.0f});
    painter.set_light(std::nullopt);
    painter.draw_instances(*snowflake_);
  }

  bool falling_{true};
  retro::Snowfall snowfall_{200.0f, 200.0f, -200.0f};
  std::vector<retro::Instance> instances_{};
  std::unique_ptr<retro::Shape> snowflake_{};
};
} // namespace

int main(int, char *[]) {
  SnowScene scene;
  return scene.run();
}

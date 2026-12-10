#include "scene_2d.hpp"

#include <gp/sdl/internal/sdl_renderer.hpp>

namespace gp::sdl {
Scene2D::Scene2D(std::shared_ptr<internal::SDLContext> ctx)
    : ctx_{ctx ? ctx : std::make_shared<internal::SDLContext>()} {}

void Scene2D::init(const int width, const int height, const std::string &title) {
  if (wnd_) {
    return;
  }
  wnd_ = std::make_unique<internal::SDLWindow>(ctx_,
                                               width,
                                               height,
                                               title,
                                               internal::SDLWindow::default_window_flags |
                                                   (high_pixel_density_ ? SDL_WINDOW_HIGH_PIXEL_DENSITY : 0));

  wnd_->set_window_event_callback([this](const misc::Event &event) { window_event_callback(event); });

  auto r = std::make_unique<internal::SDLRenderer>(*wnd_);
  r_ = std::make_shared<Renderer>(std::move(r));

  width_ = width;
  height_ = height;
}

Scene2D::~Scene2D() = default;

int Scene2D::exec() { return ctx_->exec(); }

void Scene2D::set_high_pixel_density(const bool enabled) { high_pixel_density_ = enabled; }

int Scene2D::width() const { return width_; }

int Scene2D::height() const { return height_; }

float Scene2D::pixel_density() const { return wnd_->pixel_density(); }

void Scene2D::set_text_input(const bool enabled) const { wnd_->set_text_input(enabled); }

std::uint64_t Scene2D::timestamp() const { return ctx_->timestamp(); }

void Scene2D::request_close() { ctx_->request_close(); }

std::shared_ptr<const Renderer> Scene2D::renderer() const { return r_; }

const Renderer &Scene2D::r() const { return *r_; }

std::shared_ptr<misc::KeyboardState> Scene2D::keyboard_state() const { return wnd_->keyboard_state(); }

void Scene2D::window_event_callback(const misc::Event &event) {
  if (event.type() == misc::Event::Type::Init) {
    width_ = event.init().width;
    height_ = event.init().height;
  }
  loop(event);
  if (event.type() == misc::Event::Type::Resize) {
    width_ = event.resize().width;
    height_ = event.resize().height;
  }
}
} // namespace gp::sdl

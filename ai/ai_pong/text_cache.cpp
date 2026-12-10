#include "text_cache.hpp"

#include <stdexcept>

namespace ai::pong {
TextCache::TextCache(SDL_Renderer *renderer, const std::string &font_path)
    : renderer_{renderer} {
  if (!TTF_Init()) {
    throw std::runtime_error{"Couldn't initialize TTF: " + std::string{SDL_GetError()}};
  }
  small_font_.reset(TTF_OpenFont(font_path.c_str(), 14.0f));
  normal_font_.reset(TTF_OpenFont(font_path.c_str(), 17.0f));
  large_font_.reset(TTF_OpenFont(font_path.c_str(), 26.0f));
  if (!small_font_ || !normal_font_ || !large_font_) {
    throw std::runtime_error{"Could not load font: " + std::string{SDL_GetError()}};
  }
}

TextCache::~TextCache() {
  textures_.clear();
  small_font_.reset();
  normal_font_.reset();
  large_font_.reset();
  TTF_Quit();
}

SDL_FPoint
TextCache::draw(const std::string &text, const float x, const float y, const SDL_Color color, const Size size) {
  if (text.empty()) {
    return {0.0f, 0.0f};
  }

  const auto packed_color = (std::uint32_t{color.r} << 24u) | (std::uint32_t{color.g} << 16u) |
                            (std::uint32_t{color.b} << 8u) | std::uint32_t{color.a};
  auto key = Key{text, packed_color, size};
  auto it = textures_.find(key);
  if (it == textures_.end()) {
    if (textures_.size() >= max_entries) {
      textures_.clear();
    }
    const auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>{
        TTF_RenderText_Blended(font(size), text.c_str(), 0u, color),
        &SDL_DestroySurface};
    if (!surface) {
      return {0.0f, 0.0f};
    }
    auto texture = TexturePtr{SDL_CreateTextureFromSurface(renderer_, surface.get()), &SDL_DestroyTexture};
    if (!texture) {
      return {0.0f, 0.0f};
    }
    it = textures_.emplace(std::move(key), std::move(texture)).first;
  }

  auto width = 0.0f;
  auto height = 0.0f;
  SDL_GetTextureSize(it->second.get(), &width, &height);
  const auto target = SDL_FRect{x, y, width, height};
  SDL_RenderTexture(renderer_, it->second.get(), nullptr, &target);
  return {width, height};
}

SDL_FPoint TextCache::measure(const std::string &text, const Size size) {
  auto width = 0;
  auto height = 0;
  TTF_GetStringSize(font(size), text.c_str(), 0u, &width, &height);
  return {static_cast<float>(width), static_cast<float>(height)};
}

TTF_Font *TextCache::font(const Size size) const {
  switch (size) {
  case Size::Small:
    return small_font_.get();
  case Size::Large:
    return large_font_.get();
  case Size::Normal:
  default:
    return normal_font_.get();
  }
}
} // namespace ai::pong

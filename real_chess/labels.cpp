#include "labels.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace real_chess {
namespace {
using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

// A rendered run converted to RGBA bytes, so its alpha can be read the same way on every platform.
struct Mask {
  int w{};
  int h{};
  std::vector<std::uint8_t> alpha{};
};

Mask to_mask(SDL_Surface *surface) {
  Mask mask{};
  if (!surface) {
    return mask;
  }
  const auto rgba = SurfacePtr{SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32), &SDL_DestroySurface};
  if (!rgba) {
    return mask;
  }
  mask.w = rgba->w;
  mask.h = rgba->h;
  mask.alpha.resize(static_cast<std::size_t>(mask.w) * static_cast<std::size_t>(mask.h));
  for (auto y = 0; y < mask.h; ++y) {
    const auto *row = static_cast<const std::uint8_t *>(rgba->pixels) + static_cast<std::size_t>(y) * rgba->pitch;
    for (auto x = 0; x < mask.w; ++x) {
      mask.alpha[static_cast<std::size_t>(y) * mask.w + x] = row[x * 4 + 3];
    }
  }
  return mask;
}

// Premultiplied RGBA canvas with "over" compositing.
struct Canvas {
  int w{};
  int h{};
  std::vector<glm::vec4> pixels{};

  void over(const int x, const int y, const glm::vec3 color, const float alpha) {
    if (x < 0 || y < 0 || x >= w || y >= h || alpha <= 0.0f) {
      return;
    }
    auto &p = pixels[static_cast<std::size_t>(y) * w + x];
    p = glm::vec4{color * alpha, alpha} + p * (1.0f - alpha);
  }
};
} // namespace

Labels::Labels(const std::string &font_path)
    : font_path_{font_path} {
  if (!TTF_Init()) {
    throw std::runtime_error("Couldn't initialize TTF: " + std::string{SDL_GetError()});
  }
}

Labels::~Labels() {
  rendered_.clear();
  if (font_) {
    TTF_CloseFont(font_);
  }
  TTF_Quit();
}

void Labels::define(const int id, std::vector<LabelPart> parts) {
  parts_[id] = std::move(parts);
  rendered_.erase(id);
}

bool Labels::has(const int id) const { return parts_.contains(id); }

void Labels::set_pixel_height(const int pixels) {
  const auto height = std::max(8, pixels);
  if (height == pixel_height_) {
    return;
  }
  pixel_height_ = height;
  rendered_.clear();
  if (font_) {
    TTF_CloseFont(font_);
  }
  // The glyphs fill about 80% of the line, the rest is the outline and the shadow.
  font_ = TTF_OpenFont(font_path_.c_str(), static_cast<float>(height) * 0.8f);
  if (!font_) {
    throw std::runtime_error("Couldn't load " + font_path_ + ": " + SDL_GetError());
  }
}

float Labels::bind(const int id) {
  auto it = rendered_.find(id);
  if (it == rendered_.end()) {
    it = rendered_.emplace(id, render(parts_.at(id))).first;
  }
  if (it->second.texture) {
    it->second.texture->bind();
  }
  return it->second.aspect;
}

Labels::Rendered Labels::render(const std::vector<LabelPart> &parts) const {
  const auto outline = std::max(1, pixel_height_ / 16);
  const auto shadow = std::max(1, pixel_height_ / 14);
  const auto white = SDL_Color{255, 255, 255, 255};

  struct Run {
    Mask fill;
    Mask edge;
    const LabelPart *part;
  };
  std::vector<Run> runs;
  auto width = 0;
  auto height = 0;
  for (const auto &part : parts) {
    Run run{};
    run.part = &part;
    TTF_SetFontOutline(font_, 0);
    run.fill = to_mask(SurfacePtr{TTF_RenderText_Blended(font_, part.text.c_str(), 0, white), &SDL_DestroySurface}.get());
    TTF_SetFontOutline(font_, outline);
    run.edge = to_mask(SurfacePtr{TTF_RenderText_Blended(font_, part.text.c_str(), 0, white), &SDL_DestroySurface}.get());
    TTF_SetFontOutline(font_, 0);
    width += run.edge.w;
    height = std::max(height, run.edge.h);
    runs.push_back(std::move(run));
  }
  Rendered result{};
  if (width == 0 || height == 0) {
    return result;
  }

  Canvas canvas{width + shadow, height + shadow, {}};
  canvas.pixels.assign(static_cast<std::size_t>(canvas.w) * canvas.h, glm::vec4{0.0f});
  auto x0 = 0;
  for (const auto &run : runs) {
    const auto y0 = height - run.edge.h;
    // The shadow, the outline and then the filled glyphs with their gradient.
    for (auto y = 0; y < run.edge.h; ++y) {
      for (auto x = 0; x < run.edge.w; ++x) {
        const auto a = run.edge.alpha[static_cast<std::size_t>(y) * run.edge.w + x] / 255.0f;
        canvas.over(x0 + x + shadow, y0 + y + shadow, glm::vec3{0.0f}, a * 0.55f);
      }
    }
    for (auto y = 0; y < run.edge.h; ++y) {
      for (auto x = 0; x < run.edge.w; ++x) {
        const auto a = run.edge.alpha[static_cast<std::size_t>(y) * run.edge.w + x] / 255.0f;
        canvas.over(x0 + x, y0 + y, run.part->outline, a);
      }
    }
    for (auto y = 0; y < run.fill.h; ++y) {
      const auto t = static_cast<float>(y) / static_cast<float>(std::max(1, run.fill.h - 1));
      const auto color = glm::mix(run.part->top, run.part->bottom, t);
      for (auto x = 0; x < run.fill.w; ++x) {
        const auto a = run.fill.alpha[static_cast<std::size_t>(y) * run.fill.w + x] / 255.0f;
        canvas.over(x0 + x + outline, y0 + y + outline, color, a);
      }
    }
    x0 += run.edge.w;
  }

  // Straight alpha, bottom row first (as the textures of the scene are).
  std::vector<std::uint8_t> bytes(canvas.pixels.size() * 4);
  for (auto y = 0; y < canvas.h; ++y) {
    for (auto x = 0; x < canvas.w; ++x) {
      const auto p = canvas.pixels[static_cast<std::size_t>(canvas.h - 1 - y) * canvas.w + x];
      const auto rgb = p.a > 0.0f ? glm::vec3{p} / p.a : glm::vec3{0.0f};
      auto *out = &bytes[(static_cast<std::size_t>(y) * canvas.w + x) * 4];
      out[0] = static_cast<std::uint8_t>(std::lround(std::clamp(rgb.r, 0.0f, 1.0f) * 255.0f));
      out[1] = static_cast<std::uint8_t>(std::lround(std::clamp(rgb.g, 0.0f, 1.0f) * 255.0f));
      out[2] = static_cast<std::uint8_t>(std::lround(std::clamp(rgb.b, 0.0f, 1.0f) * 255.0f));
      out[3] = static_cast<std::uint8_t>(std::lround(std::clamp(p.a, 0.0f, 1.0f) * 255.0f));
    }
  }

  result.texture = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_2D);
  result.texture->bind();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  result.texture->set_image(0, GL_RGBA8, canvas.w, canvas.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, bytes.data());
  result.texture->set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  result.texture->set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  result.texture->set_parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  result.texture->set_parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  result.aspect = static_cast<float>(canvas.w) / static_cast<float>(canvas.h);
  return result;
}
} // namespace real_chess

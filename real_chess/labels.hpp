#pragma once

#include <gp/gl/texture_object.hpp>

#include <SDL3_ttf/SDL_ttf.h>
#include <glm/glm.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace real_chess {
// One run of a caption in one style: a vertical gradient inside a dark or light outline.
struct LabelPart {
  std::string text{};
  glm::vec3 top{};
  glm::vec3 bottom{};
  glm::vec3 outline{};
};

// The captions and the menu buttons, drawn from a font at the size they have on the screen, so they stay sharp at any
// resolution (the version of 2010 used 256 x 64 images). Each one is rendered to a texture when first needed and again
// when the size changes.
class Labels {
public:
  explicit Labels(const std::string &font_path);
  ~Labels();

  Labels(const Labels &) = delete;
  Labels &operator=(const Labels &) = delete;

  void define(int id, std::vector<LabelPart> parts);
  bool has(int id) const;

  // The height of a label of one scene unit, in pixels; a change renders the labels again when they are used.
  void set_pixel_height(int pixels);

  // Binds the texture of the label and returns its width divided by its height.
  float bind(int id);

private:
  struct Rendered {
    std::unique_ptr<gp::gl::TextureObject> texture{};
    float aspect{1.0f};
  };

  Rendered render(const std::vector<LabelPart> &parts) const;

  std::string font_path_{};
  TTF_Font *font_{};
  int pixel_height_{};
  std::map<int, std::vector<LabelPart>> parts_{};
  std::map<int, Rendered> rendered_{};
};
} // namespace real_chess

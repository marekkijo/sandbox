#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <tuple>

namespace ai::pong {
/**
 * @brief Draws text with a font opened once, keeping the rendered labels as textures.
 *
 * The labels of this scene change rarely, so most frames only copy textures that already exist.
 */
class TextCache {
public:
  TextCache(SDL_Renderer *renderer, const std::string &font_path);
  ~TextCache();

  TextCache(const TextCache &) = delete;
  TextCache &operator=(const TextCache &) = delete;
  TextCache(TextCache &&) = delete;
  TextCache &operator=(TextCache &&) = delete;

  enum class Size : std::uint8_t {
    Small,
    Normal,
    Large,
  };

  /** @brief Draws the text with its top left corner at (x, y), returns its width and height. */
  SDL_FPoint draw(const std::string &text, const float x, const float y, const SDL_Color color, const Size size);

  /** @brief Width and height of the text, without drawing it. */
  SDL_FPoint measure(const std::string &text, const Size size);

private:
  using Key = std::tuple<std::string, std::uint32_t, Size>;
  using TexturePtr = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
  using FontPtr = std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)>;

  static constexpr std::size_t max_entries{512u};

  TTF_Font *font(const Size size) const;

  SDL_Renderer *renderer_;
  FontPtr small_font_{nullptr, &TTF_CloseFont};
  FontPtr normal_font_{nullptr, &TTF_CloseFont};
  FontPtr large_font_{nullptr, &TTF_CloseFont};
  std::map<Key, TexturePtr> textures_;
};
} // namespace ai::pong

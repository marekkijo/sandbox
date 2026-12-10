#include "map_file.hpp"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace hl_map {
namespace {
class Reader {
public:
  explicit Reader(const std::string_view text)
      : text_{text} {}

  // Skips white space and comments; false at the end of the text.
  bool skip() {
    while (pos_ < text_.size()) {
      const auto c = text_[pos_];
      if (c == '\n') {
        ++line_;
        ++pos_;
      } else if (std::isspace(static_cast<unsigned char>(c)) != 0) {
        ++pos_;
      } else if (c == '/' && pos_ + 1 < text_.size() && text_[pos_ + 1] == '/') {
        while (pos_ < text_.size() && text_[pos_] != '\n') {
          ++pos_;
        }
      } else {
        return true;
      }
    }
    return false;
  }

  char peek() {
    if (!skip()) {
      fail("unexpected end of the file");
    }
    return text_[pos_];
  }

  void expect(const char c) {
    if (peek() != c) {
      fail(std::string{"expected '"} + c + "'");
    }
    ++pos_;
  }

  std::string quoted() {
    expect('"');
    const auto start = pos_;
    while (pos_ < text_.size() && text_[pos_] != '"') {
      if (text_[pos_] == '\n') {
        ++line_;
      }
      ++pos_;
    }
    if (pos_ >= text_.size()) {
      fail("unterminated string");
    }
    auto value = std::string{text_.substr(start, pos_ - start)};
    ++pos_;
    return value;
  }

  // A run of characters up to white space: a number or a texture name.
  std::string_view word() {
    peek();
    const auto start = pos_;
    while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_])) == 0) {
      ++pos_;
    }
    return text_.substr(start, pos_ - start);
  }

  float number() {
    auto w = word();
    // A number may be glued to a closing parenthesis.
    while (!w.empty() && w.back() == ')') {
      w.remove_suffix(1);
      --pos_;
    }
    const auto text = std::string{w};
    char *end = nullptr;
    const auto value = std::strtof(text.c_str(), &end);
    if (text.empty() || end != text.c_str() + text.size()) {
      fail("expected a number, got '" + text + "'");
    }
    return value;
  }

  // Skips the rest of the line (texture offsets, scales, flags).
  void rest_of_line() {
    while (pos_ < text_.size() && text_[pos_] != '\n') {
      ++pos_;
    }
  }

  [[noreturn]] void fail(const std::string &what) const {
    throw std::runtime_error{"map, line " + std::to_string(line_) + ": " + what};
  }

private:
  std::string_view text_;
  std::size_t pos_{};
  int line_{1};
};

glm::vec3 point(Reader &reader) {
  reader.expect('(');
  auto p = glm::vec3{};
  p.x = reader.number();
  p.y = reader.number();
  p.z = reader.number();
  reader.expect(')');
  return p;
}

Brush brush(Reader &reader) {
  auto b = Brush{};
  reader.expect('{');
  while (reader.peek() != '}') {
    auto face = Face{};
    for (auto &p : face.points) {
      p = point(reader);
    }
    face.texture = std::string{reader.word()};
    reader.rest_of_line();
    b.faces.push_back(std::move(face));
  }
  reader.expect('}');
  return b;
}
} // namespace

const std::string &Entity::get(const std::string &key) const {
  static const auto empty = std::string{};
  const auto it = properties.find(key);
  return it == properties.end() ? empty : it->second;
}

std::optional<glm::vec3> Entity::origin() const {
  const auto &text = get("origin");
  if (text.empty()) {
    return std::nullopt;
  }
  auto stream = std::istringstream{text};
  auto p = glm::vec3{};
  if (!(stream >> p.x >> p.y >> p.z)) {
    return std::nullopt;
  }
  return p;
}

MapFile parse(const std::string_view text) {
  auto reader = Reader{text};
  auto map = MapFile{};
  while (reader.skip()) {
    reader.expect('{');
    auto entity = Entity{};
    for (;;) {
      const auto c = reader.peek();
      if (c == '}') {
        reader.expect('}');
        break;
      }
      if (c == '"') {
        auto key = reader.quoted();
        auto value = reader.quoted();
        // Old files are not consistent about the case of class names ("Func_door").
        if (key == "classname") {
          for (auto &ch : value) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
          }
        }
        entity.properties[std::move(key)] = std::move(value);
      } else if (c == '{') {
        entity.brushes.push_back(brush(reader));
      } else {
        reader.fail(std::string{"unexpected '"} + c + "'");
      }
    }
    map.entities.push_back(std::move(entity));
  }
  return map;
}

MapFile load(const std::string &path) {
  auto file = std::ifstream{path, std::ios::binary};
  if (!file) {
    throw std::runtime_error{"cannot open " + path};
  }
  auto buffer = std::ostringstream{};
  buffer << file.rdbuf();
  return parse(buffer.str());
}
} // namespace hl_map

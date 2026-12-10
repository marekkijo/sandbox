#include "stl.hpp"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace glass {
namespace {
constexpr auto header_size = std::size_t{80};
constexpr auto binary_triangle_size = std::size_t{50};

std::vector<Triangle> parse_text(const std::string_view text) {
  auto stream = std::istringstream{std::string{text}};
  auto triangles = std::vector<Triangle>{};
  auto corners = std::vector<glm::vec3>{};
  auto word = std::string{};
  while (stream >> word) {
    if (word == "vertex") {
      auto v = glm::vec3{};
      if (!(stream >> v.x >> v.y >> v.z)) {
        throw std::runtime_error("STL: a vertex without three numbers");
      }
      corners.push_back(v);
    } else if (word == "endfacet") {
      if (corners.size() == 3) {
        triangles.push_back({corners[0], corners[1], corners[2]});
      }
      corners.clear();
    }
  }
  return triangles;
}

float read_float(const std::byte *data) {
  auto value = 0.0f;
  std::memcpy(&value, data, sizeof(value));
  return value;
}
} // namespace

std::vector<Triangle> parse_stl(const std::span<const std::byte> data) {
  if (data.size() >= header_size + 4) {
    auto count = std::uint32_t{};
    std::memcpy(&count, data.data() + header_size, sizeof(count));
    // A binary file has exactly the size its triangle count says. Some binary files start with "solid" too, so the
    // size decides.
    if (data.size() == header_size + 4 + std::size_t{count} * binary_triangle_size) {
      auto triangles = std::vector<Triangle>(count);
      for (std::size_t i = 0; i < count; ++i) {
        const auto *facet = data.data() + header_size + 4 + i * binary_triangle_size + 12; // after the normal
        for (std::size_t corner = 0; corner < 3; ++corner) {
          const auto *v = facet + corner * 12;
          triangles[i][corner] = {read_float(v), read_float(v + 4), read_float(v + 8)};
        }
      }
      return triangles;
    }
  }
  const auto text = std::string_view{reinterpret_cast<const char *>(data.data()), data.size()};
  if (!text.starts_with("solid")) {
    throw std::runtime_error("STL: neither a binary nor a text file");
  }
  return parse_text(text);
}

std::vector<Triangle> load_stl(const std::string &path) {
  auto file = std::ifstream{path, std::ios::binary};
  if (!file) {
    throw std::runtime_error("Couldn't open " + path);
  }
  const auto bytes = std::vector<char>{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
  return parse_stl(std::as_bytes(std::span{bytes}));
}
} // namespace glass

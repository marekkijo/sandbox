#include "stl.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

namespace {
constexpr auto header_size = std::size_t{80};
constexpr auto count_size = std::size_t{4};
constexpr auto facet_size = std::size_t{50}; // a normal and three corners of three floats each, and two unused bytes
constexpr auto float_size = std::size_t{4};

glm::vec3 read_vector(const std::byte *data) {
  auto values = std::array<float, 3>{};
  std::memcpy(values.data(), data, sizeof(values));
  return {values[0], values[1], values[2]};
}
} // namespace

retro::Vertices read_stl(const std::span<const std::byte> file, const float fit_radius) {
  if (file.size() < header_size + count_size) {
    return {};
  }
  auto count = std::uint32_t{};
  std::memcpy(&count, file.data() + header_size, count_size);
  if ((file.size() - header_size - count_size) / facet_size < count) {
    return {};
  }

  auto vertices = retro::Vertices{};
  vertices.reserve(std::size_t{count} * 3u);
  auto lowest = glm::vec3{std::numeric_limits<float>::max()};
  auto highest = glm::vec3{std::numeric_limits<float>::lowest()};
  for (auto index = std::size_t{0}; index < count; ++index) {
    const auto *facet = file.data() + header_size + count_size + index * facet_size;
    const auto corners = std::array{read_vector(facet + 3u * float_size),
                                    read_vector(facet + 6u * float_size),
                                    read_vector(facet + 9u * float_size)};
    // The normal of the file, as the program used it; where a file leaves it out, the one the corners give.
    auto normal = read_vector(facet);
    if (glm::dot(normal, normal) < 1e-12f) {
      normal = glm::cross(corners[1] - corners[0], corners[2] - corners[0]);
    }
    normal = glm::dot(normal, normal) < 1e-30f ? glm::vec3{0.0f, 0.0f, 1.0f} : glm::normalize(normal);
    for (const auto &corner : corners) {
      vertices.push_back({corner, normal});
      lowest = glm::min(lowest, corner);
      highest = glm::max(highest, corner);
    }
  }
  if (vertices.empty()) {
    return {};
  }

  const auto center = (lowest + highest) / 2.0f;
  auto radius = 0.0f;
  for (const auto &vertex : vertices) {
    radius = std::max(radius, glm::distance(vertex.position, center));
  }
  const auto scale = radius > 0.0f ? fit_radius / radius : 1.0f;
  for (auto &vertex : vertices) {
    vertex.position = (vertex.position - center) * scale;
  }
  return vertices;
}

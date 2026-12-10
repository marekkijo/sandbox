#include "marching_cubes.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace metaballs {
namespace {
// Corner c of a cube is at (c & 1, (c >> 1) & 1, (c >> 2) & 1).
glm::vec3 corner_position(const int corner) {
  return {static_cast<float>(corner & 1), static_cast<float>((corner >> 1) & 1), static_cast<float>((corner >> 2) & 1)};
}

// Edge e runs along axis e / 4. Its lower corner has that coordinate 0 and the other two from the two bits of e % 4.
struct Edge {
  int from{};
  int to{};
  int axis{};
};

Edge edge(const int index) {
  const auto axis = index / 4;
  const auto first = (axis + 1) % 3;
  const auto second = (axis + 2) % 3;
  const auto from = ((index & 1) << first) | (((index >> 1) & 1) << second);
  return {from, from | (1 << axis), axis};
}

int edge_between(const int corner_a, const int corner_b) {
  for (auto index = 0; index < 12; ++index) {
    const auto candidate = edge(index);
    if ((candidate.from == corner_a && candidate.to == corner_b) ||
        (candidate.from == corner_b && candidate.to == corner_a)) {
      return index;
    }
  }
  return -1;
}

// The four corners of a face, going around it.
std::array<int, 4> face_corners(const int axis, const int side) {
  const auto first = (axis + 1) % 3;
  const auto second = (axis + 2) % 3;
  const auto base = side << axis;
  return {base, base | (1 << first), base | (1 << first) | (1 << second), base | (1 << second)};
}
} // namespace

MarchingCubes::MarchingCubes() {
  for (auto inside = 0u; inside < cases_.size(); ++inside) {
    cases_[inside] = make_case(inside);
  }
}

MarchingCubes::Case MarchingCubes::make_case(const unsigned inside_corners) {
  const auto is_inside = [inside_corners](const int corner) { return ((inside_corners >> corner) & 1u) != 0u; };

  // On every face the surface is a line from one cut edge of the face to another. Each cut edge of the cube lies
  // on two faces, so it gets two neighbors, and the lines join into closed loops.
  auto neighbors = std::array<std::array<int, 2>, 12>{};
  auto neighbor_counts = std::array<int, 12>{};
  const auto connect = [&neighbors, &neighbor_counts](const int a, const int b) {
    neighbors[static_cast<std::size_t>(a)][static_cast<std::size_t>(neighbor_counts[static_cast<std::size_t>(a)]++)] =
        b;
    neighbors[static_cast<std::size_t>(b)][static_cast<std::size_t>(neighbor_counts[static_cast<std::size_t>(b)]++)] =
        a;
  };
  for (auto axis = 0; axis < 3; ++axis) {
    for (auto side = 0; side < 2; ++side) {
      const auto corners = face_corners(axis, side);
      auto cut = std::array<int, 4>{}; // the cut edges of the face; edge k is between corners k and k + 1
      auto cut_count = 0;
      for (auto k = 0; k < 4; ++k) {
        const auto a = corners[static_cast<std::size_t>(k)];
        const auto b = corners[static_cast<std::size_t>((k + 1) % 4)];
        if (is_inside(a) != is_inside(b)) {
          cut[static_cast<std::size_t>(cut_count++)] = k;
        }
      }
      const auto face_edge = [&corners](const int k) {
        return edge_between(corners[static_cast<std::size_t>(k % 4)], corners[static_cast<std::size_t>((k + 1) % 4)]);
      };
      if (cut_count == 2) {
        connect(face_edge(cut[0]), face_edge(cut[1]));
      } else if (cut_count == 4) {
        // Two opposite corners are inside: each is cut off by itself. The rule looks only at the face, so the cube
        // on the other side of the face cuts it the same way and the surface has no holes.
        for (auto k = 0; k < 4; ++k) {
          if (is_inside(corners[static_cast<std::size_t>(k)])) {
            connect(face_edge(k + 3), face_edge(k));
          }
        }
      }
    }
  }

  auto triangles = Case{};
  auto visited = std::array<bool, 12>{};
  for (auto start = 0; start < 12; ++start) {
    if (visited[static_cast<std::size_t>(start)] || neighbor_counts[static_cast<std::size_t>(start)] != 2) {
      continue;
    }
    auto loop = std::vector<int>{};
    auto previous = -1;
    auto current = start;
    do {
      visited[static_cast<std::size_t>(current)] = true;
      loop.push_back(current);
      const auto &next = neighbors[static_cast<std::size_t>(current)];
      const auto following = next[0] != previous ? next[0] : next[1];
      previous = current;
      current = following;
    } while (current != start);

    // Turn the loop so that it goes counterclockwise seen from outside: its normal then points from the inside
    // corners of its edges to the outside ones.
    auto normal = glm::vec3{0.0f};
    auto outwards = glm::vec3{0.0f};
    const auto middle = [](const int index) {
      const auto ends = edge(index);
      return (corner_position(ends.from) + corner_position(ends.to)) / 2.0f;
    };
    for (auto at = std::size_t{0}; at < loop.size(); ++at) {
      normal += glm::cross(middle(loop[at]), middle(loop[(at + 1) % loop.size()]));
      const auto ends = edge(loop[at]);
      const auto direction = corner_position(ends.to) - corner_position(ends.from);
      outwards += is_inside(ends.from) ? direction : -direction;
    }
    if (glm::dot(normal, outwards) < 0.0f) {
      std::reverse(loop.begin(), loop.end());
    }

    for (auto at = std::size_t{1}; at + 1 < loop.size(); ++at) {
      triangles.push_back(static_cast<std::uint8_t>(loop[0]));
      triangles.push_back(static_cast<std::uint8_t>(loop[at]));
      triangles.push_back(static_cast<std::uint8_t>(loop[at + 1]));
    }
  }
  return triangles;
}

const std::vector<std::uint32_t> &MarchingCubes::polygonize(const std::vector<float> &values,
                                                            const int cells,
                                                            const glm::vec3 &origin,
                                                            const float cell_size,
                                                            const float threshold,
                                                            const VertexAdded &vertex_added) {
  const auto points = static_cast<std::size_t>(cells) + 1u;
  const auto point_index = [points](const std::size_t x, const std::size_t y, const std::size_t z) {
    return (z * points + y) * points + x;
  };
  indices_.clear();
  if (cells <= 0 || values.size() < points * points * points) {
    return indices_;
  }
  // Three edges start at every grid point, one along each axis.
  edge_vertices_.assign(points * points * points * 3u, -1);
  auto vertex_count = std::uint32_t{0};

  const auto last = static_cast<std::size_t>(cells);
  for (auto z = std::size_t{0}; z < last; ++z) {
    for (auto y = std::size_t{0}; y < last; ++y) {
      for (auto x = std::size_t{0}; x < last; ++x) {
        auto inside = 0u;
        for (auto corner = 0u; corner < 8u; ++corner) {
          const auto value =
              values[point_index(x + (corner & 1u), y + ((corner >> 1u) & 1u), z + ((corner >> 2u) & 1u))];
          if (value > threshold) {
            inside |= 1u << corner;
          }
        }
        if (inside == 0u || inside == 255u) {
          continue;
        }
        for (const auto cube_edge : cases_[inside]) {
          const auto ends = edge(cube_edge);
          const auto from = glm::uvec3{x + static_cast<std::size_t>(ends.from & 1),
                                       y + static_cast<std::size_t>((ends.from >> 1) & 1),
                                       z + static_cast<std::size_t>((ends.from >> 2) & 1)};
          const auto from_index = point_index(from.x, from.y, from.z);
          auto &vertex = edge_vertices_[from_index * 3u + static_cast<std::size_t>(ends.axis)];
          if (vertex < 0) {
            auto to = from;
            to[ends.axis] += 1u;
            const auto from_value = values[from_index];
            const auto to_value = values[point_index(to.x, to.y, to.z)];
            const auto part = (threshold - from_value) / (to_value - from_value);
            auto position = glm::vec3{from};
            position[ends.axis] += std::clamp(part, 0.0f, 1.0f);
            vertex_added(origin + position * cell_size);
            vertex = static_cast<std::int32_t>(vertex_count++);
          }
          indices_.push_back(static_cast<std::uint32_t>(vertex));
        }
      }
    }
  }
  return indices_;
}
} // namespace metaballs

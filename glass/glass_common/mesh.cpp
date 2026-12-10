#include "mesh.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <tuple>

namespace glass {
namespace {
constexpr auto leaf_size = 4;
constexpr auto bin_count = 12;

struct Box {
  glm::vec3 lo{std::numeric_limits<float>::max()};
  glm::vec3 hi{std::numeric_limits<float>::lowest()};

  void grow(const glm::vec3 &p) {
    lo = glm::min(lo, p);
    hi = glm::max(hi, p);
  }

  void grow(const Box &b) {
    lo = glm::min(lo, b.lo);
    hi = glm::max(hi, b.hi);
  }

  float area() const {
    const auto e = hi - lo;
    return e.x < 0.0f ? 0.0f : 2.0f * (e.x * e.y + e.y * e.z + e.z * e.x);
  }
};

struct Node {
  Box box{};
  int first{}; // first triangle (leaf) or first child
  int count{}; // triangles, 0 for a node with children
};

glm::mat3 rotation_to_y(const glm::vec3 &up) {
  const auto u = glm::normalize(up);
  const auto y = glm::vec3{0.0f, 1.0f, 0.0f};
  const auto c = glm::dot(u, y);
  if (c > 0.9999f) {
    return glm::mat3{1.0f};
  }
  if (c < -0.9999f) {
    return glm::mat3{
        glm::vec3{1,  0,  0},
        glm::vec3{0, -1,  0},
        glm::vec3{0,  0, -1}
    };
  }
  // Rodrigues
  const auto axis = glm::normalize(glm::cross(u, y));
  const auto s = std::sqrt(1.0f - c * c);
  const auto k = glm::mat3{
      glm::vec3{      0,  axis.z, -axis.y},
      glm::vec3{-axis.z,       0,  axis.x},
      glm::vec3{ axis.y, -axis.x,       0}
  };
  return glm::mat3{1.0f} + s * k + (1.0f - c) * k * k;
}

// Corners at the same place share normals; their faces are averaged, weighted by area, unless they meet at a crease.
std::vector<std::array<glm::vec3, 3>> smooth_normals(const std::vector<Triangle> &triangles, const float crease) {
  auto lo = glm::vec3{std::numeric_limits<float>::max()};
  auto hi = glm::vec3{std::numeric_limits<float>::lowest()};
  for (const auto &t : triangles) {
    for (const auto &v : t) {
      lo = glm::min(lo, v);
      hi = glm::max(hi, v);
    }
  }
  const auto cell = std::max(glm::length(hi - lo), 1e-6f) * 1e-5f;
  const auto key = [&](const glm::vec3 &v) {
    const auto q = glm::round((v - lo) / cell);
    return std::tuple{static_cast<long>(q.x), static_cast<long>(q.y), static_cast<long>(q.z)};
  };

  auto faces = std::vector<glm::vec3>(triangles.size()); // area weighted
  auto corners = std::map<std::tuple<long, long, long>, std::vector<std::size_t>>{};
  for (std::size_t i = 0; i < triangles.size(); ++i) {
    const auto &t = triangles[i];
    faces[i] = 0.5f * glm::cross(t[1] - t[0], t[2] - t[0]);
    for (const auto &v : t) {
      corners[key(v)].push_back(i);
    }
  }

  const auto cos_crease = std::cos(glm::radians(crease));
  auto normals = std::vector<std::array<glm::vec3, 3>>(triangles.size());
  for (std::size_t i = 0; i < triangles.size(); ++i) {
    const auto face_length = glm::length(faces[i]);
    const auto own = face_length > 0.0f ? faces[i] / face_length : glm::vec3{0.0f, 1.0f, 0.0f};
    for (std::size_t corner = 0; corner < 3; ++corner) {
      auto sum = glm::vec3{};
      for (const auto other : corners[key(triangles[i][corner])]) {
        const auto length = glm::length(faces[other]);
        if (length > 0.0f && glm::dot(faces[other] / length, own) >= cos_crease) {
          sum += faces[other];
        }
      }
      normals[i][corner] = glm::length(sum) > 0.0f ? glm::normalize(sum) : own;
    }
  }
  return normals;
}

class Builder {
public:
  explicit Builder(const std::vector<Triangle> &triangles)
      : triangles_{triangles} {
    order_.resize(triangles.size());
    std::iota(order_.begin(), order_.end(), 0);
    boxes_.resize(triangles.size());
    centers_.resize(triangles.size());
    for (std::size_t i = 0; i < triangles.size(); ++i) {
      for (const auto &v : triangles[i]) {
        boxes_[i].grow(v);
      }
      centers_[i] = (boxes_[i].lo + boxes_[i].hi) * 0.5f;
    }
    nodes_.push_back({});
    nodes_[0].first = 0;
    nodes_[0].count = static_cast<int>(triangles.size());
    split(0);
  }

  const std::vector<Node> &nodes() const { return nodes_; }

  const std::vector<int> &order() const { return order_; }

private:
  void split(const int index) {
    auto &node = nodes_[index];
    node.box = {};
    auto centers = Box{};
    for (auto i = node.first; i < node.first + node.count; ++i) {
      node.box.grow(boxes_[order_[i]]);
      centers.grow(centers_[order_[i]]);
    }
    if (node.count <= leaf_size) {
      return;
    }

    // the cheapest split by the surface area heuristic, over a few bins along each axis
    auto best_cost = node.box.area() * static_cast<float>(node.count);
    auto best_axis = -1;
    auto best_position = 0.0f;
    for (auto axis = 0; axis < 3; ++axis) {
      const auto lo = centers.lo[axis];
      const auto hi = centers.hi[axis];
      if (hi - lo < 1e-9f) {
        continue;
      }
      auto bins = std::array<Box, bin_count>{};
      auto counts = std::array<int, bin_count>{};
      const auto scale = bin_count / (hi - lo);
      for (auto i = node.first; i < node.first + node.count; ++i) {
        const auto t = order_[i];
        const auto b = std::min(bin_count - 1, static_cast<int>((centers_[t][axis] - lo) * scale));
        bins[b].grow(boxes_[t]);
        ++counts[b];
      }
      for (auto plane = 1; plane < bin_count; ++plane) {
        auto left = Box{};
        auto right = Box{};
        auto left_count = 0;
        auto right_count = 0;
        for (auto b = 0; b < plane; ++b) {
          if (counts[b] > 0) {
            left.grow(bins[b]);
            left_count += counts[b];
          }
        }
        for (auto b = plane; b < bin_count; ++b) {
          if (counts[b] > 0) {
            right.grow(bins[b]);
            right_count += counts[b];
          }
        }
        if (left_count == 0 || right_count == 0) {
          continue;
        }
        const auto cost = left.area() * static_cast<float>(left_count) + right.area() * static_cast<float>(right_count);
        if (cost < best_cost) {
          best_cost = cost;
          best_axis = axis;
          best_position = lo + static_cast<float>(plane) / scale;
        }
      }
    }

    auto middle = node.first;
    if (best_axis >= 0) {
      middle = static_cast<int>(std::partition(order_.begin() + node.first,
                                               order_.begin() + node.first + node.count,
                                               [&](const int t) { return centers_[t][best_axis] < best_position; }) -
                                order_.begin());
    }
    if (best_axis < 0 || middle == node.first || middle == node.first + node.count) {
      if (node.count <= leaf_size * 4) {
        return; // a few triangles that cannot be told apart: one leaf
      }
      middle = node.first + node.count / 2; // split by the middle of the list
      const auto axis = [&] {
        const auto e = centers.hi - centers.lo;
        return e.x > e.y && e.x > e.z ? 0 : (e.y > e.z ? 1 : 2);
      }();
      std::nth_element(order_.begin() + node.first,
                       order_.begin() + middle,
                       order_.begin() + node.first + node.count,
                       [&](const int a, const int b) { return centers_[a][axis] < centers_[b][axis]; });
    }

    const auto first = node.first;
    const auto count = node.count;
    const auto left = static_cast<int>(nodes_.size());
    nodes_.push_back({});
    nodes_.push_back({});
    nodes_[left].first = first;
    nodes_[left].count = middle - first;
    nodes_[left + 1].first = middle;
    nodes_[left + 1].count = first + count - middle;
    nodes_[index].first = left; // nodes_ may have moved: no reference to node from here
    nodes_[index].count = 0;
    split(left);
    split(left + 1);
  }

  const std::vector<Triangle> &triangles_;
  std::vector<int> order_{};
  std::vector<Box> boxes_{};
  std::vector<glm::vec3> centers_{};
  std::vector<Node> nodes_{};
};

void pad(std::vector<glm::vec4> &texels) {
  texels.resize(static_cast<std::size_t>(TracedMesh::rows(texels)) * TracedMesh::texture_width);
}

glm::vec2 box_span(const glm::vec3 &origin, const glm::vec3 &inverse, const glm::vec4 &lo, const glm::vec4 &hi) {
  const auto t0 = (glm::vec3{lo} - origin) * inverse;
  const auto t1 = (glm::vec3{hi} - origin) * inverse;
  const auto near = glm::min(t0, t1);
  const auto far = glm::max(t0, t1);
  return {std::max(std::max(near.x, near.y), std::max(near.z, 0.0f)), std::min(std::min(far.x, far.y), far.z)};
}
} // namespace

int TracedMesh::rows(const std::vector<glm::vec4> &texels) {
  return std::max(1, static_cast<int>((texels.size() + texture_width - 1) / texture_width));
}

std::optional<float> TracedMesh::intersect(const glm::vec3 &origin, const glm::vec3 &direction) const {
  const auto inverse = 1.0f / (direction + glm::vec3{1e-9f});
  auto best = std::numeric_limits<float>::max();
  auto found = false;
  auto stack = std::vector<int>{0};
  while (!stack.empty()) {
    const auto node = stack.back();
    stack.pop_back();
    const auto &a = nodes[static_cast<std::size_t>(node) * 2];
    const auto &b = nodes[static_cast<std::size_t>(node) * 2 + 1];
    const auto span = box_span(origin, inverse, a, b);
    if (span.x > span.y || span.x > best) {
      continue;
    }
    const auto first = static_cast<int>(a.w);
    const auto count = static_cast<int>(b.w);
    if (count == 0) {
      stack.push_back(first);
      stack.push_back(first + 1);
      continue;
    }
    for (auto t = first; t < first + count; ++t) {
      const auto v0 = glm::vec3{triangles[static_cast<std::size_t>(t) * 3]};
      const auto e1 = glm::vec3{triangles[static_cast<std::size_t>(t) * 3 + 1]} - v0;
      const auto e2 = glm::vec3{triangles[static_cast<std::size_t>(t) * 3 + 2]} - v0;
      const auto p = glm::cross(direction, e2);
      const auto det = glm::dot(e1, p);
      if (std::abs(det) < 1e-12f) {
        continue;
      }
      const auto tv = origin - v0;
      const auto u = glm::dot(tv, p) / det;
      const auto q = glm::cross(tv, e1);
      const auto v = glm::dot(direction, q) / det;
      const auto d = glm::dot(e2, q) / det;
      if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f && d > 0.0f && d < best) {
        best = d;
        found = true;
      }
    }
  }
  return found ? std::optional{best} : std::nullopt;
}

TracedMesh build_traced_mesh(std::vector<Triangle> triangles, const glm::vec3 &up, const float crease_degrees) {
  // triangles without area (to rounding) are never hit and have no normal of their own
  std::erase_if(triangles, [](const Triangle &t) {
    const auto longest = std::max({glm::length(t[1] - t[0]), glm::length(t[2] - t[1]), glm::length(t[0] - t[2])});
    return glm::length(glm::cross(t[1] - t[0], t[2] - t[0])) <= 1e-6f * longest * longest;
  });
  const auto rotation = rotation_to_y(up);
  auto bounds = Box{};
  for (auto &t : triangles) {
    for (auto &v : t) {
      v = rotation * v;
      bounds.grow(v);
    }
  }
  const auto extent = bounds.hi - bounds.lo;
  const auto scale = 2.0f / std::max({extent.x, extent.y, extent.z, 1e-9f});
  const auto center = (bounds.lo + bounds.hi) * 0.5f;
  for (auto &t : triangles) {
    for (auto &v : t) {
      v = (v - center) * scale;
      v.y += -1.0f - (bounds.lo.y - center.y) * scale;
    }
  }

  const auto normals = smooth_normals(triangles, crease_degrees);
  const auto builder = Builder{triangles};

  auto mesh = TracedMesh{};
  mesh.triangle_count = static_cast<int>(triangles.size());
  mesh.node_count = static_cast<int>(builder.nodes().size());
  for (const auto t : builder.order()) {
    for (std::size_t corner = 0; corner < 3; ++corner) {
      mesh.triangles.emplace_back(triangles[static_cast<std::size_t>(t)][corner], 0.0f);
      mesh.normals.emplace_back(normals[static_cast<std::size_t>(t)][corner], 0.0f);
    }
  }
  for (const auto &node : builder.nodes()) {
    mesh.nodes.emplace_back(node.box.lo, static_cast<float>(node.first));
    mesh.nodes.emplace_back(node.box.hi, static_cast<float>(node.count));
  }
  pad(mesh.triangles);
  pad(mesh.normals);
  pad(mesh.nodes);
  return mesh;
}
} // namespace glass

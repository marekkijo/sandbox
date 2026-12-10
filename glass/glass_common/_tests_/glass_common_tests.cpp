#include <glass_common/mesh.hpp>
#include <glass_common/optics.hpp>
#include <glass_common/stl.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace {
std::vector<glass::Triangle> icosphere_like(const int rings, const int segments) {
  auto triangles = std::vector<glass::Triangle>{};
  const auto point = [](const float theta, const float phi) {
    return glm::vec3{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};
  };
  constexpr auto pi = 3.14159265f;
  for (auto r = 0; r < rings; ++r) {
    for (auto s = 0; s < segments; ++s) {
      const auto t0 = pi * r / rings;
      const auto t1 = pi * (r + 1) / rings;
      const auto p0 = 2.0f * pi * s / segments;
      const auto p1 = 2.0f * pi * (s + 1) / segments;
      // counterclockwise seen from outside
      triangles.push_back({point(t0, p0), point(t1, p1), point(t1, p0)});
      triangles.push_back({point(t0, p0), point(t0, p1), point(t1, p1)});
    }
  }
  return triangles;
}

std::optional<float> brute_force(const std::vector<glm::vec4> &corners,
                                 const int count,
                                 const glm::vec3 &origin,
                                 const glm::vec3 &direction) {
  auto best = std::numeric_limits<float>::max();
  auto found = false;
  for (auto t = 0; t < count; ++t) {
    const auto v0 = glm::vec3{corners[t * 3]};
    const auto e1 = glm::vec3{corners[t * 3 + 1]} - v0;
    const auto e2 = glm::vec3{corners[t * 3 + 2]} - v0;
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
  return found ? std::optional{best} : std::nullopt;
}
} // namespace

TEST(Optics, AbbeNumberGivesTheIndexAndTheSpread) {
  const auto bk7 = glass::Cauchy::from_abbe(1.5168f, 64.17f);
  EXPECT_NEAR(bk7.index(587.6f), 1.5168f, 1e-5f);
  EXPECT_NEAR((bk7.index(587.6f) - 1.0f) / (bk7.index(486.1f) - bk7.index(656.3f)), 64.17f, 0.05f);
  EXPECT_GT(bk7.index(400.0f), bk7.index(700.0f));
}

TEST(Optics, AllWavelengthsTogetherAreWhite) {
  const auto average = glass::average_response(380.0f, 730.0f);
  EXPECT_GT(average.r, 0.0f);
  EXPECT_GT(average.g, 0.0f);
  EXPECT_GT(average.b, 0.0f);
  // green light looks green, red light red
  const auto green = glass::spectral_response(530.0f) / average;
  EXPECT_GT(green.g, green.r);
  EXPECT_GT(green.g, green.b);
  const auto red = glass::spectral_response(650.0f) / average;
  EXPECT_GT(red.r, red.g);
}

TEST(Stl, ReadsBinaryAndText) {
  const auto text = std::string{"solid t\nfacet normal 0 0 1\nouter loop\nvertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\n"
                                "endloop\nendfacet\nendsolid t\n"};
  const auto from_text = glass::parse_stl(std::as_bytes(std::span{text.data(), text.size()}));
  ASSERT_EQ(from_text.size(), 1u);
  EXPECT_EQ(from_text[0][1], glm::vec3(1.0f, 0.0f, 0.0f));

  auto binary = std::vector<std::byte>(84 + 50);
  const auto count = std::uint32_t{1};
  std::memcpy(binary.data() + 80, &count, 4);
  const float values[12] = {0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0};
  std::memcpy(binary.data() + 84, values, sizeof(values));
  const auto from_binary = glass::parse_stl(binary);
  ASSERT_EQ(from_binary.size(), 1u);
  EXPECT_EQ(from_binary[0][2], glm::vec3(0.0f, 3.0f, 0.0f));

  const auto junk = std::string{"not a model"};
  EXPECT_THROW(glass::parse_stl(std::as_bytes(std::span{junk.data(), junk.size()})), std::runtime_error);
}

TEST(TracedMesh, FitsTheModelOnTheFloor) {
  auto triangles = icosphere_like(12, 24);
  for (auto &t : triangles) {
    for (auto &v : t) {
      v = v * glm::vec3{5.0f, 10.0f, 5.0f} + glm::vec3{3.0f, 0.0f, 7.0f};
    }
  }
  // made with z up: z becomes y, and the longest side (y, then z) has the length 2
  const auto mesh = glass::build_traced_mesh(triangles, {0.0f, 0.0f, 1.0f});
  auto lo = glm::vec3{1e9f};
  auto hi = glm::vec3{-1e9f};
  for (auto i = 0; i < mesh.triangle_count * 3; ++i) {
    lo = glm::min(lo, glm::vec3{mesh.triangles[i]});
    hi = glm::max(hi, glm::vec3{mesh.triangles[i]});
  }
  EXPECT_NEAR(lo.y, -1.0f, 1e-4f);
  EXPECT_NEAR(hi.y - lo.y, 1.0f, 1e-3f); // the old z: half as long as the old y
  EXPECT_NEAR(hi.z - lo.z, 2.0f, 1e-3f);
  EXPECT_NEAR(lo.x + hi.x, 0.0f, 1e-4f);
  EXPECT_NEAR(lo.z + hi.z, 0.0f, 1e-4f);
  EXPECT_EQ(mesh.triangles.size() % glass::TracedMesh::texture_width, 0u);
}

TEST(TracedMesh, HierarchyFindsWhatEveryTriangleWouldFind) {
  const auto mesh = glass::build_traced_mesh(icosphere_like(30, 60), {0.0f, 0.0f, 1.0f});
  EXPECT_GT(mesh.node_count, 100);
  auto random = std::mt19937{7};
  auto uniform = std::uniform_real_distribution<float>{-1.0f, 1.0f};
  for (auto i = 0; i < 500; ++i) {
    const auto origin = glm::vec3{uniform(random), uniform(random), uniform(random)} * 3.0f;
    const auto direction = glm::normalize(glm::vec3{uniform(random), uniform(random), uniform(random)});
    const auto expected = brute_force(mesh.triangles, mesh.triangle_count, origin, direction);
    const auto actual = mesh.intersect(origin, direction);
    ASSERT_EQ(expected.has_value(), actual.has_value());
    if (expected) {
      EXPECT_NEAR(*expected, *actual, 1e-5f);
    }
  }
}

TEST(TracedMesh, SmoothNormalsPointOut) {
  const auto mesh = glass::build_traced_mesh(icosphere_like(16, 32), {0.0f, 1.0f, 0.0f});
  for (auto i = 0; i < mesh.triangle_count * 3; ++i) {
    const auto p = glm::vec3{mesh.triangles[i]};
    const auto n = glm::vec3{mesh.normals[i]};
    EXPECT_GT(glm::dot(n, p), 0.9f * glm::length(p) * glm::length(n));
  }
}

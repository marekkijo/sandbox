#include <metaballs_common/field.hpp>
#include <metaballs_common/marching_cubes.hpp>

#include <gtest/gtest.h>

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <cstdint>
#include <map>
#include <random>
#include <utility>
#include <vector>

namespace {
struct Surface {
  std::vector<glm::vec3> vertices{};
  std::vector<std::uint32_t> indices{};
};

Surface polygonize(const metaballs::Field &field, const int cells, const float half_size) {
  const auto origin = glm::vec3{-half_size};
  const auto cell_size = 2.0f * half_size / static_cast<float>(cells);
  auto values = std::vector<float>{};
  field.sample(values, cells, origin, cell_size);

  auto surface = Surface{};
  auto marching_cubes = metaballs::MarchingCubes{};
  surface.indices =
      marching_cubes.polygonize(values,
                                cells,
                                origin,
                                cell_size,
                                metaballs::Field::surface_value,
                                [&surface](const glm::vec3 &position) { surface.vertices.push_back(position); });
  return surface;
}

/** In a closed surface with a consistent winding every edge is used once in each direction. */
bool is_closed(const Surface &surface) {
  auto edges = std::map<std::pair<std::uint32_t, std::uint32_t>, int>{};
  for (auto at = std::size_t{0}; at + 2 < surface.indices.size(); at += 3) {
    for (auto corner = std::size_t{0}; corner < 3; ++corner) {
      ++edges[{surface.indices[at + corner], surface.indices[at + (corner + 1) % 3]}];
    }
  }
  for (const auto &[edge, count] : edges) {
    const auto opposite = edges.find({edge.second, edge.first});
    if (count != 1 || opposite == edges.end() || opposite->second != 1) {
      return false;
    }
  }
  return !edges.empty();
}

float area(const Surface &surface) {
  auto sum = 0.0f;
  for (auto at = std::size_t{0}; at + 2 < surface.indices.size(); at += 3) {
    const auto &a = surface.vertices[surface.indices[at]];
    const auto &b = surface.vertices[surface.indices[at + 1]];
    const auto &c = surface.vertices[surface.indices[at + 2]];
    sum += glm::length(glm::cross(b - a, c - a)) / 2.0f;
  }
  return sum;
}
} // namespace

TEST(MarchingCubesTests, OneBallIsASphere) {
  auto field = metaballs::Field{};
  field.balls.push_back({
      glm::vec3{0.1f, -0.2f, 0.05f},
      0.8f,
      glm::vec3{1.0f}
  });
  const auto surface = polygonize(field, 40, 1.5f);

  ASSERT_FALSE(surface.indices.empty());
  EXPECT_TRUE(is_closed(surface));
  for (const auto &vertex : surface.vertices) {
    EXPECT_NEAR(glm::distance(vertex, field.balls[0].center), 0.8f, 0.01f);
  }
  EXPECT_NEAR(area(surface), 4.0f * glm::pi<float>() * 0.8f * 0.8f, 0.1f);
}

TEST(MarchingCubesTests, TrianglesFaceOutwards) {
  auto field = metaballs::Field{};
  field.balls.push_back({glm::vec3{0.0f}, 0.8f, glm::vec3{1.0f}});
  const auto surface = polygonize(field, 24, 1.5f);

  for (auto at = std::size_t{0}; at + 2 < surface.indices.size(); at += 3) {
    const auto &a = surface.vertices[surface.indices[at]];
    const auto &b = surface.vertices[surface.indices[at + 1]];
    const auto &c = surface.vertices[surface.indices[at + 2]];
    const auto normal = glm::cross(b - a, c - a);
    if (glm::length(normal) > 1e-9f) {
      EXPECT_GT(glm::dot(normal, a + b + c), 0.0f);
    }
  }
}

TEST(MarchingCubesTests, MergingBallsStayClosed) {
  auto generator = std::mt19937{2009};
  auto position = std::uniform_real_distribution<float>{-0.9f, 0.9f};
  auto radius = std::uniform_real_distribution<float>{0.3f, 0.6f};
  for (auto round = 0; round < 25; ++round) {
    auto field = metaballs::Field{};
    for (auto ball = 0; ball < 6; ++ball) {
      field.balls.push_back({
          glm::vec3{position(generator), position(generator), position(generator)},
          radius(generator),
          glm::vec3{1.0f}
      });
    }
    // A coarse grid, so that the cells with two separate pieces of surface come up often.
    const auto surface = polygonize(field, 14, 3.0f);
    ASSERT_FALSE(surface.indices.empty());
    EXPECT_TRUE(is_closed(surface)) << "round " << round;
  }
}

TEST(FieldTests, NormalPointsAwayFromALoneBall) {
  auto field = metaballs::Field{};
  field.balls.push_back({
      glm::vec3{1.0f, 2.0f, 3.0f},
      0.5f,
      glm::vec3{1.0f}
  });
  const auto direction = glm::normalize(glm::vec3{1.0f, -2.0f, 0.5f});
  const auto point = field.balls[0].center + direction * 0.5f;

  EXPECT_NEAR(field.value(point), metaballs::Field::surface_value, 1e-4f);
  EXPECT_NEAR(glm::distance(field.normal(point), direction), 0.0f, 1e-4f);
}

TEST(FieldTests, ColorIsMixedBetweenBalls) {
  auto field = metaballs::Field{};
  field.balls.push_back({
      glm::vec3{-1.0f, 0.0f, 0.0f},
      0.5f,
      glm::vec3{ 1.0f, 0.0f, 0.0f}
  });
  field.balls.push_back({
      glm::vec3{1.0f, 0.0f, 0.0f},
      0.5f,
      glm::vec3{0.0f, 0.0f, 1.0f}
  });

  const auto middle = field.color(glm::vec3{0.0f});
  EXPECT_NEAR(middle.r, 0.5f, 1e-4f);
  EXPECT_NEAR(middle.b, 0.5f, 1e-4f);
  EXPECT_GT(field.color(glm::vec3{-1.0f, 0.4f, 0.0f}).r, 0.95f);
}

#include "chess_3d.hpp"

#include <gp/gl/misc.hpp>

#include <SDL3/SDL.h>
#include <cgltf.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <string_view>

namespace real_chess {
namespace {
constexpr auto pi = 3.14159265358979f;
// One square of "A Beautiful Game" is 6.25 cm.
constexpr auto khronos_square = 0.0625f;
constexpr auto turned_board_top = 0.25f;
constexpr auto lathe_segments = 48;
constexpr auto lathe_v_scale = 0.6f;
constexpr auto marble_size = 512;

using Vertex = Chess3D::Vertex;

struct Geometry {
  std::vector<Vertex> vertices{};
  std::vector<std::uint32_t> indices{};

  void quad(const Vertex &a, const Vertex &b, const Vertex &c, const Vertex &d) {
    const auto base = static_cast<std::uint32_t>(vertices.size());
    vertices.insert(vertices.end(), {a, b, c, d});
    indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  }
};

// A solid of revolution around Y from a profile of (radius, height) points, bottom to top. The normals are smooth,
// except where the profile turns by more than about 50 degrees.
void lathe(Geometry &geometry, const std::vector<glm::vec2> &profile) {
  struct Segment {
    glm::vec2 a, b;
    glm::vec2 na, nb; // normals in (radius, height) at both ends
    float va, vb;
  };
  std::vector<Segment> segments;
  auto travelled = 0.0f;
  for (std::size_t i = 0; i + 1 < profile.size(); ++i) {
    const auto d = profile[i + 1] - profile[i];
    if (glm::length(d) < 1e-6f) {
      continue;
    }
    const auto n = glm::normalize(glm::vec2{d.y, -d.x});
    // v runs along the profile, in units, so that the texture has the same scale on every piece.
    const auto va = travelled * lathe_v_scale;
    travelled += glm::length(d);
    segments.push_back({profile[i], profile[i + 1], n, n, va, travelled * lathe_v_scale});
  }
  // Smooth joints share the mean of the two normals.
  for (std::size_t i = 0; i + 1 < segments.size(); ++i) {
    auto &s0 = segments[i];
    auto &s1 = segments[i + 1];
    if (glm::dot(s0.nb, s1.na) > 0.64f) {
      const auto shared = glm::normalize(s0.nb + s1.na);
      s0.nb = shared;
      s1.na = shared;
    }
  }
  const auto make = [](const glm::vec2 point, const glm::vec2 normal, const float angle, const float u, const float v) {
    const auto c = std::cos(angle);
    const auto s = std::sin(angle);
    return Vertex{{point.x * c, point.y, point.x * s}, {normal.x * c, normal.y, normal.x * s}, {u, v}, {}};
  };
  for (const auto &segment : segments) {
    for (auto i = 0; i < lathe_segments; ++i) {
      const auto a0 = 2.0f * pi * static_cast<float>(i) / lathe_segments;
      const auto a1 = 2.0f * pi * static_cast<float>(i + 1) / lathe_segments;
      // The texture goes round twice.
      const auto u0 = 2.0f * static_cast<float>(i) / lathe_segments;
      const auto u1 = 2.0f * static_cast<float>(i + 1) / lathe_segments;
      geometry.quad(make(segment.a, segment.na, a0, u0, segment.va), make(segment.a, segment.na, a1, u1, segment.va),
                    make(segment.b, segment.nb, a1, u1, segment.vb), make(segment.b, segment.nb, a0, u0, segment.vb));
    }
  }
}

// The profile of a ball of the given radius sitting on a neck at height y0, from the neck up to the top.
void ball(std::vector<glm::vec2> &profile, const float center_y, const float radius, const float from_degrees) {
  for (auto i = 0; i <= 12; ++i) {
    const auto angle = glm::radians(from_degrees + (90.0f - from_degrees) * static_cast<float>(i) / 12.0f);
    profile.emplace_back(radius * std::cos(angle), center_y + radius * std::sin(angle));
  }
  profile.back().x = 0.0f;
}

void box(Geometry &geometry, const glm::vec3 &center, const glm::vec3 &half, const float angle = 0.0f) {
  const auto rotation = glm::rotate(glm::mat4{1.0f}, angle, glm::vec3{0.0f, 1.0f, 0.0f});
  const auto corner = [&](const float x, const float y, const float z) {
    return center + glm::vec3{rotation * glm::vec4{x * half.x, y * half.y, z * half.z, 1.0f}};
  };
  const auto face = [&](const glm::vec3 n, const glm::vec3 a, const glm::vec3 b, const glm::vec3 c, const glm::vec3 d) {
    const auto normal = glm::vec3{rotation * glm::vec4{n, 0.0f}};
    geometry.quad({a, normal, {0, 0}, {}}, {b, normal, {1, 0}, {}}, {c, normal, {1, 1}, {}}, {d, normal, {0, 1}, {}});
  };
  face({1, 0, 0}, corner(1, -1, -1), corner(1, -1, 1), corner(1, 1, 1), corner(1, 1, -1));
  face({-1, 0, 0}, corner(-1, -1, 1), corner(-1, -1, -1), corner(-1, 1, -1), corner(-1, 1, 1));
  face({0, 1, 0}, corner(-1, 1, -1), corner(1, 1, -1), corner(1, 1, 1), corner(-1, 1, 1));
  face({0, -1, 0}, corner(-1, -1, 1), corner(1, -1, 1), corner(1, -1, -1), corner(-1, -1, -1));
  face({0, 0, 1}, corner(1, -1, 1), corner(-1, -1, 1), corner(-1, 1, 1), corner(1, 1, 1));
  face({0, 0, -1}, corner(-1, -1, -1), corner(1, -1, -1), corner(1, 1, -1), corner(-1, 1, -1));
}

// Triangles of a simple counterclockwise polygon, by cutting off ears.
std::vector<std::uint32_t> triangulate(const std::vector<glm::vec2> &polygon) {
  std::vector<std::uint32_t> result;
  std::vector<std::uint32_t> left(polygon.size());
  for (std::size_t i = 0; i < left.size(); ++i) {
    left[i] = static_cast<std::uint32_t>(i);
  }
  const auto cross = [](const glm::vec2 a, const glm::vec2 b, const glm::vec2 c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
  };
  auto guard = 0;
  while (left.size() > 3 && guard++ < 10000) {
    auto cut = false;
    for (std::size_t i = 0; i < left.size(); ++i) {
      const auto ia = left[(i + left.size() - 1) % left.size()];
      const auto ib = left[i];
      const auto ic = left[(i + 1) % left.size()];
      const auto a = polygon[ia];
      const auto b = polygon[ib];
      const auto c = polygon[ic];
      if (cross(a, b, c) <= 0.0f) {
        continue;
      }
      auto inside = false;
      for (const auto other : left) {
        if (other == ia || other == ib || other == ic) {
          continue;
        }
        const auto p = polygon[other];
        if (cross(a, b, p) >= 0.0f && cross(b, c, p) >= 0.0f && cross(c, a, p) >= 0.0f) {
          inside = true;
          break;
        }
      }
      if (inside) {
        continue;
      }
      result.insert(result.end(), {ia, ib, ic});
      left.erase(left.begin() + static_cast<std::ptrdiff_t>(i));
      cut = true;
      break;
    }
    if (!cut) {
      break;
    }
  }
  if (left.size() == 3) {
    result.insert(result.end(), {left[0], left[1], left[2]});
  }
  return result;
}

// A flat shape given in (forward, up), extruded sideways; forward is -Z.
void extrude(Geometry &geometry, const std::vector<glm::vec2> &shape, const float half_thickness) {
  const auto to_world = [](const glm::vec2 p, const float x) { return glm::vec3{x, p.y, -p.x}; };
  const auto triangles = triangulate(shape);
  for (const auto side : {1.0f, -1.0f}) {
    const auto base = static_cast<std::uint32_t>(geometry.vertices.size());
    for (const auto &p : shape) {
      geometry.vertices.push_back({to_world(p, side * half_thickness), {side, 0.0f, 0.0f}, p, {}});
    }
    for (const auto index : triangles) {
      geometry.indices.push_back(base + index);
    }
  }
  for (std::size_t i = 0; i < shape.size(); ++i) {
    const auto a = shape[i];
    const auto b = shape[(i + 1) % shape.size()];
    const auto d = glm::normalize(b - a);
    const auto n2 = glm::vec2{d.y, -d.x}; // outward for a counterclockwise shape
    const auto normal = glm::vec3{0.0f, n2.y, -n2.x};
    geometry.quad({to_world(a, half_thickness), normal, {0, 0}, {}}, {to_world(b, half_thickness), normal, {1, 0}, {}},
                  {to_world(b, -half_thickness), normal, {1, 1}, {}},
                  {to_world(a, -half_thickness), normal, {0, 1}, {}});
  }
}

// Value noise on a lattice that wraps around every period cells, so that the texture tiles.
float lattice(const int x, const int y, const int period, const unsigned seed) {
  auto h = static_cast<unsigned>(((x % period) + period) % period) * 374761393u +
           static_cast<unsigned>(((y % period) + period) % period) * 668265263u + seed * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
}

float noise(const glm::vec2 p, const int period, const unsigned seed) {
  const auto cell = glm::floor(p);
  const auto f = p - cell;
  const auto s = f * f * (3.0f - 2.0f * f);
  const auto x = static_cast<int>(cell.x);
  const auto y = static_cast<int>(cell.y);
  const auto a = glm::mix(lattice(x, y, period, seed), lattice(x + 1, y, period, seed), s.x);
  const auto b = glm::mix(lattice(x, y + 1, period, seed), lattice(x + 1, y + 1, period, seed), s.x);
  return glm::mix(a, b, s.y);
}

// Fractal noise over the unit square, tiling.
float fbm(const glm::vec2 uv, const unsigned seed) {
  auto sum = 0.0f;
  auto amplitude = 0.5f;
  auto period = 4;
  for (auto octave = 0; octave < 5; ++octave) {
    sum += amplitude * noise(uv * static_cast<float>(period), period, seed + static_cast<unsigned>(octave));
    amplitude *= 0.5f;
    period *= 2;
  }
  return sum;
}

// A tiling marble: soft clouds of the base color crossed by veins.
std::vector<std::uint8_t> marble(const glm::vec3 base, const glm::vec3 cloud, const glm::vec3 vein, const unsigned seed) {
  std::vector<std::uint8_t> pixels(static_cast<std::size_t>(marble_size) * marble_size * 4);
  for (auto y = 0; y < marble_size; ++y) {
    for (auto x = 0; x < marble_size; ++x) {
      const auto uv = (glm::vec2{static_cast<float>(x), static_cast<float>(y)} + 0.5f) / static_cast<float>(marble_size);
      const auto clouds = fbm(uv, seed);
      const auto turbulence = fbm(uv + 0.37f, seed + 11u);
      // Whole numbers of waves across the square keep it tiling.
      const auto wave = std::sin(2.0f * pi * (uv.x + 2.0f * uv.y) + 9.0f * turbulence);
      const auto thin = std::pow(1.0f - std::abs(wave), 10.0f);
      const auto fine = std::pow(1.0f - std::abs(std::sin(2.0f * pi * (3.0f * uv.x - uv.y) + 14.0f * clouds)), 24.0f);
      auto color = glm::mix(base, cloud, glm::smoothstep(0.35f, 0.75f, clouds));
      color = glm::mix(color, vein, std::min(1.0f, 0.75f * thin + 0.35f * fine));
      auto *p = &pixels[(static_cast<std::size_t>(y) * marble_size + x) * 4];
      for (auto i = 0; i < 3; ++i) {
        p[i] = static_cast<std::uint8_t>(std::lround(std::clamp(color[i], 0.0f, 1.0f) * 255.0f));
      }
      p[3] = 255;
    }
  }
  return pixels;
}

// The common foot of the turned pieces.
std::vector<glm::vec2> foot(const float radius) {
  return {{0.0f, 0.0f},
          {radius, 0.0f},
          {radius, 0.07f},
          {radius - 0.05f, 0.11f},
          {radius - 0.08f, 0.15f}};
}

Geometry turned_piece(const int type) {
  Geometry geometry;
  switch (type) {
  case 0: { // king
    auto profile = foot(0.40f);
    profile.insert(profile.end(), {{0.25f, 0.21f}, {0.17f, 0.34f}, {0.13f, 0.92f}, {0.23f, 0.97f}, {0.23f, 1.01f},
                                   {0.15f, 1.04f}, {0.18f, 1.10f}, {0.22f, 1.30f}, {0.20f, 1.34f}, {0.0f, 1.36f}});
    lathe(geometry, profile);
    box(geometry, {0.0f, 1.52f, 0.0f}, {0.045f, 0.17f, 0.045f});
    box(geometry, {0.0f, 1.56f, 0.0f}, {0.13f, 0.04f, 0.045f});
  } break;
  case 1: { // queen
    auto profile = foot(0.39f);
    profile.insert(profile.end(), {{0.24f, 0.21f}, {0.16f, 0.34f}, {0.12f, 0.85f}, {0.22f, 0.90f}, {0.22f, 0.94f},
                                   {0.14f, 0.97f}, {0.17f, 1.04f}, {0.25f, 1.20f}, {0.23f, 1.24f}, {0.15f, 1.24f},
                                   {0.11f, 1.27f}});
    ball(profile, 1.33f, 0.08f, -50.0f);
    lathe(geometry, profile);
  } break;
  case 2: { // rook
    auto profile = foot(0.38f);
    profile.insert(profile.end(), {{0.24f, 0.20f}, {0.21f, 0.62f}, {0.27f, 0.68f}, {0.29f, 0.72f}, {0.29f, 0.92f},
                                   {0.21f, 0.92f}, {0.21f, 0.84f}, {0.0f, 0.84f}});
    lathe(geometry, profile);
    for (auto i = 0; i < 6; ++i) {
      const auto angle = 2.0f * pi * static_cast<float>(i) / 6.0f;
      box(geometry, {0.25f * std::cos(angle), 0.98f, 0.25f * std::sin(angle)}, {0.04f, 0.06f, 0.075f}, -angle);
    }
  } break;
  case 3: { // knight
    auto profile = foot(0.38f);
    profile.insert(profile.end(),
                   {{0.26f, 0.20f}, {0.25f, 0.30f}, {0.27f, 0.34f}, {0.24f, 0.38f}, {0.0f, 0.38f}});
    lathe(geometry, profile);
    extrude(geometry,
            {{-0.24f, 0.36f}, {0.22f, 0.36f}, {0.20f, 0.52f}, {0.14f, 0.66f}, {0.30f, 0.80f}, {0.44f, 0.90f},
             {0.47f, 0.98f}, {0.42f, 1.06f}, {0.26f, 1.08f}, {0.14f, 1.16f}, {0.10f, 1.28f}, {0.03f, 1.20f},
             {-0.04f, 1.30f}, {-0.10f, 1.18f}, {-0.20f, 1.08f}, {-0.28f, 0.90f}, {-0.30f, 0.70f}, {-0.28f, 0.52f}},
            0.13f);
  } break;
  case 4: { // bishop
    auto profile = foot(0.37f);
    profile.insert(profile.end(), {{0.22f, 0.19f}, {0.15f, 0.30f}, {0.12f, 0.62f}, {0.20f, 0.66f}, {0.20f, 0.70f},
                                   {0.13f, 0.72f}, {0.17f, 0.80f}, {0.20f, 0.90f}, {0.19f, 1.0f}, {0.14f, 1.08f},
                                   {0.06f, 1.14f}});
    ball(profile, 1.18f, 0.055f, -60.0f);
    lathe(geometry, profile);
  } break;
  default: { // pawn
    auto profile = foot(0.36f);
    profile.insert(profile.end(), {{0.22f, 0.17f}, {0.14f, 0.23f}, {0.11f, 0.42f}, {0.17f, 0.46f}, {0.17f, 0.49f},
                                   {0.10f, 0.52f}});
    ball(profile, 0.64f, 0.15f, -55.0f);
    lathe(geometry, profile);
  } break;
  }
  return geometry;
}

constexpr std::array<float, 6> turned_heights{1.7f, 1.45f, 1.05f, 1.3f, 1.25f, 0.8f};

// The node of "A Beautiful Game" that stands for each piece, by CHESS_TYPE.
constexpr std::array<const char *, 6> khronos_names{"King", "Queen", "Castle", "Knight", "Bishop", "Pawn_Body"};

glm::mat4 world_matrix(const cgltf_node *node) {
  float m[16];
  cgltf_node_transform_world(node, m);
  return glm::make_mat4(m);
}

const cgltf_node *find_node(const cgltf_data *data, const std::string &name) {
  for (cgltf_size i = 0; i < data->nodes_count; ++i) {
    if (data->nodes[i].name && name == data->nodes[i].name) {
      return &data->nodes[i];
    }
  }
  throw std::runtime_error("No node " + name + " in the chess set");
}

std::vector<float> unpack(const cgltf_accessor *accessor, const std::size_t components) {
  std::vector<float> values(accessor->count * components);
  cgltf_accessor_unpack_floats(accessor, values.data(), values.size());
  return values;
}
} // namespace

Chess3D::Chess3D(const gp::gl::TextureObject *board_texture)
    : board_texture_{board_texture} {
  program_ = gp::gl::create_shader_program("shaders/piece");
  program_->use();
  program_->set_uniform("color_map", 0);
  program_->set_uniform("normal_map", 1);
  program_->set_uniform("orm_map", 2);
}

Chess3D::~Chess3D() = default;

Chess3D::PieceSet &Chess3D::set(const Set which) {
  auto &result = which == Set::Khronos ? khronos_ : turned_;
  if (!result.loaded) {
    if (which == Set::Khronos) {
      load_khronos(result);
    } else {
      load_turned(result);
    }
    result.loaded = true;
  }
  return result;
}

float Chess3D::board_top(const Set which) const {
  const auto &pieces = which == Set::Khronos ? khronos_ : turned_;
  if (pieces.loaded) {
    return pieces.board_top;
  }
  return which == Set::Khronos ? 0.0166f / khronos_square : turned_board_top;
}

float Chess3D::piece_height(const Set which, const int type) const {
  const auto &pieces = which == Set::Khronos ? khronos_ : turned_;
  return pieces.loaded ? pieces.heights[static_cast<std::size_t>(type)] : 1.0f;
}

const gp::gl::TextureObject *Chess3D::texture(const std::string &path) {
  if (const auto it = textures_.find(path); it != textures_.end()) {
    return it->second.get();
  }
  using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
  const auto loaded = SurfacePtr{SDL_LoadSurface(path.c_str()), &SDL_DestroySurface};
  if (!loaded) {
    throw std::runtime_error("Couldn't load " + path + ": " + SDL_GetError());
  }
  const auto rgba = SurfacePtr{SDL_ConvertSurface(loaded.get(), SDL_PIXELFORMAT_RGBA32), &SDL_DestroySurface};
  if (!rgba) {
    throw std::runtime_error("Couldn't convert " + path + ": " + SDL_GetError());
  }
  std::vector<std::uint8_t> pixels(static_cast<std::size_t>(rgba->w) * rgba->h * 4);
  for (auto row = 0; row < rgba->h; ++row) {
    std::memcpy(pixels.data() + static_cast<std::size_t>(row) * rgba->w * 4,
                static_cast<const std::uint8_t *>(rgba->pixels) + static_cast<std::size_t>(row) * rgba->pitch,
                static_cast<std::size_t>(rgba->w) * 4);
  }
  // glTF puts (0, 0) at the top left corner of an image, which is the first row given to OpenGL.
  return texture(path, rgba->w, rgba->h, pixels);
}

const gp::gl::TextureObject *Chess3D::texture(const std::string &name, const int width, const int height,
                                              const std::vector<std::uint8_t> &pixels) {
  auto texture = std::make_unique<gp::gl::TextureObject>(GL_TEXTURE_2D);
  texture->bind();
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  texture->set_image(0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  texture->set_parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  texture->set_parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  texture->set_parameter(GL_TEXTURE_WRAP_S, GL_REPEAT);
  texture->set_parameter(GL_TEXTURE_WRAP_T, GL_REPEAT);
  return textures_.insert_or_assign(name, std::move(texture)).first->second.get();
}

Chess3D::Mesh Chess3D::make_mesh(const std::vector<Vertex> &vertices,
                                 const std::vector<std::uint32_t> &indices,
                                 const Material &material) {
  Mesh mesh;
  mesh.vao = std::make_unique<gp::gl::VertexArrayObject>();
  mesh.vao->bind();
  mesh.vbo = std::make_unique<gp::gl::BufferObject>(GL_ARRAY_BUFFER);
  mesh.vbo->bind();
  mesh.vbo->set_data(static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
  mesh.ebo = std::make_unique<gp::gl::BufferObject>(GL_ELEMENT_ARRAY_BUFFER);
  mesh.ebo->bind();
  mesh.ebo->set_data(static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)), indices.data(),
                     GL_STATIC_DRAW);
  const auto stride = static_cast<GLsizei>(sizeof(Vertex));
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(offsetof(Vertex, position)));
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(offsetof(Vertex, normal)));
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(offsetof(Vertex, uv)));
  glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(offsetof(Vertex, tangent)));
  for (GLuint i = 0; i < 4; ++i) {
    glEnableVertexAttribArray(i);
  }
  glBindVertexArray(0);
  mesh.count = static_cast<GLsizei>(indices.size());
  mesh.material = material;
  return mesh;
}

void Chess3D::load_khronos(PieceSet &pieces) {
  const std::string directory = "data/khronos/";
  const auto path = directory + "chess.gltf";
  cgltf_options options{};
  cgltf_data *data = nullptr;
  if (cgltf_parse_file(&options, path.c_str(), &data) != cgltf_result_success) {
    throw std::runtime_error("Couldn't read " + path);
  }
  const auto free_data = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>{data, &cgltf_free};
  if (cgltf_load_buffers(&options, data, path.c_str()) != cgltf_result_success) {
    throw std::runtime_error("Couldn't read the buffers of " + path);
  }

  // From the coordinates of the set (meters, white at -Z, file a at +X) to those of the view.
  const auto to_view = glm::rotate(glm::mat4{1.0f}, pi, glm::vec3{0.0f, 1.0f, 0.0f}) *
                       glm::scale(glm::mat4{1.0f}, glm::vec3{1.0f / khronos_square});

  const auto material_of = [&](const cgltf_material *source) {
    Material material;
    if (!source) {
      return material;
    }
    const auto &pbr = source->pbr_metallic_roughness;
    material.base_color = glm::make_vec4(pbr.base_color_factor);
    material.roughness = pbr.roughness_factor;
    material.metallic = pbr.metallic_factor;
    const auto image = [&](const cgltf_texture_view &view) -> const gp::gl::TextureObject * {
      if (!view.texture || !view.texture->image || !view.texture->image->uri) {
        return nullptr;
      }
      return texture(directory + view.texture->image->uri);
    };
    material.color = image(pbr.base_color_texture);
    material.orm = image(pbr.metallic_roughness_texture);
    material.normal = image(source->normal_texture);
    return material;
  };

  // A node and its children as meshes; origin is subtracted from the positions (the square the piece stands on).
  const auto add_node = [&](Model &model, const cgltf_node *root, const glm::vec3 origin, auto &self,
                            const cgltf_node *node, glm::vec2 &range) -> void {
    const auto transform = to_view * glm::translate(glm::mat4{1.0f}, -origin) * world_matrix(node);
    const auto normal_transform = glm::transpose(glm::inverse(glm::mat3{transform}));
    if (node->mesh) {
      for (cgltf_size p = 0; p < node->mesh->primitives_count; ++p) {
        const auto &primitive = node->mesh->primitives[p];
        std::vector<float> positions, normals, uvs, tangents;
        for (cgltf_size a = 0; a < primitive.attributes_count; ++a) {
          const auto &attribute = primitive.attributes[a];
          switch (attribute.type) {
          case cgltf_attribute_type_position:
            positions = unpack(attribute.data, 3);
            break;
          case cgltf_attribute_type_normal:
            normals = unpack(attribute.data, 3);
            break;
          case cgltf_attribute_type_texcoord:
            if (attribute.index == 0) {
              uvs = unpack(attribute.data, 2);
            }
            break;
          case cgltf_attribute_type_tangent:
            tangents = unpack(attribute.data, 4);
            break;
          default:
            break;
          }
        }
        const auto count = positions.size() / 3;
        std::vector<Vertex> vertices(count);
        for (std::size_t i = 0; i < count; ++i) {
          auto &v = vertices[i];
          v.position = glm::vec3{transform * glm::vec4{positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2], 1}};
          range.x = std::min(range.x, v.position.y);
          range.y = std::max(range.y, v.position.y);
          if (normals.size() >= (i + 1) * 3) {
            v.normal = glm::normalize(normal_transform * glm::vec3{normals[i * 3], normals[i * 3 + 1], normals[i * 3 + 2]});
          }
          if (uvs.size() >= (i + 1) * 2) {
            v.uv = {uvs[i * 2], uvs[i * 2 + 1]};
          }
          if (tangents.size() >= (i + 1) * 4) {
            const auto t = glm::mat3{transform} * glm::vec3{tangents[i * 4], tangents[i * 4 + 1], tangents[i * 4 + 2]};
            v.tangent = glm::vec4{glm::normalize(t), tangents[i * 4 + 3]};
          }
        }
        // The glass top of a pawn has the texture of the body, but its own coordinates fall on an empty part of it:
        // they are made again here, a projection of the ball onto the marble in the middle of the texture.
        if (primitive.material && primitive.material->name &&
            std::string_view{primitive.material->name}.starts_with("Pawn_Top") && count > 0) {
          auto low = vertices[0].position;
          auto high = low;
          for (const auto &v : vertices) {
            low = glm::min(low, v.position);
            high = glm::max(high, v.position);
          }
          const auto size = glm::max(high - low, glm::vec3{1e-6f});
          for (auto &v : vertices) {
            const auto p = (v.position - low) / size;
            v.uv = {0.15f + 0.3f * (p.x + p.z) / 2.0f, 0.3f + 0.2f * (1.0f - p.y)};
          }
        }
        std::vector<std::uint32_t> indices;
        if (primitive.indices) {
          indices.resize(primitive.indices->count);
          for (cgltf_size i = 0; i < primitive.indices->count; ++i) {
            indices[i] = static_cast<std::uint32_t>(cgltf_accessor_read_index(primitive.indices, i));
          }
        } else {
          for (std::size_t i = 0; i < count; ++i) {
            indices.push_back(static_cast<std::uint32_t>(i));
          }
        }
        model.push_back(make_mesh(vertices, indices, material_of(primitive.material)));
      }
    }
    for (cgltf_size c = 0; c < node->children_count; ++c) {
      self(model, root, origin, self, node->children[c], range);
    }
  };

  // The pieces stand on the board of 2010, at the height their feet have in the set.
  auto squares = 1e9f;

  for (auto color = 0; color < 2; ++color) {
    for (auto type = 0; type < 6; ++type) {
      const auto suffix = std::string{color == 0 ? "_W" : "_B"};
      const auto plain = std::string{khronos_names[static_cast<std::size_t>(type)]} + suffix;
      const cgltf_node *node = nullptr;
      try {
        node = find_node(data, plain);
      } catch (const std::runtime_error &) {
        node = find_node(data, plain + "1");
      }
      const auto world = world_matrix(node);
      const auto origin = glm::vec3{world[3].x, 0.0f, world[3].z};
      auto range = glm::vec2{1e9f, -1e9f};
      add_node(pieces.pieces[static_cast<std::size_t>(color)][static_cast<std::size_t>(type)], node, origin, add_node,
               node, range);
      squares = std::min(squares, range.x);
      pieces.heights[static_cast<std::size_t>(type)] = range.y - range.x;
    }
  }
  pieces.board_top = squares;
  add_board(pieces);
}

void Chess3D::add_board(PieceSet &pieces) {
  // The board of 2010 on a block of dark wood, 12 x 12 squares like the scene of the 2D view.
  const auto top_y = pieces.board_top;
  Geometry top;
  constexpr auto half = 6.0f;
  const auto corner = [&](const float x, const float z) {
    return Vertex{{x, top_y, z}, {0, 1, 0}, {(x + half) / (2 * half), (half - z) / (2 * half)}, {}};
  };
  top.quad(corner(-half, half), corner(half, half), corner(half, -half), corner(-half, -half));
  Material board_material;
  board_material.color = board_texture_;
  board_material.roughness = 0.55f;
  pieces.board.push_back(make_mesh(top.vertices, top.indices, board_material));

  Geometry sides;
  box(sides, {0.0f, top_y / 2.0f - 0.001f, 0.0f}, {half, top_y / 2.0f, half});
  Material wood;
  wood.base_color = {0.11f, 0.055f, 0.025f, 1.0f};
  wood.roughness = 0.6f;
  pieces.board.push_back(make_mesh(sides.vertices, sides.indices, wood));
}

void Chess3D::load_turned(PieceSet &pieces) {
  pieces.board_top = turned_board_top;

  add_board(pieces);

  // White and black marble, made here rather than loaded.
  Material ivory;
  ivory.roughness = 0.3f;
  ivory.color = texture("marble:white", marble_size, marble_size,
                        marble({0.93f, 0.91f, 0.86f}, {0.84f, 0.82f, 0.78f}, {0.52f, 0.5f, 0.5f}, 7u));
  Material ebony;
  ebony.roughness = 0.25f;
  ebony.color = texture("marble:black", marble_size, marble_size,
                        marble({0.05f, 0.05f, 0.055f}, {0.11f, 0.1f, 0.1f}, {0.42f, 0.4f, 0.38f}, 23u));
  for (auto type = 0; type < 6; ++type) {
    auto geometry = turned_piece(type);
    for (auto &v : geometry.vertices) {
      v.position.y += turned_board_top;
    }
    pieces.pieces[0][static_cast<std::size_t>(type)].push_back(make_mesh(geometry.vertices, geometry.indices, ivory));
    // The black knight looks the other way.
    for (auto &v : geometry.vertices) {
      v.position.x = -v.position.x;
      v.position.z = -v.position.z;
      v.normal.x = -v.normal.x;
      v.normal.z = -v.normal.z;
    }
    pieces.pieces[1][static_cast<std::size_t>(type)].push_back(make_mesh(geometry.vertices, geometry.indices, ebony));
    pieces.heights[static_cast<std::size_t>(type)] = turned_heights[static_cast<std::size_t>(type)];
  }
}

void Chess3D::draw_model(const Model &model, const glm::mat4 &transform) {
  program_->set_uniform("model", transform);
  program_->set_uniform("normal_model", glm::transpose(glm::inverse(transform)));
  for (const auto &mesh : model) {
    const auto &m = mesh.material;
    program_->set_uniform("base_color", m.base_color);
    program_->set_uniform("roughness", m.roughness);
    program_->set_uniform("metallic", m.metallic);
    program_->set_uniform("use_color_map", m.color ? 1 : 0);
    program_->set_uniform("use_normal_map", m.normal ? 1 : 0);
    program_->set_uniform("use_orm_map", m.orm ? 1 : 0);
    const std::array<const gp::gl::TextureObject *, 3> maps{m.color, m.normal, m.orm};
    for (std::size_t i = 0; i < maps.size(); ++i) {
      if (maps[i]) {
        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(i));
        maps[i]->bind();
      }
    }
    mesh.vao->bind();
    glDrawElements(GL_TRIANGLES, mesh.count, GL_UNSIGNED_INT, nullptr);
  }
  glBindVertexArray(0);
  glActiveTexture(GL_TEXTURE0);
}

void Chess3D::draw_board(const Set which, const glm::mat4 &view_proj, const glm::vec3 &eye) {
  auto &pieces = set(which);
  program_->use();
  program_->set_uniform("view_proj", view_proj);
  program_->set_uniform("eye", eye);
  draw_model(pieces.board, glm::mat4{1.0f});
}

void Chess3D::draw_pieces(const Set which,
                          const glm::mat4 &view_proj,
                          const glm::vec3 &eye,
                          const std::vector<Piece> &list) {
  auto &pieces = set(which);
  program_->use();
  program_->set_uniform("view_proj", view_proj);
  program_->set_uniform("eye", eye);
  for (const auto &piece : list) {
    // The models stand on the board at the origin; scale them around their foot.
    const auto foot = glm::vec3{0.0f, pieces.board_top, 0.0f};
    const auto transform = glm::translate(glm::mat4{1.0f}, piece.position) *
                           glm::scale(glm::mat4{1.0f}, glm::vec3{piece.scale}) *
                           glm::translate(glm::mat4{1.0f}, -foot);
    draw_model(pieces.pieces[static_cast<std::size_t>(piece.color)][static_cast<std::size_t>(piece.type)], transform);
  }
}
} // namespace real_chess

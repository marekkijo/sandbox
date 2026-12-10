#pragma once

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace real_chess {
// The 3D view of the board, added in 2026. One unit is one square; X goes from file a to file h, Z from rank 8 to rank
// 1 (white is at +Z), Y is up and 0 is the table.
class Chess3D {
public:
  enum class Set {
    Khronos, // the pieces of "A Beautiful Game", the Khronos glTF sample chess set (CC BY 4.0)
    Turned,  // pieces turned on a lathe in code, of marble made in code
    // Both stand on the board of 2010.
  };

  struct Piece {
    int color{}; // 0 white, 1 black (CHESS_COLOR)
    int type{};  // CHESS_TYPE: king, queen, rook, knight, bishop, pawn
    glm::vec3 position{};
    float scale{1.0f};
  };

  // board_texture: the board of 2010, which both sets stand on.
  explicit Chess3D(const gp::gl::TextureObject *board_texture);
  ~Chess3D();

  Chess3D(const Chess3D &) = delete;
  Chess3D &operator=(const Chess3D &) = delete;

  // The height of the squares above the table.
  float board_top(Set set) const;

  void draw_board(Set set, const glm::mat4 &view_proj, const glm::vec3 &eye);
  void draw_pieces(Set set, const glm::mat4 &view_proj, const glm::vec3 &eye, const std::vector<Piece> &pieces);

  // The height of a piece, for picking it with a ray.
  float piece_height(Set set, int type) const;

  struct Vertex {
    glm::vec3 position{};
    glm::vec3 normal{};
    glm::vec2 uv{};
    glm::vec4 tangent{};
  };

  struct Material {
    glm::vec4 base_color{1.0f};
    float roughness{0.5f};
    float metallic{0.0f};
    const gp::gl::TextureObject *color{};
    const gp::gl::TextureObject *normal{};
    const gp::gl::TextureObject *orm{};
  };

private:
  struct Mesh {
    std::unique_ptr<gp::gl::VertexArrayObject> vao{};
    std::unique_ptr<gp::gl::BufferObject> vbo{};
    std::unique_ptr<gp::gl::BufferObject> ebo{};
    GLsizei count{};
    Material material{};
  };
  using Model = std::vector<Mesh>;

  struct PieceSet {
    bool loaded{};
    float board_top{};
    Model board{};
    std::array<std::array<Model, 6>, 2> pieces{}; // [color][type]
    std::array<float, 6> heights{};
  };

  PieceSet &set(Set which);
  void load_khronos(PieceSet &set);
  void load_turned(PieceSet &set);
  const gp::gl::TextureObject *texture(const std::string &path);
  const gp::gl::TextureObject *texture(const std::string &name, int width, int height,
                                       const std::vector<std::uint8_t> &pixels);
  void add_board(PieceSet &set);
  static Mesh make_mesh(const std::vector<Vertex> &vertices, const std::vector<std::uint32_t> &indices,
                        const Material &material);
  void draw_model(const Model &model, const glm::mat4 &transform);

  const gp::gl::TextureObject *board_texture_{};
  std::unique_ptr<gp::gl::ShaderProgram> program_{};
  std::map<std::string, std::unique_ptr<gp::gl::TextureObject>> textures_{};
  PieceSet khronos_{};
  PieceSet turned_{};
};
} // namespace real_chess

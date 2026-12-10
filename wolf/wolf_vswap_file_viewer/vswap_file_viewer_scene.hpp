#pragma once

#include "wolf_common/vswap_file.hpp"

#include <demo_kit/scene.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <memory>

namespace wolf {
/**
 * @brief Shows the 64 x 64 pictures of a VSWAP file, the walls and the sprites, one at a time.
 */
class VswapFileViewerScene : public demo::Scene {
public:
  explicit VswapFileViewerScene(std::shared_ptr<const VswapFile> vswap_file);

private:
  enum Kind {
    Walls,
    Sprites
  };

  void setup() override;
  void teardown() override;
  void draw() override;

  void upload();

  std::shared_ptr<const VswapFile> vswap_file_{};

  int kind_{Walls};
  int wall_number_{1};
  int sprite_number_{1};

  std::unique_ptr<gp::gl::VertexArrayObject> vao_{};
  std::unique_ptr<gp::gl::BufferObject> vertex_buffer_{};
  std::unique_ptr<gp::gl::TextureObject> texture_{};
  std::unique_ptr<gp::gl::ShaderProgram> shader_program_{};
};
} // namespace wolf

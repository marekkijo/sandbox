// Bump mapping: a brick wall made of real geometry, and the same wall as a flat quad with a normal map (MSc thesis,
// 2009).
//
// The thesis had three programs: bumpMappingGeometry built a 512 x 512 grid displaced by a height map,
// normalMapGenerator rendered the normals of that grid into a normal map, and bumpMappingNormal lit a flat quad with
// that normal map. Here they are one demo: the normal map is generated from the grid at start, and G switches
// between the two walls.

#include <msc_common/demo_scene.hpp>
#include <msc_common/image.hpp>
#include <msc_common/mesh.hpp>
#include <msc_common/movable_light.hpp>
#include <msc_common/render_target.hpp>
#include <msc_common/shader_utils.hpp>

#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>

#include <glm/gtc/matrix_inverse.hpp>

#include <memory>
#include <string>

namespace {
constexpr auto height_scale = 0.1f; // the height map moves vertices up to 0.1 along z, as in the original

// The 512 x 512 grid of bumpMappingGeometry: x and y in -1..1, z from the height map, smooth normals averaged from
// the neighboring triangles.
msc::MeshData make_height_field(const std::string &path) {
  const auto image = msc::load_image(path);
  const auto width = image.width;
  const auto height = image.height;

  msc::MeshData data;
  data.vertices.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
  const auto index = [width](const int x, const int y) { return static_cast<GLuint>(x + y * width); };

  for (auto y = 0; y < height; ++y) {
    for (auto x = 0; x < width; ++x) {
      // The original read the BMP bottom-up, so y = 0 is the last row of the image.
      const auto bump = static_cast<float>(image.pixel(x, height - 1 - y)[0]) / 255.0f;
      auto &vertex = data.vertices[index(x, y)];
      vertex.position = {2.0f * static_cast<float>(x) / static_cast<float>(width - 1) - 1.0f,
                         2.0f * static_cast<float>(y) / static_cast<float>(height - 1) - 1.0f,
                         bump * height_scale};
      vertex.tex_coord = {static_cast<float>(x) / static_cast<float>(width),
                          static_cast<float>(y) / static_cast<float>(height)};
      vertex.normal = glm::vec3{0.0f};
    }
  }

  data.indices.reserve(static_cast<std::size_t>(width - 1) * static_cast<std::size_t>(height - 1) * 6);
  for (auto y = 0; y < height - 1; ++y) {
    for (auto x = 0; x < width - 1; ++x) {
      for (const auto &triangle : {
               glm::uvec3{    index(x, y), index(x + 1,     y), index(x, y + 1)},
               glm::uvec3{index(x + 1, y), index(x + 1, y + 1), index(x, y + 1)},
      }) {
        const auto &p1 = data.vertices[triangle.x].position;
        const auto &p2 = data.vertices[triangle.y].position;
        const auto &p3 = data.vertices[triangle.z].position;
        const auto face_normal = glm::normalize(glm::cross(p3 - p2, p1 - p2));
        for (auto k = 0; k < 3; ++k) {
          data.vertices[triangle[k]].normal += face_normal;
          data.indices.push_back(triangle[k]);
        }
      }
    }
  }
  for (auto &vertex : data.vertices) {
    vertex.normal = glm::normalize(vertex.normal);
  }
  return data;
}

msc::MeshData make_quad() {
  msc::MeshData data;
  data.vertices = {
      {{-1.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}},
      { {1.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},
      { {-1.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
      {  {1.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
  };
  data.indices = {0, 1, 2, 1, 3, 2};
  return data;
}

class BumpMappingDemo : public msc::DemoScene {
public:
  BumpMappingDemo() {
    using gp::misc::Event;
    add_toggle({"normal mapping (off: geometry)", &normal_mapping_, Event::ScanCode::G});
    add_toggle({"wireframe", &wireframe_, Event::ScanCode::W});
    add_parameter({"shininess", &shininess_, 1.0f, 200.0f, 20.0f, Event::ScanCode::N, Event::ScanCode::M});
    set_rotation({-30.0f, 10.0f});
    set_distance(1.5f);
  }

private:
  std::string mouse_help() const override {
    return "left mouse button: rotate, right mouse button: move the light, middle mouse button: light distance (x) "
           "and zoom (y), wheel: zoom";
  }

  void setup() override {
    const auto height_field = make_height_field("data/textures/bump512.png");
    wall_ = std::make_unique<msc::Mesh>(height_field);
    quad_ = std::make_unique<msc::Mesh>(make_quad());
    light_cube_ = std::make_unique<msc::Mesh>(msc::make_cube(0.025f));
    color_texture_ = std::make_unique<gp::gl::TextureObject>(msc::load_texture("data/textures/color512.png"));

    color_program_ = msc::create_program("shaders/common/color.vs", "shaders/common/color.fs");
    geometry_program_ = msc::create_program("shaders/tex_mapping.vs", "shaders/tex_mapping.fs");
    normal_program_ = msc::create_program("shaders/tex_mapping.vs", "shaders/normal_mapping.fs");

    // normalMapGenerator: the normals of the grid, rendered into a texture of the same size.
    normal_map_ = std::make_unique<msc::RenderTarget>(512, 512);
    const auto generator = msc::create_program("shaders/normal_gen.vs", "shaders/normal_gen.fs");
    normal_map_->bind();
    glClearColor(0.5f, 0.5f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    generator->use();
    wall_->draw();
    msc::RenderTarget::unbind();
  }

  void teardown() override {
    normal_map_.reset();
    normal_program_.reset();
    geometry_program_.reset();
    color_program_.reset();
    color_texture_.reset();
    light_cube_.reset();
    quad_.reset();
    wall_.reset();
  }

  bool on_mouse_drag(const gp::misc::Event::MouseButton button, const float dx, const float dy) override {
    if (button == gp::misc::Event::MouseButton::Middle) {
      zoom(dy * 0.005f);
    }
    return light_.drag(button, dx, dy);
  }

  void draw(const glm::mat4 &projection, const glm::mat4 &view) override {
    color_program_->use();
    color_program_->set_uniform("model_view_proj", projection * light_.model_view(distance()));
    color_program_->set_uniform("color", glm::vec4{1.0f});
    light_cube_->draw();

    auto &program = normal_mapping_ ? *normal_program_ : *geometry_program_;
    program.use();
    program.set_uniform("model_view_proj", projection * view);
    program.set_uniform("model_view", view);
    program.set_uniform("model_view_it", glm::inverseTranspose(view));
    program.set_uniform("light_position", light_.eye_position(distance()));
    program.set_uniform("global_ambient", glm::vec3{0.1f});
    program.set_uniform("light_color", glm::vec3{1.0f});
    program.set_uniform("ke", glm::vec3{0.01f});
    program.set_uniform("ka", glm::vec3{0.2f});
    program.set_uniform("kd", glm::vec3{0.9f});
    program.set_uniform("ks", glm::vec3{1.0f});
    program.set_uniform("shininess", shininess_);
    program.set_uniform("color_decal", 0);
    glActiveTexture(GL_TEXTURE0);
    color_texture_->bind();
    if (normal_mapping_) {
      program.set_uniform("normal_decal", 1);
      normal_map_->bind_texture(1);
      glActiveTexture(GL_TEXTURE0);
    }

    const auto &mesh = normal_mapping_ ? *quad_ : *wall_;
    if (wireframe_) {
      mesh.draw_wireframe();
    } else {
      mesh.draw();
    }
  }

  bool normal_mapping_{false};
  bool wireframe_{false};
  float shininess_{10.0f};
  msc::MovableLight light_{
      {30.0f, -30.0f},
      1.75f
  };

  std::unique_ptr<msc::Mesh> wall_{};
  std::unique_ptr<msc::Mesh> quad_{};
  std::unique_ptr<msc::Mesh> light_cube_{};
  std::unique_ptr<gp::gl::TextureObject> color_texture_{};
  std::unique_ptr<msc::RenderTarget> normal_map_{};
  std::unique_ptr<gp::gl::ShaderProgram> color_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> geometry_program_{};
  std::unique_ptr<gp::gl::ShaderProgram> normal_program_{};
};
} // namespace

int main(int, char *[]) {
  BumpMappingDemo demo;
  return demo.run("Bump Mapping: geometry / normal map");
}

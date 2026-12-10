#pragma once

#include <hl_map/map_file.hpp>

#include <demo_kit/scene.hpp>
#include <demo_kit/walk_input.hpp>

#include <gp/gl/buffer_object.hpp>
#include <gp/gl/shader_program.hpp>
#include <gp/gl/vertex_array_object.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

namespace hl_maps {
/**
 * @brief A viewer of Half-Life .map files: the brushes of the level as solid polygons, coloured by texture name, the
 * brush entities (doors, buttons, triggers) and point entities (characters, weapons, lights) in colours of their kind,
 * and lines from every entity to the entities it fires. Orbit around the level or fly through it.
 */
class MapScene : public demo::Scene {
public:
  MapScene();
  ~MapScene() override;

  MapScene(const MapScene &) = delete;
  MapScene &operator=(const MapScene &) = delete;

  /**
   * @brief A corner of a triangle of the level.
   */
  struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec4 color;
    float layer;  /**< Layer, or -1 for the sky, which is not lit */
    float entity; /**< Index of the entity in the map */
  };

private:
  /**
   * @brief Groups of geometry that can be hidden.
   */
  enum Layer : int { World, BrushEntities, Triggers, PointEntities, Lights, LayerCount };

  struct Mesh {
    gp::gl::VertexArrayObject vao;
    gp::gl::BufferObject vertices{GL_ARRAY_BUFFER};
    GLsizei count{};

    void set(const std::vector<Vertex> &data);
    void draw() const;
  };

  struct LoadedMap {
    std::string file;
    std::string title;
    hl_map::MapFile map;
    std::vector<std::size_t> listed; /**< The entities in the "Entity" list, after "Whole map" */
    std::vector<glm::vec3> min;      /**< Per entity: bounds in view coordinates (empty for none) */
    std::vector<glm::vec3> max;
    glm::vec3 bounds_min{};
    glm::vec3 bounds_max{};
    int selected{}; /**< Value of the "Entity" control: 0 = whole map, else 1 + index in listed */
  };

  void setup() override;
  void teardown() override;
  void resized(const int width, const int height) override;
  void update(const float seconds) override;
  void draw() override;
  void input(const gp::misc::Event &event) override;

  void pointer_pressed(const glm::vec2 &position) override;
  void pointer_released(const glm::vec2 &position) override;
  void pointer_dragged(const glm::vec2 &delta) override;
  void pointer_dragged_secondary(const glm::vec2 &delta) override;
  void pointer_zoomed(const float factor) override;

  void load_map();
  void overview();
  void select_listed();
  void fly_to_start();
  int selected_entity() const;

  glm::mat4 view_matrix() const;
  glm::mat4 projection_matrix() const;
  glm::vec3 camera_position() const;

  std::vector<LoadedMap> maps_{};
  int map_index_{};
  int camera_mode_{}; /**< 0 orbit, 1 fly */
  bool show_[LayerCount]{true, true, true, true, false};
  bool show_links_{true};
  bool show_grid_{true};
  float fly_speed_{400.0f};
  float cut_{25.0f}; /**< Percent of the height of the level cut off from above (in orbit) */

  // Orbit camera, in view coordinates (Y up).
  glm::vec3 target_{};
  float distance_{1000.0f};
  float yaw_{-35.0f};
  float pitch_{35.0f};
  glm::vec3 eased_target_{};
  float eased_distance_{1000.0f};
  // Fly camera.
  glm::vec3 eye_{};
  float fly_yaw_{};
  float fly_pitch_{};

  demo::WalkInput walk_{};
  glm::vec2 press_position_{};
  float travel_{};
  float time_{};
  int width_{1};
  int height_{1};

  std::unique_ptr<gp::gl::ShaderProgram> program_;
  std::unique_ptr<gp::gl::ShaderProgram> line_program_;
  std::unique_ptr<Mesh> solid_;
  std::unique_ptr<Mesh> translucent_;
  std::unique_ptr<Mesh> links_;
};
} // namespace hl_maps

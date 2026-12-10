#include "model_scene.hpp"

#include <gp/gl/misc.hpp>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace loaders {
ModelScene::ModelScene(std::shared_ptr<const Model> model)
    : model_{model} {}

void ModelScene::loop(const gp::misc::Event &event) {
  switch (event.type()) {
  case gp::misc::Event::Type::Init:
    last_timestamp_ms_ = event.timestamp();
    initialize(event.init().width, event.init().height);
    break;
  case gp::misc::Event::Type::Quit:
    finalize();
    break;
  case gp::misc::Event::Type::Resize:
    resize(event.resize().width, event.resize().height);
    break;
  case gp::misc::Event::Type::Redraw:
    animate(event.timestamp());
    redraw();
    swap_buffers();
    break;
  case gp::misc::Event::Type::MouseMove:
    if (event.mouse_move().left_is_down()) {
      animate_ = false;
      const auto speed_factor = 0.1f;
      camera_rot_.x += event.mouse_move().y_rel * speed_factor;
      camera_rot_.y += event.mouse_move().x_rel * speed_factor;
    }
    break;
  case gp::misc::Event::Type::MouseScroll: {
    const auto speed_factor = 0.1f;
    const auto zoom_amount = std::fabsf(event.mouse_scroll().vertical) * speed_factor;
    const auto zoom_direction = event.mouse_scroll().vertical < 0.0f;
    if (zoom_direction) {
      camera_pos_ *= 1.0f + zoom_amount;
    } else {
      camera_pos_ *= 1.0f - zoom_amount;
    }
  } break;
  case gp::misc::Event::Type::Key:
    if (event.key().action == gp::misc::Event::Action::Pressed &&
        event.key().scan_code == gp::misc::Event::ScanCode::R) {
      animate_ = !animate_;
    }
    break;
  case gp::misc::Event::Type::DragDrop:
    break;
  default:
    break;
  }
}

void ModelScene::initialize(const int width, const int height) {
  glEnable(GL_DEPTH_TEST);
  glFrontFace(GL_CCW);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
  glReadBuffer(GL_BACK);

  camera_pos_ = glm::vec3{0.0f, 1.0f, 6.0f};
  camera_rot_ = glm::vec3{0.0f, 0.0f, 0.0f};

  resize(width, height);

  upload_data();
  shader_program_ = gp::gl::create_shader_program("shaders/shader_program");
}

void ModelScene::finalize() {
  shader_program_.reset();
  meshes_.clear();
}

void ModelScene::resize(const int width, const int height) {
  glViewport(0, 0, width, height);
  projection_ = glm::perspective(glm::radians(60.0f), static_cast<float>(width) / height, 1.1f, 819200.0f);
}

void ModelScene::animate(const std::uint64_t timestamp) {
  const auto time_elapsed_ms = timestamp - last_timestamp_ms_;

  if (animate_) {
    const auto speed_factor = static_cast<float>(time_elapsed_ms) / 100.0f;
    camera_rot_.x += speed_factor;
    camera_rot_.y += speed_factor;
  }

  last_timestamp_ms_ = timestamp;
}

void ModelScene::redraw() {
  auto camera_rot_mat = glm::rotate(glm::mat4(1.0f), glm::radians(camera_rot_.x), glm::vec3(1.0f, 0.0f, 0.0f));
  camera_rot_mat = glm::rotate(camera_rot_mat, glm::radians(camera_rot_.y), glm::vec3(0.0f, 1.0f, 0.0f));
  camera_rot_mat = glm::rotate(camera_rot_mat, glm::radians(camera_rot_.z), glm::vec3(0.0f, 0.0f, 1.0f));

  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  shader_program_->use();
  shader_program_->set_uniform("camera_rot", camera_rot_mat);

  const auto view = glm::lookAt(camera_pos_, glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
  const auto viewport_mat = projection_ * view;
  shader_program_->set_uniform("viewport", viewport_mat);

  for (const auto &mesh : meshes_) {
    mesh.vao.bind();
    shader_program_->set_uniform("color", mesh.color);

    glDrawElements(GL_TRIANGLES, mesh.size, GL_UNSIGNED_INT, 0);
  }
}

void ModelScene::upload_data() {
  const auto number_of_meshes = model_->size();
  meshes_.clear();
  meshes_.reserve(number_of_meshes);

  for (std::size_t i = 0; i < number_of_meshes; i++) {
    const auto [vertices, normals, indices, color] = model_->get(i);

    auto &mesh = meshes_.emplace_back();
    mesh.vao.bind();

    mesh.vertices.bind();
    mesh.vertices.set_data(vertices.size() * sizeof(vertices[0]), glm::value_ptr(vertices[0]), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(0);

    mesh.normals.bind();
    mesh.normals.set_data(normals.size() * sizeof(normals[0]), glm::value_ptr(normals[0]), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(1);

    mesh.indices.bind();
    mesh.indices.set_data(indices.size() * sizeof(indices[0]), indices.data(), GL_STATIC_DRAW);

    mesh.color = color;
    mesh.size = static_cast<GLsizei>(indices.size());
  }
  gp::gl::VertexArrayObject::unbind();
}
} // namespace loaders

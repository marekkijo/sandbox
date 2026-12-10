#pragma once

#include <gp/gl/gl.hpp>

#include <utility>

namespace gp::gl {
/**
 * @brief Owns the name of an OpenGL object and deletes it when it goes out of scope.
 *
 * The handle can be moved but not copied, so every object is deleted exactly once. A handle that holds 0 (default
 * constructed or moved from) deletes nothing, so it can be destroyed without a current context.
 *
 * @tparam Deleter A default constructible function object that deletes one object name: `void(GLuint)`.
 */
template<typename Deleter>
class Handle {
public:
  Handle() = default;

  explicit Handle(const GLuint id) noexcept
      : id_{id} {}

  ~Handle() { reset(); }

  Handle(const Handle &) = delete;
  Handle &operator=(const Handle &) = delete;

  Handle(Handle &&other) noexcept
      : id_{std::exchange(other.id_, 0)} {}

  Handle &operator=(Handle &&other) noexcept {
    if (this != &other) {
      reset(std::exchange(other.id_, 0));
    }
    return *this;
  }

  /**
   * @brief Returns the name of the object, 0 if there is none.
   */
  [[nodiscard]] GLuint get() const noexcept { return id_; }

  [[nodiscard]] explicit operator bool() const noexcept { return id_ != 0; }

  /**
   * @brief Gives up the ownership: the object is not deleted, and the caller has to delete it.
   */
  [[nodiscard]] GLuint release() noexcept { return std::exchange(id_, 0); }

  /**
   * @brief Deletes the object held so far and takes the ownership of `id`.
   */
  void reset(const GLuint id = 0) noexcept {
    if (id_ != 0) {
      Deleter{}(id_);
    }
    id_ = id;
  }

private:
  GLuint id_{};
};

namespace deleters {
struct Buffer {
  void operator()(const GLuint id) const noexcept { glDeleteBuffers(1, &id); }
};

struct Framebuffer {
  void operator()(const GLuint id) const noexcept { glDeleteFramebuffers(1, &id); }
};

struct Program {
  void operator()(const GLuint id) const noexcept { glDeleteProgram(id); }
};

struct Renderbuffer {
  void operator()(const GLuint id) const noexcept { glDeleteRenderbuffers(1, &id); }
};

struct Sampler {
  void operator()(const GLuint id) const noexcept { glDeleteSamplers(1, &id); }
};

struct Shader {
  void operator()(const GLuint id) const noexcept { glDeleteShader(id); }
};

struct Texture {
  void operator()(const GLuint id) const noexcept { glDeleteTextures(1, &id); }
};

struct VertexArray {
  void operator()(const GLuint id) const noexcept { glDeleteVertexArrays(1, &id); }
};
} // namespace deleters

/**
 * @brief Throws std::runtime_error naming `what` when OpenGL returned 0 for a new object.
 * @return The name given.
 */
GLuint check_created(const GLuint id, const char *what);
} // namespace gp::gl

#include "handle.hpp"

#include <stdexcept>
#include <string>

namespace gp::gl {
GLuint check_created(const GLuint id, const char *what) {
  if (id == 0) {
    throw std::runtime_error(std::string{"Failed to create "} + what);
  }
  return id;
}
} // namespace gp::gl

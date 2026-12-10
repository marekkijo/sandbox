#pragma once

#include <gp/gl/shader_program.hpp>
#include <gp/gl/texture_object.hpp>

#include <memory>
#include <string>
#include <string_view>

namespace gp::gl {
/**
 * @brief Creates a shader program from the files `<program_name>.vs` and `<program_name>.fs`.
 *
 * @param program_name The path of the shaders without the extensions (e.g., "shaders/shader_program").
 * @return A unique pointer to the created shader program.
 * @throw std::runtime_error In case of errors during loading, compilation or linking of the shader program.
 */
std::unique_ptr<ShaderProgram> create_shader_program(const std::string &program_name);

/**
 * @brief Creates a shader program from a vertex and a fragment shader file, given with their extensions, so the
 * stages of different programs can be shared.
 * @throw std::runtime_error In case of errors during loading, compilation or linking of the shader program.
 */
std::unique_ptr<ShaderProgram> create_shader_program(const std::string &vertex_shader_file,
                                                     const std::string &fragment_shader_file);

/**
 * @brief Creates a shader program from the source code of a vertex and a fragment shader, without the #version line,
 * which Shader adds.
 * @throw std::runtime_error In case of errors during compilation or linking of the shader program.
 */
std::unique_ptr<ShaderProgram> create_shader_program_from_source(const std::string_view vertex_shader_code,
                                                                 const std::string_view fragment_shader_code);

/**
 * @brief Loads a PNG or BMP file into a repeating, mipmapped 2D RGB texture. The first row of the file becomes the
 * top of the texture (t = 1).
 * @throw std::runtime_error If the file cannot be loaded.
 */
TextureObject load_texture(const std::string &path);
} // namespace gp::gl

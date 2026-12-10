#pragma once

#include <glm/glm.hpp>

namespace glass {
/**
 * @brief The index of refraction of a material as a function of the wavelength, after Cauchy: n = a + b / lambda^2,
 * lambda in micrometres.
 */
struct Cauchy {
  float a{1.5f};
  float b{0.0f};

  float index(const float wavelength_nm) const;

  /**
   * @brief The coefficients that give the index n_d at the yellow helium line (587.6 nm) and the Abbe number V_d,
   * which says how little the index changes between the blue (486.1 nm) and the red (656.3 nm) lines of hydrogen:
   * V_d = (n_d - 1) / (n_F - n_C).
   */
  static Cauchy from_abbe(const float index_d, const float abbe);
};

/**
 * @brief How much light of one wavelength adds to red, green and blue (linear sRGB): the CIE 1931 color matching
 * functions (the fit of Wyman, Sloan and Shirley, 2013) turned into sRGB. Can be negative.
 */
glm::vec3 spectral_response(const float wavelength_nm);

/**
 * @brief The average of spectral_response() over a range of wavelengths. Dividing by it makes light that has all
 * wavelengths equally come out white.
 */
glm::vec3 average_response(const float from_nm, const float to_nm);
} // namespace glass

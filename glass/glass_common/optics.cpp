#include "optics.hpp"

#include <cmath>

namespace glass {
namespace {
constexpr auto line_d = 0.5876f;
constexpr auto line_f = 0.4861f;
constexpr auto line_c = 0.6563f;

float lobe(const float x, const float mu, const float sigma_below, const float sigma_above) {
  const auto t = (x - mu) / (x < mu ? sigma_below : sigma_above);
  return std::exp(-0.5f * t * t);
}
} // namespace

float Cauchy::index(const float wavelength_nm) const {
  const auto micrometres = wavelength_nm * 0.001f;
  return a + b / (micrometres * micrometres);
}

Cauchy Cauchy::from_abbe(const float index_d, const float abbe) {
  const auto b = (index_d - 1.0f) / (abbe * (1.0f / (line_f * line_f) - 1.0f / (line_c * line_c)));
  return {index_d - b / (line_d * line_d), b};
}

glm::vec3 spectral_response(const float wavelength_nm) {
  const auto l = wavelength_nm;
  const auto x = 1.056f * lobe(l, 599.8f, 37.9f, 31.0f) + 0.362f * lobe(l, 442.0f, 16.0f, 26.7f) -
                 0.065f * lobe(l, 501.1f, 20.4f, 26.2f);
  const auto y = 0.821f * lobe(l, 568.8f, 46.9f, 40.5f) + 0.286f * lobe(l, 530.9f, 16.3f, 31.1f);
  const auto z = 1.217f * lobe(l, 437.0f, 11.8f, 36.0f) + 0.681f * lobe(l, 459.0f, 26.0f, 13.8f);
  // XYZ to linear sRGB (D65), column by column
  const auto xyz_to_rgb =
      glm::mat3{3.2406f, -0.9689f, 0.0557f, -1.5372f, 1.8758f, -0.2040f, -0.4986f, 0.0415f, 1.0570f};
  return xyz_to_rgb * glm::vec3{x, y, z};
}

glm::vec3 average_response(const float from_nm, const float to_nm) {
  constexpr auto steps = 2000;
  auto sum = glm::vec3{};
  for (auto i = 0; i < steps; ++i) {
    sum += spectral_response(from_nm + (to_nm - from_nm) * (static_cast<float>(i) + 0.5f) / steps);
  }
  return sum / static_cast<float>(steps);
}
} // namespace glass

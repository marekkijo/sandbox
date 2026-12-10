#include "trainer.hpp"

namespace ai::pong {
void ChartSeries::push(const float value) {
  values.push_back(value);
  if (values.size() < max_size) {
    return;
  }
  for (auto i = std::size_t{0u}; i < values.size() / 2u; i++) {
    values[i] = (values[2u * i] + values[2u * i + 1u]) / 2.0f;
  }
  values.resize(values.size() / 2u);
}
} // namespace ai::pong

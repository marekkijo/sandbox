#include "geometry_test_scene.hpp"

#include "wolf_common/raw_map_from_wolf.hpp"

#include <gp/utils/utils.hpp>

#include <cstddef>
#include <memory>
#include <vector>

int main(int, char *[]) {
  gp::utils::set_working_directory();

  auto raw_map_from_wolf = wolf::RawMapFromWolf{"data/MAPHEAD.WL6", "data/GAMEMAPS.WL6"};
  auto maps = std::vector<std::unique_ptr<const wolf::RawMap>>{};
  for (auto index = std::size_t{0}; index < raw_map_from_wolf.number_of_maps(); ++index) {
    maps.push_back(raw_map_from_wolf.create_map(index));
  }

  auto scene = wolf::GeometryTestScene{std::move(maps)};
  return scene.run(1520, 760);
}

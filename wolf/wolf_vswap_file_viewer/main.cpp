#include "vswap_file_viewer_scene.hpp"

#include "wolf_common/vswap_file.hpp"

#include <gp/utils/utils.hpp>

#include <memory>

int main(int, char *[]) {
  gp::utils::set_working_directory();

  auto vswap_file = std::make_shared<const wolf::VswapFile>("data/VSWAP.WL6");
  auto scene = wolf::VswapFileViewerScene{std::move(vswap_file)};
  return scene.run(1024, 768);
}

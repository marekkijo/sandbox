# The demo builds on the scene of the thesis demos: its two cube maps are the
# first two backgrounds. The models are four of the STL viewer of 2006.
add_msc_demo(glass DATA cubemaps/lake cubemaps/church)
target_link_libraries(glass glass_common)
add_target_resources(glass RESOURCES data/models DESTINATIONS data/models)

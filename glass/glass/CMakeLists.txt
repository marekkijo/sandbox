# The demo builds on the scene of the thesis demos: their photographed cube
# maps are its backgrounds. On a web page only the lake is packaged, the others
# are fetched when they are picked. The models are four of the STL viewer of
# 2006.
add_msc_demo(glass DATA cubemaps WEB_DATA cubemaps/lake)
target_link_libraries(glass glass_common)
add_target_resources(glass RESOURCES data/models DESTINATIONS data/models)

# The demo draws with the scene and the cube maps of the thesis demos, which it
# shared its effects with in 2009.
add_msc_demo(metaballs DATA cubemaps/church cubemaps/lake)
target_link_libraries(metaballs metaballs_common)

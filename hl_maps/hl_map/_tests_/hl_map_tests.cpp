#include <hl_map/brush.hpp>
#include <hl_map/entities.hpp>
#include <hl_map/map_file.hpp>

#include <gtest/gtest.h>

#include <glm/glm.hpp>

#include <algorithm>
#include <stdexcept>

namespace {
// A box from (256, -192, -96) to (272, 192, 96), as QuArK 6.2 writes it (from knife.map).
constexpr auto box_map = R"(// This map has been written by QuArK
// Entity 0
{
 "classname" "worldspawn"
 "wad" "../valve/halflife.wad"
 {
  ( 432 0 96 ) ( 432 128 96 ) ( 560 0 96 ) FIFTIES_WALL14Y -432 0 0 1 1 //TX1
  ( 432 0 -96 ) ( 432 -128 -96 ) ( 560 0 -96 ) {FENCE -432 0 0 1 -1 //TX1
  ( 432 192 272 ) ( 432 192 400 ) ( 304 192 272 ) FIFTIES_WALL14Y 432 272 0 -1 1 //TX1
  ( 432 -192 272 ) ( 432 -192 400 ) ( 560 -192 272 ) FIFTIES_WALL14Y -432 272 0 1 1 //TX1
  ( 272 0 272 ) ( 272 0 400 ) ( 272 128 272 ) FIFTIES_WALL14Y 0 272 0 1 1 //TX1
  ( 256 0 272 ) ( 256 0 400 ) ( 256 -128 272 ) FIFTIES_WALL14Y 0 272 0 -1 1 //TX1
 }
}
{
 "classname" "Func_Button"
 "target" "door1"
 "origin" "1 2 3"
}
{
 "classname" "func_door"
 "targetname" "door1"
}
{
 "classname" "multi_manager"
 "door1#2" "0.5"
 "targetname" "mm"
}
)";

TEST(MapFile, ReadsEntitiesAndBrushes) {
  const auto map = hl_map::parse(box_map);
  ASSERT_EQ(map.entities.size(), 4u);
  EXPECT_EQ(map.entities[0].class_name(), "worldspawn");
  ASSERT_EQ(map.entities[0].brushes.size(), 1u);
  ASSERT_EQ(map.entities[0].brushes[0].faces.size(), 6u);
  EXPECT_EQ(map.entities[0].brushes[0].faces[1].texture, "{FENCE");
  EXPECT_EQ(map.entities[0].brushes[0].faces[0].points[2], glm::vec3(560.0f, 0.0f, 96.0f));
  EXPECT_EQ(map.entities[1].class_name(), "func_button"); // class names are lower case
  ASSERT_TRUE(map.entities[1].origin().has_value());
  EXPECT_EQ(*map.entities[1].origin(), glm::vec3(1.0f, 2.0f, 3.0f));
  EXPECT_FALSE(map.entities[2].origin().has_value());
}

TEST(MapFile, ReportsTheLineOfAnError) {
  try {
    hl_map::parse("{\n \"classname\" \"worldspawn\"\n ( 1 2 3 )\n}");
    FAIL();
  } catch (const std::runtime_error &error) {
    EXPECT_NE(std::string{error.what()}.find("line 3"), std::string::npos);
  }
}

TEST(Brush, NormalsPointOut) {
  const auto map = hl_map::parse(box_map);
  const auto &faces = map.entities[0].brushes[0].faces;
  const auto top = hl_map::plane_of(faces[0]);
  EXPECT_NEAR(top.normal.z, 1.0f, 1e-6f);
  EXPECT_NEAR(top.distance, 96.0f, 1e-3f);
  const auto inside = glm::vec3{264.0f, 0.0f, 0.0f};
  for (const auto &face : faces) {
    const auto plane = hl_map::plane_of(face);
    EXPECT_LT(glm::dot(plane.normal, inside) - plane.distance, 0.0f);
  }
}

TEST(Brush, BoxHasSixQuads) {
  const auto map = hl_map::parse(box_map);
  const auto polygons = hl_map::polygons_of(map.entities[0].brushes[0]);
  ASSERT_EQ(polygons.size(), 6u);
  auto bounds = hl_map::Bounds{};
  for (const auto &polygon : polygons) {
    EXPECT_EQ(polygon.corners.size(), 4u);
    for (const auto &corner : polygon.corners) {
      bounds.add(corner);
    }
  }
  EXPECT_NEAR(bounds.min.x, 256.0f, 1e-2f);
  EXPECT_NEAR(bounds.max.x, 272.0f, 1e-2f);
  EXPECT_NEAR(bounds.min.y, -192.0f, 1e-2f);
  EXPECT_NEAR(bounds.max.y, 192.0f, 1e-2f);
  EXPECT_NEAR(bounds.min.z, -96.0f, 1e-2f);
  EXPECT_NEAR(bounds.max.z, 96.0f, 1e-2f);
}

TEST(Brush, CutsACornerOffAWedge) {
  // The box with one more plane that cuts its top edge at x = 272 off: a slanted roof.
  auto map = hl_map::parse(box_map);
  auto brush = map.entities[0].brushes[0];
  brush.faces.push_back({{glm::vec3{264, 0, 96}, glm::vec3{264, 128, 96}, glm::vec3{272, 0, 88}}, "ROOF"});
  const auto polygons = hl_map::polygons_of(brush);
  ASSERT_EQ(polygons.size(), 7u);
  const auto roof = std::find_if(polygons.begin(), polygons.end(), [](const auto &p) { return p.texture == "ROOF"; });
  ASSERT_NE(roof, polygons.end());
  EXPECT_GT(roof->normal.x, 0.5f);
  EXPECT_GT(roof->normal.z, 0.5f);
}

TEST(Entities, LinksTargetsAndMultiManagerKeys) {
  const auto map = hl_map::parse(box_map);
  const auto l = hl_map::links(map);
  ASSERT_EQ(l.size(), 2u);
  EXPECT_EQ(l[0], (std::pair<std::size_t, std::size_t>{1, 2}));
  EXPECT_EQ(l[1], (std::pair<std::size_t, std::size_t>{3, 2}));
  EXPECT_EQ(hl_map::label_of(map.entities[1]), "func_button -> door1");
  EXPECT_EQ(hl_map::label_of(map.entities[2]), "func_door \"door1\"");
}

TEST(Entities, Categories) {
  using hl_map::Category;
  EXPECT_EQ(hl_map::category_of("func_door_rotating"), Category::Door);
  EXPECT_EQ(hl_map::category_of("trigger_once"), Category::Trigger);
  EXPECT_EQ(hl_map::category_of("monster_barney"), Category::Monster);
  EXPECT_EQ(hl_map::category_of("weapon_crowbar"), Category::Pickup);
  EXPECT_EQ(hl_map::category_of("weaponbox"), Category::Pickup);
  EXPECT_EQ(hl_map::category_of("info_player_start"), Category::PlayerStart);
  EXPECT_TRUE(hl_map::texture_is_hidden("clip"));
  EXPECT_FALSE(hl_map::texture_is_hidden("AAATRIGGER"));
  EXPECT_EQ(hl_map::texture_color("CRETE1"), hl_map::texture_color("crete1"));
}
} // namespace

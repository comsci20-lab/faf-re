// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The map editor's markers (src/editor/tools/EdMarkers.cpp): new names skip the ones taken, a new marker
// carries its type's properties in the saves' order, and positions, colours and path links read back.

#include "editor/tools/EdMarkers.h"
#include "editor/tools/EdPickFilter.h"

#include <algorithm>

#include <gtest/gtest.h>

namespace
{
  using scfa::editor::SaveEntry;

  TEST(
    Markers,
    NamesSkipTheOnesTaken
  )
  {
    const scfa::editor::MarkerType* const mass = scfa::editor::FindMarkerType("Mass");
    const scfa::editor::MarkerType* const start = scfa::editor::FindMarkerType("Blank Marker");
    ASSERT_NE(mass, nullptr);
    ASSERT_NE(start, nullptr);
    std::vector<SaveEntry> markers = {{"Mass 00", {}}, {"Mass 01", {}}, {"ARMY_1", {}}, {"ARMY_3", {}}};
    EXPECT_EQ(scfa::editor::NextMarkerName(markers, *mass), "Mass 02");
    EXPECT_EQ(scfa::editor::NextMarkerName(markers, *start), "ARMY_2");
  }

  TEST(
    Markers,
    ANewMarkerReadsBack
  )
  {
    const scfa::editor::MarkerType* const node = scfa::editor::FindMarkerType("Land Path Node");
    ASSERT_NE(node, nullptr);
    SaveEntry marker = scfa::editor::NewMarker(*node, "LandPN00", 10.5f, 20.0f, 30.5f);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    ASSERT_TRUE(scfa::editor::MarkerPosition(marker, x, y, z));
    EXPECT_FLOAT_EQ(x, 10.5f);
    EXPECT_FLOAT_EQ(z, 30.5f);
    EXPECT_EQ(scfa::editor::MarkerTypeOf(marker), "Land Path Node");
    EXPECT_EQ(scfa::editor::MarkerColor(marker), 0xFF00FF00u);
    EXPECT_EQ(marker.Get("graph"), "STRING( 'DefaultLand' )");
    // The saves' order: the type's own properties, then color, type, prop, orientation, position.
    EXPECT_EQ(marker.properties.front().first, "hint");
    EXPECT_EQ(marker.properties.back().first, "position");
    marker.Set("adjacentTo", scfa::editor::StringValue("LandPN01 LandPN02"));
    const std::vector<std::string> links = scfa::editor::MarkerLinks(marker);
    ASSERT_EQ(links.size(), 2u);
    EXPECT_EQ(links[1], "LandPN02");
  }

  TEST(
    Markers,
    PathNodesLinkBothWaysAndUnlink
  )
  {
    const scfa::editor::MarkerType* const land = scfa::editor::FindMarkerType("Land Path Node");
    const scfa::editor::MarkerType* const water = scfa::editor::FindMarkerType("Water Path Node");
    const scfa::editor::MarkerType* const mass = scfa::editor::FindMarkerType("Mass");
    ASSERT_NE(land, nullptr);
    std::vector<SaveEntry> markers = {
      scfa::editor::NewMarker(*land, "LandPN00", 10.5f, 0.0f, 10.5f),
      scfa::editor::NewMarker(*land, "LandPN01", 30.5f, 0.0f, 10.5f),
      scfa::editor::NewMarker(*land, "LandPN02", 50.5f, 0.0f, 10.5f),
      scfa::editor::NewMarker(*water, "WaterPN00", 70.5f, 0.0f, 10.5f),
      scfa::editor::NewMarker(*mass, "Mass 00", 90.5f, 0.0f, 10.5f),
    };
    EXPECT_TRUE(scfa::editor::IsPathNode(markers[0]));
    EXPECT_FALSE(scfa::editor::IsPathNode(markers[4]));
    EXPECT_TRUE(scfa::editor::SetMarkerLink(markers, "LandPN00", "LandPN01", true));
    EXPECT_TRUE(scfa::editor::SetMarkerLink(markers, "LandPN01", "LandPN02", true));
    EXPECT_FALSE(scfa::editor::SetMarkerLink(markers, "LandPN01", "LandPN00", true)); // already linked
    EXPECT_EQ(markers[1].Get("adjacentTo"), "STRING( 'LandPN00 LandPN02' )");
    EXPECT_EQ(markers[0].Get("adjacentTo"), "STRING( 'LandPN01' )");
    EXPECT_TRUE(scfa::editor::MarkersLinked(markers, "LandPN02", "LandPN01"));
    // Different graphs and non-nodes don't link.
    EXPECT_FALSE(scfa::editor::SetMarkerLink(markers, "LandPN00", "WaterPN00", true));
    EXPECT_FALSE(scfa::editor::SetMarkerLink(markers, "Mass 00", "LandPN00", true));
    // A one-sided link (as some maps have) still counts and unlinks both ways.
    markers[2].Set("adjacentTo", scfa::editor::StringValue("LandPN01 LandPN00"));
    EXPECT_TRUE(scfa::editor::MarkersLinked(markers, "LandPN00", "LandPN02"));
    EXPECT_TRUE(scfa::editor::SetMarkerLink(markers, "LandPN00", "LandPN02", false));
    EXPECT_FALSE(scfa::editor::MarkersLinked(markers, "LandPN00", "LandPN02"));
    // Deleting LandPN01 drops the links that name it.
    EXPECT_EQ(scfa::editor::RemoveLinksTo(markers, "LandPN01"), 2);
    EXPECT_EQ(markers[0].Get("adjacentTo"), "STRING( '' )");
    EXPECT_TRUE(scfa::editor::MarkerLinks(markers[2]).empty());
  }

  TEST(
    Markers,
    GroupsForTheTree
  )
  {
    using scfa::editor::MarkerGroup;
    const auto of = [](const char* const type) {
      return scfa::editor::MarkerGroupOf(
        scfa::editor::NewMarker(*scfa::editor::FindMarkerType(type), "m", 0.0f, 0.0f, 0.0f)
      );
    };
    EXPECT_EQ(of("Blank Marker"), MarkerGroup::Starts);
    EXPECT_EQ(of("Mass"), MarkerGroup::Resources);
    EXPECT_EQ(of("Hydrocarbon"), MarkerGroup::Resources);
    EXPECT_EQ(of("Rally Point"), MarkerGroup::Ai);
    EXPECT_EQ(of("Naval Link"), MarkerGroup::Ai);
    EXPECT_EQ(of("Air Path Node"), MarkerGroup::PathNodes);
    EXPECT_EQ(of("Camera Info"), MarkerGroup::Other);
    // A type the palette doesn't know (a mod's) goes to Other.
    SaveEntry odd{"x", {{"type", scfa::editor::StringValue("Weather Generator")}}};
    EXPECT_EQ(scfa::editor::MarkerGroupOf(odd), MarkerGroup::Other);
  }

  TEST(
    Markers,
    PickFilterSeparatesPathNodesFromOtherMarkers
  )
  {
    using scfa::editor::MarkerGroup;
    scfa::editor::PickFilter filter;
    EXPECT_TRUE(filter.All()) << "everything pickable at first";
    filter.markers = false;
    EXPECT_FALSE(filter.Marker(MarkerGroup::Resources));
    EXPECT_FALSE(filter.Marker(MarkerGroup::Starts));
    EXPECT_TRUE(filter.Marker(MarkerGroup::PathNodes)) << "path nodes are their own kind";
    filter.markers = true;
    filter.pathNodes = false;
    EXPECT_FALSE(filter.Marker(MarkerGroup::PathNodes));
    EXPECT_TRUE(filter.Marker(MarkerGroup::Ai));
    EXPECT_FALSE(filter.All());
  }

  TEST(
    Markers,
    NearestOfATypeWithinReach
  )
  {
    const scfa::editor::MarkerType* const land = scfa::editor::FindMarkerType("Land Path Node");
    const scfa::editor::MarkerType* const mass = scfa::editor::FindMarkerType("Mass");
    const std::vector<SaveEntry> markers = {
      scfa::editor::NewMarker(*mass, "Mass 00", 10.5f, 0.0f, 10.5f),
      scfa::editor::NewMarker(*land, "LandPN00", 11.5f, 0.0f, 10.5f),
    };
    EXPECT_EQ(scfa::editor::MarkerNear(markers, "Land Path Node", 10.5f, 10.5f, 1.5f), 1);
    EXPECT_EQ(scfa::editor::MarkerNear(markers, "Mass", 11.5f, 10.5f, 1.5f), 0);
    EXPECT_EQ(scfa::editor::MarkerNear(markers, "Land Path Node", 20.5f, 10.5f, 1.5f), -1);
  }
  TEST(
    Markers,
    AirNodeGridAsFafmeLaysIt
  )
  {
    // FAForeverMapEditor's 10 km preset: 16 x 16 nodes over a 512 map, 32 apart from 16.5, 3 to 8 links each.
    const std::vector<SaveEntry> existing = {{"AirPN00", {}}, {"Mass 01", {}}};
    const std::vector<SaveEntry> grid =
      scfa::editor::AirNodeGrid(existing, 16, 0.0f, 0.0f, 512.0f, 512.0f, [](float, float) {
      return 20.0f;
    });
    ASSERT_EQ(grid.size(), 256U);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    ASSERT_TRUE(scfa::editor::MarkerPosition(grid[0], x, y, z));
    EXPECT_FLOAT_EQ(x, 16.5f);
    EXPECT_FLOAT_EQ(z, 16.5f);
    EXPECT_FLOAT_EQ(y, 20.0f);
    ASSERT_TRUE(scfa::editor::MarkerPosition(grid[17], x, y, z));
    EXPECT_FLOAT_EQ(x, 48.5f);
    EXPECT_FLOAT_EQ(z, 48.5f);
    EXPECT_EQ(scfa::editor::MarkerTypeOf(grid[0]), "Air Path Node");
    // Names skip the taken one.
    EXPECT_EQ(grid[0].name, "AirPN01");
    // A corner has 3 neighbours, an edge 5, the inside 8.
    EXPECT_EQ(scfa::editor::MarkerLinks(grid[0]).size(), 3U);
    EXPECT_EQ(scfa::editor::MarkerLinks(grid[5]).size(), 5U);
    EXPECT_EQ(scfa::editor::MarkerLinks(grid[17]).size(), 8U);
    // Links go both ways.
    const std::vector<std::string> links = scfa::editor::MarkerLinks(grid[17]);
    EXPECT_NE(std::find(links.begin(), links.end(), grid[0].name), links.end());
    const std::vector<std::string> back = scfa::editor::MarkerLinks(grid[0]);
    EXPECT_NE(std::find(back.begin(), back.end(), grid[17].name), back.end());
  }

  TEST(
    Markers,
    TypedValuesReadAndWriteBack
  )
  {
    using scfa::editor::MarkerValue;
    const MarkerValue colour = scfa::editor::ParseMarkerValue("STRING( 'ff800080' )");
    ASSERT_EQ(colour.kind, MarkerValue::Kind::String);
    EXPECT_EQ(colour.text, "ff800080");
    float rgba[4] = {};
    ASSERT_TRUE(scfa::editor::MarkerColourText(colour.text, rgba));
    EXPECT_NEAR(rgba[3], 1.0f, 1e-6f);            // alpha first
    EXPECT_NEAR(rgba[0], 128.0f / 255.0f, 1e-6f); // then red
    EXPECT_NEAR(rgba[1], 0.0f, 1e-6f);
    EXPECT_NEAR(rgba[2], 128.0f / 255.0f, 1e-6f);
    EXPECT_EQ(scfa::editor::MarkerColourOf(rgba), "ff800080");
    EXPECT_FALSE(scfa::editor::MarkerColourText("Blank Marker", rgba));

    const MarkerValue position = scfa::editor::ParseMarkerValue("VECTOR3( 672.5, 18.6797, 346.5 )");
    ASSERT_EQ(position.kind, MarkerValue::Kind::Vector3);
    EXPECT_FLOAT_EQ(position.number[1], 18.6797f);
    EXPECT_EQ(scfa::editor::WriteMarkerValue(position), "VECTOR3( 672.5, 18.6797, 346.5 )");

    const MarkerValue amount = scfa::editor::ParseMarkerValue("FLOAT( 100.000000 )");
    ASSERT_EQ(amount.kind, MarkerValue::Kind::Float);
    EXPECT_EQ(scfa::editor::WriteMarkerValue(amount), "FLOAT( 100.000000 )");

    const MarkerValue hint = scfa::editor::ParseMarkerValue("BOOLEAN( true )");
    ASSERT_EQ(hint.kind, MarkerValue::Kind::Bool);
    EXPECT_TRUE(hint.flag);
    EXPECT_EQ(scfa::editor::WriteMarkerValue(hint), "BOOLEAN( true )");

    const MarkerValue type = scfa::editor::ParseMarkerValue("STRING( 'Blank Marker' )");
    EXPECT_EQ(scfa::editor::WriteMarkerValue(type), "STRING( 'Blank Marker' )");
    // Anything else is kept as written.
    const MarkerValue other = scfa::editor::ParseMarkerValue("{ 'a', 'b' }");
    EXPECT_EQ(other.kind, MarkerValue::Kind::Raw);
    EXPECT_EQ(scfa::editor::WriteMarkerValue(other), "{ 'a', 'b' }");
  }

  TEST(
    Markers,
    GameTemplatesAddTypesAndATypeChanges
  )
  {
    const std::string lua = "MarkerTemplates = {\n"
                            "    ['Mass'] = {\n        resource = true,\n        amount = 100,\n    },\n"
                            "    ['Mod Beacon'] = {\n        hint = true,\n        scale = 1.5,\n"
                            "\t\tprop = \"/env/common/props/markers/M_Expansion_prop.bp\",\n"
                            "\t\tcolor = \"ff123456\",\n        offset = VECTOR3(0,1,0),\n    },\n}\n";
    EXPECT_EQ(scfa::editor::AddMarkerTemplates(lua), 1) << "Mass is built in already";
    const scfa::editor::MarkerType* const beacon = scfa::editor::FindMarkerType("Mod Beacon");
    ASSERT_NE(beacon, nullptr);
    EXPECT_STREQ(beacon->group, "Game");
    EXPECT_STREQ(beacon->color, "ff123456");
    EXPECT_STREQ(beacon->prop, "M_Expansion_prop.bp");
    ASSERT_EQ(beacon->extra.size(), 3U);
    EXPECT_EQ(beacon->extra[0].second, "BOOLEAN( true )");
    EXPECT_EQ(beacon->extra[1].second, "FLOAT( 1.500000 )");
    EXPECT_EQ(beacon->extra[2].first, "offset");
    EXPECT_EQ(scfa::editor::AddMarkerTemplates(lua), 0) << "once";
    // A mass point turned into the beacon: Mass's own properties go, the beacon's come, the place stays.
    const scfa::editor::MarkerType* const mass = scfa::editor::FindMarkerType("Mass");
    ASSERT_NE(mass, nullptr);
    const scfa::editor::SaveEntry point = scfa::editor::NewMarker(*mass, "Mass 07", 10.0f, 20.0f, 30.0f);
    const scfa::editor::SaveEntry changed = scfa::editor::WithMarkerType(point, *beacon);
    EXPECT_EQ(changed.name, "Mass 07");
    EXPECT_EQ(scfa::editor::MarkerTypeOf(changed), "Mod Beacon");
    EXPECT_TRUE(changed.Get("amount").empty());
    EXPECT_EQ(changed.Get("hint"), "BOOLEAN( true )");
    float x = 0, y = 0, z = 0;
    ASSERT_TRUE(scfa::editor::MarkerPosition(changed, x, y, z));
    EXPECT_FLOAT_EQ(z, 30.0f);
  }
  TEST(
    Markers,
    StrayMarkersArePulledOntoTheMap
  )
  {
    const scfa::editor::MarkerType* const mass = scfa::editor::FindMarkerType("Mass");
    ASSERT_NE(mass, nullptr);
    std::vector<SaveEntry> markers = {
      scfa::editor::NewMarker(*mass, "Mass 00", 100.0f, 5.0f, 100.0f), // inside: stays
      scfa::editor::NewMarker(*mass, "Mass 01", -20.0f, 5.0f, 300.0f), // off the left edge
      scfa::editor::NewMarker(*mass, "Mass 02", 600.0f, 5.0f, 700.0f), // off a corner
      scfa::editor::NewMarker(*mass, "Mass 03", 256.0f, 5.0f, 512.0f), // on the edge: inside
    };
    const auto moved = scfa::editor::PullMarkersInside(markers, 0.0f, 0.0f, 512.0f, 512.0f, 2.0f, [](float x, float z) {
      return x * 0.01f + z * 0.001f;
    });
    ASSERT_EQ(moved.size(), 2u);
    EXPECT_EQ(moved[0], "Mass 01");
    EXPECT_EQ(moved[1], "Mass 02");
    float x = 0.0f, y = 0.0f, z = 0.0f;
    ASSERT_TRUE(scfa::editor::MarkerPosition(markers[1], x, y, z));
    EXPECT_FLOAT_EQ(x, 2.0f);
    EXPECT_FLOAT_EQ(z, 300.0f);
    EXPECT_NEAR(y, 0.02f + 0.3f, 1e-4f);
    ASSERT_TRUE(scfa::editor::MarkerPosition(markers[2], x, y, z));
    EXPECT_FLOAT_EQ(x, 510.0f);
    EXPECT_FLOAT_EQ(z, 510.0f);
    ASSERT_TRUE(scfa::editor::MarkerPosition(markers[0], x, y, z));
    EXPECT_FLOAT_EQ(y, 5.0f);
  }

} // namespace

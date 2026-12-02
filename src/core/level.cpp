#include <FEHLCD.h>
#include <FEHUtility.h>
#include <tigr.h>
#include <pugixml.hpp>

#include "level.h"

void load_fail() {
    LCD.SetFontScale(0.5);
    LCD.WriteAt("Error loading level", 5, 5);
    LCD.WriteAt("Try running the executable from project root?", 5, 25);
    LCD.Update();
    Sleep(999999999);
}

template <typename T>
bool in_vector(std::vector<T> v, T x) {
    for (T y : v) {
        if (x == y) return true;
    }
    return false;
}

Level::Level()
{
    // Load level
    // Open level file
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_file("bin/maps/test.tmx");
    if (!result) load_fail();
    pugi::xml_node map_node = doc.child("map");
    tile_size = map_node.attribute("tilewidth").as_int();

    std::vector<int> platform_tiles;

    // Get tileset information
    for (pugi::xml_node tileset_node = map_node.child("tileset"); tileset_node; tileset_node = tileset_node.next_sibling("tileset")) {
        Tileset tileset;
        tileset.first_gid = tileset_node.attribute("firstgid").as_int();
        const std::string source_path = tileset_node.attribute("source").value();
        const std::string real_source_path = "bin/tilesets" + source_path.substr(source_path.find_last_of('/'));

        // Open the tileset file
        pugi::xml_document ts_doc;
        pugi::xml_parse_result ts_result = ts_doc.load_file(real_source_path.c_str());
        if (!ts_result) load_fail();
        pugi::xml_node ts_node = ts_doc.child("tileset");

        // Load PNG from filename in tileset file
        pugi::xml_node property_pngname = ts_node.child("properties").find_child_by_attribute("property", "name", "pngname");
        tileset.tigr = tigrLoadImage((std::string("bin/assets/") + property_pngname.attribute("value").value()).c_str());

        // Append tileset
        tilesets.push_back(tileset);

        // Scan for tiles with collision: platform
        for (pugi::xml_node tile_node = ts_node.child("tile"); tile_node; tile_node = tile_node.next_sibling("tile")) {
            const std::string collision = tile_node.child("properties")
                .find_child_by_attribute("property", "name", "collision")
                .attribute("value").value();
            if (collision == "platform") platform_tiles.push_back(tile_node.attribute("id").as_int() + tileset.first_gid);
        }
    }

    // Process level file
    for (pugi::xml_node layer_node = map_node.child("layer"); layer_node; layer_node = layer_node.next_sibling("layer")) {
        map_width = layer_node.attribute("width").as_int();
        const std::string layer_text = layer_node.child("data").text().get();
        // Process text (separated by commas) into layer vector
        std::vector<int> layer;
        size_t idx_start = 0;
        size_t idx_end = layer_text.find(',');
        while (idx_end != std::string::npos) {
            const int tile_id = std::stoi(layer_text.substr(idx_start, idx_end - idx_start));
            layer.push_back(tile_id);
            idx_start = idx_end + 1;
            idx_end = layer_text.find(',', idx_start);

            // Add appropriate type to platform_tiles
            // Only on the terrain layer
            if (std::string(layer_node.attribute("name").value()) == "Terrain") {
                terrain_type.push_back(tile_id == 0 ? Collision::None : in_vector(platform_tiles, tile_id) ? Collision::Platform : Collision::Block);
            }
        }
        layer.push_back(std::stoi(layer_text.substr(idx_start)));
        layers.push_back(std::move(layer)); // we wont need layer anymore so std::move
    }

    // Get spawn point
    for (pugi::xml_node objectgroup_node = map_node.child("objectgroup"); objectgroup_node; objectgroup_node = objectgroup_node.next_sibling("objectgroup")) {
        pugi::xml_node start_obj = objectgroup_node.find_child_by_attribute("object", "name", "Start");
        if (start_obj) {
            player_spawn.x = start_obj.attribute("x").as_int();
            player_spawn.y = start_obj.attribute("y").as_int();
            break;
        }
    }

}

void Level::draw(Coords camera) const
{
    // Iterate over layers
    for (const auto& layer : layers) {
        // Iterate over each position on screen
        for (int x = camera.x / tile_size; x <= (camera.x + LCD_WIDTH) / tile_size; x++) {
            for (int y = camera.y / tile_size; y <= (camera.y + LCD_HEIGHT) / tile_size; y++) {
                // Get tile_id for that position
                const int layer_idx = y * map_width + x;
                if (layer_idx < 0 || layer_idx >= layer.size()) continue;
                int tile_id = layer[layer_idx];
                if (tile_id == 0) continue; // Empty tile
                // Find appropriate tileset for this tile_id
                int i;
                for (i = 0; i < tilesets.size(); i++) {
                    if (tilesets[i].first_gid > tile_id) break;
                }
                const Tileset &tileset = tilesets[i - 1];
                // Copy tile from tileset to screen
                tigrBlitAlpha(
                    LCD.getScreen(), // Destination
                    tileset.tigr, // Source
                    x * tile_size - camera.x, // Destination x
                    y * tile_size - camera.y, // Destination y
                    (tile_id - tileset.first_gid) * tile_size % tileset.tigr->w, // Source x
                    (tile_id - tileset.first_gid) * tile_size / tileset.tigr->w * tile_size, // Source y
                    tile_size, // Width
                    tile_size, // Height
                    1 // Alpha
                );
            }
        }
    }
}
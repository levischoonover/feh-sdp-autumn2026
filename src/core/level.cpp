#include <cmath>

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <tigr.h>
#include <pugixml.hpp>

#include "level.h"
#include "game.h"
#include "mob.h"

class Player;

Tigr* tigr_from_image_node(pugi::xml_node inode) {
    const std::string img_full_path = inode.attribute("source").value();
    const std::string img_path = "bin" + img_full_path.substr(img_full_path.find("/assets/"));
    return tigrLoadImage(img_path.c_str());
}

Coords parallax_effect(const Coords& camera, const Coords& parallax) {
    return {
        (camera.x + LCD_WIDTH / 2.0) * parallax.x - LCD_WIDTH / 2.0,
        (camera.y + LCD_HEIGHT / 2.0) * parallax.y - LCD_HEIGHT / 2.0
    };
}

void load_fail() {
    LCD.SetFontScale(0.5);
    LCD.WriteAt("Error loading level", 5, 5);
    LCD.WriteAt("Try running the executable from project root?", 5, 25);
    LCD.Update();
    Sleep(999999999);
}

void Level::draw_tile(int gid, int x, int y, float opacity, int tile_size2) const{
    if (tile_size2 == 0) tile_size2 = tile_size;
    if (gid == 0) return; // Empty tile

    // Check if it's an animation
    if (animated_tiles.contains(gid)) {
        Animation anim = animated_tiles.at(gid);
        int time = (tile_size2 == 128 ? TimeNowMSec() - confetti_start : TimeNowMSec()) % anim.total_time;
        int i = 0;
        while (i + 1 < anim.frame_times.size() && anim.frame_times[i + 1] <= time) i++;
        gid = anim.frames[i];
    }

    // Find appropriate tileset for this gid
    int i;
    for (i = 0; i < tilesets.size(); i++) {
        if (tilesets[i].first_gid > gid) break;
    }
    const Tileset& tileset = tilesets[i - 1];

    // Copy tile from tileset to screen
    tigrBlitAlpha(
        LCD.getScreen(), // Destination
        tileset.tigr, // Source
        x, // Destination x
        y, // Destination y
        (gid - tileset.first_gid) * tile_size2 % tileset.tigr->w, // Source x
        (gid - tileset.first_gid) * tile_size2 / tileset.tigr->w * tile_size2, // Source y
        tile_size2, // Width
        tile_size2, // Height
        opacity // Alpha
    );
}

template <typename T>
T clamp(T min, T val, T max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

Level::Level(Game& game)
{
    // Load level
    // Open level file
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_file("bin/maps/test.tmx");
    if (!result) load_fail();
    pugi::xml_node map_node = doc.child("map");
    tile_size = map_node.attribute("tilewidth").as_int();

    std::unordered_map<int, Collision> tile_types;

    auto process_tileset = [&](const std::string& real_source_path, const int first_gid) {
        pugi::xml_document ts_doc;
        pugi::xml_parse_result ts_result = ts_doc.load_file(real_source_path.c_str());
        if (!ts_result) load_fail();
        pugi::xml_node ts_node = ts_doc.child("tileset");

        // Append tileset
        Tigr* const tigr = tigr_from_image_node(ts_node.child("image"));
        tilesets.push_back({ first_gid, tigr });

        // Scan properties of tiles
        for (pugi::xml_node tile_node = ts_node.child("tile"); tile_node; tile_node = tile_node.next_sibling("tile")) {
            const int gid = tile_node.attribute("id").as_int() + first_gid;

            // Collision
            const std::string collision = tile_node.child("properties")
                .find_child_by_attribute("property", "name", "collision")
                .attribute("value").value();
            if (collision == "platform") tile_types[gid] = Collision::Platform;
            else if (collision == "slabtop") tile_types[gid] = Collision::SlabTop;
            else if (collision == "slabbottom") tile_types[gid] = Collision::SlabBottom;
            else if (collision == "slableft") tile_types[gid] = Collision::SlabLeft;
            else if (collision == "slabright") tile_types[gid] = Collision::SlabRight;
            else if (collision == "jump") tile_types[gid] = Collision::Jump;
            else if (collision == "checkpoint") tile_types[gid] = Collision::Checkpoint;
            else if (collision == "win") tile_types[gid] = Collision::Win;
            else tile_types[gid] = Collision::Block;

            // Collectible
            const std::string c_type = tile_node.child("properties")
                .find_child_by_attribute("property", "name", "collectible")
                .attribute("value").value();
            if (c_type == "coin") {
                collectible_tiles[gid] = Collectible::Coin;
            }
            if (c_type == "coinhud") {
                coin_tile_gid = gid;
            }
            if (c_type == "doublejump") collectible_tiles[gid] = Collectible::DoubleJump;

            // Animation
            pugi::xml_node animation_node = tile_node.child("animation");
            if (animation_node) {
                Animation a;
                // Iterate over frames in animation
                int time = 0;
                for (pugi::xml_node frame_node = animation_node.child("frame"); frame_node; frame_node =frame_node.next_sibling("frame")) {
                    a.frames.push_back(frame_node.attribute("tileid").as_int() + first_gid);
                    a.frame_times.push_back(time);
                    time += frame_node.attribute("duration").as_int();
                }
                a.total_time = time;
                animated_tiles[gid] = std::move(a);
            }

            // Death
            if (tile_node.child("properties").find_child_by_attribute("property", "name", "deadly").attribute("value").as_bool()) death_tiles[gid] = true;
        }
    };

    // Find all tilesets in map file
    for (pugi::xml_node tileset_node = map_node.child("tileset"); tileset_node; tileset_node = tileset_node.next_sibling("tileset")) {
        // Process tileset
        const std::string source_path = tileset_node.attribute("source").value();
        const std::string real_source_path = "bin/tilesets" + source_path.substr(source_path.find_last_of('/'));
        process_tileset(real_source_path, tileset_node.attribute("firstgid").as_int());
    }

    process_tileset("bin/tilesets/Confetti.tsx", 1000000);

    // Find all imagelayers in map file
    for (pugi::xml_node imglayer_node = map_node.child("imagelayer"); imglayer_node; imglayer_node = imglayer_node.next_sibling("imagelayer")) {

        // Save image layer
        image_layers.push_back({
            { // Parallax
                imglayer_node.attribute("parallaxx").as_double(1.0), // Parallax: default value 1.0
                imglayer_node.attribute("parallaxy").as_double(1.0)
            },
            { // Offset
                imglayer_node.attribute("offsetx").as_double(0), // Offset: default value 0
                imglayer_node.attribute("offsety").as_double(0)
            },
            imglayer_node.attribute("repeatx").as_bool(false), // Repeat x
            imglayer_node.attribute("repeaty").as_bool(false), // Repeat y
            imglayer_node.attribute("opacity").as_float(1.0), // Opacity
            tigr_from_image_node(imglayer_node.child("image")) // Tigr
        });
    }

    // Find all layers in map file
    for (pugi::xml_node layer_node = map_node.child("layer"); layer_node; layer_node = layer_node.next_sibling("layer")) {
        // Process layer

        // Set this.map_width
        map_width = layer_node.attribute("width").as_int();

        // Process text (separated by commas) into layer vector
        const std::string layer_text = layer_node.child("data").text().get();
        std::vector<int> layer_tiles;
        size_t idx_start = 0;
        size_t idx_end = layer_text.find(',');
        while (idx_end != std::string::npos) {
            const int tile_id = std::stoi(layer_text.substr(idx_start, idx_end - idx_start));
            layer_tiles.push_back(tile_id);
            idx_start = idx_end + 1;
            idx_end = layer_text.find(',', idx_start);

            // Add appropriate type to terrain_type
            // Only on the terrain layer
            if (std::string(layer_node.attribute("name").value()) == "Terrain") {
                terrain_type.push_back(tile_types.contains(tile_id) ? tile_types[tile_id] : tile_id == 0 ? Collision::None : Collision::Block);
                death_layer.push_back(death_tiles.contains(tile_id));
            }
        }
        layer_tiles.push_back(std::stoi(layer_text.substr(idx_start))); // Last one

        // Append layer
        if (std::string(layer_node.attribute("name").value()) == "Collectibles") {
            if (game.collecibles_layer.empty()) {
                collectible_layer_original = { layer_tiles, {1.0, 1.0}, 1.0 };
                collectible_layer = { std::move(layer_tiles), {1.0, 1.0}, 1.0 };
            } else {
                collectible_layer = { std::move(game.collecibles_layer), {1.0, 1.0}, 1.0 };
            }
        } else {
            layers.push_back({
                std::move(layer_tiles), // Tiles: we won't need this anymore to std::move
                { // Parallax
                    layer_node.attribute("parallaxx").as_double(1.0), // Parallax: default value 1.0
                    layer_node.attribute("parallaxy").as_double(1.0)
                },
                layer_node.attribute("opacity").as_float(1.0) // Opacity
            });
        }
    }

    // Find all objectgroups in map file
    for (pugi::xml_node objectgroup_node = map_node.child("objectgroup"); objectgroup_node; objectgroup_node = objectgroup_node.next_sibling("objectgroup")) {

        // Search for spawn point
        pugi::xml_node start_obj = objectgroup_node.find_child_by_attribute("object", "name", "Start");
        if (start_obj) {
            player_spawn.x = start_obj.attribute("x").as_double();
            player_spawn.y = start_obj.attribute("y").as_double();
        }

        // Add mobs
        for (pugi::xml_node obj_node = objectgroup_node.child("object"); obj_node; obj_node = obj_node.next_sibling("object")) {
            std::string name = obj_node.attribute("name").value();
            Coords sp {
                obj_node.attribute("x").as_double(),
                obj_node.attribute("y").as_double()
            };
            if (name == "Spawn Bee") original_mobs.emplace_back(sp, MobType::Bee);
            else if (name == "Spawn Boar") original_mobs.emplace_back(sp, MobType::Boar);
            else if (name == "Spawn Snail") original_mobs.emplace_back(sp, MobType::Snail);
        }

        // Spawn mobs
        for (auto m : original_mobs) {
            mobs.emplace_back(m.coords, m.mt);
        }
    }

}

void Level::tick(const Player& player) {
    // Put any consumed double-jumps back
    if (!tile_replacement_queue.empty()) {
        TileReplacement trq_item = tile_replacement_queue.front();
        if (trq_item.replacement_time <= TimeNowMSec()) {
            tile_replacement_queue.pop();
            collectible_layer.tiles[trq_item.idx] = trq_item.tile_id;
        }
    }

    // Tick mobs
    for (auto& mob : mobs) {
        mob.tick(*this, player);
    }
}

void Level::draw(Coords camera) const
{
    // Draw imagelayers first
    for (const auto& img_layer : image_layers) {

        // Compute actual position (parallax effect)
        Coords pcamera = parallax_effect(camera, img_layer.parallax);
        pcamera.x -= img_layer.offset.x;
        pcamera.y -= img_layer.offset.y;

        // Draw image
        auto draw_img = [&](const Coords& dest_pos) {
            tigrBlitAlpha(
                LCD.getScreen(), // Destination
                img_layer.tigr, // Source
                dest_pos.x, // Destination x
                dest_pos.y, // Destination y
                0, // Source x
                0, // Source y
                img_layer.tigr->w, // Width
                img_layer.tigr->h, // Height
                img_layer.opacity // Alpha
            );
        };
        auto negative_mod = [](double a, double b) {
            return a - b * (std::floor(a / b) + 1);
        };
        auto do_y_axis = [&](double x) {
            if (img_layer.repeat_y) {
                for (double y = negative_mod(pcamera.y, img_layer.tigr->h); y < LCD_HEIGHT; y += img_layer.tigr->h) {
                    draw_img({ x, y });
                }
            } else { // Prevent image from extending past screen (assuming it's big enough)
                draw_img({ x, clamp(static_cast<double>(LCD_HEIGHT - img_layer.tigr->h), -pcamera.y, 0.0) });
            }
        };
        if (img_layer.repeat_x) {
            for (double x = negative_mod(pcamera.x, img_layer.tigr->w); x < LCD_WIDTH; x += img_layer.tigr->w) {
                do_y_axis(x);
            }
        } else {
            do_y_axis(clamp(static_cast<double>(LCD_WIDTH - img_layer.tigr->w), -pcamera.x, 0.0));
        }
        

    }


    auto draw_layer = [&](const Layer& layer) {
        // Compute actual position (parallax effect)
        const Coords pcamera = parallax_effect(camera, layer.parallax);


        // Iterate over each tile position that will be visible
        for (int x = pcamera.x / tile_size; x <= (pcamera.x + LCD_WIDTH) / tile_size; x++) {
            for (int y = pcamera.y / tile_size; y <= (pcamera.y + LCD_HEIGHT) / tile_size; y++) {
                // Get tile_id for that position
                const int layer_idx = y * map_width + x;
                if (layer_idx < 0 || layer_idx >= layer.tiles.size() || x < 0 || x >= map_width) continue;
                int tile_id = layer.tiles[layer_idx];

                // Draw tile
                draw_tile(tile_id, x * tile_size - pcamera.x, y * tile_size - pcamera.y, layer.opacity);
            }
        }
    };

    // Iterate over layers
    for (const auto& layer : layers) {
        draw_layer(layer);
    }
    draw_layer(collectible_layer);
    if (TimeNowMSec() - confetti_start < 1000) draw_tile(1000000, confetti_location.x - camera.x, confetti_location.y - camera.y, 1.0, 128);

    // Draw mobs
    for (const auto& mob : mobs) {
        mob.draw(camera);
    }
}

void Level::save() {
    // Put all tiles back (doublejumps)
    while (!tile_replacement_queue.empty()) {
        TileReplacement trq_item = tile_replacement_queue.front();
        tile_replacement_queue.pop();
        collectible_layer.tiles[trq_item.idx] = trq_item.tile_id;
    }
}


void Level::reset(Game& game) {
    // reset collectibles
    if (game.collecibles_layer.empty()) {
        collectible_layer = collectible_layer_original;
    } else {
        collectible_layer = { std::move(game.collecibles_layer), {1.0, 1.0}, 1.0 };
    }

    // Spawn mobs
    mobs.clear();
    for (auto m : original_mobs) {
        mobs.emplace_back(m.coords, m.mt);
    }
}
#ifndef LEVEL_H
#define LEVEL_H

#include <vector>
#include <unordered_map>

#include <tigr.h>

#include "types.h"

struct Tileset
{
    int first_gid;
    Tigr* tigr;
};

struct Layer
{
    std::vector<int> tiles;
    Coords parallax;
    float opacity;
};

struct ImageLayer
{
    Coords parallax;
    Coords offset;
    bool repeat_x;
    bool repeat_y;
    float opacity;
    Tigr* tigr;
};

enum class Collision
{
    Block,
    Platform,
    None
};

enum class Collectible {
    Coin,
    None
};

class Game;

class Level
{
    public:
        Level(Game& game);
        void draw(Coords camera) const;
        int map_width; // in tiles
        std::vector<Collision> terrain_type;
        std::unordered_map<int, Collectible> collectible_tiles;
        Layer collectible_layer;
        Coords player_spawn{};
        int tile_size; // in pixels
        void draw_tile(int gid, int x, int y, float opacity = 1.0) const;
        int coin_tile_gid;
    private:
        std::vector<Layer> layers;
        std::vector<Tileset> tilesets;
        std::vector<ImageLayer> image_layers;
};

#endif

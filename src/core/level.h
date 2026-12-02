#ifndef LEVEL_H
#define LEVEL_H

#include <vector>

#include "types.h"

struct Tileset
{
    int first_gid;
    Tigr* tigr;
};

enum class Collision {
    Block,
    Platform,
    None
};

class Level
{
    public:
        Level();
        void draw(Coords camera) const;
        int map_width; // in tiles
        std::vector<Collision> terrain_type;
        Coords player_spawn{};
    private:
        int tile_size; // in pixels
        std::vector<std::vector<int>> layers;
        std::vector<Tileset> tilesets;
};

#endif
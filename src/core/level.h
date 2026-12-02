#ifndef LEVEL_H
#define LEVEL_H

#include <vector>
#include <tigr.h>

#include "types.h"

struct Tileset
{
    int first_gid;
    Tigr* tigr;
};

class Level
{
    public:
        Level();
        void draw(Coords camera) const;
    private:
        int map_width;
        int tile_size;
        std::vector<std::vector<int>> layers;
        std::vector<Tileset> tilesets;
};

#endif

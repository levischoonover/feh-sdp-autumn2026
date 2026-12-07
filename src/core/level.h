#ifndef LEVEL_H
#define LEVEL_H

#include <vector>
#include <unordered_map>
#include <queue>

#include <tigr.h>

#include "types.h"
#include "mob.h"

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

struct Animation
{
    std::vector<int> frames;
    std::vector<int> frame_times;
    int total_time;
};

struct TileReplacement
{
    int idx;
    int tile_id;
    unsigned long replacement_time;
};

enum class Collision
{
    Block,
    Platform,
    SlabTop,
    SlabBottom,
    SlabLeft,
    SlabRight,
    Jump,
    Checkpoint,
    Win,
    None
};

enum class Collectible {
    Coin,
    DoubleJump,
    None
};

struct MobSpawn {
    Coords coords;
    MobType mt;
};

class Game;
class Player;

class Level
{
    public:
        Level(Game& game);
        void tick(const Player& player);
        void draw(Coords camera) const;
        int map_width; // in tiles
        std::vector<Collision> terrain_type;
        std::unordered_map<int, Collectible> collectible_tiles;
        int coin_tile_gid;
        Layer collectible_layer;
        Layer collectible_layer_original;
        Coords player_spawn{};
        int tile_size; // in pixels
        void draw_tile(int gid, int x, int y, float opacity = 1.0, int tile_size2 = 0) const;
        std::queue<TileReplacement> tile_replacement_queue;
        std::unordered_map<int, bool> death_tiles;
        std::vector<bool> death_layer;
        int confetti_start;
        static constexpr int confetti_time = 16*64/5;
        Coords confetti_location;
        void reset(Game& game);
        void save();
        std::vector<Mob> mobs;
        static constexpr double jump_pad_velocity = 2.7;
    private:
        std::vector<Layer> layers;
        std::vector<Tileset> tilesets;
        std::vector<ImageLayer> image_layers;
        std::unordered_map<int, Animation> animated_tiles;
        std::vector<MobSpawn> original_mobs;
};

#endif

#ifndef MOB_H
#define MOB_H

#include <vector>

#include "tigr.h"
#include "types.h"


class Level;


enum class MobType {
    Bee,
    Boar,
    Snail,
    None
};


enum class AnimationStatusBee {
    Fly,
    Attack,
    last
};

enum class AnimationStatusBoar {
    Walk,
    Run,
    last
};

enum class AnimationStatusSnail {
    Walk,
    Hide,
    Unhide,
    last
};

struct CoordsInt {
    int x;
    int y;
};


class Mob
{
    public:
        Mob(Coords sp, MobType mt);
        void tick(const Level& level);
        void draw(const Coords& camera) const;
        Coords position;
        Coords size;
    private:
        MobType mt;

        Coords velocity{};
        static constexpr double move_speed = 0.72;
        static constexpr double gravity = 0.028;
        int animation_frame = 0;
        bool facing_right;

        size_t animation_index;
        size_t num_animations;
        std::vector<Tigr*> sprites;
        std::vector<Tigr*> sprites_flipped;
        std::vector<char*> sprite_filepaths;
        std::vector<int> animation_length;
        CoordsInt sprite_size;
        Coords draw_offset;

};

#endif
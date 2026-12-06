#ifndef GAME_H
#define GAME_H

#include <vector>

#include "tigr.h"

struct Statistics {
    int coins = 0;
    int jumps = 0;
    double blocks_walked = 0;
    int deaths = 0;
    double player_spawn_x = 0;
    double player_spawn_y = 0;
};

class Level;

class Game
{
    public:
        Game(char* argv0);
        ~Game();
        void draw(const Level& level) const;
        void save(const Level& level);
        Statistics stats;
        std::vector<int> collecibles_layer;
    private:
        Tigr* hud_tigr;
        char* g_argv0;
};

#endif

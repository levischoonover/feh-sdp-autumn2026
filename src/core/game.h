#ifndef GAME_H
#define GAME_H

#include "tigr.h"

class Level;

class Game
{
    public:
        struct Statistics {
            int coins = 0;
            int jumps = 0;
            int blocks_walked = 0;
            int deaths = 0;
        };
        Game(char* g_argv0);
        ~Game();
        void draw(const Level& level) const;
        void save();
        Statistics stats;
    private:
        Tigr* hud_tigr;
        char* g_argv0;
};

#endif

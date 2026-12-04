#ifndef GAME_H
#define GAME_H

#include "tigr.h"

class Level;

class Game
{
    public:
        Game();
        void draw(const Level& level) const;
        void save() const;
        int coins;
    private:
        Tigr* hud_tigr;

};

#endif

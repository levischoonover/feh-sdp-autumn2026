#include <FEHLCD.h>

#include "mob.h"
#include "level.h"

template <std::size_t N>
void load_sprites(
    const std::array<const char*,N>& sprite_filepaths,
    size_t num_animations,
    std::array<Tigr*, N>& sprites,
    std::array<Tigr*, N>& sprites_flipped,
    CoordsInt sprite_size
) {
    for (size_t i = 0; i < num_animations; i++) {
        // Load PNG
        sprites[i] = tigrLoadImage(sprite_filepaths[i]);

        // Precompute flipped sprites
        sprites_flipped[i] = tigrBitmap(sprites[i]->w, sprites[i]->h);
        for (int x = 0; x < sprites[i]->w; x++) {
            tigrBlit(
                sprites_flipped[i], // Destination
                sprites[i], // Source
                (x / sprite_size.x + 1) * sprite_size.x - (x + 1) % sprite_size.x, // Desination X
                0, // Destination Y
                x, // Source X
                0, // Source Y
                1, // Width
                sprite_size.y // Height
            );
        }
    }
}


Mob::Mob(Coords sp)
: position {sp}
{
}

Bee::Bee(Coords sp) : Mob(sp)
{
    size = {10, 10};
    load_sprites(sprite_filepaths, num_animations, sprites, sprites_flipped, sprite_size);
}
Boar::Boar(Coords sp) : Mob(sp)
{
    size = {20, 20};
    load_sprites(sprite_filepaths, num_animations, sprites, sprites_flipped, sprite_size);
}
Snail::Snail(Coords sp) : Mob(sp)
{
    size = {16, 13};
    load_sprites(sprite_filepaths, num_animations, sprites, sprites_flipped, sprite_size);
}


void Mob::tick(const Level& level) {

}


void Mob::draw(const Coords& camera) const {

}
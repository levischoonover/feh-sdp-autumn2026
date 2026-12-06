#include <FEHLCD.h>
#include <FEHUtility.h>

#include "mob.h"
#include "level.h"

void load_fail3() {
    LCD.SetFontScale(0.5);
    LCD.WriteAt("Error loading level", 5, 5);
    LCD.WriteAt("Could not find sprite files", 5, 25);
    LCD.Update();
    Sleep(999999999);
}


Mob::Mob(Coords sp, MobType mt) : position {sp}, mt{mt}
{
    switch (mt) {
        case MobType::Bee:
            size = {10, 10};
            position.y -= size.y;
            animation_index = static_cast<size_t>(AnimationStatusBee::Fly);
            num_animations = static_cast<size_t>(AnimationStatusBee::last);
            sprite_filepaths = {
                "bin/assets/Mob/Small Bee/Fly/Fly-Sheet.png",
                "bin/assets/Mob/Small Bee/Attack/Attack-Sheet.png"
            };
            animation_length = {20, 20};
            sprite_size = {64, 64};
            draw_offset = {-27, -27};
            break;
        case MobType::Boar:
            size = {20, 20};
            position.y -= size.y;
            animation_index = static_cast<size_t>(AnimationStatusBoar::Walk);
            num_animations = static_cast<size_t>(AnimationStatusBoar::last);
            sprite_filepaths = {
                "bin/assets/Mob/Boar/Walk/Walk-Base-Sheet.png",
                "bin/assets/Mob/Boar/Run/Run-Sheet.png"
            };
            animation_length = {20, 20};
            sprite_size = {48, 32};
            draw_offset = {-15, -12};
            break;
        case MobType::Snail:
            size = {16, 13};
            position.y -= size.y;
            animation_index = static_cast<size_t>(AnimationStatusSnail::Walk);
            num_animations = static_cast<size_t>(AnimationStatusSnail::last);
            sprite_filepaths = {
                "bin/assets/Mob/Snail/walk-Sheet.png",
                "bin/assets/Mob/Snail/Hide-Sheet.png",
                "bin/assets/Mob/Snail/Unhide-Sheet.png"
            };
            animation_length = {20, 20, 20};
            sprite_size = {48, 32};
            draw_offset = {-15, -19};
            break;
    }


    // Load sprites
    for (size_t i = 0; i < num_animations; i++) {
        // Load PNG
        Tigr* normal = tigrLoadImage(sprite_filepaths[i]);
        if (!normal) load_fail3();
        sprites.push_back(normal);

        // Precompute flipped sprites
        Tigr* reversed = tigrBitmap(normal->w, normal->h);
        for (int x = 0; x < normal->w; x++) {
            tigrBlit(
                reversed, // Destination
                normal, // Source
                (x / sprite_size.x + 1) * sprite_size.x - (x + 1) % sprite_size.x, // Desination X
                0, // Destination Y
                x, // Source X
                0, // Source Y
                1, // Width
                sprite_size.y // Height
            );
        }
        sprites_flipped.push_back(reversed);
    }
}


void Mob::tick(const Level& level) {
    animation_frame++;
}


void Mob::draw(const Coords& camera) const {
    int frame = animation_frame / animation_length[animation_index];

    tigrBlitAlpha(
        LCD.getScreen(), // Destination
        facing_right ? sprites[animation_index] : sprites_flipped[animation_index], // Source
        position.x - camera.x + draw_offset.x, // Destination x
        position.y - camera.y + draw_offset.y, // Destination y
        frame * sprite_size.x % sprites[animation_index]->w, // Source x
        0, // Source y
        sprite_size.x, // Width
        sprite_size.y, // Height
        1.0 // Alpha
    );

    // LCD.SetFontColor(0xff0000);
    // LCD.FillRectangle(position.x - camera.x, position.y - camera.y, size.x, size.y);
}
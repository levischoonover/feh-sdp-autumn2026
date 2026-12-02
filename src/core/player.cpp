#include <FEHLCD.h>
#include <FEHKeyboard.h>

#include "player.h"


// Constructor
Player::Player(const Level& level) : position{level.player_spawn}
{
}

void Player::tick(const Level& level)
{

    // Get keyboard input
    const bool input_left = Keyboard.isPressed(KEY_LEFT) || Keyboard.isPressed(KEY_A);
    const bool input_right = Keyboard.isPressed(KEY_RIGHT) || Keyboard.isPressed(KEY_D);
    const bool input_up = Keyboard.isPressed(KEY_UP) || Keyboard.isPressed(KEY_W);

    // Update velocity according to keyboard input
    // The keyboard input is cached between frames
    const double target_vel_x = (input_left ? -move_speed : 0) + (input_right ? move_speed : 0);
    const bool decelerating = target_vel_x < velocity.x ^ velocity.x < 0;
    velocity.x = velocity.x + (target_vel_x - velocity.x) * move_acceleration * (on_ground ? 1 : acc_mult_in_air) * (decelerating ? acc_mult_decelerating : 1);
    if (input_up && on_ground && !up_input_consumed) {
        // Jump
        velocity.y = -jump_strength;
        up_input_consumed = true;
    } else {
        // Gravity
        velocity.y += gravity * (velocity.y < 0 ? (input_up ? gravity_mult_input_held : gravity_mult_input_released) : 1);
    }
    if (!input_up) up_input_consumed = false;

    // Move according to velocity
    position.x += velocity.x;
    position.y += velocity.y;

    // Check for collisions
    on_ground = false;
    if (position.x < 0) {
        position.x = 0;
        velocity.x = 0;
    } else if (position.x + size.x > LCD_WIDTH) {
        position.x = LCD_WIDTH - size.x;
        velocity.x = 0;
    }
    if (position.y < 0) {
        position.y = 0;
        velocity.y = 0;
    } else if (position.y + size.y > LCD_HEIGHT) {
        position.y = LCD_HEIGHT - size.y;
        velocity.y = 0;
        on_ground = true;
    }



}

void Player::draw() const
{
    LCD.SetFontColor(RED);
    LCD.FillRectangle(position.x, position.y, size.x, size.y);
}
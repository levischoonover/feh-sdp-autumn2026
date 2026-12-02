#include <FEHLCD.h>
#include <FEHUtility.h>

#include "core/player.h"

int main() {
    constexpr unsigned long ms_per_tick = 5;

    // reset time and grab initial time
    ResetTime();
    auto lastTime = TimeNowMSec();
    unsigned long elapsed = 0;

    Player player{};

    // Game loop
    while (true)
    {
        // Update time
        const auto now = TimeNowMSec();
        elapsed += now - lastTime;
        elapsed = elapsed > 50 ? 50 : elapsed;
        lastTime = now;

        // Tick
        while (elapsed >= ms_per_tick) {
            player.tick(); // If you want to pass elapsed here you can but im lazy lol
            elapsed -= ms_per_tick;
        }

        // Draw
        LCD.Clear();
        player.draw();
        LCD.Update();
    }
}

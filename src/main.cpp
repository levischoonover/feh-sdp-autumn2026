#include <FEHLCD.h>
#include <FEHRandom.h>
#include <FEHUtility.h>

#include "core/player.h"

int main() {
    // seed for rand function
    Random.Seed();
    // reset time and grab initial time
    ResetTime();
    double lastTime = TimeNow();

    Player player = Player();

    // render loop
    while (true)
    {
        double now = TimeNow();
        float elasped = now - lastTime;
        lastTime = now;

        player.UpdatePlayer(elasped);

        LCD.Update();
    }

    return 0;
}

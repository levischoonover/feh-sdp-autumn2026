#include <FEHLCD.h>
#include <FEHRandom.h>
#include <FEHUtility.h>

int main() {
    // seed for rand function
    Random.Seed();
    // reset time and grab initial time
    ResetTime();
    double lastTime = TimeNow();
    float x = 0, y = 100;

    // render loop
    while (true)
    {
        double now = TimeNow();
        float elasped = now - lastTime;
        lastTime = now;

        LCD.Update();
    }

    return 0;
}

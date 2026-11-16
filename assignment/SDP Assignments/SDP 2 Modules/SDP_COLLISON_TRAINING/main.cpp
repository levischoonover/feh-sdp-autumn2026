#include "FEHLCD.h"
#include "FEHUtility.h"

void Collision_Training();

/*
    SDP Training Minigame #3
  
    There are two circles – one on the left, one on the right.​
    The two circles go from one side to the opposite side.​
    Make it so that when the two circles collide, they disappear.​
*/
void CollisionTraining() {
    int x1 = 50, y1 = 100;
    int x2 = 290, y2 = 100;
    int r = 10;

    // Draw Runner 1
    LCD.SetFontColor(RED);
    LCD.DrawCircle(x1, y1, r);
    LCD.FillCircle(x1, y1, r);

    // Draw Runner 2
    LCD.SetFontColor(BLUE);
    LCD.DrawCircle(x2, y2, r);
    LCD.FillCircle(x2, y2, r);

    LCD.Update();

    // Runners run toward each other
    while (x1 < 310 || x2 > 0) {
        // Clear previous racers by drawing black over them
        LCD.SetFontColor(BLACK);
        LCD.FillCircle(x1, y1, r);
        LCD.FillCircle(x2, y2, r);
        LCD.Update();

        // Update racer coordinates
        x1 += 2;
        x2 -= 2;

        // If runners collide, runners disappear
        if (/*****CODE*****/) {
            // Runners disappear
            /*****CODE*****/

            // Exit loop
            /*****CODE*****/
        }

        // Redraw Runner 1
        LCD.SetFontColor(RED);
        LCD.DrawCircle(x1, y1, r);
        LCD.FillCircle(x1, y1, r);

        // Redraw Runner 2
        LCD.SetFontColor(BLUE);
        LCD.DrawCircle(x2, y2, r);
        LCD.FillCircle(x2, y2, r);
        
        Sleep(0.1);
    }

}

int main() {
    // Clear background
    LCD.SetBackgroundColor(BLACK);
    LCD.Clear();

    CollisionTraining();

    while (1) {
        LCD.Update();
        // Never end
    }
    return 0;
}
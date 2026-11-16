#include "FEHLCD.h"
#include "FEHUtility.h"

void GravityTraining();

/*
    SDP Training Minigame #2
  
    There is a circle that jumps but stays in the air.​
    Make the circle fall back down.
*/
void GravityTraining() {
    float x, y;

    int x1 = 150, y1 = 220;
    int r = 10;

    // Draw jumper
    LCD.SetFontColor(RED);
    LCD.DrawCircle(x1, y1, r);
    LCD.FillCircle(x1, y1, r);
    LCD.Update();

    // Wait for touch - use x and y
    while (/*****CODE*****/) {}

    // Touch - use x and y
    while (/*****CODE*****/){}

    // Jump into the air
    while (y1 > 50) {
        // Clear previous jumper
        LCD.SetFontColor(BLACK);
        LCD.FillCircle(x1, y1, r);
        LCD.Update();

        // Change y coordinate
        y1 -= 5;

        // Draw new jumper
        LCD.SetFontColor(RED);
        LCD.DrawCircle(x1, y1, r);
        LCD.FillCircle(x1, y1, r);

        Sleep(.1);
    }
    
    // Fall back down
    while (/*****CODE*****/) {
        // Make jumper fall back down - This is very similar to the jump loop
        /*****CODE*****/
    }
}

int main() {
    // Clear background
    LCD.SetBackgroundColor(BLACK);
    LCD.Clear();

    GravityTraining();

    while (1) {
        LCD.Update();
        // Never end
    }
    return 0;
}
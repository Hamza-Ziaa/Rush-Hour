// Name: Ali Raza & Muhammad Hamza Zia
// Student ID: 260201094 & 260201003
// Section: <Your Section>
// ============================================================
//  RUSH HOUR - Programming Fundamentals (CS07), Fall 2026
//  Pick up passengers, drop them at the GREEN square, avoid
//  cars and obstacles, and score 100 points in 3 minutes.
// ============================================================

#include "util.h"
#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
using namespace std;

// ============================================================
//  1. CONSTANTS AND GLOBAL VARIABLES
// ============================================================
const int ROWS = 20, COLS = 20;        // the board is 20 x 20 cells
const int CELL = 30;                   // one cell is 30 x 30 pixels
const int BOARD_X = 20, BOARD_Y = 40;  // bottom-left corner of the board (pixels)
const int WINDOW_W = 960, WINDOW_H = 690;
const int TICK_MS = 50;                // the game clock ticks every 50 ms (20 times a second)

// Which screen is showing
const int SCR_MENU = 0, SCR_COLOUR = 1, SCR_NAME = 2, SCR_PLAY = 3, SCR_SCORES = 4, SCR_OVER = 5;

// Colours {red, green, blue} from 0.0 to 1.0
float cWhite[3] = { 1, 1, 1 },        cBlack[3] = { 0, 0, 0 };
float cGrey[3] = { 0.25, 0.25, 0.3 }, cLit[3] = { 1, 0.85, 0.45 };
float cSky[3] = { 0.65, 0.85, 1 },    cBackground[3] = { 0.07, 0.08, 0.14 };
float cPanel[3] = { 0.13, 0.15, 0.25 }, cYellow[3] = { 1, 0.82, 0 };
float cRed[3] = { 0.9, 0.1, 0.1 },    cGreen[3] = { 0.1, 0.8, 0.25 };
float cOrange[3] = { 1, 0.6, 0.1 },   cPink[3] = { 1, 0.3, 0.65 };
float cBrown[3] = { 0.6, 0.38, 0.15 }, cLeaf[3] = { 0.12, 0.55, 0.18 };

// Directions: 0 = up, 1 = down, 2 = left, 3 = right
int dirRow[4] = { -1, 1, 0, 0 };       // how the row changes
int dirCol[4] = { 0, 0, -1, 1 };       // how the column changes

int screen = SCR_PLAY;                 // which screen is showing now
long tick = 0;                         // clock ticks since the game started
string playerName = "Player";
int **board = NULL;                    // board[row][col]: 1 = road (white), 0 = building (black)

// ============================================================
//  2. HELPER FUNCTIONS
// ============================================================

int randomBelow(int n) {               // random number from 0 to n-1
    return rand() % n;
}

// Number of up/down/left/right steps between two cells (1 = next to each other)
int distanceBetween(int r1, int c1, int r2, int c2) {
    return abs(r1 - r2) + abs(c1 - c2);
}

// ============================================================
//  3. CREATING AND DELETING THE GAME OBJECTS (dynamic memory)
// ============================================================

// ============================================================
//  5. DRAWING  (pixel (0,0) is the bottom-left of the window; board row 0 is the TOP row)
// ============================================================

// ============================================================
//  6. KEYBOARD, TIMER AND main()
// ============================================================

// TEMPORARY main: only so the file compiles after commit 1.
// Step 4 replaces it with the real main().
int main() {
    return 0;
}

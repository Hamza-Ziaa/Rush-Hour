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

bool isRoad(int r, int c) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return false;   // outside the board
    return board[r][c] == 1;
}

// ============================================================
//  3. CREATING AND DELETING THE GAME OBJECTS (dynamic memory)
// ============================================================

// Reserves memory with "new". freeGameMemory() gives it back with "delete".
void createGameMemory() {
    board = new int*[ROWS];            // an array of ROWS pointers ...
    for (int r = 0; r < ROWS; r++) {
        board[r] = new int[COLS];      // ... each pointing to an array of COLS numbers
    }
}

void freeGameMemory() {                // safe to call more than once
    if (board != NULL) {
        for (int r = 0; r < ROWS; r++) {
            delete[] board[r];         // delete every row first ...
        }
        delete[] board;                // ... then the array of rows
        board = NULL;
    }
}

// The city: 3x3 blocks of buildings with 2-cell-wide roads between them.
// A cell is a building when both its row and column are in the "block" part of each group of 5.
void buildBoard() {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (r % 5 >= 2 && c % 5 >= 2) board[r][c] = 0;   // building
            else board[r][c] = 1;                            // road
        }
    }
}

void startNewGame() {
    freeGameMemory();                  // in case an old game is still in memory
    createGameMemory();
    buildBoard();
    tick = 0;
    screen = SCR_PLAY;
}

// ============================================================
//  5. DRAWING  (pixel (0,0) is the bottom-left of the window; board row 0 is the TOP row)
// ============================================================

int cellX(int c) { return BOARD_X + c * CELL; }
int cellY(int r) { return BOARD_Y + (ROWS - 1 - r) * CELL; }

// Roads are white squares; buildings are black squares with four windows (some lit)
void drawBoard() {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int x = cellX(c), y = cellY(r);
            if (board[r][c] == 1) {
                DrawSquare(x, y, CELL, cWhite);
            }
            else {
                DrawSquare(x, y, CELL, cBlack);
                for (int w = 0; w < 4; w++) {
                    float *windowColour = ((r * 3 + c * 5 + w) % 4 == 0) ? cLit : cGrey;
                    DrawSquare(x + 5 + (w % 2) * 13, y + 5 + (w / 2) * 13, 7, windowColour);
                }
            }
        }
    }
}

// GLUT calls this every time the window must be redrawn
void GameDisplay() {
    glClearColor(cBackground[0], cBackground[1], cBackground[2], 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    if (screen == SCR_PLAY) {
        DrawString(BOARD_X, 655, "RUSH HOUR", cYellow);
        drawBoard();
    }
    glutSwapBuffers();
}

// ============================================================
//  6. KEYBOARD, TIMER AND main()
// ============================================================

void SetCanvasSize(int width, int height) {            // lets us draw in pixels
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Letters, numbers, Space, Enter, Esc
void normalKeyDown(unsigned char key, int x, int y) {
    if (key == KEY_ESC) {
        freeGameMemory();
        exit(0);
    }
}

// GLUT calls this every 50 ms: the heartbeat of the game
void Timer(int unused) {
    if (screen == SCR_PLAY) {
        tick++;
    }
    glutPostRedisplay();                               // redraw the window
    glutTimerFunc(TICK_MS, Timer, 0);                  // call us again in 50 ms
}

int main(int argc, char* argv[]) {
    InitRandomizer();                                  // different random numbers every run
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(40, 20);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutCreateWindow("Rush Hour");
    SetCanvasSize(WINDOW_W, WINDOW_H);

    glutDisplayFunc(GameDisplay);
    glutKeyboardFunc(normalKeyDown);
    glutTimerFunc(TICK_MS, Timer, 0);

    startNewGame();                                    // no menu yet: start playing at once
    glutMainLoop();
    return 0;
}

// Name: Ali Raza & Muhammad Hamza Zia
// Student ID: 260201094 & 260201003
// Section: A
// ============================================================
//  RUSH HOUR (Programming Fundamentals CS-07-A)
//  Pick up passengers, drop them at the GREEN square, avoid
//  cars and obstacles, and score 100 points in 3 minutes.
// ============================================================

#include "util.h"
#include <iostream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <fstream>
#include <cctype>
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

const int TAXI_RED = 0, TAXI_YELLOW = 1;
const int OBSTACLE_COUNT = 6;          // trees and boxes
const int WAITING = 4;                 // passengers waiting (always 4, so always 3 to 5)
const int GAME_SECONDS = 180;          // 3 minutes
const int WIN_SCORE = 100;
const int START_CARS = 3;              // other cars at the start
const int MAX_CARS = 12;
const int TOP_SCORES = 5;

// Colours {red, green, blue} from 0.0 to 1.0
float cWhite[3] = { 1, 1, 1 },        cBlack[3] = { 0, 0, 0 };
float cGrey[3] = { 0.25, 0.25, 0.3 }, cLit[3] = { 1, 0.85, 0.45 };
float cSky[3] = { 0.65, 0.85, 1 },    cBackground[3] = { 0.07, 0.08, 0.14 };
float cPanel[3] = { 0.13, 0.15, 0.25 }, cYellow[3] = { 1, 0.82, 0 };
float cRed[3] = { 0.9, 0.1, 0.1 },    cGreen[3] = { 0.1, 0.8, 0.25 };
float cOrange[3] = { 1, 0.6, 0.1 },   cPink[3] = { 1, 0.3, 0.65 };
float cBrown[3] = { 0.6, 0.38, 0.15 }, cLeaf[3] = { 0.12, 0.55, 0.18 };
// Other cars: none of them is red or yellow
float cBlue[3] = { 0.2, 0.45, 0.95 }, cViolet[3] = { 0.6, 0.3, 0.85 };
float cTeal[3] = { 0.1, 0.65, 0.6 },  cNavy[3] = { 0.12, 0.2, 0.55 };
float *carPalette[4] = { cBlue, cViolet, cTeal, cNavy };

// Directions: 0 = up, 1 = down, 2 = left, 3 = right
int dirRow[4] = { -1, 1, 0, 0 };       // how the row changes
int dirCol[4] = { 0, 0, -1, 1 };       // how the column changes

int screen = SCR_PLAY;                 // which screen is showing now
long tick = 0;                         // clock ticks since the game started
string playerName = "Player";
int **board = NULL;                    // board[row][col]: 1 = road (white), 0 = building (black)

int taxiRow = 0, taxiCol = 0;          // row 0, column 0 = top-left corner
int taxiColour = TAXI_YELLOW;
int taxiDelay = 3;                     // ticks between taxi moves (smaller = faster)
long lastMoveTick = 0;
int heldDirection = -1;                // arrow key being held (0-3), -1 = none
int score = 0;
bool hitAllowed = true;                // false after a crash until the taxi moves again
string message = "";                   // short message on the side panel

// Obstacles and passengers: item number i is at (obsRow[i], obsCol[i]) and so on.
// These arrays are created with "new" when a game starts.
int *obsRow = NULL, *obsCol = NULL, *obsIsTree = NULL;
int *pasRow = NULL, *pasCol = NULL;
bool carrying = false;                 // is a passenger inside the taxi?
int destRow = 0, destCol = 0;          // the GREEN destination
int delivered = 0;
time_t startTime;
int timeLeft = GAME_SECONDS;
bool wonGame = false;
// Other cars: car number i is at (carRow[i], carCol[i]) and moves in direction carDir[i]
int *carRow = NULL, *carCol = NULL, *carDir = NULL, *carColour = NULL, *carNear = NULL;
int carCount = 0;
int carDelay = 14;                     // ticks between car moves (smaller = faster)
// Leaderboard: two arrays of size 5
string highNames[TOP_SCORES];
int highScores[TOP_SCORES];
int highCount = 0;                     // how many entries are filled in (0 on the first run)
bool madeLeaderboard = false;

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

bool obstacleAt(int r, int c) {
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        if (obsRow[i] == r && obsCol[i] == c) return true;
    }
    return false;
}

int passengerAt(int r, int c) {        // passenger number at (r, c), or -1 if nobody is there
    for (int i = 0; i < WAITING; i++) {
        if (pasRow[i] == r && pasCol[i] == c) return i;
    }
    return -1;
}

int carAt(int r, int c) {              // car number at (r, c), or -1
    for (int i = 0; i < carCount; i++) {
        if (carRow[i] == r && carCol[i] == c) return i;
    }
    return -1;
}

// A cell is free if it is a road and nothing is standing on it
bool cellIsFree(int r, int c) {
    if (!isRoad(r, c) || obstacleAt(r, c) || passengerAt(r, c) != -1) return false;
    if (r == taxiRow && c == taxiCol) return false;
    if (carrying && r == destRow && c == destCol) return false;
    if (carAt(r, c) != -1) return false;
    return true;
}

// ============================================================
//  LEADERBOARD (file handling). Scores live in the arrays
//  highNames[] / highScores[] and are saved in highscores.txt
// ============================================================

// Sorts from highest to lowest (bubble sort). The names move together with the scores.
// "names" and "scores" are pointers to the arrays; *(scores + j) is the same as scores[j].
void sortScores(string *names, int *scores, int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (*(scores + j) < *(scores + j + 1)) {
                int tempScore = *(scores + j);
                *(scores + j) = *(scores + j + 1);
                *(scores + j + 1) = tempScore;
                string tempName = *(names + j);
                *(names + j) = *(names + j + 1);
                *(names + j + 1) = tempName;
            }
        }
    }
}

// Reads highscores.txt. If the file does not exist (first run) the leaderboard stays empty.
void loadHighScores(string *names, int *scores, int *count) {
    *count = 0;
    ifstream file("highscores.txt");
    if (!file.is_open()) return;
    string name;
    int s;
    while (*count < TOP_SCORES && file >> name >> s) {
        *(names + *count) = name;
        *(scores + *count) = s;
        (*count)++;
    }
    file.close();
    sortScores(names, scores, *count);
}

// Writes the arrays to highscores.txt (the old content is overwritten)
void saveHighScores(string *names, int *scores, int count) {
    ofstream file("highscores.txt");
    if (!file.is_open()) {
        cout << "Could not open highscores.txt for writing" << endl;
        return;
    }
    for (int i = 0; i < count; i++) {
        file << *(names + i) << " " << *(scores + i) << endl;
    }
    file.close();
}

// Adds a score to the leaderboard if it is good enough. Returns true if it made the list.
bool addHighScore(string name, int newScore) {
    if (highCount < TOP_SCORES) {                       // an empty place is left
        highNames[highCount] = name;
        highScores[highCount] = newScore;
        highCount++;
    }
    else if (newScore > highScores[highCount - 1]) {    // replace the lowest score
        highNames[highCount - 1] = name;
        highScores[highCount - 1] = newScore;
    }
    else {
        return false;
    }
    sortScores(highNames, highScores, highCount);
    saveHighScores(highNames, highScores, highCount);
    return true;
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
    obsRow = new int[OBSTACLE_COUNT];
    obsCol = new int[OBSTACLE_COUNT];
    obsIsTree = new int[OBSTACLE_COUNT];
    pasRow = new int[WAITING];
    pasCol = new int[WAITING];
    carRow = new int[MAX_CARS];
    carCol = new int[MAX_CARS];
    carDir = new int[MAX_CARS];
    carColour = new int[MAX_CARS];
    carNear = new int[MAX_CARS];
}

void freeGameMemory() {                // safe to call more than once
    if (board != NULL) {
        for (int r = 0; r < ROWS; r++) {
            delete[] board[r];         // delete every row first ...
        }
        delete[] board;                // ... then the array of rows
        board = NULL;
    }
    delete[] obsRow;  delete[] obsCol;  delete[] obsIsTree;
    delete[] pasRow;  delete[] pasCol;
    obsRow = obsCol = obsIsTree = pasRow = pasCol = NULL;
    delete[] carRow;  delete[] carCol;  delete[] carDir;
    delete[] carColour;  delete[] carNear;
    carRow = carCol = carDir = carColour = carNear = NULL;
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

// Obstacles go on random road cells. No two obstacles may touch (not even diagonally),
// so a road can never be blocked completely.
void placeObstacles() {
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        obsRow[i] = -1;                // -1 = not placed yet
        obsCol[i] = -1;
    }
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        int r, c;
        bool ok;
        do {
            r = randomBelow(ROWS);
            c = randomBelow(COLS);
            ok = isRoad(r, c) && (r + c > 4);          // a road, and not near the taxi's start
            for (int j = 0; j < i; j++) {
                if (abs(obsRow[j] - r) <= 1 && abs(obsCol[j] - c) <= 1) ok = false;
            }
        } while (!ok);                                 // try again until the place is OK
        obsRow[i] = r;
        obsCol[i] = c;
        obsIsTree[i] = (i % 2 == 0) ? 1 : 0;           // trees and boxes take turns
    }
}

// Puts passenger number i on a random free cell, at least 4 cells away from the taxi
void spawnPassenger(int i) {
    pasRow[i] = -1;                    // forget the old place first
    pasCol[i] = -1;
    int r, c;
    do {
        r = randomBelow(ROWS);
        c = randomBelow(COLS);
    } while (!cellIsFree(r, c) || distanceBetween(r, c, taxiRow, taxiCol) < 4);
    pasRow[i] = r;
    pasCol[i] = c;
}

// Puts car number i on a random free cell, at least 5 cells away from the taxi
void spawnCar(int i) {
    int r, c;
    do {
        r = randomBelow(ROWS);
        c = randomBelow(COLS);
    } while (!cellIsFree(r, c) || distanceBetween(r, c, taxiRow, taxiCol) < 5);
    carRow[i] = r;
    carCol[i] = c;
    carDir[i] = randomBelow(4);
    carColour[i] = randomBelow(4);     // an index into carPalette
    carNear[i] = 0;
}

void startNewGame() {
    freeGameMemory();                  // in case an old game is still in memory
    createGameMemory();
    buildBoard();
    tick = 0;
    carCount = 0;
    carDelay = 14;
    carrying = false;
    delivered = 0;
    wonGame = false;
    startTime = time(NULL);
    timeLeft = GAME_SECONDS;
    taxiRow = 0;
    taxiCol = 0;
    heldDirection = -1;
    lastMoveTick = 0;
    score = 0;
    hitAllowed = true;
    message = "Good luck!";
    if (taxiColour == TAXI_YELLOW) taxiDelay = 3;      // the yellow taxi is faster ...
    else taxiDelay = 5;                                // ... than the red one
    placeObstacles();
    for (int i = 0; i < WAITING; i++) {
        pasRow[i] = -1;
        pasCol[i] = -1;
    }
    for (int i = 0; i < WAITING; i++) {
        spawnPassenger(i);
    }
    for (int i = 0; i < START_CARS; i++) {
        spawnCar(carCount);
        carCount++;
    }
    screen = SCR_PLAY;
}

// Called when the 3 minutes are over
void finishGame() {
    wonGame = (score >= WIN_SCORE);
    madeLeaderboard = addHighScore(playerName, score);
    freeGameMemory();
    screen = SCR_OVER;
}

// ============================================================
//  4. GAMEPLAY
// ============================================================

// Takes points off for a crash. hitAllowed makes sure one crash is counted only once:
// it stays false until the taxi really moves again.
void crash(int points, string text) {
    if (hitAllowed) {
        score = score - points;
        hitAllowed = false;
        message = text;
    }
}

// +1 point when the taxi overtakes a car (gets right next to it). carNear[i] remembers that
// this car was already counted; it is cleared when the taxi is 3 or more cells away.
void checkOvertakes() {
    for (int i = 0; i < carCount; i++) {
        int d = distanceBetween(carRow[i], carCol[i], taxiRow, taxiCol);
        if (d == 1 && carNear[i] == 0) {
            score = score + 1;
            carNear[i] = 1;
            message = "Overtake +1";
        }
        else if (d >= 3) {
            carNear[i] = 0;
        }
    }
}

// Tries to move the taxi one cell (called when an arrow key is pressed or held)
void tryMoveTaxi(int dRow, int dCol) {
    if (tick - lastMoveTick < taxiDelay) return;       // speed limit
    int newRow = taxiRow + dRow;
    int newCol = taxiCol + dCol;
    if (!isRoad(newRow, newCol)) return;               // buildings and the edge: just cannot go
    lastMoveTick = tick;

    // yellow loses more points on obstacles, red loses more on cars
    int obstaclePenalty = (taxiColour == TAXI_RED) ? 2 : 4;
    int carPenalty = (taxiColour == TAXI_RED) ? 3 : 2;

    if (obstacleAt(newRow, newCol)) {
        crash(obstaclePenalty, "Hit obstacle -" + Num2Str(obstaclePenalty));
        return;                                        // the taxi stays where it is
    }
    if (carAt(newRow, newCol) != -1) {
        crash(carPenalty, "Hit a car -" + Num2Str(carPenalty));
        return;
    }
    if (passengerAt(newRow, newCol) != -1) {
        crash(5, "Hit a person -5");
        return;
    }
    taxiRow = newRow;                                  // nothing in the way: move
    taxiCol = newCol;
    hitAllowed = true;                                 // the next crash counts again
    checkOvertakes();
}

// Picks the destination for a passenger picked up at (pickRow, pickCol): a road cell that is
// not an obstacle, not the pickup place and at least 5 cells from the taxi.
void chooseDestination(int pickRow, int pickCol) {
    int r, c;
    do {
        r = randomBelow(ROWS);
        c = randomBelow(COLS);
    } while (!isRoad(r, c) || obstacleAt(r, c) || passengerAt(r, c) != -1
             || (r == pickRow && c == pickCol) || distanceBetween(r, c, taxiRow, taxiCol) < 5);
    destRow = r;
    destCol = c;
}

// Spacebar: pick up a passenger or drop the passenger off
void pickUpOrDrop() {
    if (carrying) {
        if (taxiRow == destRow && taxiCol == destCol) {        // we may only drop at the destination
            carrying = false;
            score = score + 10;
            delivered++;
            message = "Dropped off +10";
            if (delivered % 2 == 0) {                          // every 2 deliveries: harder!
                if (carCount < MAX_CARS) {
                    spawnCar(carCount);                        // one more car ...
                    carCount++;
                }
                if (carDelay > 4) carDelay = carDelay - 2;     // ... and all cars get faster
                message = "Level up! +10";
            }
        }
        else {
            message = "Not the destination!";
        }
        return;
    }
    for (int i = 0; i < WAITING; i++) {                        // look for a person next to the taxi
        if (distanceBetween(pasRow[i], pasCol[i], taxiRow, taxiCol) == 1) {
            chooseDestination(pasRow[i], pasCol[i]);
            carrying = true;
            spawnPassenger(i);                                 // a new person appears: 4 always wait
            message = "Passenger picked up";
            return;
        }
    }
    message = "No passenger nearby";
}

// Returns a random direction in which a car at (r, c) can move, or -1 if it is boxed in
int freeDirection(int r, int c) {
    int start = randomBelow(4);
    for (int k = 0; k < 4; k++) {
        int d = (start + k) % 4;
        if (cellIsFree(r + dirRow[d], c + dirCol[d])) return d;
    }
    return -1;
}

// Moves one car one cell. row, col and dir are POINTERS to this car's data in the arrays,
// so writing *row = ... changes the real car.
void moveOneCar(int *row, int *col, int *dir) {
    int newRow = *row + dirRow[*dir];
    int newCol = *col + dirCol[*dir];
    if (newRow == taxiRow && newCol == taxiCol) {
        crash((taxiColour == TAXI_RED) ? 3 : 2, "Car hit you");
    }
    // turn when blocked, and now and then (1 time in 8) just to wander around
    if (!cellIsFree(newRow, newCol) || randomBelow(8) == 0) {
        int d = freeDirection(*row, *col);
        if (d == -1) return;                           // boxed in: wait a moment
        *dir = d;
        newRow = *row + dirRow[d];
        newCol = *col + dirCol[d];
    }
    *row = newRow;
    *col = newCol;
}

void moveAllCars() {
    for (int i = 0; i < carCount; i++) {
        moveOneCar(&carRow[i], &carCol[i], &carDir[i]);    // &x means "the address of x"
    }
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

// A car: a rectangle with a window, two wheels and (for the taxi) a roof sign
void drawCar(int x, int y, float *colour, bool isTaxi) {
    DrawRectangle(x + 2, y + 6, CELL - 4, 16, colour);
    DrawRectangle(x + 9, y + 10, 12, 8, cSky);
    DrawCircle(x + 8, y + 6, 4, cBlack);
    DrawCircle(x + CELL - 8, y + 6, 4, cBlack);
    if (isTaxi) DrawRectangle(x + 12, y + 21, 6, 4, cWhite);
}

// A passenger: a stick figure
void drawPassenger(int x, int y) {
    int cx = x + CELL / 2;
    DrawCircle(cx, y + 23, 3.5, cPink);                    // head
    DrawLine(cx, y + 19, cx, y + 11, 3, cPink);            // body
    DrawLine(cx - 5, y + 16, cx + 5, y + 16, 3, cPink);    // arms
    DrawLine(cx, y + 11, cx - 4, y + 4, 3, cPink);         // legs
    DrawLine(cx, y + 11, cx + 4, y + 4, 3, cPink);
}

// An obstacle: a tree or a box
void drawObstacle(int x, int y, int isTree) {
    if (isTree == 1) {
        DrawRectangle(x + 12, y + 3, 6, 10, cBrown);       // trunk
        DrawCircle(x + 15, y + 19, 9, cLeaf);              // leaves
    }
    else {
        DrawSquare(x + 5, y + 5, 20, cBrown);
        DrawLine(x + 5, y + 5, x + 25, y + 25, 2, cBlack);
        DrawLine(x + 5, y + 25, x + 25, y + 5, 2, cBlack);
    }
}

// Everything that stands on the board
void drawObjects() {
    if (carrying) {                                        // the destination: a GREEN square
        DrawSquare(cellX(destCol) + 1, cellY(destRow) + 1, CELL - 2, cGreen);
    }
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        drawObstacle(cellX(obsCol[i]), cellY(obsRow[i]), obsIsTree[i]);
    }
    for (int i = 0; i < WAITING; i++) {
        drawPassenger(cellX(pasCol[i]), cellY(pasRow[i]));
    }
    for (int i = 0; i < carCount; i++) {
        drawCar(cellX(carCol[i]), cellY(carRow[i]), carPalette[carColour[i]], false);
    }
    if (taxiColour == TAXI_RED) drawCar(cellX(taxiCol), cellY(taxiRow), cRed, true);
    else drawCar(cellX(taxiCol), cellY(taxiRow), cYellow, true);
}

// The panel on the right
void drawSidePanel() {
    int x = 668;
    DrawRectangle(650, BOARD_Y, 290, ROWS * CELL, cPanel);
    DrawString(x, 600, "Player: " + playerName, cWhite);
    if (taxiColour == TAXI_RED) DrawString(x, 565, "Taxi: Red", cRed);
    else DrawString(x, 565, "Taxi: Yellow", cYellow);
    DrawString(x, 515, "Score: " + Num2Str(score), cWhite);
    int seconds = timeLeft % 60;
    string secondsText = Num2Str(seconds);
    if (seconds < 10) secondsText = "0" + secondsText;     // show 2:05, not 2:5
    DrawString(x, 480, "Time: " + Num2Str(timeLeft / 60) + ":" + secondsText, cWhite);
    DrawString(x, 445, "Delivered: " + Num2Str(delivered), cWhite);
    DrawString(x, 410, "Goal: " + Num2Str(WIN_SCORE) + " points", cLit);
    if (carrying) {
        DrawString(x, 350, "Drive to the GREEN", cGreen);
        DrawString(x, 320, "square, press Space", cGreen);
    }
    else {
        DrawString(x, 350, "Stop next to a", cWhite);
        DrawString(x, 320, "person, press Space", cWhite);
    }
    DrawString(x, 260, message, cOrange);
    DrawString(x, 120, "Arrows: drive", cWhite);
    DrawString(x, 90, "Esc: quit", cWhite);
}

void drawGameOverScreen() {
    DrawString(380, 520, "TIME IS UP!", cYellow);
    DrawString(330, 460, playerName + ", your score: " + Num2Str(score), cWhite);
    if (wonGame) DrawString(400, 400, "YOU WIN!", cGreen);
    else DrawString(400, 400, "YOU LOSE", cRed);
    if (madeLeaderboard) DrawString(350, 340, "You made the leaderboard!", cLit);
    DrawString(330, 270, "Press Enter for the menu", cWhite);
}

void drawMenuScreen() {
    DrawString(380, 560, "RUSH HOUR", cYellow);
    DrawString(350, 450, "1 - Play game", cWhite);
    DrawString(350, 400, "2 - Leaderboard", cWhite);
    DrawString(350, 350, "Esc - Quit", cWhite);
}

void drawColourScreen() {
    DrawString(350, 560, "Choose your taxi", cYellow);
    DrawString(350, 480, "R - Red taxi", cRed);
    DrawString(350, 430, "Y - Yellow taxi (faster)", cYellow);
    DrawString(350, 380, "A - Random taxi", cWhite);
}

void drawNameScreen() {
    if (taxiColour == TAXI_RED) DrawString(350, 580, "Your taxi is RED", cRed);
    else DrawString(350, 580, "Your taxi is YELLOW", cYellow);
    DrawString(350, 500, "Enter your name:", cYellow);
    DrawString(350, 440, playerName + "_", cWhite);
    DrawString(350, 370, "Press Enter to start", cWhite);
}

void drawLeaderboardScreen() {
    DrawString(370, 580, "TOP 5 SCORES", cYellow);
    if (highCount == 0) DrawString(370, 480, "No scores yet", cWhite);
    for (int i = 0; i < highCount; i++) {
        DrawString(330, 520 - i * 45, Num2Str(i + 1) + ".", cLit);
        DrawString(380, 520 - i * 45, highNames[i], cWhite);
        DrawString(600, 520 - i * 45, Num2Str(highScores[i]), cWhite);
    }
    DrawString(330, 220, "Press any key to go back", cWhite);
}

// GLUT calls this every time the window must be redrawn
void GameDisplay() {
    glClearColor(cBackground[0], cBackground[1], cBackground[2], 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    if (screen == SCR_PLAY) {
        DrawString(BOARD_X, 655, "RUSH HOUR", cYellow);
        drawBoard();
        drawObjects();
        drawSidePanel();
    }
    else if (screen == SCR_OVER) drawGameOverScreen();
    else if (screen == SCR_MENU) drawMenuScreen();
    else if (screen == SCR_COLOUR) drawColourScreen();
    else if (screen == SCR_NAME) drawNameScreen();
    else if (screen == SCR_SCORES) drawLeaderboardScreen();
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

// Arrow key -> direction number (0 up, 1 down, 2 left, 3 right), or -1 for other keys
int directionOfKey(int key) {
    if (key == GLUT_KEY_UP) return 0;
    if (key == GLUT_KEY_DOWN) return 1;
    if (key == GLUT_KEY_LEFT) return 2;
    if (key == GLUT_KEY_RIGHT) return 3;
    return -1;
}

void specialKeyDown(int key, int x, int y) {           // an arrow key was pressed
    int dir = directionOfKey(key);
    if (screen == SCR_PLAY && dir != -1) {
        heldDirection = dir;                           // the timer keeps driving while it is held
        tryMoveTaxi(dirRow[dir], dirCol[dir]);         // and move right now
    }
}

void specialKeyUp(int key, int x, int y) {             // an arrow key was released
    if (directionOfKey(key) == heldDirection) heldDirection = -1;
}

// Letters, numbers, Space, Enter, Esc
void normalKeyDown(unsigned char key, int x, int y) {
    if (key == KEY_ESC) {
        freeGameMemory();
        exit(0);
    }
    if (screen == SCR_PLAY && key == ' ') pickUpOrDrop();
    else if (screen == SCR_MENU) {
        if (key == '1') screen = SCR_COLOUR;
        if (key == '2') screen = SCR_SCORES;
    }
    else if (screen == SCR_SCORES) {
        screen = SCR_MENU;                             // any key goes back
    }
    else if (screen == SCR_COLOUR) {
        if (key == 'r' || key == 'R') taxiColour = TAXI_RED;
        else if (key == 'y' || key == 'Y') taxiColour = TAXI_YELLOW;
        else if (key == 'a' || key == 'A') taxiColour = randomBelow(2);    // random: 0 or 1
        else return;                                   // some other key: stay on this screen
        playerName = "";
        screen = SCR_NAME;
    }
    else if (screen == SCR_NAME) {
        if (key == 13 && playerName.length() > 0) startNewGame();          // Enter
        else if ((key == 8 || key == 127) && playerName.length() > 0) {    // Backspace
            playerName.erase(playerName.length() - 1);
        }
        else if (playerName.length() < 10 && (isalnum(key) || key == '_')) {
            playerName += (char)key;                   // letters, digits and _ only
        }
    }
    else if (screen == SCR_OVER && key == 13) {
        screen = SCR_MENU;
    }
}

// GLUT calls this every 50 ms: the heartbeat of the game
void Timer(int unused) {
    if (screen == SCR_PLAY) {
        tick++;
        if (heldDirection != -1) {                     // keep driving while an arrow key is held
            tryMoveTaxi(dirRow[heldDirection], dirCol[heldDirection]);
        }
        timeLeft = GAME_SECONDS - (int)difftime(time(NULL), startTime);
        if (timeLeft <= 0) {
            timeLeft = 0;
            finishGame();
        }
        else if (tick % carDelay == 0) {
            moveAllCars();                             // cars move once every carDelay ticks
        }
    }
    glutPostRedisplay();                               // redraw the window
    glutTimerFunc(TICK_MS, Timer, 0);                  // call us again in 50 ms
}

int main(int argc, char* argv[]) {
    InitRandomizer();                                  // different random numbers every run
    loadHighScores(highNames, highScores, &highCount);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(40, 20);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutCreateWindow("Rush Hour");
    SetCanvasSize(WINDOW_W, WINDOW_H);

    glutDisplayFunc(GameDisplay);
    glutKeyboardFunc(normalKeyDown);
    glutIgnoreKeyRepeat(1);                            // we do our own repeating in Timer()
    glutSpecialFunc(specialKeyDown);
    glutSpecialUpFunc(specialKeyUp);
    glutTimerFunc(TICK_MS, Timer, 0);

    screen = SCR_MENU;                                 // start at the menu
    glutMainLoop();
    return 0;
}

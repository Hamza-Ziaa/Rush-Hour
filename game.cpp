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

// ---------- 1. constants and global variables ----------
const int ROWS = 20, COLS = 20;        // 20 x 20 board
const int CELL = 30;                   // size of one cell in pixels
const int BOARD_X = 20, BOARD_Y = 40;  // where the board starts on the window
const int WINDOW_W = 960, WINDOW_H = 690;
const int TICK_MS = 50;                // game clock: one tick every 50 ms

// screens
const int SCR_MENU = 0, SCR_COLOUR = 1, SCR_NAME = 2, SCR_PLAY = 3, SCR_SCORES = 4, SCR_OVER = 5;

const int TAXI_RED = 0, TAXI_YELLOW = 1;
const int OBSTACLE_COUNT = 6;          // trees and boxes
const int WAITING = 4;                 // passengers waiting at any time (3 to 5 allowed)
const int GAME_SECONDS = 180;          // 3 minutes in seconds
const int WIN_SCORE = 100;
const int START_CARS = 3;              // cars at the start
const int MAX_CARS = 12;
const int TOP_SCORES = 5;

// colours {red, green, blue}, each from 0 to 1
float cWhite[3] = { 1, 1, 1 },        cBlack[3] = { 0, 0, 0 };
float cGrey[3] = { 0.25, 0.25, 0.3 }, cLit[3] = { 1, 0.85, 0.45 };
float cSky[3] = { 0.65, 0.85, 1 },    cBackground[3] = { 0.07, 0.08, 0.14 };
float cPanel[3] = { 0.13, 0.15, 0.25 }, cYellow[3] = { 1, 0.82, 0 };
float cRed[3] = { 0.9, 0.1, 0.1 },    cGreen[3] = { 0.1, 0.8, 0.25 };
float cOrange[3] = { 1, 0.6, 0.1 },   cPink[3] = { 1, 0.3, 0.65 };
float cBrown[3] = { 0.6, 0.38, 0.15 }, cLeaf[3] = { 0.12, 0.55, 0.18 };
// colours for the other cars (not red or yellow)
float cBlue[3] = { 0.2, 0.45, 0.95 }, cViolet[3] = { 0.6, 0.3, 0.85 };
float cTeal[3] = { 0.1, 0.65, 0.6 },  cNavy[3] = { 0.12, 0.2, 0.55 };
// colours for the white screens (menu, name, leaderboard ...)
float cInk[3] = { 0.10, 0.12, 0.25 },     cButton[3] = { 0.92, 0.93, 0.97 };
float cGold[3] = { 0.85, 0.55, 0.0 },     cDarkRed[3] = { 0.80, 0.10, 0.10 };
float cDarkGreen[3] = { 0.05, 0.55, 0.20 }, cGreyText[3] = { 0.45, 0.45, 0.50 };
float *carPalette[4] = { cBlue, cViolet, cTeal, cNavy };

// directions: 0 = up, 1 = down, 2 = left, 3 = right
int dirRow[4] = { -1, 1, 0, 0 };       // change in row
int dirCol[4] = { 0, 0, -1, 1 };       // change in column

int screen = SCR_PLAY;                 // current screen
long tick = 0;                         // ticks since the game started
string playerName = "Player";
int **board = NULL;                    // 1 = road, 0 = building

int taxiRow = 0, taxiCol = 0;          // taxi starts at the top-left corner
int taxiColour = TAXI_YELLOW;
int taxiDelay = 3;                     // ticks to wait between moves (smaller = faster)
long lastMoveTick = 0;
int heldDirection = -1;                // arrow key that is held down, -1 = none
int score = 0;
bool hitAllowed = true;                // stops one crash from being counted again and again
string message = "";                   // message shown on the side panel

// obstacle i is at (obsRow[i], obsCol[i]), same idea for passengers
// these arrays are made with new when the game starts
int *obsRow = NULL, *obsCol = NULL, *obsIsTree = NULL;
int *pasRow = NULL, *pasCol = NULL;
bool carrying = false;                 // is a passenger in the taxi?
int destRow = 0, destCol = 0;          // green destination
int delivered = 0;
time_t startTime;
int timeLeft = GAME_SECONDS;
bool wonGame = false;
// car i is at (carRow[i], carCol[i]) and moves in direction carDir[i]
int *carRow = NULL, *carCol = NULL, *carDir = NULL, *carColour = NULL, *carNear = NULL;
int carCount = 0;
int carDelay = 14;                     // ticks between car moves (smaller = faster)
// leaderboard arrays (size 5)
string highNames[TOP_SCORES];
int highScores[TOP_SCORES];
int highCount = 0;                     // entries used so far (0 on first run)
bool madeLeaderboard = false;


// ---------- 2. helper functions ----------

int randomBelow(int n) {               // random number from 0 to n-1
    return rand() % n;
}

// steps between two cells (1 means they are next to each other)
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

int passengerAt(int r, int c) {        // returns passenger index at (r, c), or -1
    for (int i = 0; i < WAITING; i++) {
        if (pasRow[i] == r && pasCol[i] == c) return i;
    }
    return -1;
}

int carAt(int r, int c) {              // returns car index at (r, c), or -1
    for (int i = 0; i < carCount; i++) {
        if (carRow[i] == r && carCol[i] == c) return i;
    }
    return -1;
}

// a cell is free if it is a road with nothing on it
bool cellIsFree(int r, int c) {
    if (!isRoad(r, c) || obstacleAt(r, c) || passengerAt(r, c) != -1) return false;
    if (r == taxiRow && c == taxiCol) return false;
    if (carrying && r == destRow && c == destCol) return false;
    if (carAt(r, c) != -1) return false;
    return true;
}

// ---------- leaderboard (file handling) ----------
// names and scores are kept in two arrays and saved in highscores.txt

// bubble sort, highest score first. names are swapped along with scores.
// names and scores are pointers to the arrays, *(scores + j) is scores[j]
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

// reads highscores.txt, if it is missing (first run) the leaderboard stays empty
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

// writes the arrays to highscores.txt (overwrites the old file)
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

// adds the score if it is good enough, returns true if it made the list
bool addHighScore(string name, int newScore) {
    if (highCount < TOP_SCORES) {                       // list not full yet
        highNames[highCount] = name;
        highScores[highCount] = newScore;
        highCount++;
    }
    else if (newScore > highScores[highCount - 1]) {    // list is full, replace the lowest score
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


// ---------- 3. creating and deleting the game objects ----------

// reserves memory with new (freeGameMemory gives it back with delete)
void createGameMemory() {
    board = new int*[ROWS];            // array of row pointers
    for (int r = 0; r < ROWS; r++) {
        board[r] = new int[COLS];      // each row has COLS numbers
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

void freeGameMemory() {                // can be called more than once
    if (board != NULL) {
        for (int r = 0; r < ROWS; r++) {
            delete[] board[r];         // delete the rows first
        }
        delete[] board;                // then the array of rows
        board = NULL;
    }
    delete[] obsRow;
    delete[] obsCol;
    delete[] obsIsTree;
    delete[] pasRow;
    delete[] pasCol;
    obsRow = obsCol = obsIsTree = pasRow = pasCol = NULL;
    delete[] carRow;
    delete[] carCol;
    delete[] carDir;
    delete[] carColour;
    delete[] carNear;
    carRow = carCol = carDir = carColour = carNear = NULL;
}

// city made of 3x3 building blocks with 2 cell wide roads between them.
// row and column are looked at in groups of 5, the last 3 of each group are building
void buildBoard() {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (r % 5 >= 2 && c % 5 >= 2) board[r][c] = 0;   // building
            else board[r][c] = 1;                            // road
        }
    }
}

// puts obstacles on random roads. two obstacles never touch (even diagonally)
// so the road can't get blocked completely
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
            ok = isRoad(r, c) && (r + c > 4);          // must be a road and not near the taxi start
            for (int j = 0; j < i; j++) {
                if (abs(obsRow[j] - r) <= 1 && abs(obsCol[j] - c) <= 1) ok = false;
            }
        } while (!ok);                                 // keep trying until the place is ok
        obsRow[i] = r;
        obsCol[i] = c;
        if (i % 2 == 0) obsIsTree[i] = 1;              // alternate tree and box
        else obsIsTree[i] = 0;
    }
}

// puts passenger i on a random free cell, at least 4 cells from the taxi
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

// puts car i on a random free cell, at least 5 cells from the taxi
void spawnCar(int i) {
    int r, c;
    do {
        r = randomBelow(ROWS);
        c = randomBelow(COLS);
    } while (!cellIsFree(r, c) || distanceBetween(r, c, taxiRow, taxiCol) < 5);
    carRow[i] = r;
    carCol[i] = c;
    carDir[i] = randomBelow(4);
    carColour[i] = randomBelow(4);     // index into carPalette
    carNear[i] = 0;
}

void startNewGame() {
    freeGameMemory();                  // delete the old game if there is one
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
    if (taxiColour == TAXI_YELLOW) taxiDelay = 3;      // yellow taxi is faster
    else taxiDelay = 5;                                // than the red one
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

// called when the time is up
void finishGame() {
    wonGame = (score >= WIN_SCORE);
    madeLeaderboard = addHighScore(playerName, score);
    freeGameMemory();
    screen = SCR_OVER;
}


// ---------- 4. gameplay ----------

// takes points off for a crash. hitAllowed makes sure one crash is counted once,
// it becomes true again only when the taxi moves
void crash(int points, string text) {
    if (hitAllowed) {
        score = score - points;
        hitAllowed = false;
        message = text;
    }
}

// +1 when the taxi overtakes a car (comes right next to it).
// carNear[i] remembers the car was already counted, it resets when the taxi is 3+ cells away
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

// moves the taxi one cell if it can
void tryMoveTaxi(int dRow, int dCol) {
    if (tick - lastMoveTick < taxiDelay) return;       // speed limit
    int newRow = taxiRow + dRow;
    int newCol = taxiCol + dCol;
    if (!isRoad(newRow, newCol)) return;               // building or edge: can't go there
    lastMoveTick = tick;

    // penalties depend on the taxi colour
    int obstaclePenalty = 4;
    int carPenalty = 2;
    if (taxiColour == TAXI_RED) {
        obstaclePenalty = 2;
        carPenalty = 3;
    }

    if (obstacleAt(newRow, newCol)) {
        crash(obstaclePenalty, "Hit obstacle -" + Num2Str(obstaclePenalty));
        return;                                        // taxi stays where it is
    }
    if (carAt(newRow, newCol) != -1) {
        crash(carPenalty, "Hit a car -" + Num2Str(carPenalty));
        return;
    }
    if (passengerAt(newRow, newCol) != -1) {
        crash(5, "Hit a person -5");
        return;
    }
    taxiRow = newRow;                                  // nothing in the way so move
    taxiCol = newCol;
    hitAllowed = true;                                 // next crash will count
    checkOvertakes();
}

// picks the destination: a road cell, not an obstacle, not the pickup cell
// and at least 5 cells away from the taxi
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

// space bar: pick up or drop off
void pickUpOrDrop() {
    if (carrying) {
        if (taxiRow == destRow && taxiCol == destCol) {        // can only drop at the destination
            carrying = false;
            score = score + 10;
            delivered++;
            message = "Dropped off +10";
            if (delivered % 2 == 0) {                          // every 2 deliveries the game gets harder
                if (carCount < MAX_CARS) {
                    spawnCar(carCount);                        // one more car
                    carCount++;
                }
                if (carDelay > 4) carDelay = carDelay - 2;     // and the cars get faster
                message = "Level up! +10";
            }
        }
        else {
            message = "Not the destination!";
        }
        return;
    }
    for (int i = 0; i < WAITING; i++) {                        // look for a passenger next to the taxi
        if (distanceBetween(pasRow[i], pasCol[i], taxiRow, taxiCol) == 1) {
            chooseDestination(pasRow[i], pasCol[i]);
            carrying = true;
            spawnPassenger(i);                                 // new passenger so there are always 4
            message = "Passenger picked up";
            return;
        }
    }
    message = "No passenger nearby";
}

// gives a random direction the car can go in, -1 if it is stuck
int freeDirection(int r, int c) {
    int start = randomBelow(4);
    for (int k = 0; k < 4; k++) {
        int d = (start + k) % 4;
        if (cellIsFree(r + dirRow[d], c + dirCol[d])) return d;
    }
    return -1;
}

// moves one car. row, col and dir are pointers to the car's data in the arrays
// so *row = ... changes the real car
void moveOneCar(int *row, int *col, int *dir) {
    int newRow = *row + dirRow[*dir];
    int newCol = *col + dirCol[*dir];
    if (newRow == taxiRow && newCol == taxiCol) {
        int carPenalty = 2;
        if (taxiColour == TAXI_RED) carPenalty = 3;
        crash(carPenalty, "Car hit you");
    }
    // turn if blocked, and sometimes (1 in 8) turn anyway
    if (!cellIsFree(newRow, newCol) || randomBelow(8) == 0) {
        int d = freeDirection(*row, *col);
        if (d == -1) return;                           // stuck, wait
        *dir = d;
        newRow = *row + dirRow[d];
        newCol = *col + dirCol[d];
    }
    *row = newRow;
    *col = newCol;
}

void moveAllCars() {
    for (int i = 0; i < carCount; i++) {
        moveOneCar(&carRow[i], &carCol[i], &carDir[i]);    // &x is the address of x
    }
}


// ---------- 5. drawing  ----------

int cellX(int c) { return BOARD_X + c * CELL; }
int cellY(int r) { return BOARD_Y + (ROWS - 1 - r) * CELL; }

// roads are white, buildings are black with 4 small windows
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
                    float *windowColour = cGrey;
                    if ((r * 3 + c * 5 + w) % 4 == 0) windowColour = cLit;   // some windows are lit
                    DrawSquare(x + 5 + (w % 2) * 13, y + 5 + (w / 2) * 13, 7, windowColour);
                }
            }
        }
    }
}

// car = rectangle + window + 2 wheels (taxi also has a roof sign)
void drawCar(int x, int y, float *colour, bool isTaxi) {
    DrawRectangle(x + 2, y + 6, CELL - 4, 16, colour);
    DrawRectangle(x + 9, y + 10, 12, 8, cSky);
    DrawCircle(x + 8, y + 6, 4, cBlack);
    DrawCircle(x + CELL - 8, y + 6, 4, cBlack);
    if (isTaxi) DrawRectangle(x + 12, y + 21, 6, 4, cWhite);
}

// passenger = stick figure
void drawPassenger(int x, int y) {
    int cx = x + CELL / 2;
    DrawCircle(cx, y + 23, 3.5, cPink);                    // head
    DrawLine(cx, y + 19, cx, y + 11, 3, cPink);            // body
    DrawLine(cx - 5, y + 16, cx + 5, y + 16, 3, cPink);    // arms
    DrawLine(cx, y + 11, cx - 4, y + 4, 3, cPink);         // legs
    DrawLine(cx, y + 11, cx + 4, y + 4, 3, cPink);
}

// obstacle = tree or box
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

// draws everything standing on the board
void drawObjects() {
    if (carrying) {                                        // green destination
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

// side panel
void drawSidePanel() {
    int x = 668;
    DrawRectangle(650, BOARD_Y, 290, ROWS * CELL, cPanel);
    DrawString(x, 600, "Player: " + playerName, cWhite);
    if (taxiColour == TAXI_RED) DrawString(x, 565, "Taxi: Red", cRed);
    else DrawString(x, 565, "Taxi: Yellow", cYellow);
    DrawString(x, 515, "Score: " + Num2Str(score), cWhite);
    int seconds = timeLeft % 60;
    string secondsText = Num2Str(seconds);
    if (seconds < 10) secondsText = "0" + secondsText;     // 2:05 and not 2:5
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

// ---- text for the white screens ----
// DrawString from util.cpp has only one size, so here we use GLUT's stroke font,
// which can be scaled. size 0.3 is roughly 30 pixels tall, 0.7 is roughly 70.
void drawText(float x, float y, string text, float *colour, float size) {
    glColor3fv(colour);
    glLineWidth(2.5);
    for (int copy = 0; copy < 2; copy++) {          // drawn twice, 1 pixel apart, to make it bolder
        glPushMatrix();
        glTranslatef(x + copy, y, 0);
        glScalef(size, size, 1);
        for (unsigned int i = 0; i < text.length(); i++) {
            glutStrokeCharacter(GLUT_STROKE_ROMAN, text[i]);
        }
        glPopMatrix();
    }
    glLineWidth(1);
}

float textWidth(string text, float size) {
    return glutStrokeLength(GLUT_STROKE_ROMAN, (const unsigned char *)text.c_str()) * size;
}

// writes the text in the middle of the window
void drawCentered(float y, string text, float *colour, float size) {
    drawText(WINDOW_W / 2 - textWidth(text, size) / 2, y, text, colour, size);
}

// a light grey box with text inside, used for the menu options
void drawButton(int x, int y, int width, string text) {
    DrawRectangle(x, y, width, 56, cButton);
    drawText(x + 25, y + 15, text, cInk, 0.28);
}

void drawGameOverScreen() {
    drawCentered(540, "TIME IS UP!", cInk, 0.6);
    drawCentered(470, playerName + ", your score: " + Num2Str(score), cInk, 0.32);
    if (wonGame) drawCentered(320, "YOU WIN!", cDarkGreen, 0.9);
    else drawCentered(320, "YOU LOSE", cDarkRed, 0.9);
    if (madeLeaderboard) drawCentered(240, "You made the leaderboard!", cGold, 0.3);
    drawCentered(180, "Press Enter for the menu", cGreyText, 0.25);
}

void drawMenuScreen() {
    drawCentered(560, "RUSH HOUR", cInk, 0.85);

    // a small road with the two taxis
    DrawRectangle(0, 470, WINDOW_W, 50, cGrey);
    for (int x = 10; x < WINDOW_W; x += 60) {
        DrawRectangle(x, 493, 30, 4, cWhite);
    }
    drawCar(250, 478, cYellow, true);
    drawCar(680, 478, cRed, true);

    drawButton(280, 360, 400, "1   Play Game");
    drawButton(280, 280, 400, "2   Leaderboard");
    drawButton(280, 200, 400, "Esc   Quit");
    drawCentered(60, "Programming Fundamentals CS-07-A", cGreyText, 0.18);
}

void drawColourScreen() {
    drawCentered(560, "CHOOSE YOUR TAXI", cInk, 0.55);
    drawButton(220, 430, 520, "R   Red Taxi");
    drawButton(220, 350, 520, "Y   Yellow Taxi (faster)");
    drawButton(220, 270, 520, "A   Random Taxi");
    drawCar(775, 443, cRed, true);
    drawCar(775, 363, cYellow, true);
    drawCentered(150, "Press a key to choose", cGreyText, 0.22);
}

void drawNameScreen() {
    drawCentered(560, "ENTER YOUR NAME", cInk, 0.55);
    if (taxiColour == TAXI_RED) drawCentered(490, "Your taxi is RED", cDarkRed, 0.3);
    else drawCentered(490, "Your taxi is YELLOW", cGold, 0.3);

    // the box where the name appears
    DrawRectangle(280, 370, 400, 70, cInk);
    DrawRectangle(283, 373, 394, 64, cWhite);
    drawText(300, 390, playerName + "_", cInk, 0.38);

    drawCentered(290, "Press Enter to start", cGreyText, 0.25);
}

void drawLeaderboardScreen() {
    drawCentered(560, "TOP 5 SCORES", cInk, 0.6);
    if (highCount == 0) drawCentered(400, "No scores yet", cGreyText, 0.35);
    for (int i = 0; i < highCount; i++) {
        int y = 460 - i * 70;
        DrawRectangle(240, y, 480, 56, cButton);
        drawText(265, y + 15, Num2Str(i + 1) + ".", cGold, 0.3);
        drawText(325, y + 15, highNames[i], cInk, 0.3);
        string scoreText = Num2Str(highScores[i]);
        drawText(695 - textWidth(scoreText, 0.3), y + 15, scoreText, cInk, 0.3);   // right aligned
    }
    drawCentered(70, "Press any key to go back", cGreyText, 0.22);
}

// GLUT calls this whenever the window is redrawn
void GameDisplay() {
    if (screen == SCR_PLAY) {
        glClearColor(cBackground[0], cBackground[1], cBackground[2], 1.0);   // dark background while playing
    }
    else {
        glClearColor(1, 1, 1, 1);                                            // white for the other screens
    }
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

void SetCanvasSize(int width, int height) {            // so we can draw using pixels
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// arrow key -> direction number, -1 for other keys
int directionOfKey(int key) {
    if (key == GLUT_KEY_UP) return 0;
    if (key == GLUT_KEY_DOWN) return 1;
    if (key == GLUT_KEY_LEFT) return 2;
    if (key == GLUT_KEY_RIGHT) return 3;
    return -1;
}

void specialKeyDown(int key, int x, int y) {           // arrow key pressed
    int dir = directionOfKey(key);
    if (screen == SCR_PLAY && dir != -1) {
        heldDirection = dir;                           // timer keeps moving the taxi while held
        tryMoveTaxi(dirRow[dir], dirCol[dir]);         // and move now
    }
}

void specialKeyUp(int key, int x, int y) {             // arrow key released
    if (directionOfKey(key) == heldDirection) heldDirection = -1;
}

// normal keys: letters, space, enter, esc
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
        else return;                                   // wrong key, stay here
        playerName = "";
        screen = SCR_NAME;
    }
    else if (screen == SCR_NAME) {
        if (key == 13 && playerName.length() > 0) startNewGame();          // Enter
        else if ((key == 8 || key == 127) && playerName.length() > 0) {    // Backspace
            playerName.erase(playerName.length() - 1);
        }
        else if (playerName.length() < 10 && (isalnum(key) || key == '_')) {
            playerName += (char)key;                   // only letters, digits and _
        }
    }
    else if (screen == SCR_OVER && key == 13) {
        screen = SCR_MENU;
    }
}

// runs every 50 ms, this is the main game loop
void Timer(int unused) {
    if (screen == SCR_PLAY) {
        tick++;
        if (heldDirection != -1) {                     // keep moving while an arrow key is held
            tryMoveTaxi(dirRow[heldDirection], dirCol[heldDirection]);
        }
        timeLeft = GAME_SECONDS - (int)difftime(time(NULL), startTime);
        if (timeLeft <= 0) {
            timeLeft = 0;
            finishGame();
        }
        else if (tick % carDelay == 0) {
            moveAllCars();                             // cars move every carDelay ticks
        }
    }
    glutPostRedisplay();                               // redraw
    glutTimerFunc(TICK_MS, Timer, 0);                  // call again after 50 ms
}

int main(int argc, char* argv[]) {
    InitRandomizer();                                  // different random numbers each run
    loadHighScores(highNames, highScores, &highCount);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(40, 20);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutCreateWindow("Rush Hour");
    SetCanvasSize(WINDOW_W, WINDOW_H);

    glutDisplayFunc(GameDisplay);
    glutKeyboardFunc(normalKeyDown);
    glutIgnoreKeyRepeat(1);                            // repeating is done in Timer()
    glutSpecialFunc(specialKeyDown);
    glutSpecialUpFunc(specialKeyUp);
    glutTimerFunc(TICK_MS, Timer, 0);

    screen = SCR_MENU;                                 // game starts at the menu
    glutMainLoop();
    return 0;
}

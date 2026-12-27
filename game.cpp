// ============================================================ 
// Afnan
// ============================================================
//  game.cpp  –  Rush Hour Game (Smart Wall Turning & Fast Angry Big Enemy)
//  Features:
//    1. Bad Ice Cream style grid ice walls + extra small blocks + outer walls
//    2. Two small enemies have higher speed + smart left/right/up/down turning
//    3. Big enemy charges fast when angry, then calms for 5s to wander
//    4. Golden Food every 5th food (2x points: 15 * 2 = 30)
//    5. 3 Lives -> Game Over screen with Restart & Exit buttons
// ============================================================

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, DrawRoundRect, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for sqrt, fabs, cos, sin, etc.
#include <vector>    // for storing ice blocks

using namespace std;

// ============================================================
//  GLOBAL VARIABLES & GAME STATE
// ============================================================

const int WIN_W = 1020;
const int WIN_H = 840;
const int CAR_SIZE = 24;

// Arena playable area (inside the outer ice walls and below HUD)
const float ARENA_LEFT = 36.0f;
const float ARENA_RIGHT = WIN_W - 36.0f;
const float ARENA_BOTTOM = 36.0f;
const float ARENA_TOP = 732.0f;

// Ice block structure (Bad Ice Cream grid-style blocks + small blocks)
struct IceBlock {
    float x;
    float y;
    float size;
};

vector<IceBlock> iceWalls;
const float TILE = 48.0f;
const float SMALL_TILE = 24.0f;

// Player car position & velocity
float carX = 498.0f;
float carY = 370.0f;
float vx = 0.0f;
float vy = 0.0f;

// Car movement settings
const float ACCEL = 2.6f;
const float MAX_SPEED = 16.0f;
const float FRICTION = 0.88f;
const float BOUNCE_DAMP = 0.60f;

// Score, lives (strictly 3), food count, boost & game-over states
int score = 0;
const int WIN_SCORE = 150;
const int MAX_LIVES = 3;
int lives = MAX_LIVES;
int foodsEaten = 0;
const int BASE_FOOD_POINTS = 15;
int boostCooldown = 0;
int catchCooldown = 0;
bool isGameOver = false;
bool isGameWon = false;

// End-screen buttons (in OpenGL bottom-left coordinates)
const int BTN_W = 180;
const int BTN_H = 52;
const int RESTART_BTN_X = WIN_W / 2 - 200;
const int EXIT_BTN_X = WIN_W / 2 + 20;
const int BTN_Y = 275;

// Food pickup (normal or golden every 5th food)
float pickupX = 680.0f;
float pickupY = 520.0f;
const int PICKUP_RADIUS = 14;
bool isGoldenFood = false;

// Two small chasing enemies (increased speed + turn memory)
float enemy1X = 120.0f;
float enemy1Y = 120.0f;
float enemy1TurnX = 0.0f;
float enemy1TurnY = 0.0f;
int enemy1TurnTicks = 0;

float enemy2X = 860.0f;
float enemy2Y = 620.0f;
float enemy2TurnX = 0.0f;
float enemy2TurnY = 0.0f;
int enemy2TurnTicks = 0;

const float ENEMY_SPEED = 6.4f;
const int ENEMY_SIZE = 32;

// Third larger enemy with 5-second calm/wander cycle & fast angry chase
float bigEnemyX = 500.0f;
float bigEnemyY = 610.0f;
float bigTurnX = 0.0f;
float bigTurnY = 0.0f;
int bigTurnTicks = 0;

const int BIG_ENEMY_SIZE = 48;
const float BIG_CALM_SPEED = 2.5f;
const float BIG_RAGE_SPEED = 11.5f;
float bigWanderAngle = 0.7f;
bool isBigEnemyRaging = true;
int bigModeStartMs = 0;
const int BIG_CALM_DURATION_MS = 5000;
const int BIG_RAGE_DURATION_MS = 6000;

// Forward declarations
void spawnPickup();
void spawnAllEnemies();

//    Ursham
// ============================================================
//  SETUP FUNCTIONS
// ============================================================

void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void addIceRow(float startX, float startY, int count, float blockSize = TILE) {
    for (int i = 0; i < count; i++) {
        iceWalls.push_back({startX + i * blockSize, startY, blockSize});
    }
}

void addIceCol(float startX, float startY, int count, float blockSize = TILE) {
    for (int i = 0; i < count; i++) {
        iceWalls.push_back({startX, startY + i * blockSize, blockSize});
    }
}

void addSmallBlock(float x, float y) {
    iceWalls.push_back({x, y, SMALL_TILE});
}

void initIceWalls() {
    iceWalls.clear();

    // Original ice walls
    addIceRow(132.0f, 560.0f, 4);
    addIceCol(132.0f, 464.0f, 2);

    addIceRow(696.0f, 560.0f, 4);
    addIceCol(840.0f, 464.0f, 2);

    addIceRow(132.0f, 160.0f, 4);
    addIceCol(132.0f, 208.0f, 2);

    addIceRow(696.0f, 160.0f, 4);
    addIceCol(840.0f, 208.0f, 2);

    addIceRow(414.0f, 512.0f, 4);
    addIceRow(414.0f, 208.0f, 4);

    addIceCol(324.0f, 312.0f, 3);
    addIceCol(648.0f, 312.0f, 3);

    // Extra walls for tighter lanes
    addIceRow(252.0f, 640.0f, 2);
    addIceRow(672.0f, 640.0f, 2);
    addIceRow(252.0f, 92.0f, 2);
    addIceRow(672.0f, 92.0f, 2);

    addIceCol(68.0f, 336.0f, 2);
    addIceCol(904.0f, 336.0f, 2);

    // Extra small ice blocks scattered in open pockets
    addSmallBlock(228.0f, 420.0f);
    addSmallBlock(768.0f, 420.0f);
    addSmallBlock(228.0f, 288.0f);
    addSmallBlock(768.0f, 288.0f);
    addSmallBlock(498.0f, 636.0f);
    addSmallBlock(498.0f, 112.0f);
    addSmallBlock(396.0f, 384.0f);
    addSmallBlock(600.0f, 384.0f);
}

//   Afnan
bool rectsOverlap(float ax, float ay, float aw, float ah,
                  float bx, float by, float bw, float bh) {
    return (ax < bx + bw) && (ax + aw > bx) &&
           (ay < by + bh) && (ay + ah > by);
}

bool pointInRect(float px, float py, float rx, float ry, float rw, float rh) {
    return (px >= rx) && (px <= rx + rw) && (py >= ry) && (py <= ry + rh);
}

bool isNearAnyIceBlock(float px, float py, float margin) {
    for (size_t i = 0; i < iceWalls.size(); i++) {
        const IceBlock &b = iceWalls[i];
        if (px > b.x - margin && px < b.x + b.size + margin &&
            py > b.y - margin && py < b.y + b.size + margin) {
            return true;
        }
    }
    return false;
}

bool isOnAnyIceBlock(float x, float y, int size) {
    for (size_t i = 0; i < iceWalls.size(); i++) {
        const IceBlock &b = iceWalls[i];
        if (rectsOverlap(x, y, size, size, b.x, b.y, b.size, b.size)) {
            return true;
        }
    }
    return false;
}

void spawnPickup() {
    isGoldenFood = (((foodsEaten + 1) % 5) == 0);

    for (int tries = 0; tries < 60; tries++) {
        float x = ARENA_LEFT + 45.0f + (rand() % (int)(ARENA_RIGHT - ARENA_LEFT - 90));
        float y = ARENA_BOTTOM + 45.0f + (rand() % (int)(ARENA_TOP - ARENA_BOTTOM - 90));
        if (!isNearAnyIceBlock(x, y, PICKUP_RADIUS + 8.0f)) {
            pickupX = x;
            pickupY = y;
            return;
        }
    }

    pickupX = 510.0f;
    pickupY = 380.0f;
}

void spawnSingleEnemy(float &ex, float &ey, int size, bool checkOther, float otherX, float otherY) {
    for (int tries = 0; tries < 70; tries++) {
        float x = ARENA_LEFT + 30.0f + (rand() % (int)(ARENA_RIGHT - ARENA_LEFT - size - 60));
        float y = ARENA_BOTTOM + 30.0f + (rand() % (int)(ARENA_TOP - ARENA_BOTTOM - size - 60));

        float dx = x - carX;
        float dy = y - carY;
        float distToPlayer = sqrt(dx * dx + dy * dy);

        bool farFromOther = true;
        if (checkOther) {
            float odx = x - otherX;
            float ody = y - otherY;
            if (sqrt(odx * odx + ody * ody) < 190.0f) {
                farFromOther = false;
            }
        }

        if (distToPlayer > 240.0f && farFromOther && !isOnAnyIceBlock(x, y, size)) {
            ex = x;
            ey = y;
            return;
        }
    }

    ex = checkOther ? 860.0f : 70.0f;
    ey = 70.0f;
}

void spawnAllEnemies() {
    spawnSingleEnemy(enemy1X, enemy1Y, ENEMY_SIZE, false, 0.0f, 0.0f);
    spawnSingleEnemy(enemy2X, enemy2Y, ENEMY_SIZE, true, enemy1X, enemy1Y);
    spawnSingleEnemy(bigEnemyX, bigEnemyY, BIG_ENEMY_SIZE, true, enemy1X, enemy1Y);

    enemy1TurnTicks = 0;
    enemy2TurnTicks = 0;
    bigTurnTicks = 0;

    isBigEnemyRaging = true;
    bigModeStartMs = glutGet(GLUT_ELAPSED_TIME);
}

void restartGame() {
    score = 0;
    lives = MAX_LIVES;
    foodsEaten = 0;
    boostCooldown = 0;
    catchCooldown = 0;
    isGameOver = false;
    isGameWon = false;

    carX = 498.0f;
    carY = 370.0f;
    vx = 0.0f;
    vy = 0.0f;

    spawnPickup();
    spawnAllEnemies();
    cout << "Game restarted!" << endl;
}

//   Ursham
// ============================================================
//  SOLID ICE WALL & SMART TURN MOVEMENT LOGIC
// ============================================================

void resolveIceWallCollisions(float &x, float &y, float &velX, float &velY,
                              int size, bool bounce) {
    for (size_t i = 0; i < iceWalls.size(); i++) {
        const IceBlock &b = iceWalls[i];
        if (!rectsOverlap(x, y, size, size, b.x, b.y, b.size, b.size)) {
            continue;
        }

        float overlapLeft   = (x + size) - b.x;
        float overlapRight  = (b.x + b.size) - x;
        float overlapBottom = (y + size) - b.y;
        float overlapTop    = (b.y + b.size) - y;

        float minX = (overlapLeft < overlapRight) ? overlapLeft : overlapRight;
        float minY = (overlapBottom < overlapTop) ? overlapBottom : overlapTop;

        if (minX < minY) {
            if (overlapLeft < overlapRight) {
                x = b.x - size;
            } else {
                x = b.x + b.size;
            }
            if (bounce) velX = -velX * BOUNCE_DAMP;
            else velX = 0.0f;
        } else {
            if (overlapBottom < overlapTop) {
                y = b.y - size;
            } else {
                y = b.y + b.size;
            }
            if (bounce) velY = -velY * BOUNCE_DAMP;
            else velY = 0.0f;
        }
    }
}

void clampToArena(float &x, float &y, int size, bool &hitBorder) {
    hitBorder = false;
    if (x < ARENA_LEFT) {
        x = ARENA_LEFT;
        hitBorder = true;
    } else if (x > ARENA_RIGHT - size) {
        x = ARENA_RIGHT - size;
        hitBorder = true;
    }

    if (y < ARENA_BOTTOM) {
        y = ARENA_BOTTOM;
        hitBorder = true;
    } else if (y > ARENA_TOP - size) {
        y = ARENA_TOP - size;
        hitBorder = true;
    }
}

void moveEnemySmartTurn(float &ex, float &ey, int size, float speed,
                          float targetX, float targetY,
                          float &turnX, float &turnY, int &turnTicks) {
    float dx = targetX - ex;
    float dy = targetY - ey;
    float dist = sqrt(dx * dx + dy * dy);
    if (dist < 0.5f) {
        return;
    }

    float dirX = dx / dist;
    float dirY = dy / dist;
    float dummyVx = 0.0f;
    float dummyVy = 0.0f;

    if (turnTicks > 0) {
        float beforeX = ex;
        float beforeY = ey;

        ex += turnX * speed;
        resolveIceWallCollisions(ex, ey, dummyVx, dummyVy, size, false);

        ey += turnY * speed;
        resolveIceWallCollisions(ex, ey, dummyVx, dummyVy, size, false);

        bool hitBorder = false;
        clampToArena(ex, ey, size, hitBorder);

        turnTicks--;

        if (hitBorder || (fabs(ex - beforeX) < 0.25f && fabs(ey - beforeY) < 0.25f)) {
            turnX = -turnX;
            turnY = -turnY;
            turnTicks = 8;
        }
        return;
    }

    float startX = ex;
    float startY = ey;

    ex += dirX * speed;
    resolveIceWallCollisions(ex, ey, dummyVx, dummyVy, size, false);

    ey += dirY * speed;
    resolveIceWallCollisions(ex, ey, dummyVx, dummyVy, size, false);

    bool hitBorder = false;
    clampToArena(ex, ey, size, hitBorder);

    float movedDist = sqrt((ex - startX) * (ex - startX) + (ey - startY) * (ey - startY));

    if (hitBorder || movedDist < speed * 0.45f) {
        if (fabs(dirX) >= fabs(dirY)) {
            turnX = 0.0f;
            turnY = (dy >= 0.0f) ? 1.0f : -1.0f;
        } else {
            turnX = (dx >= 0.0f) ? 1.0f : -1.0f;
            turnY = 0.0f;
        }

        float testX = ex + turnX * speed;
        float testY = ey + turnY * speed;
        float tvx = 0.0f, tvy = 0.0f;
        resolveIceWallCollisions(testX, testY, tvx, tvy, size, false);
        if (fabs(testX - ex) < 0.2f && fabs(testY - ey) < 0.2f) {
            turnX = -turnX;
            turnY = -turnY;
        }

        turnTicks = 8;
    }
}

void updateBigEnemy() {
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    int elapsedMs = nowMs - bigModeStartMs;

    if (isBigEnemyRaging && elapsedMs >= BIG_RAGE_DURATION_MS) {
        isBigEnemyRaging = false;
        bigModeStartMs = nowMs;
        bigTurnTicks = 0;
        bigWanderAngle = (float)(rand() % 628) / 100.0f;
    } else if (!isBigEnemyRaging && elapsedMs >= BIG_CALM_DURATION_MS) {
        isBigEnemyRaging = true;
        bigModeStartMs = nowMs;
        bigTurnTicks = 0;
    }

    if (isBigEnemyRaging) {
        float targetX = carX + CAR_SIZE * 0.5f - BIG_ENEMY_SIZE * 0.5f;
        float targetY = carY + CAR_SIZE * 0.5f - BIG_ENEMY_SIZE * 0.5f;
        moveEnemySmartTurn(bigEnemyX, bigEnemyY, BIG_ENEMY_SIZE, BIG_RAGE_SPEED,
                           targetX, targetY, bigTurnX, bigTurnY, bigTurnTicks);
    } else {
        if (rand() % 12 == 0) {
            bigWanderAngle += ((rand() % 90) - 45) * 0.01745f;
        }

        float prevX = bigEnemyX;
        float prevY = bigEnemyY;
        float dummyVx = 0.0f;
        float dummyVy = 0.0f;

        bigEnemyX += cos(bigWanderAngle) * BIG_CALM_SPEED;
        resolveIceWallCollisions(bigEnemyX, bigEnemyY, dummyVx, dummyVy, BIG_ENEMY_SIZE, false);

        bigEnemyY += sin(bigWanderAngle) * BIG_CALM_SPEED;
        resolveIceWallCollisions(bigEnemyX, bigEnemyY, dummyVx, dummyVy, BIG_ENEMY_SIZE, false);

        bool hitBorder = false;
        clampToArena(bigEnemyX, bigEnemyY, BIG_ENEMY_SIZE, hitBorder);

        if (hitBorder || (fabs(bigEnemyX - prevX) < 0.1f && fabs(bigEnemyY - prevY) < 0.1f)) {
            bigWanderAngle += 1.57f;
        }
    }
}

void triggerBoost() {
    if (isGameOver || isGameWon || boostCooldown > 0) {
        return;
    }

    float speed = sqrt(vx * vx + vy * vy);
    if (speed > 0.1f) {
        vx = (vx / speed) * MAX_SPEED * 1.45f;
        vy = (vy / speed) * MAX_SPEED * 1.45f;
    } else {
        vx = MAX_SPEED * 1.2f;
    }

    score += 2;
    boostCooldown = 25;
}

void applyPhysics() {
    if (isGameOver || isGameWon) {
        return;
    }

    if (boostCooldown > 0) boostCooldown--;
    if (catchCooldown > 0) catchCooldown--;

    carX += vx;
    carY += vy;
    vx *= FRICTION;
    vy *= FRICTION;

    if (fabs(vx) < 0.05f) vx = 0.0f;
    if (fabs(vy) < 0.05f) vy = 0.0f;

    float speed = sqrt(vx * vx + vy * vy);
    if (speed > MAX_SPEED) {
        vx = (vx / speed) * MAX_SPEED;
        vy = (vy / speed) * MAX_SPEED;
    }

    bool playerBorder = false;
    clampToArena(carX, carY, CAR_SIZE, playerBorder);
    if (playerBorder) {
        vx = -vx * BOUNCE_DAMP;
        vy = -vy * BOUNCE_DAMP;
    }

    resolveIceWallCollisions(carX, carY, vx, vy, CAR_SIZE, true);

    float targetX = carX + CAR_SIZE * 0.5f - ENEMY_SIZE * 0.5f;
    float targetY = carY + CAR_SIZE * 0.5f - ENEMY_SIZE * 0.5f;

    moveEnemySmartTurn(enemy1X, enemy1Y, ENEMY_SIZE, ENEMY_SPEED,
                       targetX, targetY, enemy1TurnX, enemy1TurnY, enemy1TurnTicks);
    moveEnemySmartTurn(enemy2X, enemy2Y, ENEMY_SIZE, ENEMY_SPEED,
                       targetX, targetY, enemy2TurnX, enemy2TurnY, enemy2TurnTicks);
    updateBigEnemy();
}

void handleEnemyCatch() {
    lives--;
    if (lives <= 0) {
        lives = 0;
        isGameOver = true;
        vx = 0.0f;
        vy = 0.0f;
        cout << "GAME OVER! All 3 lives lost. Final Score: " << score << endl;
    } else {
        catchCooldown = 12;
        spawnAllEnemies();
        cout << "Caught! Lives remaining: " << lives << " / " << MAX_LIVES << endl;
    }
}

void checkCollisions() {
    if (isGameOver || isGameWon) {
        return;
    }

    float carCenterX = carX + CAR_SIZE * 0.5f;
    float carCenterY = carY + CAR_SIZE * 0.5f;

    float pdx = carCenterX - pickupX;
    float pdy = carCenterY - pickupY;
    float pDist = sqrt(pdx * pdx + pdy * pdy);

    if (pDist < (CAR_SIZE * 0.5f + PICKUP_RADIUS)) {
        foodsEaten++;
        int points = isGoldenFood ? (BASE_FOOD_POINTS * 2) : BASE_FOOD_POINTS;
        score += points;

        cout << (isGoldenFood ? "GOLDEN FOOD (2x)! " : "Food eaten! ")
             << "Foods: " << foodsEaten
             << " | +" << points << " pts"
             << " | Score: " << score << endl;

        spawnPickup();
    }

    if (score >= WIN_SCORE) {
        isGameWon = true;
        vx = 0.0f;
        vy = 0.0f;
        cout << "YOU WIN! Final Score: " << score << endl;
        return;
    }

    if (catchCooldown == 0) {
        bool hitEnemy1 = rectsOverlap(carX, carY, CAR_SIZE, CAR_SIZE,
                                       enemy1X, enemy1Y, ENEMY_SIZE, ENEMY_SIZE);
        bool hitEnemy2 = rectsOverlap(carX, carY, CAR_SIZE, CAR_SIZE,
                                       enemy2X, enemy2Y, ENEMY_SIZE, ENEMY_SIZE);
        bool hitBigEnemy = isBigEnemyRaging &&
                           rectsOverlap(carX, carY, CAR_SIZE, CAR_SIZE,
                                        bigEnemyX, bigEnemyY, BIG_ENEMY_SIZE, BIG_ENEMY_SIZE);

        if (hitEnemy1 || hitEnemy2 || hitBigEnemy) {
            handleEnemyCatch();
        }
    }
}

//   Afnan
// ============================================================
//  DRAWING FUNCTIONS
// ============================================================

void drawSingleIceCube(int x, int y, int s) {
    DrawRoundRect(x, y, s, s, colors[DEEP_SKY_BLUE], 6);
    DrawRoundRect(x + 2, y + 2, s - 4, s - 4, colors[LIGHT_CYAN], 4);
    if (s >= 32) {
        DrawLine(x + 7, y + s - 8, x + s - 10, y + s - 8, 3, colors[WHITE]);
        DrawLine(x + 7, y + 10, x + 7, y + s - 8, 3, colors[WHITE]);
        DrawLine(x + 12, y + s - 14, x + s - 16, y + 16, 2, colors[WHITE]);
    } else {
        DrawLine(x + 4, y + s - 5, x + s - 5, y + s - 5, 2, colors[WHITE]);
    }
}

void drawOuterBoundaryWalls() {
    int thick = 26;
    DrawRoundRect(4, 4, thick, (int)ARENA_TOP + 12, colors[DEEP_SKY_BLUE], 4);
    DrawRoundRect(WIN_W - thick - 4, 4, thick, (int)ARENA_TOP + 12, colors[DEEP_SKY_BLUE], 4);
    DrawRoundRect(4, 4, WIN_W - 8, thick, colors[DEEP_SKY_BLUE], 4);
    DrawRoundRect(4, (int)ARENA_TOP, WIN_W - 8, 18, colors[DEEP_SKY_BLUE], 4);
}

void drawIceWalls() {
    for (size_t i = 0; i < iceWalls.size(); i++) {
        const IceBlock &b = iceWalls[i];
        drawSingleIceCube((int)b.x, (int)b.y, (int)b.size);
    }
}

void drawCar() {
    DrawRoundRect((int)carX, (int)carY, CAR_SIZE, CAR_SIZE, colors[GOLD], 6);
    DrawSquare((int)carX + 6, (int)carY + 6, CAR_SIZE - 12, colors[YELLOW]);
}

void drawPickup() {
    if (isGoldenFood) {
        DrawCircle((int)pickupX, (int)pickupY, PICKUP_RADIUS + 3, colors[GOLD]);
        DrawCircle((int)pickupX, (int)pickupY, PICKUP_RADIUS, colors[YELLOW]);
        DrawCircle((int)pickupX, (int)pickupY, PICKUP_RADIUS / 2, colors[WHITE]);
    } else {
        DrawCircle((int)pickupX, (int)pickupY, PICKUP_RADIUS, colors[SPRING_GREEN]);
        DrawCircle((int)pickupX, (int)pickupY, PICKUP_RADIUS / 2, colors[WHITE]);
    }
}

void drawSingleEnemy(float ex, float ey, int size) {
    DrawRoundRect((int)ex, (int)ey, size, size, colors[SALMON], 7);
    DrawLine((int)ex + 6, (int)ey + 6,
             (int)ex + size - 6, (int)ey + size - 6,
             3, colors[WHITE]);
    DrawLine((int)ex + size - 6, (int)ey + 6,
             (int)ex + 6, (int)ey + size - 6,
             3, colors[WHITE]);
}

void drawBigEnemy() {
    int x = (int)bigEnemyX;
    int y = (int)bigEnemyY;
    int s = BIG_ENEMY_SIZE;

    int bodyColor = isBigEnemyRaging ? CRIMSON : TEAL;
    DrawRoundRect(x, y, s, s, colors[bodyColor], 9);
    DrawSquare(x + 10, y + 10, s - 20, colors[WHITE]);
    DrawCircle(x + s / 2, y + s / 2, 5, colors[BLACK]);
}

void drawEnemies() {
    drawSingleEnemy(enemy1X, enemy1Y, ENEMY_SIZE);
    drawSingleEnemy(enemy2X, enemy2Y, ENEMY_SIZE);
    drawBigEnemy();
}

void drawHud() {
    DrawString(40, 795, "SCORE: " + Num2Str(score) + "/" + Num2Str(WIN_SCORE), colors[GOLD]);
    DrawString(235, 795, "LIVES: " + Num2Str(lives) + "/" + Num2Str(MAX_LIVES), colors[SPRING_GREEN]);
    DrawString(375, 795, "FOODS: " + Num2Str(foodsEaten), colors[YELLOW]);
    DrawString(505, 795, (boostCooldown == 0 ? "BOOST: READY [B/SPACE]" : "BOOST CD: " + Num2Str(boostCooldown)),
               (boostCooldown == 0 ? colors[SPRING_GREEN] : colors[SALMON]));
    DrawString(745, 795, (isBigEnemyRaging ? "BIG ENEMY: ANGRY FAST" : "BIG ENEMY: CALM (5s)"),
               (isBigEnemyRaging ? colors[SALMON] : colors[LIGHT_CYAN]));

    DrawString(40, 762, "3 Lives Only | Faster Small Enemies | Extra Ice Blocks | Reach " + Num2Str(WIN_SCORE) + " to WIN",
               colors[LIGHT_GRAY]);
}

void drawEndScreen(const string &titleText, int titleColor) {
    int panelW = 540;
    int panelH = 320;
    int panelX = (WIN_W - panelW) / 2;
    int panelY = 225;

    DrawRoundRect(panelX, panelY, panelW, panelH, colors[DARK_SLATE_GRAY], 14);
    DrawRoundRect(panelX + 6, panelY + 6, panelW - 12, panelH - 12, colors[SLATE_GRAY], 12);

    DrawString(WIN_W / 2 - 85, panelY + 260, titleText, colors[titleColor]);
    DrawString(WIN_W / 2 - 125, panelY + 205, "FINAL SCORE: " + Num2Str(score), colors[GOLD]);
    DrawString(WIN_W / 2 - 125, panelY + 165, "FOODS EATEN: " + Num2Str(foodsEaten), colors[YELLOW]);

    DrawRoundRect(RESTART_BTN_X, BTN_Y, BTN_W, BTN_H, colors[SPRING_GREEN], 10);
    DrawString(RESTART_BTN_X + 38, BTN_Y + 20, "RESTART [R]", colors[BLACK]);

    DrawRoundRect(EXIT_BTN_X, BTN_Y, BTN_W, BTN_H, colors[SALMON], 10);
    DrawString(EXIT_BTN_X + 42, BTN_Y + 20, "EXIT [ESC]", colors[WHITE]);
}

void GameDisplay() {
    glClearColor(0.06f, 0.11f, 0.19f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    drawOuterBoundaryWalls();
    drawIceWalls();
    drawPickup();
    drawEnemies();
    drawCar();
    drawHud();

    if (isGameWon) {
        drawEndScreen("YOU WIN!", SPRING_GREEN);
    } else if (isGameOver) {
        drawEndScreen("GAME OVER", SALMON);
    }

    glutSwapBuffers();
}

//   Ursham
// ============================================================
//  INPUT & TIMER CALLBACKS
// ============================================================

void NonPrintableKeys(int key, int x, int y) {
    if (isGameOver || isGameWon) {
        return;
    }

    if (key == GLUT_KEY_LEFT) vx -= ACCEL;
    else if (key == GLUT_KEY_RIGHT) vx += ACCEL;
    else if (key == GLUT_KEY_UP) vy += ACCEL;
    else if (key == GLUT_KEY_DOWN) vy -= ACCEL;

    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y) {
    if (key == 27) {
        exit(0);
    }

    if (key == 'r' || key == 'R') {
        restartGame();
        glutPostRedisplay();
        return;
    }

    if (!isGameOver && !isGameWon && (key == 'b' || key == 'B' || key == ' ')) {
        triggerBoost();
    }

    glutPostRedisplay();
}

void Timer(int unused) {
    applyPhysics();
    checkCollisions();

    glutTimerFunc(100, Timer, 0);
    glutPostRedisplay();
}

void MouseMoved(int x, int y) {
    glutPostRedisplay();
}

void MousePressedAndMoved(int x, int y) {
    glutPostRedisplay();
}

void MouseClicked(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float glX = (float)x;
        float glY = (float)(WIN_H - y);

        if (isGameOver || isGameWon) {
            if (pointInRect(glX, glY, RESTART_BTN_X, BTN_Y, BTN_W, BTN_H)) {
                restartGame();
            } else if (pointInRect(glX, glY, EXIT_BTN_X, BTN_Y, BTN_W, BTN_H)) {
                exit(0);
            }
        } else {
            pickupX = glX;
            pickupY = glY;
        }
    } else if (!isGameOver && !isGameWon && button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        triggerBoost();
    }

    glutPostRedisplay();
}

// ============================================================
//  MAIN ENTRY POINT
// ============================================================
int main(int argc, char* argv[]) {
    InitRandomizer();
    initIceWalls();
    spawnPickup();
    spawnAllEnemies();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("Rush Hour Overdrive - Bad Ice Cream Walls");
    SetCanvasSize(WIN_W, WIN_H);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);
    glutTimerFunc(100, Timer, 0);

    glutMainLoop();

    return 0;
}
// ============================================================
//  game.cpp  –  Rush Hour Game (Overhauled Physics & Arcade Mode)
//  Department of Computing
//
//  HOW TO BUILD AND RUN:
//    1. bash install-libraries.sh   (only needed once)
//    2. make
//    3. ./game
// ============================================================

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.

using namespace std;

// ============================================================
//  GLOBAL VARIABLES & GAME STATE
// ============================================================

const int WIN_W = 1020;
const int WIN_H = 840;
const int CAR_SIZE = 24;

// Player car position & velocity physics
float carX = 400.0f;
float carY = 400.0f;
float vx = 0.0f;
float vy = 0.0f;

// Physics tuning parameters
const float ACCEL = 2.4f;        // thrust added per input tick
const float MAX_SPEED = 16.0f;   // speed cap
const float FRICTION = 0.88f;    // velocity damping when coasting
const float BOUNCE_DAMP = 0.65f; // energy retained on wall bounce

// Score & gameplay state
int score = 0;
int lives = 3;
int boostCooldown = 0;           // ticks remaining before next boost

// Collectible pickup orb
float pickupX = 680.0f;
float pickupY = 520.0f;
const int PICKUP_RADIUS = 14;

// Moving hazard block
float hazardX = 550.0f;
float hazardY = 260.0f;
float hazardVx = 4.5f;
float hazardVy = 3.0f;
const int HAZARD_SIZE = 34;

// ============================================================
//  SetCanvasSize
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ============================================================
//  NEW FUNCTIONS: Spawning, Physics, Collisions & Boost
// ============================================================

void spawnPickup() {
    pickupX = 90 + (rand() % (WIN_W - 180));
    pickupY = 90 + (rand() % (WIN_H - 220));
}

void spawnHazard() {
    hazardX = 120 + (rand() % (WIN_W - 240));
    hazardY = 120 + (rand() % (WIN_H - 260));
    hazardVx = ((rand() % 2 == 0) ? 1 : -1) * (3.5f + (rand() % 4));
    hazardVy = ((rand() % 2 == 0) ? 1 : -1) * (2.5f + (rand() % 4));
}

void triggerBoost() {
    if (boostCooldown > 0) {
        return;
    }

    float speed = sqrt(vx * vx + vy * vy);
    if (speed > 0.1f) {
        vx = (vx / speed) * MAX_SPEED * 1.45f;
        vy = (vy / speed) * MAX_SPEED * 1.45f;
    } else {
        vx = MAX_SPEED * 1.2f;
    }

    // Knock back nearby hazard slightly
    float dx = hazardX - carX;
    float dy = hazardY - carY;
    float dist = sqrt(dx * dx + dy * dy);
    if (dist > 1.0f && dist < 240.0f) {
        hazardVx += (dx / dist) * 6.0f;
        hazardVy += (dy / dist) * 6.0f;
    }

    score += 2; // small bonus for skilled boost
    boostCooldown = 25; // 2.5 seconds at 100ms timer
    cout << "BOOST ACTIVATED! Score: " << score << endl;
}

void applyCarPhysics() {
    if (boostCooldown > 0) {
        boostCooldown--;
    }

    // Apply velocity and friction
    carX += vx;
    carY += vy;
    vx *= FRICTION;
    vy *= FRICTION;

    if (fabs(vx) < 0.05f) vx = 0.0f;
    if (fabs(vy) < 0.05f) vy = 0.0f;

    // Clamp max speed
    float speed = sqrt(vx * vx + vy * vy);
    if (speed > MAX_SPEED) {
        vx = (vx / speed) * MAX_SPEED;
        vy = (vy / speed) * MAX_SPEED;
    }

    // Left / Right wall bounce
    if (carX < 20.0f) {
        carX = 20.0f;
        vx = -vx * BOUNCE_DAMP;
    } else if (carX > WIN_W - CAR_SIZE - 20.0f) {
        carX = WIN_W - CAR_SIZE - 20.0f;
        vx = -vx * BOUNCE_DAMP;
    }

    // Bottom / Top wall bounce
    if (carY < 20.0f) {
        carY = 20.0f;
        vy = -vy * BOUNCE_DAMP;
    } else if (carY > WIN_H - CAR_SIZE - 90.0f) {
        carY = WIN_H - CAR_SIZE - 90.0f;
        vy = -vy * BOUNCE_DAMP;
    }

    // Move hazard & bounce off walls
    hazardX += hazardVx;
    hazardY += hazardVy;

    if (hazardX < 30.0f || hazardX > WIN_W - HAZARD_SIZE - 30.0f) {
        hazardVx = -hazardVx;
    }
    if (hazardY < 30.0f || hazardY > WIN_H - HAZARD_SIZE - 100.0f) {
        hazardVy = -hazardVy;
    }
}

void checkCollisions() {
    float carCenterX = carX + CAR_SIZE * 0.5f;
    float carCenterY = carY + CAR_SIZE * 0.5f;

    // 1. Pickup collision (+15 points)
    float pdx = carCenterX - pickupX;
    float pdy = carCenterY - pickupY;
    float pDist = sqrt(pdx * pdx + pdy * pdy);
    if (pDist < (CAR_SIZE * 0.5f + PICKUP_RADIUS)) {
        score += 15;
        cout << "Picked up orb! +15 points | Score = " << score << endl;
        spawnPickup();
    }

    // 2. Hazard collision (-10 points + impulse bounce)
    bool overlapX = (carX < hazardX + HAZARD_SIZE) && (carX + CAR_SIZE > hazardX);
    bool overlapY = (carY < hazardY + HAZARD_SIZE) && (carY + CAR_SIZE > hazardY);

    if (overlapX && overlapY) {
        score -= 10;
        if (score < 0) score = 0;

        float hCenterX = hazardX + HAZARD_SIZE * 0.5f;
        float hCenterY = hazardY + HAZARD_SIZE * 0.5f;
        float pushX = carCenterX - hCenterX;
        float pushY = carCenterY - hCenterY;
        float len = sqrt(pushX * pushX + pushY * pushY);
        if (len < 0.01f) len = 1.0f;

        vx = (pushX / len) * 11.0f;
        vy = (pushY / len) * 11.0f;

        // Reposition hazard so car doesn't get stuck inside it
        spawnHazard();
        cout << "Hit hazard! -10 points | Score = " << score << endl;
    }
}

// ============================================================
//  DRAWING FUNCTIONS (New Color Scheme)
// ============================================================

void drawArenaDecor() {
    // Subtle road lane markers & corner zones
    DrawLine(0, 740, WIN_W, 740, 3, colors[SLATE_GRAY]);
    DrawLine(WIN_W / 2, 30, WIN_W / 2, 720, 2, colors[DARK_SLATE_GRAY]);
    DrawRoundRect(40, 40, 120, 40, colors[DARK_SLATE_GRAY], 10);
    DrawRoundRect(WIN_W - 160, 40, 120, 40, colors[DARK_SLATE_GRAY], 10);
}

void drawCar() {
    // Outer chassis in bright cyan + inner core highlight in gold
    DrawRoundRect((int)carX, (int)carY, CAR_SIZE, CAR_SIZE, colors[CYAN], 6);
    DrawSquare((int)carX + 6, (int)carY + 6, CAR_SIZE - 12, colors[GOLD]);
}

void drawPickup() {
    DrawCircle((int)pickupX, (int)pickupY, PICKUP_RADIUS, colors[SPRING_GREEN]);
    DrawCircle((int)pickupX, (int)pickupY, PICKUP_RADIUS / 2, colors[WHITE]);
}

void drawHazard() {
    DrawRoundRect((int)hazardX, (int)hazardY, HAZARD_SIZE, HAZARD_SIZE, colors[SALMON], 7);
    DrawLine((int)hazardX + 6, (int)hazardY + 6,
             (int)hazardX + HAZARD_SIZE - 6, (int)hazardY + HAZARD_SIZE - 6,
             3, colors[WHITE]);
}

void drawHud() {
    DrawString(40, 795, "SCORE: " + Num2Str(score), colors[GOLD]);
    DrawString(240, 795, "SPEED: " + Num2Str((int)sqrt(vx * vx + vy * vy)), colors[CYAN]);
    DrawString(460, 795, (boostCooldown == 0 ? "BOOST: READY [B/SPACE]" : "BOOST CD: " + Num2Str(boostCooldown)),
               (boostCooldown == 0 ? colors[SPRING_GREEN] : colors[SALMON]));
    DrawString(40, 762, "Arrows: Accelerate | B / Space: Boost | ESC: Quit (+15 Orb / -10 Hazard)",
               colors[LIGHT_GRAY]);
}

void GameDisplay() {
    // Deep midnight slate board background
    glClearColor(0.07f, 0.09f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    drawArenaDecor();
    drawPickup();
    drawHazard();
    drawCar();
    drawHud();

    glutSwapBuffers();
}

// ============================================================
//  INPUT & TIMER CALLBACKS
// ============================================================

void NonPrintableKeys(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT) {
        vx -= ACCEL;
    } else if (key == GLUT_KEY_RIGHT) {
        vx += ACCEL;
    } else if (key == GLUT_KEY_UP) {
        vy += ACCEL;
    } else if (key == GLUT_KEY_DOWN) {
        vy -= ACCEL;
    }

    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y) {
    if (key == 27) {
        exit(0);
    }

    if (key == 'b' || key == 'B' || key == ' ') {
        triggerBoost();
    }

    glutPostRedisplay();
}

void Timer(int unused) {
    applyCarPhysics();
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
        // Left-click sets a new target orb position for extra practice/fun
        pickupX = (float)x;
        pickupY = (float)(WIN_H - y);
        cout << "Orb moved to (" << pickupX << ", " << pickupY << ")" << endl;
    } else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        triggerBoost();
    }

    glutPostRedisplay();
}

// ============================================================
//  MAIN ENTRY POINT
// ============================================================
int main(int argc, char* argv[]) {
    InitRandomizer();
    spawnPickup();
    spawnHazard();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("Rush Hour Overdrive - Department of Computing");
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

// ============================================================
// Nme: Afnan Ahmad Khan, Ursham Wahab
// Roll no. 260201049, 260201044
// Section: A
// Subject: Programming Fundamentals 
//  Rush Hour (Complete Full File, OpenGL / GLUT)
//  Controls:
//    Start Screen: S = Start Game, ESC = Exit
//    In Game:
//      Arrow Keys : Snap to lane line and drive
//      B / Space  : Nitro boost (uses fuel)
//      H          : Horn (briefly slows nearby red traffic)
//      P          : Pause / Resume
//      M          : Toggle corner minimap
//      R          : Restart match
//      ESC        : Quit
// ============================================================

#include "util.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// screen size, lane positions and game tuning values

namespace Config {
    constexpr int WIN_W = 1020;
    constexpr int WIN_H = 840;

    constexpr float ROAD_LEFT   = 36.0f;
    constexpr float ROAD_RIGHT  = WIN_W - 36.0f;
    constexpr float ROAD_BOTTOM = 36.0f;
    constexpr float ROAD_TOP    = 732.0f;

    constexpr int H_LANE_COUNT = 4;
    constexpr float H_LANES[H_LANE_COUNT] = {140.0f, 300.0f, 460.0f, 620.0f};

    constexpr int V_LANE_COUNT = 4;
    constexpr float V_LANES[V_LANE_COUNT] = {180.0f, 390.0f, 600.0f, 810.0f};

    constexpr float TAXI_W = 34.0f;
    constexpr float TAXI_H = 22.0f;
    constexpr float TAXI_ACCEL = 4.2f;
    constexpr float TAXI_MAX_SPEED = 18.0f;
    constexpr float TAXI_FRICTION = 0.87f;
    constexpr float BLOCK_BOUNCE = 0.35f;

    constexpr int MAX_LIVES = 3;
    constexpr int TARGET_SCORE = 150;
    constexpr int PICKUP_REWARD = 15;
    constexpr int DROPOFF_REWARD = 30;
    constexpr int VIP_REWARD = 20;
    constexpr int INITIAL_TIME_TICKS = 950; // ~95s at 100ms per tick

    constexpr float MAX_FUEL = 100.0f;
    constexpr float BOOST_COST = 16.0f;
    constexpr int HORN_COOLDOWN = 24;
    constexpr int HIT_COOLDOWN = 26;

    constexpr float STOP_RADIUS = 24.0f;
    constexpr float PASSENGER_RADIUS = 16.0f;
    constexpr int MIN_PASSENGERS = 3;
    constexpr int MAX_PASSENGERS = 5;
    constexpr float PI = 3.14159265f;

    constexpr int BTN_W = 180;
    constexpr int BTN_H = 52;
    constexpr int RESTART_X = WIN_W / 2 - 200;
    constexpr int EXIT_X    = WIN_W / 2 + 20;
    constexpr int BTN_Y     = 275;

    constexpr int START_BTN_X = WIN_W / 2 - 200;
    constexpr int START_BTN_Y = 165;
    constexpr int MENU_EXIT_X = WIN_W / 2 + 20;
    constexpr int MENU_EXIT_Y = 165;
    constexpr int LEADERBOARD_COUNT = 5;
}

// ----- structs (Ursham) -----

struct BuildingBlock {
    float x, y, w, h;
    int fillColor;
    bool stripe;
};

struct RedVehicle {
    float x, y, w, h;
    float vx, vy;
    bool horizontal;
    bool isBus;
    int slowTicks;
};

struct FareStop {
    float x, y;
    bool vip;
};

struct Passenger {
    float x, y;
    bool vip;
    bool active;
};

struct ParkingBay {
    float x, y, w, h;
};

struct FuelPump {
    float x, y, radius;
};

struct Signal {
    float x, y;
    bool horizontalGreen;
    int ticksRemaining;
};

struct Spark {
    float x, y, vx, vy;
    int life;
    int color;
};

struct Toast {
    string message;
    int ticks;
    int color;
};

struct Taxi {
    float x, y;
    float vx, vy;
    float heading;
    bool horizontalLine;
    int laneIndex;
    float fuel;
    bool inSafeBay;
    bool atFuelPump;
};

struct MatchState {
    int score;
    int lives;
    int faresDone;
    int combo;
    int comboTicks;
    int timeTicks;
    int hitCooldown;
    int hornCooldown;
    int signalPenaltyTicks;
    int tickCount;
    bool hasFare;
    bool paused;
    bool won;
    bool lost;
    bool minimap;
};

struct LeaderboardEntry {
    string name;
    int score;
};

// global game data

vector<BuildingBlock> blocks;
vector<RedVehicle> vehicles;
vector<Passenger> passengers;
vector<ParkingBay> bays;
vector<FuelPump> pumps;
vector<Signal> signals;
vector<Spark> sparks;

Taxi taxi;
MatchState match;
FareStop pickupStop;
FareStop dropoffStop;
Toast toast;

bool onStartScreen = true;
bool scoreRecordedForMatch = false;
vector<LeaderboardEntry> leaderboard;
const char* HIGHSCORE_FILE = "highscores.txt";

// ----- small helper functions (Afnan) -----

bool overlaps(float ax, float ay, float aw, float ah,
              float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

bool insideRect(float px, float py, float rx, float ry, float rw, float rh) {
    return px >= rx && px <= rx + rw && py >= ry && py <= ry + rh;
}

int closestLane(float coord, const float lanes[], int count) {
    int idx = 0;
    float best = fabs(coord - lanes[0]);
    for (int i = 1; i < count; ++i) {
        float d = fabs(coord - lanes[i]);
        if (d < best) {
            best = d;
            idx = i;
        }
    }
    return idx;
}

bool hitsAnyBlock(float x, float y, float w, float h, float pad = 0.0f) {
    for (const auto &b : blocks) {
        if (overlaps(x - pad, y - pad, w + pad * 2.0f, h + pad * 2.0f,
                     b.x, b.y, b.w, b.h)) {
            return true;
        }
    }
    return false;
}

float taxiCentreX() { return taxi.x + Config::TAXI_W * 0.5f; }
float taxiCentreY() { return taxi.y + Config::TAXI_H * 0.5f; }

bool taxiInParkingBay() {
    for (const auto &bay : bays) {
        if (overlaps(taxi.x, taxi.y, Config::TAXI_W, Config::TAXI_H,
                     bay.x, bay.y, bay.w, bay.h)) {
            return true;
        }
    }
    return false;
}

bool taxiNearFuelPump() {
    float centreX = taxiCentreX();
    float centreY = taxiCentreY();
    for (const auto &pump : pumps) {
        if (hypot(centreX - pump.x, centreY - pump.y) < pump.radius + 18.0f) {
            return true;
        }
    }
    return false;
}

bool taxiInSafeZone() {
    return taxiInParkingBay() || taxiNearFuelPump();
}

void showToast(const string &msg, int color, int ticks = 22) {
    toast = {msg, ticks, color};
}

void emitSparks(float x, float y, int count, int color, float speed = 4.5f) {
    for (int i = 0; i < count; ++i) {
        float angle = static_cast<float>(rand() % 360) * Config::PI / 180.0f;
        float mag = 1.2f + static_cast<float>(rand() % 100) / 100.0f * speed;
        sparks.push_back({x, y, cos(angle) * mag, sin(angle) * mag,
                          10 + (rand() % 10), color});
    }
}

void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ----- leaderboard file helpers -----

void sortLeaderboard() {
    sort(leaderboard.begin(), leaderboard.end(),
         [](const LeaderboardEntry &a, const LeaderboardEntry &b) {
             return a.score > b.score;
         });
    if (static_cast<int>(leaderboard.size()) > Config::LEADERBOARD_COUNT) {
        leaderboard.resize(Config::LEADERBOARD_COUNT);
    }
}

void loadLeaderboard() {
    leaderboard.clear();
    ifstream fin(HIGHSCORE_FILE);
    if (fin.is_open()) {
        string name;
        int pts;
        while (static_cast<int>(leaderboard.size()) < Config::LEADERBOARD_COUNT &&
               fin >> name >> pts) {
            leaderboard.push_back({name, pts});
        }
        fin.close();
    }
    while (static_cast<int>(leaderboard.size()) < Config::LEADERBOARD_COUNT) {
        leaderboard.push_back({"---", 0});
    }
    sortLeaderboard();
}

void saveLeaderboard() {
    ofstream fout(HIGHSCORE_FILE, ios::trunc);
    if (!fout.is_open()) return;
    for (const auto &entry : leaderboard) {
        fout << entry.name << " " << entry.score << "\n";
    }
    fout.close();
}

void recordCurrentScore() {
    if (scoreRecordedForMatch) return;
    scoreRecordedForMatch = true;

    if (static_cast<int>(leaderboard.size()) < Config::LEADERBOARD_COUNT) {
        loadLeaderboard();
    }
    leaderboard.push_back({"Afnan", match.score});
    sortLeaderboard();
    saveLeaderboard();
}

// ----- building the map, passengers and traffic (Ursham) -----

void buildBlocks() {
    blocks.clear();
    constexpr float mx = 36.0f;
    constexpr float my = 34.0f;

    const float rows[4][2] = {
        {Config::ROAD_BOTTOM + 20.0f, Config::H_LANES[0] - my},
        {Config::H_LANES[0] + my,      Config::H_LANES[1] - my},
        {Config::H_LANES[1] + my,      Config::H_LANES[2] - my},
        {Config::H_LANES[2] + my,      Config::H_LANES[3] - my}
    };

    const float cols[5][2] = {
        {Config::ROAD_LEFT + 20.0f, Config::V_LANES[0] - mx},
        {Config::V_LANES[0] + mx,     Config::V_LANES[1] - mx},
        {Config::V_LANES[1] + mx,     Config::V_LANES[2] - mx},
        {Config::V_LANES[2] + mx,     Config::V_LANES[3] - mx},
        {Config::V_LANES[3] + mx,     Config::ROAD_RIGHT - 20.0f}
    };

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 5; ++c) {
            float x = cols[c][0];
            float w = cols[c][1] - x;
            float y = rows[r][0];
            float h = rows[r][1] - y;
            if (w > 28.0f && h > 22.0f) {
                int fill = ((r + c) % 2 == 0) ? DARK_GRAY : SLATE_GRAY;
                blocks.push_back({x, y, w, h, fill, ((r * 5 + c) % 3 == 0)});
            }
        }
    }

    blocks.push_back({Config::V_LANES[0] + mx, Config::H_LANES[3] + my,
                      (Config::V_LANES[1] - mx) - (Config::V_LANES[0] + mx),
                      (Config::ROAD_TOP - 20.0f) - (Config::H_LANES[3] + my),
                      DARK_GRAY, true});
    blocks.push_back({Config::V_LANES[2] + mx, Config::H_LANES[3] + my,
                      (Config::V_LANES[3] - mx) - (Config::V_LANES[2] + mx),
                      (Config::ROAD_TOP - 20.0f) - (Config::H_LANES[3] + my),
                      SLATE_GRAY, false});
}

void buildParkingBays() {
    bays.clear();
    constexpr float bw = 66.0f;
    constexpr float bh = 46.0f;
    const float centers[4][2] = {
        {Config::V_LANES[0], Config::H_LANES[0]},
        {Config::V_LANES[1], Config::H_LANES[3]},
        {Config::V_LANES[2], Config::H_LANES[0]},
        {Config::V_LANES[3], Config::H_LANES[3]}
    };
    for (const auto &pt : centers) {
        bays.push_back({pt[0] - bw * 0.5f, pt[1] - bh * 0.5f, bw, bh});
    }
}

void buildFuelPumps() {
    pumps = {
        {Config::V_LANES[0], Config::H_LANES[1], 22.0f},
        {Config::V_LANES[3], Config::H_LANES[2], 22.0f}
    };
}

void buildSignals() {
    signals.clear();
    for (int i = 0; i < Config::H_LANE_COUNT; ++i) {
        for (int j = 0; j < Config::V_LANE_COUNT; ++j) {
            bool hGreen = ((i + j) % 2 == 0);
            int ticks = 45 + ((i * 11 + j * 17) % 35);
            signals.push_back({Config::V_LANES[j], Config::H_LANES[i], hGreen, ticks});
        }
    }
}

FareStop chooseStop(const FareStop &avoid) {
    vector<FareStop> pool;
    for (int i = 0; i < Config::H_LANE_COUNT; ++i) {
        for (int j = 0; j < Config::V_LANE_COUNT; ++j) {
            FareStop candidate{Config::V_LANES[j], Config::H_LANES[i], (rand() % 3 == 0)};
            if (hitsAnyBlock(candidate.x - Config::STOP_RADIUS,
                             candidate.y - Config::STOP_RADIUS,
                             Config::STOP_RADIUS * 2.0f,
                             Config::STOP_RADIUS * 2.0f, 4.0f)) {
                continue;
            }
            if (hypot(candidate.x - avoid.x, candidate.y - avoid.y) > 200.0f) {
                pool.push_back(candidate);
            }
        }
    }
    if (pool.empty()) return {Config::V_LANES[3], Config::H_LANES[0], false};
    return pool[rand() % pool.size()];
}

int countActivePassengers() {
    int count = 0;
    for (const auto &p : passengers) {
        if (p.active) ++count;
    }
    return count;
}

bool isPassengerSpotFree(float x, float y) {
    if (hitsAnyBlock(x - Config::PASSENGER_RADIUS, y - Config::PASSENGER_RADIUS,
                     Config::PASSENGER_RADIUS * 2.0f, Config::PASSENGER_RADIUS * 2.0f, 4.0f)) {
        return false;
    }
    if (hypot(x - taxiCentreX(), y - taxiCentreY()) < 90.0f) return false;
    for (const auto &bay : bays) {
        if (insideRect(x, y, bay.x, bay.y, bay.w, bay.h)) return false;
    }
    for (const auto &pump : pumps) {
        if (hypot(x - pump.x, y - pump.y) < pump.radius + 26.0f) return false;
    }
    for (const auto &p : passengers) {
        if (p.active && hypot(x - p.x, y - p.y) < 85.0f) return false;
    }
    return true;
}

void spawnPassenger() {
    vector<pair<float, float>> spots;
    for (int i = 0; i < Config::H_LANE_COUNT; ++i) {
        for (int j = 0; j < Config::V_LANE_COUNT; ++j) {
            float x = Config::V_LANES[j];
            float y = Config::H_LANES[i];
            if (isPassengerSpotFree(x, y)) spots.push_back({x, y});
        }
    }
    if (spots.empty()) return;
    auto chosen = spots[rand() % spots.size()];
    passengers.push_back({chosen.first, chosen.second, (rand() % 4 == 0), true});
}

void ensurePassengerCount() {
    passengers.erase(
        remove_if(passengers.begin(), passengers.end(),
                  [](const Passenger &p) { return !p.active; }),
        passengers.end());

    int desired = Config::MIN_PASSENGERS + (rand() % (Config::MAX_PASSENGERS - Config::MIN_PASSENGERS + 1));
    while (countActivePassengers() < Config::MIN_PASSENGERS ||
           (countActivePassengers() < desired && static_cast<int>(passengers.size()) < Config::MAX_PASSENGERS)) {
        size_t before = passengers.size();
        spawnPassenger();
        if (passengers.size() == before) break;
    }
}

void buildVehicles() {
    vehicles.clear();

    for (int i = 0; i < Config::H_LANE_COUNT; ++i) {
        float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        float speed = (8.5f + i * 1.15f) * dir;
        float y = Config::H_LANES[i] - 11.0f;

        vehicles.push_back({140.0f + i * 165.0f, y, 44.0f, 22.0f, speed, 0.0f, true, false, 0});
        vehicles.push_back({650.0f + i * 75.0f,  y, 44.0f, 22.0f, speed, 0.0f, true, false, 0});
    }

    for (int j = 0; j < Config::V_LANE_COUNT; ++j) {
        float dir = (j % 2 == 0) ? -1.0f : 1.0f;
        float speed = (7.8f + j * 1.05f) * dir;
        float x = Config::V_LANES[j] - 11.0f;
        bool bus = (j == 1);
        float len = bus ? 60.0f : 44.0f;

        vehicles.push_back({x, 140.0f + j * 130.0f, 22.0f, len, 0.0f, speed, false, bus, 0});
    }
}

void startNewMatch() {
    scoreRecordedForMatch = false;
    match = {0, Config::MAX_LIVES, 0, 0, 0, Config::INITIAL_TIME_TICKS,
             0, 0, 0, 0, false, false, false, false, true};

    taxi = {Config::V_LANES[1] - Config::TAXI_W * 0.5f,
            Config::H_LANES[1] - Config::TAXI_H * 0.5f,
            0.0f, 0.0f, 0.0f, true, 1, Config::MAX_FUEL, false, false};

    sparks.clear();
    passengers.clear();
    buildBlocks();
    buildParkingBays();
    buildFuelPumps();
    buildSignals();
    buildVehicles();

    passengers.push_back({Config::V_LANES[0], Config::H_LANES[3], false, true});
    ensurePassengerCount();

    pickupStop = {passengers[0].x, passengers[0].y, passengers[0].vip};
    dropoffStop = chooseStop(pickupStop);
    showToast("PICK UP FARE! PARK & FUEL = SAFE", SPRING_GREEN, 30);
}

void launchGameFromMenu() {
    onStartScreen = false;
    startNewMatch();
}

// ----- controls and game logic (Afnan) -----

void useNitro() {
    if (onStartScreen || match.paused || match.lost || match.won) return;
    if (taxi.fuel < Config::BOOST_COST) {
        showToast("LOW FUEL! USE PUMP OR PARK BAY", RED, 18);
        return;
    }

    taxi.fuel = max(0.0f, taxi.fuel - Config::BOOST_COST);
    float burst = Config::TAXI_MAX_SPEED * 1.15f;
    if (taxi.horizontalLine) {
        taxi.vx = ((taxi.vx >= 0.0f) ? 1.0f : -1.0f) * burst;
        taxi.vy = 0.0f;
    } else {
        taxi.vy = ((taxi.vy >= 0.0f) ? 1.0f : -1.0f) * burst;
        taxi.vx = 0.0f;
    }
    emitSparks(taxi.x + Config::TAXI_W * 0.5f, taxi.y + Config::TAXI_H * 0.5f, 8, YELLOW, 4.5f);
    showToast("NITRO BOOST!", YELLOW, 12);
}

void honkHorn() {
    if (onStartScreen || match.paused || match.lost || match.won || match.hornCooldown > 0) return;
    match.hornCooldown = Config::HORN_COOLDOWN;

    float tx = taxiCentreX();
    float ty = taxiCentreY();
    int slowed = 0;

    for (auto &v : vehicles) {
        float vx = v.x + v.w * 0.5f;
        float vy = v.y + v.h * 0.5f;
        if (hypot(vx - tx, vy - ty) < 165.0f) {
            v.vx *= 0.65f;
            v.vy *= 0.65f;
            v.slowTicks = 12;
            ++slowed;
        }
    }
    emitSparks(tx, ty, 10, WHITE, 5.0f);
    showToast(slowed > 0 ? "HONK! TRAFFIC SLOWED" : "BEEP BEEP!",
              slowed > 0 ? LIGHT_CYAN : WHITE, 14);
}

void bounceOffBlocks() {
    for (const auto &b : blocks) {
        if (!overlaps(taxi.x, taxi.y, Config::TAXI_W, Config::TAXI_H,
                     b.x, b.y, b.w, b.h)) {
            continue;
        }
        float overlapLeft = (taxi.x + Config::TAXI_W) - b.x;
        float overlapRight = (b.x + b.w) - taxi.x;
        float overlapBottom = (taxi.y + Config::TAXI_H) - b.y;
        float overlapTop = (b.y + b.h) - taxi.y;

        if (min(overlapLeft, overlapRight) < min(overlapBottom, overlapTop)) {
            taxi.x = (overlapLeft < overlapRight) ? (b.x - Config::TAXI_W) : (b.x + b.w);
            taxi.vx = -taxi.vx * Config::BLOCK_BOUNCE;
        } else {
            taxi.y = (overlapBottom < overlapTop) ? (b.y - Config::TAXI_H) : (b.y + b.h);
            taxi.vy = -taxi.vy * Config::BLOCK_BOUNCE;
        }
    }
}

void stepVehicles() {
    for (auto &v : vehicles) {
        float factor = (v.slowTicks > 0) ? (--v.slowTicks, 0.45f) : 1.0f;
        v.x += v.vx * factor;
        v.y += v.vy * factor;

        if (v.horizontal) {
            if (v.vx > 0.0f && v.x > Config::ROAD_RIGHT + 20.0f) v.x = Config::ROAD_LEFT - v.w - 20.0f;
            if (v.vx < 0.0f && v.x + v.w < Config::ROAD_LEFT - 20.0f) v.x = Config::ROAD_RIGHT + 20.0f;
        } else {
            if (v.vy > 0.0f && v.y > Config::ROAD_TOP + 20.0f) v.y = Config::ROAD_BOTTOM - v.h - 20.0f;
            if (v.vy < 0.0f && v.y + v.h < Config::ROAD_BOTTOM - 20.0f) v.y = Config::ROAD_TOP + 20.0f;
        }
    }
}

void stepSignals() {
    for (auto &s : signals) {
        if (--s.ticksRemaining <= 0) {
            s.horizontalGreen = !s.horizontalGreen;
            s.ticksRemaining = 50 + (rand() % 35);
        }
    }
}

void stepSparks() {
    for (size_t i = 0; i < sparks.size();) {
        sparks[i].x += sparks[i].vx;
        sparks[i].y += sparks[i].vy;
        sparks[i].vx *= 0.90f;
        sparks[i].vy *= 0.90f;
        if (--sparks[i].life <= 0) sparks.erase(sparks.begin() + i);
        else ++i;
    }
}

void moveTaxi() {
    if (taxi.horizontalLine) {
        taxi.x += taxi.vx;
        taxi.vy = 0.0f;
        taxi.vx *= Config::TAXI_FRICTION;
        if (fabs(taxi.vx) < 0.05f) taxi.vx = 0.0f;
        taxi.vx = max(-Config::TAXI_MAX_SPEED, min(Config::TAXI_MAX_SPEED, taxi.vx));
        if (fabs(taxi.vx) > 0.3f) taxi.heading = (taxi.vx > 0.0f) ? 0.0f : Config::PI;
    } else {
        taxi.y += taxi.vy;
        taxi.vx = 0.0f;
        taxi.vy *= Config::TAXI_FRICTION;
        if (fabs(taxi.vy) < 0.05f) taxi.vy = 0.0f;
        taxi.vy = max(-Config::TAXI_MAX_SPEED, min(Config::TAXI_MAX_SPEED, taxi.vy));
        if (fabs(taxi.vy) > 0.3f) taxi.heading = (taxi.vy > 0.0f) ? (Config::PI * 0.5f) : (-Config::PI * 0.5f);
    }

    bounceOffBlocks();
    taxi.x = max(Config::ROAD_LEFT, min(Config::ROAD_RIGHT - Config::TAXI_W, taxi.x));
    taxi.y = max(Config::ROAD_BOTTOM, min(Config::ROAD_TOP - Config::TAXI_H, taxi.y));

    if (taxi.horizontalLine) taxi.y = Config::H_LANES[taxi.laneIndex] - Config::TAXI_H * 0.5f;
    else taxi.x = Config::V_LANES[taxi.laneIndex] - Config::TAXI_W * 0.5f;
}

bool updateSafeZone() {
    bool wasSafe = taxi.inSafeBay || taxi.atFuelPump;
    taxi.inSafeBay = taxiInParkingBay();
    taxi.atFuelPump = taxiNearFuelPump();
    bool isSafe = taxi.inSafeBay || taxi.atFuelPump;

    float centreX = taxiCentreX();
    float centreY = taxiCentreY();

    if (isSafe) {
        match.signalPenaltyTicks = 0;
        if (taxi.inSafeBay && taxi.fuel < Config::MAX_FUEL) {
            taxi.fuel = min(Config::MAX_FUEL, taxi.fuel + 1.8f);
        }
        if (taxi.atFuelPump) {
            for (const auto &pump : pumps) {
                if (hypot(centreX - pump.x, centreY - pump.y) < pump.radius + 18.0f &&
                    taxi.fuel < Config::MAX_FUEL) {
                    taxi.fuel = min(Config::MAX_FUEL, taxi.fuel + 4.5f);
                    if (match.tickCount % 8 == 0) {
                        emitSparks(pump.x, pump.y, 3, SPRING_GREEN, 2.2f);
                    }
                }
            }
        }
        if (!wasSafe && match.tickCount > 10) {
            showToast(taxi.atFuelPump ? "SAFE FUEL STATION" : "SAFE PARKING ZONE",
                      SPRING_GREEN, 14);
        }
    }

    return isSafe;
}

void checkRedLight(bool isSafe) {
    float centreX = taxiCentreX();
    float centreY = taxiCentreY();

    if (!isSafe && match.signalPenaltyTicks == 0 && hypot(taxi.vx, taxi.vy) >= 6.0f) {
        for (const auto &s : signals) {
            if (hypot(centreX - s.x, centreY - s.y) < 20.0f) {
                bool ok = taxi.horizontalLine ? s.horizontalGreen : !s.horizontalGreen;
                if (!ok) {
                    match.signalPenaltyTicks = 30;
                    match.score = max(0, match.score - 5);
                    showToast("RED LIGHT! -5 PTS", RED, 20);
                }
                break;
            }
        }
    }
}

void checkCrash(bool isSafe) {
    float centreX = taxiCentreX();
    float centreY = taxiCentreY();

    if (!isSafe && match.hitCooldown == 0) {
        for (const auto &v : vehicles) {
            if (overlaps(taxi.x, taxi.y, Config::TAXI_W, Config::TAXI_H, v.x, v.y, v.w, v.h)) {
                --match.lives;
                match.hitCooldown = Config::HIT_COOLDOWN;
                match.combo = 0;
                taxi.vx *= -0.35f;
                taxi.vy *= -0.35f;
                emitSparks(centreX, centreY, 14, RED, 6.0f);
                if (match.lives <= 0) {
                    match.lives = 0;
                    match.lost = true;
                    recordCurrentScore();
                } else {
                    showToast("CRASH! -1 LIFE", RED, 20);
                }
                break;
            }
        }
    }
}

void handleFare() {
    float centreX = taxiCentreX();
    float centreY = taxiCentreY();

    if (!match.hasFare) {
        for (auto &p : passengers) {
            if (!p.active) continue;
            if (hypot(centreX - p.x, centreY - p.y) < Config::PASSENGER_RADIUS + 26.0f) {
                p.active = false;
                pickupStop = {p.x, p.y, p.vip};
                match.hasFare = true;
                match.score += Config::PICKUP_REWARD;
                dropoffStop = chooseStop(pickupStop);
                ensurePassengerCount();
                emitSparks(p.x, p.y, 12, SPRING_GREEN, 4.5f);
                showToast(dropoffStop.vip ? "VIP FARE! HEAD TO DROP-OFF" : "FARE PICKED UP!", GOLD, 24);
                break;
            }
        }
    } else {
        if (hypot(centreX - dropoffStop.x, centreY - dropoffStop.y) < Config::STOP_RADIUS + 24.0f) {
            match.hasFare = false;
            ++match.faresDone;
            ++match.combo;
            match.comboTicks = 260;

            int gained = Config::DROPOFF_REWARD + (dropoffStop.vip ? Config::VIP_REWARD : 0) + (match.combo - 1) * 5;
            match.score += gained;
            match.timeTicks = min(Config::INITIAL_TIME_TICKS, match.timeTicks + 180);
            taxi.fuel = min(Config::MAX_FUEL, taxi.fuel + 15.0f);

            emitSparks(dropoffStop.x, dropoffStop.y, 16, GOLD, 5.5f);
            showToast("DROPPED! +" + Num2Str(gained) + " PTS", GOLD, 25);
            ensurePassengerCount();
            pickupStop = passengers.empty() ? chooseStop(dropoffStop)
                                          : FareStop{passengers[0].x, passengers[0].y, passengers[0].vip};
        }
    }
}

void stepWorld() {
    if (onStartScreen || match.paused || match.lost || match.won) return;

    ++match.tickCount;
    if (match.hitCooldown > 0) --match.hitCooldown;
    if (match.hornCooldown > 0) --match.hornCooldown;
    if (match.signalPenaltyTicks > 0) --match.signalPenaltyTicks;
    if (toast.ticks > 0) --toast.ticks;
    if (match.comboTicks > 0 && --match.comboTicks == 0) match.combo = 0;

    if (--match.timeTicks <= 0) {
        match.timeTicks = 0;
        match.lost = true;
        recordCurrentScore();
        return;
    }

    ensurePassengerCount();
    stepSignals();
    stepVehicles();
    stepSparks();

    moveTaxi();
    bool isSafe = updateSafeZone();
    checkRedLight(isSafe);
    checkCrash(isSafe);
    handleFare();

    if (match.score >= Config::TARGET_SCORE) {
        match.won = true;
        taxi.vx = taxi.vy = 0.0f;
        recordCurrentScore();
    }
}

// ----- drawing (Ursham) -----

void renderStartLeaderboardScreen() {
    DrawRoundRect(36, 36, Config::WIN_W - 72, Config::WIN_H - 72, colors[DARK_SLATE_GRAY], 16);
    DrawRoundRect(52, 52, Config::WIN_W - 104, Config::WIN_H - 104, colors[SLATE_GRAY], 14);

    DrawString(Config::WIN_W / 2 - 115, 710, "RUSH HOUR", colors[YELLOW]);
    DrawString(Config::WIN_W / 2 - 125, 650, "TOP 5 LEADERBOARD", colors[SPRING_GREEN]);

    int boxW = 540, boxH = 310;
    int boxX = (Config::WIN_W - boxW) / 2;
    int boxY = 300;
    DrawRoundRect(boxX, boxY, boxW, boxH, colors[BLACK], 12);

    for (size_t i = 0; i < leaderboard.size(); ++i) {
        int rowY = boxY + boxH - 55 - static_cast<int>(i) * 52;
        string line = Num2Str(static_cast<int>(i) + 1) + ".  " +
                      leaderboard[i].name + "   -   " + Num2Str(leaderboard[i].score);
        DrawString(boxX + 60, rowY, line, (i == 0) ? colors[GOLD] : colors[WHITE]);
    }

    DrawRoundRect(Config::START_BTN_X, Config::START_BTN_Y, Config::BTN_W, Config::BTN_H,
                  colors[SPRING_GREEN], 10);
    DrawString(Config::START_BTN_X + 44, Config::START_BTN_Y + 20, "START [S]", colors[BLACK]);

    DrawRoundRect(Config::MENU_EXIT_X, Config::MENU_EXIT_Y, Config::BTN_W, Config::BTN_H,
                  colors[RED], 10);
    DrawString(Config::MENU_EXIT_X + 42, Config::MENU_EXIT_Y + 20, "EXIT [ESC]", colors[WHITE]);
}

void renderRoads() {
    DrawRoundRect(static_cast<int>(Config::ROAD_LEFT), static_cast<int>(Config::ROAD_BOTTOM),
                  static_cast<int>(Config::ROAD_RIGHT - Config::ROAD_LEFT),
                  static_cast<int>(Config::ROAD_TOP - Config::ROAD_BOTTOM),
                  colors[DARK_SLATE_GRAY], 4);

    for (int i = 0; i < Config::H_LANE_COUNT; ++i) {
        DrawLine(static_cast<int>(Config::ROAD_LEFT) + 8, static_cast<int>(Config::H_LANES[i]),
                 static_cast<int>(Config::ROAD_RIGHT) - 8, static_cast<int>(Config::H_LANES[i]),
                 2, colors[LIGHT_GRAY]);
    }
    for (int j = 0; j < Config::V_LANE_COUNT; ++j) {
        DrawLine(static_cast<int>(Config::V_LANES[j]), static_cast<int>(Config::ROAD_BOTTOM) + 8,
                 static_cast<int>(Config::V_LANES[j]), static_cast<int>(Config::ROAD_TOP) - 8,
                 2, colors[LIGHT_GRAY]);
    }

    constexpr int curb = 18;
    DrawRoundRect(8, 8, curb, static_cast<int>(Config::ROAD_TOP) + 6, colors[SLATE_GRAY], 4);
    DrawRoundRect(Config::WIN_W - curb - 8, 8, curb, static_cast<int>(Config::ROAD_TOP) + 6, colors[SLATE_GRAY], 4);
    DrawRoundRect(8, 8, Config::WIN_W - 16, curb, colors[SLATE_GRAY], 4);
    DrawRoundRect(8, static_cast<int>(Config::ROAD_TOP), Config::WIN_W - 16, 14, colors[SLATE_GRAY], 4);
}

void renderBlocks() {
    for (const auto &b : blocks) {
        int x = static_cast<int>(b.x), y = static_cast<int>(b.y);
        int w = static_cast<int>(b.w), h = static_cast<int>(b.h);
        DrawRoundRect(x, y, w, h, colors[SLATE_GRAY], 6);
        if (w > 16 && h > 16) DrawRoundRect(x + 5, y + 5, w - 10, h - 10, colors[b.fillColor], 4);
        if (b.stripe && w > 30 && h > 24) DrawLine(x + 10, y + h / 2, x + w - 10, y + h / 2, 2, colors[LIGHT_GRAY]);
    }
}

void renderBays() {
    for (const auto &bay : bays) {
        bool occupied = overlaps(taxi.x, taxi.y, Config::TAXI_W, Config::TAXI_H, bay.x, bay.y, bay.w, bay.h);
        int x = static_cast<int>(bay.x), y = static_cast<int>(bay.y);
        int w = static_cast<int>(bay.w), h = static_cast<int>(bay.h);
        int col = occupied ? SPRING_GREEN : LIGHT_CYAN;
        DrawRoundRect(x, y, w, h, colors[col], 6);
        DrawRoundRect(x + 4, y + 4, w - 8, h - 8, colors[DARK_SLATE_GRAY], 4);
        DrawString(x + 13, y + h / 2 - 5, "PARK", colors[col]);
    }
}

void renderSignalsAndPumps() {
    for (const auto &s : signals) {
        int x = static_cast<int>(s.x), y = static_cast<int>(s.y);
        DrawCircle(x - 16, y + 12, 4, colors[s.horizontalGreen ? SPRING_GREEN : RED]);
        DrawCircle(x + 16, y - 12, 4, colors[!s.horizontalGreen ? SPRING_GREEN : RED]);
    }
    for (const auto &p : pumps) {
        int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
        float centreX = taxiCentreX();
        float centreY = taxiCentreY();
        bool active = hypot(centreX - p.x, centreY - p.y) < p.radius + 18.0f;
        int col = active ? SPRING_GREEN : LIGHT_CYAN;
        DrawCircle(x, y, static_cast<int>(p.radius) + 4, colors[col]);
        DrawCircle(x, y, static_cast<int>(p.radius), colors[DARK_SLATE_GRAY]);
        DrawCircle(x, y, 8, colors[col]);
        DrawString(x - 16, y + 28, "FUEL", colors[col]);
    }
}

void renderStopsAndVehicles() {
    int pulse = (match.tickCount % 6 < 3) ? 3 : 0;

    if (!match.hasFare) {
        for (const auto &p : passengers) {
            if (!p.active) continue;
            int col = p.vip ? GOLD : YELLOW;
            DrawCircle(static_cast<int>(p.x), static_cast<int>(p.y),
                       static_cast<int>(Config::PASSENGER_RADIUS) + pulse, colors[col]);
            DrawCircle(static_cast<int>(p.x), static_cast<int>(p.y), 6, colors[BLACK]);
            DrawString(static_cast<int>(p.x) - 14, static_cast<int>(p.y) + 21,
                       p.vip ? "VIP" : "PAX", colors[col]);
        }
    } else {
        int col = dropoffStop.vip ? GOLD : SPRING_GREEN;
        DrawCircle(static_cast<int>(dropoffStop.x), static_cast<int>(dropoffStop.y),
                   static_cast<int>(Config::STOP_RADIUS) + pulse, colors[col]);
        DrawCircle(static_cast<int>(dropoffStop.x), static_cast<int>(dropoffStop.y), 9, colors[WHITE]);
        DrawString(static_cast<int>(dropoffStop.x) - 30, static_cast<int>(dropoffStop.y) + 28,
                   dropoffStop.vip ? "VIP DROP" : "DROP-OFF", colors[col]);
    }

    for (const auto &v : vehicles) {
        int x = static_cast<int>(v.x), y = static_cast<int>(v.y);
        int w = static_cast<int>(v.w), h = static_cast<int>(v.h);
        DrawRoundRect(x, y, w, h, colors[RED], 6);
        int pad = v.isBus ? 12 : 9;
        if (w > h) DrawRoundRect(x + pad, y + 4, w - pad * 2, h - 8, colors[CRIMSON], 3);
        else DrawRoundRect(x + 4, y + pad, w - 8, h - pad * 2, colors[CRIMSON], 3);
        if (v.slowTicks > 0) DrawCircle(x + w / 2, y + h / 2, 4, colors[YELLOW]);
    }
}

void renderTaxi() {
    if (match.hitCooldown > 0 && (match.hitCooldown % 4) < 2) return;

    int x = static_cast<int>(taxi.x), y = static_cast<int>(taxi.y);
    int w = static_cast<int>(Config::TAXI_W), h = static_cast<int>(Config::TAXI_H);

    DrawRoundRect(x, y, w, h, colors[YELLOW], 6);
    DrawRoundRect(x + 9, y + 5, w - 18, h - 10, colors[BLACK], 3);
    DrawSquare(x + w / 2 - 3, y + h / 2 - 3, 6, colors[match.hasFare ? SPRING_GREEN : WHITE]);

    int hx = static_cast<int>(x + w * 0.5f + cos(taxi.heading) * (w * 0.45f));
    int hy = static_cast<int>(y + h * 0.5f + sin(taxi.heading) * (h * 0.45f));
    DrawCircle(hx, hy, 3, colors[WHITE]);
}

void renderMinimap() {
    if (!match.minimap) return;
    constexpr int mw = 148, mh = 104;
    constexpr int mx = Config::WIN_W - mw - 46;
    constexpr int my = 46;

    DrawRoundRect(mx - 3, my - 3, mw + 6, mh + 6, colors[BLACK], 4);
    DrawRoundRect(mx, my, mw, mh, colors[DARK_SLATE_GRAY], 3);

    float sx = static_cast<float>(mw) / (Config::ROAD_RIGHT - Config::ROAD_LEFT);
    float sy = static_cast<float>(mh) / (Config::ROAD_TOP - Config::ROAD_BOTTOM);

    for (const auto &b : blocks) {
        DrawRoundRect(mx + static_cast<int>((b.x - Config::ROAD_LEFT) * sx),
                      my + static_cast<int>((b.y - Config::ROAD_BOTTOM) * sy),
                      max(2, static_cast<int>(b.w * sx)),
                      max(2, static_cast<int>(b.h * sy)), colors[SLATE_GRAY], 1);
    }
    for (const auto &bay : bays) {
        DrawCircle(mx + static_cast<int>((bay.x + bay.w * 0.5f - Config::ROAD_LEFT) * sx),
                   my + static_cast<int>((bay.y + bay.h * 0.5f - Config::ROAD_BOTTOM) * sy),
                   2, colors[SPRING_GREEN]);
    }
    for (const auto &pump : pumps) {
        DrawCircle(mx + static_cast<int>((pump.x - Config::ROAD_LEFT) * sx),
                   my + static_cast<int>((pump.y - Config::ROAD_BOTTOM) * sy),
                   2, colors[LIGHT_CYAN]);
    }
    for (const auto &v : vehicles) {
        DrawCircle(mx + static_cast<int>((v.x - Config::ROAD_LEFT) * sx),
                   my + static_cast<int>((v.y - Config::ROAD_BOTTOM) * sy), 2, colors[RED]);
    }
    if (!match.hasFare) {
        for (const auto &p : passengers) {
            if (!p.active) continue;
            DrawCircle(mx + static_cast<int>((p.x - Config::ROAD_LEFT) * sx),
                       my + static_cast<int>((p.y - Config::ROAD_BOTTOM) * sy),
                       3, p.vip ? colors[GOLD] : colors[YELLOW]);
        }
    } else {
        DrawCircle(mx + static_cast<int>((dropoffStop.x - Config::ROAD_LEFT) * sx),
                   my + static_cast<int>((dropoffStop.y - Config::ROAD_BOTTOM) * sy),
                   3, colors[SPRING_GREEN]);
    }
    DrawCircle(mx + static_cast<int>((taxi.x - Config::ROAD_LEFT) * sx),
               my + static_cast<int>((taxi.y - Config::ROAD_BOTTOM) * sy),
               4, colors[YELLOW]);
}

void renderHud() {
    int secs = (match.timeTicks + 9) / 10;
    int fuel = static_cast<int>(taxi.fuel);
    int paxCount = countActivePassengers();
    bool isSafe = taxi.inSafeBay || taxi.atFuelPump;
    string zoneLabel = taxi.atFuelPump ? "SAFE FUEL" : (taxi.inSafeBay ? "SAFE PARK" : "ON ROAD");

    DrawString(36, 798, "SCORE: " + Num2Str(match.score) + "/" + Num2Str(Config::TARGET_SCORE), colors[YELLOW]);
    DrawString(195, 798, "LIVES: " + Num2Str(match.lives) + "/" + Num2Str(Config::MAX_LIVES), colors[SPRING_GREEN]);
    DrawString(315, 798, "PAX: " + Num2Str(paxCount), colors[YELLOW]);
    DrawString(405, 798, "FARES: " + Num2Str(match.faresDone), colors[WHITE]);
    DrawString(515, 798, "COMBO: x" + Num2Str(max(1, match.combo)), colors[GOLD]);
    DrawString(625, 798, "TIME: " + Num2Str(secs) + "s", secs <= 15 ? colors[RED] : colors[GOLD]);
    DrawString(725, 798, "FUEL: " + Num2Str(fuel) + "%", fuel < 25 ? colors[RED] : colors[LIGHT_CYAN]);
    DrawString(845, 798, zoneLabel, isSafe ? colors[SPRING_GREEN] : colors[LIGHT_GRAY]);

    DrawString(36, 764,
               "Arrows: Line Drive | B/Space: Nitro | H: Horn | PARK & FUEL: Safe | P: Pause | M: Map | R: Restart",
               colors[LIGHT_GRAY]);

    if (toast.ticks > 0) {
        DrawRoundRect(Config::WIN_W / 2 - 155, 694, 310, 28, colors[BLACK], 6);
        DrawString(Config::WIN_W / 2 - 135, 703, toast.message, colors[toast.color]);
    }
}

void renderEndOverlay(const string &title, int titleColor) {
    constexpr int pw = 540, ph = 320;
    constexpr int px = (Config::WIN_W - pw) / 2, py = 225;

    DrawRoundRect(px, py, pw, ph, colors[DARK_SLATE_GRAY], 14);
    DrawRoundRect(px + 6, py + 6, pw - 12, ph - 12, colors[SLATE_GRAY], 12);
    DrawString(Config::WIN_W / 2 - 75, py + 260, title, colors[titleColor]);
    DrawString(Config::WIN_W / 2 - 125, py + 205, "FINAL SCORE: " + Num2Str(match.score), colors[YELLOW]);
    DrawString(Config::WIN_W / 2 - 125, py + 165, "FARES COMPLETED: " + Num2Str(match.faresDone), colors[WHITE]);

    DrawRoundRect(Config::RESTART_X, Config::BTN_Y, Config::BTN_W, Config::BTN_H, colors[SPRING_GREEN], 10);
    DrawString(Config::RESTART_X + 38, Config::BTN_Y + 20, "RESTART [R]", colors[BLACK]);

    DrawRoundRect(Config::EXIT_X, Config::BTN_Y, Config::BTN_W, Config::BTN_H, colors[RED], 10);
    DrawString(Config::EXIT_X + 42, Config::BTN_Y + 20, "EXIT [ESC]", colors[WHITE]);
}

void GameDisplay() {
    glClearColor(0.08f, 0.10f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (onStartScreen) {
        renderStartLeaderboardScreen();
        glutSwapBuffers();
        return;
    }

    renderRoads();
    renderBlocks();
    renderBays();
    renderSignalsAndPumps();
    renderStopsAndVehicles();
    renderTaxi();

    for (const auto &sp : sparks) {
        DrawCircle(static_cast<int>(sp.x), static_cast<int>(sp.y), 3, colors[sp.color]);
    }

    renderMinimap();
    renderHud();

    if (match.paused && !match.lost && !match.won) {
        DrawRoundRect(Config::WIN_W / 2 - 150, Config::WIN_H / 2 - 45, 300, 90, colors[DARK_SLATE_GRAY], 10);
        DrawString(Config::WIN_W / 2 - 58, Config::WIN_H / 2 + 6, "PAUSED", colors[YELLOW]);
        DrawString(Config::WIN_W / 2 - 115, Config::WIN_H / 2 - 24, "Press [P] to resume", colors[WHITE]);
    }
    if (match.won) renderEndOverlay("YOU WIN!", SPRING_GREEN);
    else if (match.lost) renderEndOverlay("GAME OVER", RED);

    glutSwapBuffers();
}

// ----- input, timer and main (Ursham) -----

void NonPrintableKeys(int key, int, int) {
    if (onStartScreen || match.paused || match.lost || match.won) return;

    float cx = taxiCentreX();
    float cy = taxiCentreY();

    if (key == GLUT_KEY_LEFT || key == GLUT_KEY_RIGHT) {
        taxi.horizontalLine = true;
        taxi.laneIndex = closestLane(cy, Config::H_LANES, Config::H_LANE_COUNT);
        taxi.y = Config::H_LANES[taxi.laneIndex] - Config::TAXI_H * 0.5f;
        taxi.vy = 0.0f;
        taxi.vx += (key == GLUT_KEY_LEFT) ? -Config::TAXI_ACCEL : Config::TAXI_ACCEL;
    } else if (key == GLUT_KEY_UP || key == GLUT_KEY_DOWN) {
        taxi.horizontalLine = false;
        taxi.laneIndex = closestLane(cx, Config::V_LANES, Config::V_LANE_COUNT);
        taxi.x = Config::V_LANES[taxi.laneIndex] - Config::TAXI_W * 0.5f;
        taxi.vx = 0.0f;
        taxi.vy += (key == GLUT_KEY_UP) ? Config::TAXI_ACCEL : -Config::TAXI_ACCEL;
    }
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int, int) {
    if (key == 27) exit(0);

    if (onStartScreen) {
        if (key == 's' || key == 'S') {
            launchGameFromMenu();
            glutPostRedisplay();
        }
        return;
    }

    if (key == 'r' || key == 'R') { startNewMatch(); glutPostRedisplay(); return; }
    if (key == 'p' || key == 'P') { match.paused = !match.paused; glutPostRedisplay(); return; }
    if (key == 'm' || key == 'M') { match.minimap = !match.minimap; glutPostRedisplay(); return; }
    if (key == 'h' || key == 'H') { honkHorn(); glutPostRedisplay(); return; }
    if (key == 'b' || key == 'B' || key == ' ') { useNitro(); glutPostRedisplay(); return; }
    glutPostRedisplay();
}

void Timer(int) {
    stepWorld();
    glutTimerFunc(100, Timer, 0);
    glutPostRedisplay();
}

void MouseMoved(int, int) { glutPostRedisplay(); }
void MousePressedAndMoved(int, int) { glutPostRedisplay(); }

void MouseClicked(int button, int state, int x, int y) {
    float gx = static_cast<float>(x);
    float gy = static_cast<float>(Config::WIN_H - y);

    if (onStartScreen) {
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
            if (insideRect(gx, gy, Config::START_BTN_X, Config::START_BTN_Y, Config::BTN_W, Config::BTN_H)) {
                launchGameFromMenu();
            } else if (insideRect(gx, gy, Config::MENU_EXIT_X, Config::MENU_EXIT_Y, Config::BTN_W, Config::BTN_H)) {
                exit(0);
            }
        }
        glutPostRedisplay();
        return;
    }

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN && (match.lost || match.won)) {
        if (insideRect(gx, gy, Config::RESTART_X, Config::BTN_Y, Config::BTN_W, Config::BTN_H)) startNewMatch();
        else if (insideRect(gx, gy, Config::EXIT_X, Config::BTN_Y, Config::BTN_W, Config::BTN_H)) exit(0);
    } else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        useNitro();
    }
    glutPostRedisplay();
}

int main(int argc, char* argv[]) {
    InitRandomizer();
    loadLeaderboard();
    startNewMatch();
    onStartScreen = true;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(Config::WIN_W, Config::WIN_H);
    glutCreateWindow("Rush Hour");
    SetCanvasSize(Config::WIN_W, Config::WIN_H);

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
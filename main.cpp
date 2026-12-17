#include <SDL2/SDL.h>
#include <emscripten.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>

const int SCREEN_W = 800;
const int SCREEN_H = 600;
const int WORLD_W = 2000;
const int WORLD_H = 2000;

struct Car {
    float x, y;
    float vx, vy;
    float angle;
    float speed;
    float w, h;
    Uint8 r, g, b;
    bool isPolice;
};

struct Pedestrian {
    float x, y;
    float vx, vy;
    bool alive;
};

struct Building {
    SDL_Rect rect;
    Uint8 r, g, b;
};

SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;

Car player = {400.0f, 400.0f, 0.0f, 0.0f, 0.0f, 0.0f, 36.0f, 18.0f, 230, 40, 40, false};
std::vector<Car> cops;
std::vector<Pedestrian> peds;
std::vector<Building> buildings;

int wantedLevel = 0;
int score = 0;
float sirenTimer = 0.0f;

bool checkRectCollision(float x, float y, float radius, const SDL_Rect& b) {
    float closestX = std::fmax(b.x, std::fmin(x, b.x + b.w));
    float closestY = std::fmax(b.y, std::fmin(y, b.y + b.h));
    float dx = x - closestX;
    float dy = y - closestY;
    return (dx * dx + dy * dy) < (radius * radius);
}

void spawnPolice() {
    float angle = (rand() % 360) * 3.14159f / 180.0f;
    float spawnX = player.x + cosf(angle) * 550.0f;
    float spawnY = player.y + sinf(angle) * 550.0f;
    spawnX = std::fmax(50.0f, std::fmin((float)WORLD_W - 50.0f, spawnX));
    spawnY = std::fmax(50.0f, std::fmin((float)WORLD_H - 50.0f, spawnY));
    cops.push_back({spawnX, spawnY, 0, 0, 0, 0, 36.0f, 18.0f, 30, 80, 220, true});
}

void initWorld() {
    srand((unsigned int)time(nullptr));
    // Generate city blocks separated by wide streets
    for (int gx = 150; gx < WORLD_W - 250; gx += 350) {
        for (int gy = 150; gy < WORLD_H - 250; gy += 350) {
            Uint8 shade = 70 + (rand() % 40);
            buildings.push_back({{gx, gy, 220, 220}, shade, shade, (Uint8)(shade + 10)});
        }
    }
    // Spawn pedestrians on sidewalks
    for (int i = 0; i < 45; ++i) {
        float px = (float)(100 + rand() % (WORLD_W - 200));
        float py = (float)(100 + rand() % (WORLD_H - 200));
        float ang = (rand() % 360) * 3.14159f / 180.0f;
        peds.push_back({px, py, cosf(ang) * 0.8f, sinf(ang) * 0.8f, true});
    }
}

void drawRotatedCar(const Car& c, float camX, float camY) {
    SDL_Texture* tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, (int)c.w, (int)c.h);
    SDL_SetRenderTarget(renderer, tex);

    // Car body
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
    SDL_RenderClear(renderer);

    // Windshield
    SDL_SetRenderDrawColor(renderer, 30, 40, 50, 255);
    SDL_Rect windshield = {(int)(c.w * 0.55f), 2, (int)(c.w * 0.22f), (int)(c.h - 4)};
    SDL_RenderFillRect(renderer, &windshield);

    // Police lightbar
    if (c.isPolice) {
        bool flash = ((int)(sirenTimer * 10) % 2) == 0;
        SDL_SetRenderDrawColor(renderer, flash ? 255 : 30, 30, flash ? 30 : 255, 255);
        SDL_Rect lightbar = {(int)(c.w * 0.4f), 2, 5, (int)(c.h - 4)};
        SDL_RenderFillRect(renderer, &lightbar);
    }

    SDL_SetRenderTarget(renderer, nullptr);

    SDL_Rect dst = {(int)(c.x - c.w / 2.0f - camX), (int)(c.y - c.h / 2.0f - camY), (int)c.w, (int)c.h};
    double deg = c.angle * 180.0 / 3.14159265;
    SDL_RenderCopyEx(renderer, tex, nullptr, &dst, deg, nullptr, SDL_FLIP_NONE);
    SDL_DestroyTexture(tex);
}

void gameLoop() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) emscripten_cancel_main_loop();
    }

    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    sirenTimer += 0.016f;

    // Player driving physics (GTA 1 top-down style)
    float accel = 0.25f;
    float maxSpeed = 7.5f;
    float friction = 0.96f;

    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) {
        player.speed += accel;
    } else if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) {
        player.speed -= accel * 0.8f;
    } else {
        player.speed *= friction;
    }

    // Handbrake drift
    float turnRate = 0.055f;
    if (keys[SDL_SCANCODE_SPACE]) {
        player.speed *= 0.92f;
        turnRate = 0.085f;
    }

    player.speed = std::fmax(-3.5f, std::fmin(maxSpeed, player.speed));

    if (std::fabs(player.speed) > 0.2f) {
        float dir = (player.speed >= 0) ? 1.0f : -1.0f;
        if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) player.angle -= turnRate * dir;
        if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) player.angle += turnRate * dir;
    }

    float nextX = player.x + cosf(player.angle) * player.speed;
    float nextY = player.y + sinf(player.angle) * player.speed;

    // Building & boundary collision
    bool hitWall = (nextX < 20 || nextX > WORLD_W - 20 || nextY < 20 || nextY > WORLD_H - 20);
    for (const auto& b : buildings) {
        if (checkRectCollision(nextX, nextY, 14.0f, b.rect)) {
            hitWall = true;
            break;
        }
    }

    if (!hitWall) {
        player.x = nextX;
        player.y = nextY;
    } else {
        player.speed = -player.speed * 0.4f;
    }

    // Update pedestrians
    for (auto& p : peds) {
        if (!p.alive) continue;
        p.x += p.vx;
        p.y += p.vy;
        if (p.x < 30 || p.x > WORLD_W - 30) p.vx = -p.vx;
        if (p.y < 30 || p.y > WORLD_H - 30) p.vy = -p.vy;

        // Check if hit by player car
        float dx = player.x - p.x;
        float dy = player.y - p.y;
        if ((dx * dx + dy * dy) < 400.0f && std::fabs(player.speed) > 2.0f) {
            p.alive = false;
            score += 100;
            if (wantedLevel < 5) wantedLevel++;
            if ((int)cops.size() < wantedLevel) spawnPolice();
        }
    }

    // Update police AI
    for (auto& cop : cops) {
        float targetAngle = atan2f(player.y - cop.y, player.x - cop.x);
        float diff = targetAngle - cop.angle;
        while (diff > 3.14159f) diff -= 6.28318f;
        while (diff < -3.14159f) diff += 6.28318f;
        cop.angle += diff * 0.06f;

        float cx = cop.x + cosf(cop.angle) * 5.2f;
        float cy = cop.y + sinf(cop.angle) * 5.2f;

        bool copHit = false;
        for (const auto& b : buildings) {
            if (checkRectCollision(cx, cy, 14.0f, b.rect)) {
                copHit = true;
                cop.angle += 1.2f;
                break;
            }
        }
        if (!copHit) {
            cop.x = cx;
            cop.y = cy;
        }

        // Busted check if police pin a slow player
        float pdx = player.x - cop.x;
        float pdy = player.y - cop.y;
        if ((pdx * pdx + pdy * pdy) < 650.0f && std::fabs(player.speed) < 1.2f) {
            // Reset on bust
            wantedLevel = 0;
            score = 0;
            cops.clear();
            player.x = 400.0f;
            player.y = 400.0f;
            player.speed = 0.0f;
            break;
        }
    }

    // Camera follows player
    float camX = std::fmax(0.0f, std::fmin((float)(WORLD_W - SCREEN_W), player.x - SCREEN_W / 2.0f));
    float camY = std::fmax(0.0f, std::fmin((float)(WORLD_H - SCREEN_H), player.y - SCREEN_H / 2.0f));

    // Render asphalt background
    SDL_SetRenderDrawColor(renderer, 45, 45, 50, 255);
    SDL_RenderClear(renderer);

    // Road grid markings
    SDL_SetRenderDrawColor(renderer, 200, 180, 50, 255);
    for (int x = 85; x < WORLD_W; x += 350) {
        SDL_RenderDrawLine(renderer, (int)(x - camX), 0, (int)(x - camX), SCREEN_H);
    }
    for (int y = 85; y < WORLD_H; y += 350) {
        SDL_RenderDrawLine(renderer, 0, (int)(y - camY), SCREEN_W, (int)(y - camY));
    }

    // Render buildings + 3D roof depth offset (classic GTA 1 look)
    for (const auto& b : buildings) {
        SDL_Rect base = {(int)(b.rect.x - camX), (int)(b.rect.y - camY), b.rect.w, b.rect.h};
        SDL_SetRenderDrawColor(renderer, b.r - 25, b.g - 25, b.b - 25, 255);
        SDL_RenderFillRect(renderer, &base);

        // Parallax rooftop shift
        float roofShiftX = (b.rect.x + b.rect.w / 2.0f - (camX + SCREEN_W / 2.0f)) * 0.06f;
        float roofShiftY = (b.rect.y + b.rect.h / 2.0f - (camY + SCREEN_H / 2.0f)) * 0.06f;
        SDL_Rect roof = {(int)(base.x + roofShiftX), (int)(base.y + roofShiftY), b.rect.w, b.rect.h};
        SDL_SetRenderDrawColor(renderer, b.r + 20, b.g + 20, b.b + 20, 255);
        SDL_RenderFillRect(renderer, &roof);
    }

    // Render pedestrians
    for (const auto& p : peds) {
        SDL_Rect pr = {(int)(p.x - 4 - camX), (int)(p.y - 4 - camY), 8, 8};
        if (p.alive) {
            SDL_SetRenderDrawColor(renderer, 240, 200, 150, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 160, 20, 20, 255);
        }
        SDL_RenderFillRect(renderer, &pr);
    }

    // Render cars
    for (const auto& cop : cops) drawRotatedCar(cop, camX, camY);
    drawRotatedCar(player, camX, camY);

    // HUD: Wanted Stars (Top Right)
    for (int i = 0; i < 5; ++i) {
        SDL_Rect star = {SCREEN_W - 180 + (i * 32), 20, 22, 22};
        if (i < wantedLevel) {
            SDL_SetRenderDrawColor(renderer, 255, 215, 0, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 90, 90, 90, 255);
        }
        SDL_RenderFillRect(renderer, &star);
    }

    SDL_RenderPresent(renderer);
}

int main() {
    SDL_Init(SDL_INIT_VIDEO);
    window = SDL_CreateWindow("GTA 1 WebAssembly", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_W, SCREEN_H, 0);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    initWorld();
    emscripten_set_main_loop(gameLoop, 60, 1);
    return 0;
}

#include <SDL2/SDL.h>
#include <emscripten.h>
#include <cmath>
#include <vector>

struct Rect { float x, y, w, h; };

// Player Car State
float carX = 400.0f, carY = 300.0f;
float carAngle = 0.0f;
float carSpeed = 0.0f;
const float MAX_SPEED = 6.0f;
const float ACCEL = 0.2f;
const float FRICTION = 0.05f;
const float TURN_SPEED = 0.06f;

// City Buildings (Collision Blocks)
std::vector<Rect> buildings = {
    {100, 100, 150, 150}, {350, 80, 200, 120}, {650, 100, 120, 180},
    {100, 380, 180, 140}, {380, 400, 140, 140}, {600, 360, 160, 180}
};

SDL_Window* window;
SDL_Renderer* renderer;

bool checkCollision(float x, float y) {
    for (const auto& b : buildings) {
        if (x + 12 > b.x && x - 12 < b.x + b.w &&
            y + 12 > b.y && y - 12 < b.y + b.h) {
            return true;
        }
    }
    return (x < 15 || x > 785 || y < 15 || y > 585);
}

void gameLoop() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) emscripten_cancel_main_loop();
    }

    const Uint8* keys = SDL_GetKeyboardState(NULL);

    // Acceleration & Braking
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) carSpeed += ACCEL;
    else if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) carSpeed -= ACCEL;
    else {
        if (carSpeed > 0) carSpeed = std::max(0.0f, carSpeed - FRICTION);
        if (carSpeed < 0) carSpeed = std::min(0.0f, carSpeed + FRICTION);
    }

    // Clamp Speed
    if (carSpeed > MAX_SPEED) carSpeed = MAX_SPEED;
    if (carSpeed < -MAX_SPEED / 2) carSpeed = -MAX_SPEED / 2;

    // Steering (only turn when moving)
    if (std::abs(carSpeed) > 0.1f) {
        float dir = (carSpeed > 0) ? 1.0f : -1.0f;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) carAngle -= TURN_SPEED * dir;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) carAngle += TURN_SPEED * dir;
    }

    // Movement & Collision
    float nextX = carX + std::cos(carAngle) * carSpeed;
    float nextY = carY + std::sin(carAngle) * carSpeed;

    if (!checkCollision(nextX, carY)) carX = nextX;
    else carSpeed *= -0.5f; // Bounce off walls

    if (!checkCollision(carX, nextY)) carY = nextY;
    else carSpeed *= -0.5f;

    // --- RENDERING ---
    // Asphalt Road Background
    SDL_SetRenderDrawColor(renderer, 45, 45, 50, 255);
    SDL_RenderClear(renderer);

    // Road Lines
    SDL_SetRenderDrawColor(renderer, 200, 180, 50, 255);
    for (int i = 0; i < 800; i += 40) {
        SDL_Rect lineH = {i, 300, 20, 4};
        SDL_RenderFillRect(renderer, &lineH);
    }
    for (int i = 0; i < 600; i += 40) {
        SDL_Rect lineV = {310, i, 4, 20};
        SDL_RenderFillRect(renderer, &lineV);
    }

    // Draw Buildings (Roofs + Shadows)
    for (const auto& b : buildings) {
        SDL_Rect shadow = {(int)b.x + 8, (int)b.y + 8, (int)b.w, (int)b.h};
        SDL_SetRenderDrawColor(renderer, 20, 20, 25, 255);
        SDL_RenderFillRect(renderer, &shadow);

        SDL_Rect roof = {(int)b.x, (int)b.y, (int)b.w, (int)b.h};
        SDL_SetRenderDrawColor(renderer, 110, 115, 125, 255);
        SDL_RenderFillRect(renderer, &roof);
    }

    // Draw Rotated Player Car
    SDL_Point corners[5];
    float cosA = std::cos(carAngle), sinA = std::sin(carAngle);
    float hw = 16.0f, hh = 9.0f; // Half-width and half-height
    float dx[4] = {-hw, hw, hw, -hw};
    float dy[4] = {-hh, -hh, hh, hh};

    for (int i = 0; i < 4; i++) {
        corners[i].x = (int)(carX + dx[i] * cosA - dy[i] * sinA);
        corners[i].y = (int)(carY + dx[i] * sinA + dy[i] * cosA);
    }
    corners[4] = corners[0];

    // Car Body (Red) & Headlights
    SDL_SetRenderDrawColor(renderer, 220, 40, 40, 255);
    SDL_RenderDrawLines(renderer, corners, 5);
    
    // Fill inner car core
    SDL_Rect core = {(int)carX - 7, (int)carY - 7, 14, 14};
    SDL_RenderFillRect(renderer, &core);

    // Front Bumper Indicator (Yellow)
    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
    SDL_RenderDrawLine(renderer, corners[1].x, corners[1].y, corners[2].x, corners[2].y);

    SDL_RenderPresent(renderer);
}

int main() {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_CreateWindowAndRenderer(800, 600, 0, &window, &renderer);
    emscripten_set_main_loop(gameLoop, 60, 1);
    return 0;
}

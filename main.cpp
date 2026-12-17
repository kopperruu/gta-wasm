cpp
#include <SDL2/SDL.h>
#include <emscripten.h>
#include <cmath>

// Car state
float carX = 400.0f, carY = 300.0f;
float carAngle = 0.0f;
float carSpeed = 0.0f;

SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;

// Simple city buildings (x, y, width, height)
SDL_Rect buildings[] = {
    {100, 100, 180, 180},
    {520, 100, 180, 180},
    {100, 380, 180, 180},
    {520, 380, 180, 180}
};

void gameLoop() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) emscripten_cancel_main_loop();
    }

    const Uint8* keys = SDL_GetKeyboardState(NULL);

    // Acceleration & Braking (Up / Down or W / S)
    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) carSpeed += 0.2f;
    else if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) carSpeed -= 0.15f;
    else carSpeed *= 0.96f; // Friction

    // Cap speed
    if (carSpeed > 6.0f) carSpeed = 6.0f;
    if (carSpeed < -3.0f) carSpeed = -3.0f;

    // Steering (only turns when moving, like GTA 1)
    if (std::abs(carSpeed) > 0.2f) {
        float turnDir = (carSpeed > 0) ? 1.0f : -1.0f;
        if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) carAngle -= 0.05f * turnDir;
        if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) carAngle += 0.05f * turnDir;
    }

    // Move car
    float nextX = carX + std::cos(carAngle) * carSpeed;
    float nextY = carY + std::sin(carAngle) * carSpeed;

    // Basic collision with buildings
    SDL_Rect carHitbox = {(int)nextX - 10, (int)nextY - 10, 20, 20};
    bool crashed = false;
    for (const auto& b : buildings) {
        if (SDL_HasIntersection(&carHitbox, &b)) {
            crashed = true;
            carSpeed = -carSpeed * 0.5f; // Bounce back
            break;
        }
    }

    if (!crashed) {
        carX = nextX;
        carY = nextY;
    }

    // Clear screen (Asphalt gray)
    SDL_SetRenderDrawColor(renderer, 50, 50, 55, 255);
    SDL_RenderClear(renderer);

    // Draw road lines
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
    SDL_RenderDrawLine(renderer, 400, 0, 400, 600);
    SDL_RenderDrawLine(renderer, 0, 330, 800, 330);

    // Draw buildings (Red/Brown rooftops)
    SDL_SetRenderDrawColor(renderer, 150, 60, 50, 255);
    for (const auto& b : buildings) {
        SDL_RenderFillRect(renderer, &b);
    }

    // Draw player car (Yellow)
    SDL_SetRenderDrawColor(renderer, 255, 215, 0, 255);
    SDL_Rect carRect = {(int)carX - 12, (int)carY - 8, 24, 16};
    SDL_RenderFillRect(renderer, &carRect);

    // Draw headlights direction indicator
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    int frontX = (int)(carX + std::cos(carAngle) * 15);
    int frontY = (int)(carY + std::sin(carAngle) * 15);
    SDL_RenderDrawLine(renderer, (int)carX, (int)carY, frontX, frontY);

    SDL_RenderPresent(renderer);
}

int main() {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_CreateWindowAndRenderer(800, 600, 0, &window, &renderer);
    emscripten_set_main_loop(gameLoop, 60, 1);
    return 0;
}

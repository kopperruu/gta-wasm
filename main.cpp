#include <emscripten.h>
#include <emscripten/html5.h>
#include <cmath>

struct Entity {
    float x, y, angle, speed;
    bool inCar;
};

Entity player = {400.0f, 300.0f, 0.0f, 0.0f, false};
Entity car = {460.0f, 300.0f, 0.0f, 0.0f, false};
bool keys[256] = {false};

EM_BOOL key_callback(int eventType, const EmscriptenKeyboardEvent *e, void *userData) {
    bool isDown = (eventType == EMSCRIPTEN_EVENT_KEYDOWN);
    if (e->keyCode < 256) keys[e->keyCode] = isDown;

    // Press 'E' (69) or 'Enter' (13) to enter/exit car
    if (isDown && (e->keyCode == 69 || e->keyCode == 13)) {
        if (player.inCar) {
            player.inCar = false;
            player.x = car.x - std::sin(car.angle) * 35.0f;
            player.y = car.y + std::cos(car.angle) * 35.0f;
        } else {
            float dx = player.x - car.x;
            float dy = player.y - car.y;
            if (std::sqrt(dx*dx + dy*dy) < 55.0f) {
                player.inCar = true;
            }
        }
    }
    return EM_TRUE;
}

void game_loop() {
    if (player.inCar) {
        if (keys[38] || keys[87]) car.speed += 0.25f; // Up / W
        if (keys[40] || keys[83]) car.speed -= 0.20f; // Down / S
        car.speed *= 0.96f; // Friction

        if (std::abs(car.speed) > 0.2f) {
            float dir = (car.speed > 0) ? 1.0f : -1.0f;
            if (keys[37] || keys[65]) car.angle -= 0.05f * dir; // Left / A
            if (keys[39] || keys[68]) car.angle += 0.05f * dir; // Right / D
        }
        car.x += std::cos(car.angle) * car.speed;
        car.y += std::sin(car.angle) * car.speed;
        player.x = car.x;
        player.y = car.y;
    } else {
        float moveSpeed = 3.0f;
        if (keys[38] || keys[87]) player.y -= moveSpeed;
        if (keys[40] || keys[83]) player.y += moveSpeed;
        if (keys[37] || keys[65]) player.x -= moveSpeed;
        if (keys[39] || keys[68]) player.x += moveSpeed;
        car.speed *= 0.92f;
        car.x += std::cos(car.angle) * car.speed;
        car.y += std::sin(car.angle) * car.speed;
    }

    // Render directly to HTML5 Canvas via JS bridge
    EM_ASM({
        const canvas = document.getElementById('canvas');
        const ctx = canvas.getContext('2d');
        
        // City Asphalt & Roads
        ctx.fillStyle = '#2b2b2b';
        ctx.fillRect(0, 0, canvas.width, canvas.height);
        
        // Road markings
        ctx.strokeStyle = '#e6b800';
        ctx.setLineDash([20, 15]);
        ctx.lineWidth = 4;
        ctx.strokeRect(100, 100, 600, 400);
        ctx.setLineDash([]);

        // Buildings (Top-down roofs)
        ctx.fillStyle = '#555555';
        ctx.fillRect(160, 160, 200, 120);
        ctx.fillRect(440, 160, 200, 120);
        ctx.fillRect(160, 320, 480, 120);

        // Draw Car
        ctx.save();
        ctx.translate($0, $1);
        ctx.rotate($2);
        ctx.fillStyle = '#d9381e';
        ctx.fillRect(-22, -12, 44, 24);
        ctx.fillStyle = '#87ceeb'; // Windshield
        ctx.fillRect(6, -9, 8, 18);
        ctx.restore();

        // Draw Player (if on foot)
        if (!$3) {
            ctx.fillStyle = '#ffcc00';
            ctx.beginPath();
            ctx.arc($4, $5, 8, 0, Math.PI * 2);
            ctx.fill();
        }
    }, car.x, car.y, car.angle, player.inCar, player.x, player.y);
}

int main() {
    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, 1, key_callback);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, 1, key_callback);
    emscripten_set_main_loop(game_loop, 60, 1);
    return 0;
}

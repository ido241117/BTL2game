#include <SDL3/SDL.h>
#include <iostream>
#include <cmath>
#include <random>

const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 800;
const int FPS = 60;

// Colors
struct Color {
    Uint8 r, g, b, a;
    Color(Uint8 r = 0, Uint8 g = 0, Uint8 b = 0, Uint8 a = 255) : r(r), g(g), b(b), a(a) {}
};

const Color BLACK(0, 0, 0);
const Color WHITE(255, 255, 255);
const Color CYAN(0, 255, 255);
const Color GREEN(50, 205, 50);
const Color RED(255, 69, 0);
const Color PURPLE(138, 43, 226);
const Color GOLD(255, 215, 0);

// Helper function to draw circle
void drawCircle(SDL_Renderer* renderer, int x, int y, int radius) {
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius) {
                SDL_RenderPoint(renderer, x + dx, y + dy);
            }
        }
    }
}

// Helper function to draw filled circle
void drawFilledCircle(SDL_Renderer* renderer, int x, int y, int radius) {
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius) {
                SDL_RenderPoint(renderer, x + dx, y + dy);
            }
        }
    }
}

// Ball class
class Ball {
public:
    float x, y;
    float vx, vy;
    int size;
    float speed;
    
    Ball(float x, float y, float speed = 8.0f) : x(x), y(y), speed(speed), size(8) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_real_distribution<> angleDist(-0.5, 0.5);
        static std::uniform_int_distribution<> directionDist(0, 1);
        
        float direction = directionDist(gen) == 0 ? -1 : 1;
        vx = speed * direction;
        vy = speed * angleDist(gen);
    }
    
    void update() {
        x += vx;
        y += vy;
        
        // Wall collision (top and bottom)
        if (y <= size || y >= SCREEN_HEIGHT - size) {
            vy *= -1;
            y = std::max((float)size, std::min((float)(SCREEN_HEIGHT - size), y));
        }
    }
    
    bool paddleCollision(float paddleX, float paddleY, float paddleW, float paddleH) {
        if (x - size < paddleX + paddleW && x + size > paddleX &&
            y - size < paddleY + paddleH && y + size > paddleY) {
            
            // Calculate hit position relative to paddle center
            float paddleCenterY = paddleY + paddleH / 2;
            float hitPos = (y - paddleCenterY) / (paddleH / 2);
            hitPos = std::max(-1.0f, std::min(1.0f, hitPos));
            
            // Reverse horizontal direction
            vx *= -1;
            
            // Adjust vertical velocity based on hit position
            vy = hitPos * speed * 0.75f;
            
            // Increase speed slightly
            float currentSpeed = std::sqrt(vx * vx + vy * vy);
            if (currentSpeed < speed * 2) {
                vx *= 1.05f;
                vy *= 1.05f;
            }
            
            // Move ball away from paddle
            if (paddleX < SCREEN_WIDTH / 2) {
                x = paddleX + paddleW + size;
            } else {
                x = paddleX - size;
            }
            
            return true;
        }
        return false;
    }
    
    void reset() {
        x = SCREEN_WIDTH / 2;
        y = SCREEN_HEIGHT / 2;
        
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_real_distribution<> angleDist(-0.5, 0.5);
        static std::uniform_int_distribution<> directionDist(0, 1);
        
        float direction = directionDist(gen) == 0 ? -1 : 1;
        vx = speed * direction;
        vy = speed * angleDist(gen);
    }
    
    void draw(SDL_Renderer* renderer) {
        SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
        drawFilledCircle(renderer, (int)x, (int)y, size);
        SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, CYAN.a);
        drawCircle(renderer, (int)x, (int)y, size);
    }
};

// Paddle class
class Paddle {
public:
    float x, y;
    int width, height;
    float speed;
    bool isPlayer;
    
    Paddle(float x, float y, bool isPlayer = true) : x(x), y(y), width(15), height(100), speed(8), isPlayer(isPlayer) {}
    
    void update(const bool* keys, const Ball* ball = nullptr) {
        if (isPlayer && keys) {
            if (keys[SDL_SCANCODE_UP] && y > 0) {
                y -= speed;
            }
            if (keys[SDL_SCANCODE_DOWN] && y < SCREEN_HEIGHT - height) {
                y += speed;
            }
        } else if (!isPlayer && ball) {
            // Simple AI
            float targetY = ball->y - height / 2;
            if (std::abs(targetY - y) > 5) {
                if (targetY > y) {
                    y += speed * 0.5f;
                } else {
                    y -= speed * 0.5f;
                }
            }
        }
        
        // Keep paddle within bounds
        y = std::max(0.0f, std::min((float)(SCREEN_HEIGHT - height), y));
    }
    
    void draw(SDL_Renderer* renderer) {
        SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
        SDL_FRect rect = {x, y, (float)width, (float)height};
        SDL_RenderFillRect(renderer, &rect);
    }
};

// Game class
class Game {
public:
    Game() : window(nullptr), renderer(nullptr), running(true), 
             player1Score(0), player2Score(0) {
        paddle1 = new Paddle(SCREEN_WIDTH - 45, SCREEN_HEIGHT / 2 - 50, true);
        paddle2 = new Paddle(30, SCREEN_HEIGHT / 2 - 50, false);
        ball = new Ball(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    }
    
    ~Game() {
        delete paddle1;
        delete paddle2;
        delete ball;
    }
    
    bool init() {
        if (SDL_Init(SDL_INIT_VIDEO) < 0) {
            std::cerr << "SDL could not initialize! SDL Error: " << SDL_GetError() << std::endl;
            return false;
        }
        
        window = SDL_CreateWindow("Simple Ping Pong", SCREEN_WIDTH, SCREEN_HEIGHT, 0);
        if (!window) {
            std::cerr << "Window could not be created! SDL Error: " << SDL_GetError() << std::endl;
            return false;
        }
        
        renderer = SDL_CreateRenderer(window, nullptr);
        if (!renderer) {
            std::cerr << "Renderer could not be created! SDL Error: " << SDL_GetError() << std::endl;
            return false;
        }
        
        return true;
    }
    
    void run() {
        Uint64 lastTime = SDL_GetTicks();
        const Uint64 targetFrameTime = 1000 / FPS;
        
        while (running) {
            Uint64 currentTime = SDL_GetTicks();
            Uint64 deltaTime = currentTime - lastTime;
            
            if (deltaTime >= targetFrameTime) {
                handleEvents();
                update();
                draw();
                lastTime = currentTime;
            }
        }
    }
    
    void cleanup() {
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
    }
    
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    bool running;
    
    Paddle* paddle1;
    Paddle* paddle2;
    Ball* ball;
    
    int player1Score;
    int player2Score;
    
    void handleEvents() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }
    }
    
    void update() {
        const bool* keys = SDL_GetKeyboardState(nullptr);
        
        // Update paddles
        paddle1->update(keys);
        paddle2->update(nullptr, ball);
        
        // Update ball
        ball->update();
        
        // Paddle collisions
        if (ball->paddleCollision(paddle1->x, paddle1->y, paddle1->width, paddle1->height)) {
            // Hit sound effect could go here
        }
        
        if (ball->paddleCollision(paddle2->x, paddle2->y, paddle2->width, paddle2->height)) {
            // Hit sound effect could go here
        }
        
        // Score when ball goes off screen
        if (ball->x < 0) {
            player1Score++;
            ball->reset();
        } else if (ball->x > SCREEN_WIDTH) {
            player2Score++;
            ball->reset();
        }
    }
    
    void draw() {
        // Clear screen
        SDL_SetRenderDrawColor(renderer, BLACK.r, BLACK.g, BLACK.b, BLACK.a);
        SDL_RenderClear(renderer);
        
        // Draw center line
        for (int y = 0; y < SCREEN_HEIGHT; y += 20) {
            SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
            SDL_FRect rect = {SCREEN_WIDTH/2 - 2, (float)y, 4, 10};
            SDL_RenderFillRect(renderer, &rect);
        }
        
        // Draw paddles
        paddle1->draw(renderer);
        paddle2->draw(renderer);
        
        // Draw ball
        ball->draw(renderer);
        
        // Draw scores (simplified - just rectangles)
        SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, CYAN.a);
        SDL_FRect score1 = {SCREEN_WIDTH/2 + 20, 40, 50, 40};
        SDL_RenderFillRect(renderer, &score1);
        SDL_SetRenderDrawColor(renderer, PURPLE.r, PURPLE.g, PURPLE.b, PURPLE.a);
        SDL_FRect score2 = {SCREEN_WIDTH/2 - 70, 40, 50, 40};
        SDL_RenderFillRect(renderer, &score2);
        
        SDL_RenderPresent(renderer);
    }
};

int main(int argc, char* argv[]) {
    Game game;
    
    if (!game.init()) {
        std::cerr << "Failed to initialize game!" << std::endl;
        return -1;
    }
    
    game.run();
    game.cleanup();
    
    return 0;
}

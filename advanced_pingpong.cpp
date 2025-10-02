#include <SDL3/SDL.h>
#include <iostream>
#include <cmath>
#include <random>
#include <vector>
#include <string>
#include <algorithm>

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
const Color BLUE(100, 149, 237);
const Color PINK(255, 20, 147);

// Game states
enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER
};

enum class Difficulty {
    EASY,
    MEDIUM,
    HARD
};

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

// Particle class
class Particle {
public:
    float x, y;
    float vx, vy;
    Color color;
    int lifetime;
    int maxLifetime;
    int size;
    
    Particle(float x, float y, const Color& color, float vx, float vy, int lifetime = 60) 
        : x(x), y(y), vx(vx), vy(vy), color(color), lifetime(lifetime), maxLifetime(lifetime) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> sizeDist(2, 5);
        size = sizeDist(gen);
    }
    
    void update() {
        x += vx;
        y += vy;
        lifetime--;
        
        // Fade out effect
        float alpha = (float)lifetime / maxLifetime;
        color.a = (Uint8)(255 * alpha);
    }
    
    void draw(SDL_Renderer* renderer) {
        if (lifetime > 0) {
            SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
            drawFilledCircle(renderer, (int)x, (int)y, size);
        }
    }
    
    bool isAlive() const {
        return lifetime > 0;
    }
};

// Star class for background
class Star {
public:
    float x, y;
    float speed;
    int size;
    int brightness;
    
    Star() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> xDist(0, SCREEN_WIDTH);
        static std::uniform_int_distribution<> yDist(0, SCREEN_HEIGHT);
        static std::uniform_real_distribution<> speedDist(0.1f, 1.0f);
        static std::uniform_int_distribution<> sizeDist(1, 3);
        static std::uniform_int_distribution<> brightnessDist(100, 255);
        
        x = xDist(gen);
        y = yDist(gen);
        speed = speedDist(gen);
        size = sizeDist(gen);
        brightness = brightnessDist(gen);
    }
    
    void update() {
        y += speed;
        if (y > SCREEN_HEIGHT) {
            y = 0;
            static std::random_device rd;
            static std::mt19937 gen(rd());
            static std::uniform_int_distribution<> xDist(0, SCREEN_WIDTH);
            x = xDist(gen);
        }
    }
    
    void draw(SDL_Renderer* renderer) {
        SDL_SetRenderDrawColor(renderer, brightness, brightness, brightness, 255);
        drawFilledCircle(renderer, (int)x, (int)y, size);
    }
};

// Ball class
class Ball {
public:
    float x, y;
    float vx, vy;
    int size;
    float speed;
    std::vector<std::pair<float, float>> trail;
    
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
        
        // Add to trail
        trail.push_back({x, y});
        if (trail.size() > 10) {
            trail.erase(trail.begin());
        }
        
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
        trail.clear();
    }
    
    void draw(SDL_Renderer* renderer) {
        // Draw trail
        for (size_t i = 0; i < trail.size(); i++) {
            float alpha = (float)i / trail.size() * 0.3f;
            SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, (Uint8)(255 * alpha));
            drawFilledCircle(renderer, (int)trail[i].first, (int)trail[i].second, size);
        }
        
        // Draw ball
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
    
    void update(const bool* keys, const Ball* ball = nullptr, Difficulty difficulty = Difficulty::MEDIUM) {
        if (isPlayer && keys) {
            if (keys[SDL_SCANCODE_UP] && y > 0) {
                y -= speed;
            }
            if (keys[SDL_SCANCODE_DOWN] && y < SCREEN_HEIGHT - height) {
                y += speed;
            }
        } else if (!isPlayer && ball) {
            // AI with difficulty
            float targetY = ball->y - height / 2;
            float speedFactor;
            int predictionError;
            
            switch (difficulty) {
                case Difficulty::EASY:
                    speedFactor = 0.2f;
                    predictionError = rand() % 61 - 30; // -30 to 30
                    break;
                case Difficulty::MEDIUM:
                    speedFactor = 0.5f;
                    predictionError = rand() % 31 - 15; // -15 to 15
                    break;
                case Difficulty::HARD:
                    speedFactor = 1.0f;
                    predictionError = rand() % 11 - 5; // -5 to 5
                    break;
            }
            
            targetY += predictionError;
            
            if (std::abs(targetY - y) > 5) {
                if (targetY > y) {
                    y += speed * speedFactor;
                } else {
                    y -= speed * speedFactor;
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
    Game() : window(nullptr), renderer(nullptr), state(GameState::MENU), 
             running(true), gameMode("vs_computer"), difficulty(Difficulty::MEDIUM),
             player1Score(0), player2Score(0), menuTime(0), menuPulse(0.0f) {
        
        // Initialize stars
        stars.resize(100);
        for (auto& star : stars) {
            star = Star();
        }
        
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
        
        window = SDL_CreateWindow("Advanced Ping Pong", SCREEN_WIDTH, SCREEN_HEIGHT, 0);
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
    
    GameState state;
    std::string gameMode;
    Difficulty difficulty;
    
    std::vector<Star> stars;
    std::vector<Particle> particles;
    
    Paddle* paddle1;
    Paddle* paddle2;
    Ball* ball;
    
    int player1Score;
    int player2Score;
    int menuTime;
    float menuPulse;
    
    void handleEvents() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN) {
                if (state == GameState::MENU) {
                    handleMenuInput(event.key.key);
                } else if (state == GameState::PLAYING) {
                    if (event.key.key == SDLK_SPACE) {
                        state = GameState::PAUSED;
                    }
                } else if (state == GameState::PAUSED) {
                    if (event.key.key == SDLK_SPACE) {
                        state = GameState::PLAYING;
                    } else if (event.key.key == SDLK_ESCAPE) {
                        state = GameState::MENU;
                    }
                } else if (state == GameState::GAME_OVER) {
                    if (event.key.key == SDLK_SPACE) {
                        resetGame();
                        state = GameState::PLAYING;
                    } else if (event.key.key == SDLK_ESCAPE) {
                        state = GameState::MENU;
                    }
                }
            }
        }
    }
    
    void handleMenuInput(SDL_Keycode key) {
        switch (key) {
            case SDLK_1:
                gameMode = "vs_computer";
                resetGame();
                state = GameState::PLAYING;
                break;
            case SDLK_2:
                gameMode = "vs_human";
                resetGame();
                state = GameState::PLAYING;
                break;
            case SDLK_E:
                difficulty = Difficulty::EASY;
                break;
            case SDLK_M:
                difficulty = Difficulty::MEDIUM;
                break;
            case SDLK_H:
                difficulty = Difficulty::HARD;
                break;
            case SDLK_ESCAPE:
                running = false;
                break;
        }
    }
    
    void update() {
        // Update background stars
        for (auto& star : stars) {
            star.update();
        }
        
        // Update particles
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return !p.isAlive(); }), particles.end());
        
        for (auto& particle : particles) {
            particle.update();
        }
        
        if (state == GameState::MENU) {
            menuTime++;
            menuPulse = std::abs(std::sin(menuTime * 0.05f)) * 0.3f + 0.7f;
        } else if (state == GameState::PLAYING) {
            updateGameplay();
        }
    }
    
    void updateGameplay() {
        const bool* keys = SDL_GetKeyboardState(nullptr);
        
        // Update paddles
        paddle1->update(keys);
        
        if (gameMode == "vs_human") {
            // Player 2 controls (W/S keys)
            bool keysP2[SDL_SCANCODE_COUNT] = {false};
            keysP2[SDL_SCANCODE_W] = keys[SDL_SCANCODE_W];
            keysP2[SDL_SCANCODE_S] = keys[SDL_SCANCODE_S];
            paddle2->update(keysP2);
        } else {
            paddle2->update(nullptr, ball, difficulty);
        }
        
        // Update ball
        ball->update();
        
        // Paddle collisions
        if (ball->paddleCollision(paddle1->x, paddle1->y, paddle1->width, paddle1->height)) {
            addHitEffect(ball->x, ball->y);
        }
        
        if (ball->paddleCollision(paddle2->x, paddle2->y, paddle2->width, paddle2->height)) {
            addHitEffect(ball->x, ball->y);
        }
        
        // Score when ball goes off screen
        if (ball->x < 0) {
            player1Score++;
            ball->reset();
            if (player1Score >= 11) {
                state = GameState::GAME_OVER;
            }
        } else if (ball->x > SCREEN_WIDTH) {
            player2Score++;
            ball->reset();
            if (player2Score >= 11) {
                state = GameState::GAME_OVER;
            }
        }
    }
    
    void addHitEffect(float x, float y) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_real_distribution<> velDist(-5, 5);
        
        for (int i = 0; i < 10; i++) {
            float vx = velDist(gen);
            float vy = velDist(gen);
            particles.push_back(Particle(x, y, CYAN, vx, vy));
        }
    }
    
    void resetGame() {
        player1Score = 0;
        player2Score = 0;
        ball->reset();
        particles.clear();
    }
    
    void draw() {
        // Clear screen
        SDL_SetRenderDrawColor(renderer, BLACK.r, BLACK.g, BLACK.b, BLACK.a);
        SDL_RenderClear(renderer);
        
        // Draw background stars
        for (auto& star : stars) {
            star.draw(renderer);
        }
        
        switch (state) {
            case GameState::MENU:
                drawMenu();
                break;
            case GameState::PLAYING:
                drawGame();
                break;
            case GameState::PAUSED:
                drawGame();
                drawPauseOverlay();
                break;
            case GameState::GAME_OVER:
                drawGame();
                drawGameOver();
                break;
        }
        
        SDL_RenderPresent(renderer);
    }
    
    void drawMenu() {
        // Animated background gradient
        for (int y = 0; y < SCREEN_HEIGHT; y += 4) {
            float gradientFactor = (float)y / SCREEN_HEIGHT;
            Uint8 colorR = (Uint8)(20 + (30 * gradientFactor * menuPulse));
            Uint8 colorG = (Uint8)(10 + (50 * gradientFactor));
            Uint8 colorB = (Uint8)(40 + (60 * gradientFactor));
            
            SDL_SetRenderDrawColor(renderer, colorR, colorG, colorB, 255);
            SDL_FRect rect = {0, (float)y, SCREEN_WIDTH, 4};
            SDL_RenderFillRect(renderer, &rect);
        }
        
        // Title with rainbow effect
        std::string title = "ADVANCED PING PONG";
        Color rainbowColors[] = {
            Color(255, 100, 100), Color(255, 150, 0), Color(255, 255, 0),
            Color(100, 255, 100), Color(100, 150, 255), Color(150, 100, 255),
            Color(255, 100, 255)
        };
        
        float titleX = SCREEN_WIDTH / 2 - 300;
        for (size_t i = 0; i < title.length(); i++) {
            if (title[i] != ' ') {
                int colorIndex = (i + menuTime / 10) % 7;
                Color color = rainbowColors[colorIndex];
                Color pulseColor(color.r * menuPulse, color.g * menuPulse, color.b * menuPulse);
                
                // Draw character (simplified)
                SDL_SetRenderDrawColor(renderer, pulseColor.r, pulseColor.g, pulseColor.b, pulseColor.a);
                SDL_FRect charRect = {titleX + i * 35, 100, 30, 50};
                SDL_RenderFillRect(renderer, &charRect);
            }
        }
        
        // Menu options
        std::vector<std::pair<std::string, Color>> menuItems = {
            {"1. Play vs Computer", CYAN},
            {"2. Play vs Human", PURPLE},
            {"", WHITE}, // Spacer
            {"Difficulty: " + std::to_string((int)difficulty), GREEN},
            {"(Press E/M/H to change)", WHITE},
            {"", WHITE}, // Spacer
            {"SPACE: Pause Game", GOLD},
            {"ESC: Quit", RED}
        };
        
        float y = 300;
        for (const auto& item : menuItems) {
            if (!item.first.empty()) {
                // Draw menu item (simplified)
                SDL_SetRenderDrawColor(renderer, item.second.r, item.second.g, item.second.b, item.second.a);
                SDL_FRect itemRect = {SCREEN_WIDTH/2 - 200, y, 400, 30};
                SDL_RenderFillRect(renderer, &itemRect);
            }
            y += 40;
        }
        
        // Update and draw menu particles
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return !p.isAlive(); }), particles.end());
        
        for (auto& particle : particles) {
            particle.update();
            particle.draw(renderer);
        }
        
        // Add floating particles
        static std::random_device rd;
        static std::mt19937 gen(rd());
        if (gen() % 100 < 30) {
            float x = gen() % SCREEN_WIDTH;
            float y = gen() % SCREEN_HEIGHT;
            Color colors[] = {CYAN, PURPLE, GOLD, PINK};
            Color color = colors[gen() % 4];
            float vx = (gen() % 200 - 100) / 100.0f;
            float vy = (gen() % 150 - 200) / 100.0f;
            particles.push_back(Particle(x, y, color, vx, vy, 120));
        }
    }
    
    void drawGame() {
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
        
        // Draw particles
        for (auto& particle : particles) {
            particle.draw(renderer);
        }
        
        // Draw scores
        SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, CYAN.a);
        SDL_FRect score1 = {SCREEN_WIDTH/2 + 20, 40, 50, 40};
        SDL_RenderFillRect(renderer, &score1);
        SDL_SetRenderDrawColor(renderer, PINK.r, PINK.g, PINK.b, PINK.a);
        SDL_FRect score2 = {SCREEN_WIDTH/2 - 70, 40, 50, 40};
        SDL_RenderFillRect(renderer, &score2);
    }
    
    void drawPauseOverlay() {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
        SDL_FRect overlay = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &overlay);
        
        // Draw "PAUSED" text
        SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
        SDL_FRect pauseRect = {SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 - 30, 300, 60};
        SDL_RenderFillRect(renderer, &pauseRect);
    }
    
    void drawGameOver() {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
        SDL_FRect overlay = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &overlay);
        
        // Draw winner text
        std::string winner = (player1Score > player2Score) ? "PLAYER 1 WINS!" : "PLAYER 2 WINS!";
        SDL_SetRenderDrawColor(renderer, GOLD.r, GOLD.g, GOLD.b, GOLD.a);
        SDL_FRect winnerRect = {SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 - 50, 400, 50};
        SDL_RenderFillRect(renderer, &winnerRect);
        
        // Draw final score
        std::string finalScore = std::to_string(player1Score) + " - " + std::to_string(player2Score);
        SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
        SDL_FRect scoreRect = {SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2, 200, 30};
        SDL_RenderFillRect(renderer, &scoreRect);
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

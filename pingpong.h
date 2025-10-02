#ifndef PINGPONG_H
#define PINGPONG_H

#include <SDL3/SDL.h>
#include <SDL3/SDL_image.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <string>
#include <map>

// Game constants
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
    GAME_OVER,
    HIGH_SCORES
};

enum class Difficulty {
    EASY,
    MEDIUM,
    HARD
};

enum class PowerUpType {
    SPEED_BOOST,
    PADDLE_GROW,
    PADDLE_SHRINK,
    MULTI_BALL,
    SHIELD,
    FREEZE
};

// Vector2D class
class Vector2D {
public:
    float x, y;
    
    Vector2D(float x = 0, float y = 0) : x(x), y(y) {}
    
    Vector2D operator+(const Vector2D& other) const {
        return Vector2D(x + other.x, y + other.y);
    }
    
    Vector2D operator*(float scalar) const {
        return Vector2D(x * scalar, y * scalar);
    }
    
    float magnitude() const {
        return std::sqrt(x * x + y * y);
    }
    
    Vector2D normalize() const {
        float mag = magnitude();
        if (mag == 0) return Vector2D(0, 0);
        return Vector2D(x / mag, y / mag);
    }
};

// Particle class
class Particle {
public:
    float x, y;
    Vector2D velocity;
    Color color;
    int lifetime;
    int maxLifetime;
    int size;
    
    Particle(float x, float y, const Color& color, const Vector2D& velocity, int lifetime = 60);
    void update();
    void draw(SDL_Renderer* renderer) const;
    bool isAlive() const;
};

// Star class for background
class Star {
public:
    float x, y;
    float speed;
    int size;
    int brightness;
    
    Star();
    void update();
    void draw(SDL_Renderer* renderer) const;
};

// PowerUp class
class PowerUp {
public:
    float x, y;
    PowerUpType powerType;
    int size;
    int lifetime;
    float floatOffset;
    
    PowerUp(float x, float y, PowerUpType type);
    void update();
    void draw(SDL_Renderer* renderer) const;
    bool isAlive() const;
    SDL_FRect getRect() const;
    bool operator==(const PowerUp& other) const;
};

// Ball class
class Ball {
public:
    float x, y;
    Vector2D velocity;
    int size;
    float baseSpeed;
    float speedMultiplier;
    std::vector<Vector2D> trail;
    
    Ball(float x, float y, float speed = 8.0f);
    void update();
    bool paddleCollision(const SDL_FRect& paddleRect, float paddleCenterY);
    void resetPosition(int direction = 0);
    SDL_FRect getRect() const;
    void draw(SDL_Renderer* renderer) const;
};

// Paddle class
class Paddle {
public:
    float x, y;
    int width;
    int baseHeight;
    int height;
    float speed;
    bool isPlayer;
    std::map<PowerUpType, int> effects;
    bool shieldActive;
    int shieldDuration;
    
    Paddle(float x, float y, bool isPlayer = true);
    void update(const bool* keys, const Ball* ball = nullptr, Difficulty difficulty = Difficulty::MEDIUM);
    void applyEffect(PowerUpType effectType, int duration = 300);
    void removeEffect(PowerUpType effectType);
    SDL_FRect getRect() const;
    float getCenterY() const;
    void draw(SDL_Renderer* renderer);
    
private:
    void aiMove(const Ball* ball, Difficulty difficulty);
};

// Game class
class Game {
public:
    Game();
    ~Game();
    
    bool init();
    void run();
    void cleanup();
    
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    // Fonts removed for simplicity - using basic shapes for text
    
    GameState state;
    bool running;
    std::string gameMode;
    Difficulty difficulty;
    
    std::vector<Star> stars;
    std::vector<Particle> particles;
    std::vector<PowerUp> powerUps;
    std::vector<Ball> balls;
    
    Paddle* paddle1; // Right paddle (Player 1)
    Paddle* paddle2; // Left paddle (Player 2/Computer)
    
    int player1Score;
    int player2Score;
    int powerUpTimer;
    int powerUpSpawnInterval;
    int screenShake;
    int freezeTimer;
    int menuTime;
    float menuPulse;
    
    void handleEvents();
    void handleMenuInput(SDL_Keycode key);
    void update();
    void updateGameplay();
    void updatePowerUps();
    void spawnPowerUp();
    void applyPowerUp(PowerUpType powerType, Ball* ball);
    void addHitEffect(float x, float y);
    void addScoreEffect();
    void addPowerUpEffect(float x, float y);
    void resetGame();
    
    void draw();
    void drawMenu();
    void drawGame(float shakeX = 0, float shakeY = 0);
    void drawPauseOverlay();
    void drawGameOver();
    void drawHighScores();
    
    void saveHighScore();
    void loadHighScores();
};

#endif // PINGPONG_H

#include "pingpong.h"
#include <random>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Helper function to draw circle
void drawCircle(SDL_Renderer* renderer, int x, int y, int radius) {
    for (int i = 0; i < 360; i++) {
        float angle = i * M_PI / 180.0f;
        int px = x + radius * cos(angle);
        int py = y + radius * sin(angle);
        SDL_RenderPoint(renderer, px, py);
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

// Particle implementation
Particle::Particle(float x, float y, const Color& color, const Vector2D& velocity, int lifetime)
    : x(x), y(y), color(color), velocity(velocity), lifetime(lifetime), maxLifetime(lifetime) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> sizeDist(2, 5);
    size = sizeDist(gen);
}

void Particle::update() {
    x += velocity.x;
    y += velocity.y;
    lifetime--;
    
    // Fade out effect
    float alpha = (float)lifetime / maxLifetime;
    color.a = (Uint8)(255 * alpha);
}

void Particle::draw(SDL_Renderer* renderer) const {
    if (lifetime > 0) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        drawFilledCircle(renderer, (int)x, (int)y, size);
    }
}

bool Particle::isAlive() const {
    return lifetime > 0;
}

// Star implementation
Star::Star() {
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

void Star::update() {
    y += speed;
    if (y > SCREEN_HEIGHT) {
        y = 0;
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> xDist(0, SCREEN_WIDTH);
        x = xDist(gen);
    }
}

void Star::draw(SDL_Renderer* renderer) const {
    SDL_SetRenderDrawColor(renderer, brightness, brightness, brightness, 255);
    drawFilledCircle(renderer, (int)x, (int)y, size);
}

// PowerUp implementation
PowerUp::PowerUp(float x, float y, PowerUpType type) 
    : x(x), y(y), powerType(type), size(30), lifetime(300), floatOffset(0) {}

void PowerUp::update() {
    lifetime--;
    floatOffset += 0.1f;
    y += std::sin(floatOffset) * 0.5f;
}

void PowerUp::draw(SDL_Renderer* renderer) const {
    if (lifetime > 0) {
        Color color;
        switch (powerType) {
            case PowerUpType::SPEED_BOOST: color = CYAN; break;
            case PowerUpType::PADDLE_GROW: color = GREEN; break;
            case PowerUpType::PADDLE_SHRINK: color = RED; break;
            case PowerUpType::MULTI_BALL: color = PURPLE; break;
            case PowerUpType::SHIELD: color = GOLD; break;
            case PowerUpType::FREEZE: color = BLUE; break;
        }
        
        // Draw power-up with pulsing effect
        float pulse = std::abs(std::sin(floatOffset * 2)) * 5 + size;
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        drawCircle(renderer, (int)x, (int)y, (int)pulse);
        drawFilledCircle(renderer, (int)x, (int)y, size / 2);
    }
}

bool PowerUp::isAlive() const {
    return lifetime > 0;
}

SDL_FRect PowerUp::getRect() const {
    return {x - size, y - size, size * 2, size * 2};
}

bool PowerUp::operator==(const PowerUp& other) const {
    return x == other.x && y == other.y && powerType == other.powerType;
}

// Ball implementation
Ball::Ball(float x, float y, float speed) 
    : x(x), y(y), baseSpeed(speed), speedMultiplier(1.0f), size(8) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<> angleDist(-0.5, 0.5);
    static std::uniform_int_distribution<> directionDist(0, 1);
    
    float direction = directionDist(gen) == 0 ? -1 : 1;
    velocity = Vector2D(speed * direction, speed * angleDist(gen));
}

void Ball::update() {
    x += velocity.x * speedMultiplier;
    y += velocity.y * speedMultiplier;
    
    // Add to trail
    trail.push_back(Vector2D(x, y));
    if (trail.size() > 10) {
        trail.erase(trail.begin());
    }
    
    // Wall collision
    if (y <= size || y >= SCREEN_HEIGHT - size) {
        velocity.y *= -1;
        y = std::max((float)size, std::min((float)(SCREEN_HEIGHT - size), y));
    }
}

bool Ball::paddleCollision(const SDL_FRect& paddleRect, float paddleCenterY) {
    SDL_FRect ballRect = getRect();
    if (SDL_HasRectIntersectionFloat(&ballRect, &paddleRect)) {
        // Calculate hit position relative to paddle center
        float hitPos = (y - paddleCenterY) / (paddleRect.h / 2);
        hitPos = std::max(-1.0f, std::min(1.0f, hitPos));
        
        // Reverse horizontal direction
        velocity.x *= -1;
        
        // Adjust vertical velocity based on hit position
        velocity.y = hitPos * baseSpeed * 0.75f;
        
        // Increase speed slightly
        float currentSpeed = velocity.magnitude();
        if (currentSpeed < baseSpeed * 2) {
            velocity = velocity * 1.05f;
        }
        
        // Move ball away from paddle
        if (paddleRect.x < SCREEN_WIDTH / 2) {
            x = paddleRect.x + paddleRect.w + size;
        } else {
            x = paddleRect.x - size;
        }
        
        return true;
    }
    return false;
}

void Ball::resetPosition(int direction) {
    x = SCREEN_WIDTH / 2;
    y = SCREEN_HEIGHT / 2;
    
    if (direction == 0) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> directionDist(0, 1);
        direction = directionDist(gen) == 0 ? -1 : 1;
    }
    
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<> angleDist(-0.5, 0.5);
    
    velocity = Vector2D(baseSpeed * direction, baseSpeed * angleDist(gen));
    speedMultiplier = 1.0f;
    trail.clear();
}

SDL_FRect Ball::getRect() const {
    return {x - size, y - size, size * 2, size * 2};
}

void Ball::draw(SDL_Renderer* renderer) const {
    // Draw trail
    for (size_t i = 0; i < trail.size(); i++) {
        float alpha = (float)i / trail.size() * 0.3f;
        SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, (Uint8)(255 * alpha));
        drawFilledCircle(renderer, (int)trail[i].x, (int)trail[i].y, size);
    }
    
    // Draw ball
    SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
    drawFilledCircle(renderer, (int)x, (int)y, size);
    SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, CYAN.a);
    drawCircle(renderer, (int)x, (int)y, size);
}

// Paddle implementation
Paddle::Paddle(float x, float y, bool isPlayer) 
    : x(x), y(y), width(15), baseHeight(100), height(baseHeight), speed(8), 
      isPlayer(isPlayer), shieldActive(false), shieldDuration(0) {}

void Paddle::update(const bool* keys, const Ball* ball, Difficulty difficulty) {
    // Update effects
    for (auto it = effects.begin(); it != effects.end();) {
        it->second--;
        if (it->second <= 0) {
            removeEffect(it->first);
            it = effects.erase(it);
        } else {
            ++it;
        }
    }
    
    // Update shield
    if (shieldDuration > 0) {
        shieldDuration--;
        if (shieldDuration <= 0) {
            shieldActive = false;
        }
    }
    
    // Player movement
    if (isPlayer && keys) {
        if (keys[SDL_SCANCODE_UP] && y > 0) {
            y -= speed;
        }
        if (keys[SDL_SCANCODE_DOWN] && y < SCREEN_HEIGHT - height) {
            y += speed;
        }
    }
    // AI movement
    else if (!isPlayer && ball) {
        aiMove(ball, difficulty);
    }
    
    // Keep paddle within bounds
    y = std::max(0.0f, std::min((float)(SCREEN_HEIGHT - height), y));
}

void Paddle::aiMove(const Ball* ball, Difficulty difficulty) {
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

void Paddle::applyEffect(PowerUpType effectType, int duration) {
    effects[effectType] = duration;
    
    switch (effectType) {
        case PowerUpType::PADDLE_GROW:
            height = std::min((int)(baseHeight * 1.5f), 150);
            break;
        case PowerUpType::PADDLE_SHRINK:
            height = std::max((int)(baseHeight * 0.5f), 50);
            break;
        case PowerUpType::SHIELD:
            shieldActive = true;
            shieldDuration = duration;
            break;
    }
}

void Paddle::removeEffect(PowerUpType effectType) {
    if (effectType == PowerUpType::PADDLE_GROW || effectType == PowerUpType::PADDLE_SHRINK) {
        height = baseHeight;
    }
}

SDL_FRect Paddle::getRect() const {
    return {x, y, width, height};
}

float Paddle::getCenterY() const {
    return y + height / 2;
}

void Paddle::draw(SDL_Renderer* renderer) {
    Color color = WHITE;
    if (effects.find(PowerUpType::PADDLE_GROW) != effects.end()) {
        color = GREEN;
    } else if (effects.find(PowerUpType::PADDLE_SHRINK) != effects.end()) {
        color = RED;
    }
    
    SDL_FRect rect = getRect();
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
    
    // Draw shield effect
    if (shieldActive) {
        SDL_FRect shieldRect = {x - 5, y - 5, width + 10, height + 10};
        SDL_SetRenderDrawColor(renderer, GOLD.r, GOLD.g, GOLD.b, GOLD.a);
        SDL_RenderRect(renderer, &shieldRect);
    }
}

// Game implementation
Game::Game() : window(nullptr), renderer(nullptr), state(GameState::MENU), 
              running(true), gameMode("vs_computer"), difficulty(Difficulty::MEDIUM),
              paddle1(nullptr), paddle2(nullptr), player1Score(0), player2Score(0),
              powerUpTimer(0), powerUpSpawnInterval(600), screenShake(0), 
              freezeTimer(0), menuTime(0), menuPulse(0.0f) {
    
    // Initialize stars
    stars.resize(100);
    for (auto& star : stars) {
        star = Star();
    }
}

Game::~Game() {
    cleanup();
}

bool Game::init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    window = SDL_CreateWindow("Space Ping Pong", SCREEN_WIDTH, SCREEN_HEIGHT, 0);
    if (!window) {
        std::cerr << "Window could not be created! SDL Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::cerr << "Renderer could not be created! SDL Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Fonts removed for simplicity - using basic shapes for text
    
    resetGame();
    return true;
}

void Game::run() {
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

void Game::cleanup() {
    if (paddle1) delete paddle1;
    if (paddle2) delete paddle2;
    
    // Font cleanup removed
    
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    
    SDL_Quit();
}

void Game::handleEvents() {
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
            } else if (state == GameState::HIGH_SCORES) {
                if (event.key.key == SDLK_ESCAPE) {
                    state = GameState::MENU;
                }
            }
        }
    }
}

void Game::handleMenuInput(SDL_Keycode key) {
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
        case SDLK_3:
            state = GameState::HIGH_SCORES;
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

void Game::update() {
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
    
    // Update screen shake
    if (screenShake > 0) {
        screenShake--;
    }
}

void Game::updateGameplay() {
    const bool* keys = SDL_GetKeyboardState(nullptr);
    
    // Handle freeze effect
    if (freezeTimer > 0) {
        freezeTimer--;
        return;
    }
    
    // Update paddles
    paddle1->update(keys);
    
    if (gameMode == "vs_human") {
        // Player 2 controls (W/S keys)
        bool keysP2[SDL_SCANCODE_COUNT] = {false};
        keysP2[SDL_SCANCODE_W] = keys[SDL_SCANCODE_W];
        keysP2[SDL_SCANCODE_S] = keys[SDL_SCANCODE_S];
        paddle2->update(keysP2);
    } else {
        paddle2->update(nullptr, &balls[0], difficulty);
    }
    
    // Update balls
    for (auto it = balls.begin(); it != balls.end();) {
        it->update();
        
        // Paddle collisions
        if (it->paddleCollision(paddle1->getRect(), paddle1->getCenterY())) {
            addHitEffect(it->x, it->y);
        }
        
        if (it->paddleCollision(paddle2->getRect(), paddle2->getCenterY())) {
            addHitEffect(it->x, it->y);
        }
        
        // Score when ball goes off screen
        if (it->x < 0) {
            player1Score++;
            it = balls.erase(it);
            addScoreEffect();
            if (balls.empty()) {
                balls.push_back(Ball(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2));
            }
        } else if (it->x > SCREEN_WIDTH) {
            player2Score++;
            it = balls.erase(it);
            addScoreEffect();
            if (balls.empty()) {
                balls.push_back(Ball(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2));
            }
        } else {
            ++it;
        }
    }
    
    // Update power-ups
    updatePowerUps();
    
    // Check for game over
    if (player1Score >= 11 || player2Score >= 11) {
        state = GameState::GAME_OVER;
        saveHighScore();
    }
}

void Game::updatePowerUps() {
    // Spawn new power-ups
    powerUpTimer++;
    if (powerUpTimer >= powerUpSpawnInterval) {
        spawnPowerUp();
        powerUpTimer = 0;
    }
    
    // Update existing power-ups
    powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(),
        [](const PowerUp& p) { return !p.isAlive(); }), powerUps.end());
    
    for (auto& powerUp : powerUps) {
        powerUp.update();
        
        // Check collisions with balls
        for (auto& ball : balls) {
            SDL_FRect powerUpRect = powerUp.getRect();
            SDL_FRect ballRect = ball.getRect();
            if (SDL_HasRectIntersectionFloat(&powerUpRect, &ballRect)) {
                applyPowerUp(powerUp.powerType, &ball);
                powerUps.erase(std::find(powerUps.begin(), powerUps.end(), powerUp));
                addPowerUpEffect(powerUp.x, powerUp.y);
                break;
            }
        }
    }
}

void Game::spawnPowerUp() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> xDist(SCREEN_WIDTH / 4, 3 * SCREEN_WIDTH / 4);
    static std::uniform_int_distribution<> yDist(100, SCREEN_HEIGHT - 100);
    static std::uniform_int_distribution<> typeDist(0, 5);
    
    float x = xDist(gen);
    float y = yDist(gen);
    PowerUpType type = (PowerUpType)(typeDist(gen) + 1);
    
    powerUps.push_back(PowerUp(x, y, type));
}

void Game::applyPowerUp(PowerUpType powerType, Ball* ball) {
    switch (powerType) {
        case PowerUpType::SPEED_BOOST:
            ball->speedMultiplier = 1.5f;
            break;
        case PowerUpType::MULTI_BALL:
            if (balls.size() < 3) {
                Ball newBall(ball->x, ball->y);
                newBall.velocity.y *= -1;
                balls.push_back(newBall);
            }
            break;
        case PowerUpType::FREEZE:
            freezeTimer = 120; // 2 seconds
            break;
        case PowerUpType::PADDLE_GROW:
        case PowerUpType::PADDLE_SHRINK:
        case PowerUpType::SHIELD:
            if (ball->x > SCREEN_WIDTH / 2) {
                paddle1->applyEffect(powerType);
            } else {
                paddle2->applyEffect(powerType);
            }
            break;
    }
}

void Game::addHitEffect(float x, float y) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<> velDist(-5, 5);
    
    for (int i = 0; i < 10; i++) {
        Vector2D velocity(velDist(gen), velDist(gen));
        particles.push_back(Particle(x, y, CYAN, velocity));
    }
    screenShake = 5;
}

void Game::addScoreEffect() {
    screenShake = 10;
}

void Game::addPowerUpEffect(float x, float y) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<> velDist(-8, 8);
    
    for (int i = 0; i < 15; i++) {
        Vector2D velocity(velDist(gen), velDist(gen));
        particles.push_back(Particle(x, y, GOLD, velocity));
    }
}

void Game::resetGame() {
    balls.clear();
    balls.push_back(Ball(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2));
    
    if (paddle1) delete paddle1;
    if (paddle2) delete paddle2;
    
    paddle1 = new Paddle(SCREEN_WIDTH - 45, SCREEN_HEIGHT / 2 - 50, true);
    paddle2 = new Paddle(30, SCREEN_HEIGHT / 2 - 50, gameMode == "vs_human");
    
    powerUps.clear();
    particles.clear();
    player1Score = 0;
    player2Score = 0;
    powerUpTimer = 0;
    freezeTimer = 0;
    screenShake = 0;
}

void Game::draw() {
    // Screen shake effect
    float shakeX = (screenShake > 0) ? (rand() % (screenShake * 2) - screenShake) : 0;
    float shakeY = (screenShake > 0) ? (rand() % (screenShake * 2) - screenShake) : 0;
    
    // Clear screen
    SDL_SetRenderDrawColor(renderer, BLACK.r, BLACK.g, BLACK.b, BLACK.a);
    SDL_RenderClear(renderer);
    
    // Draw background stars
    for (const auto& star : stars) {
        star.draw(renderer);
    }
    
    switch (state) {
        case GameState::MENU:
            drawMenu();
            break;
        case GameState::PLAYING:
            drawGame(shakeX, shakeY);
            break;
        case GameState::PAUSED:
            drawGame(shakeX, shakeY);
            drawPauseOverlay();
            break;
        case GameState::GAME_OVER:
            drawGame(shakeX, shakeY);
            drawGameOver();
            break;
        case GameState::HIGH_SCORES:
            drawHighScores();
            break;
    }
    
    SDL_RenderPresent(renderer);
}

void Game::drawMenu() {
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
    std::string title = "SPACE PING PONG";
    Color rainbowColors[] = {
        Color(255, 100, 100), Color(255, 150, 0), Color(255, 255, 0),
        Color(100, 255, 100), Color(100, 150, 255), Color(150, 100, 255),
        Color(255, 100, 255)
    };
    
    float titleX = SCREEN_WIDTH / 2 - 280;
    for (size_t i = 0; i < title.length(); i++) {
        if (title[i] != ' ') {
            int colorIndex = (i + menuTime / 10) % 7;
            Color color = rainbowColors[colorIndex];
            Color pulseColor(color.r * menuPulse, color.g * menuPulse, color.b * menuPulse);
            
            // Draw character (simplified - would need proper text rendering)
            SDL_SetRenderDrawColor(renderer, pulseColor.r, pulseColor.g, pulseColor.b, pulseColor.a);
            SDL_FRect charRect = {titleX + i * 42, 100, 30, 50};
            SDL_RenderFillRect(renderer, &charRect);
        }
    }
    
    // Menu options
    std::vector<std::pair<std::string, Color>> menuItems = {
        {"1. Play vs Computer", CYAN},
        {"2. Play vs Human", PURPLE},
        {"3. High Scores", GOLD},
        {"", WHITE}, // Spacer
        {"Difficulty: " + std::to_string((int)difficulty), GREEN},
        {"(Press E/M/H to change)", WHITE},
        {"", WHITE}, // Spacer
        {"ESC. Quit", RED}
    };
    
    float y = 280;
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
        Vector2D velocity((gen() % 200 - 100) / 100.0f, (gen() % 150 - 200) / 100.0f);
        particles.push_back(Particle(x, y, color, velocity, 120));
    }
}

void Game::drawGame(float shakeX, float shakeY) {
    // Draw center line
    for (int y = 0; y < SCREEN_HEIGHT; y += 20) {
        SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
        SDL_FRect lineRect = {SCREEN_WIDTH/2 - 2 + shakeX, y + shakeY, 4, 10};
        SDL_RenderFillRect(renderer, &lineRect);
    }
    
    // Draw paddles
    paddle1->draw(renderer);
    paddle2->draw(renderer);
    
    // Draw balls
    for (const auto& ball : balls) {
        ball.draw(renderer);
    }
    
    // Draw power-ups
    for (const auto& powerUp : powerUps) {
        powerUp.draw(renderer);
    }
    
    // Draw particles
    for (const auto& particle : particles) {
        particle.draw(renderer);
    }
    
    // Draw scores
    std::string score1 = std::to_string(player1Score);
    std::string score2 = std::to_string(player2Score);
    
    // Draw score backgrounds
    SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, 100);
    SDL_FRect score1Rect = {SCREEN_WIDTH/2 + 20, 40, 50, 40};
    SDL_RenderFillRect(renderer, &score1Rect);
    SDL_SetRenderDrawColor(renderer, PINK.r, PINK.g, PINK.b, 100);
    SDL_FRect score2Rect = {SCREEN_WIDTH/2 - 70, 40, 50, 40};
    SDL_RenderFillRect(renderer, &score2Rect);
    
    // Draw freeze overlay
    if (freezeTimer > 0) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 255, 50);
        SDL_FRect freezeRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &freezeRect);
        
        // Draw "FROZEN!" text
        SDL_SetRenderDrawColor(renderer, BLUE.r, BLUE.g, BLUE.b, BLUE.a);
        SDL_FRect frozenRect = {SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2 - 20, 200, 40};
        SDL_RenderFillRect(renderer, &frozenRect);
    }
}

void Game::drawPauseOverlay() {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
    SDL_FRect overlayRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(renderer, &overlayRect);
    
    // Draw "PAUSED" text
    SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
    SDL_FRect pauseRect = {SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 - 30, 300, 60};
    SDL_RenderFillRect(renderer, &pauseRect);
}

void Game::drawGameOver() {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
    SDL_FRect gameOverRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(renderer, &gameOverRect);
    
    // Draw winner text
    std::string winner = (player1Score > player2Score) ? "PLAYER 1 WINS!" : "PLAYER 2 WINS!";
    SDL_SetRenderDrawColor(renderer, GOLD.r, GOLD.g, GOLD.b, GOLD.a);
    SDL_FRect winnerRect = {SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 - 50, 400, 50};
    SDL_RenderFillRect(renderer, &winnerRect);
    
    // Draw final score
    std::string finalScore = std::to_string(player1Score) + " - " + std::to_string(player2Score);
    SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
    SDL_FRect finalScoreRect = {SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2, 200, 30};
    SDL_RenderFillRect(renderer, &finalScoreRect);
}

void Game::drawHighScores() {
    // Draw "HIGH SCORES" title
    SDL_SetRenderDrawColor(renderer, CYAN.r, CYAN.g, CYAN.b, CYAN.a);
    SDL_FRect titleRect = {SCREEN_WIDTH/2 - 200, 150, 400, 50};
    SDL_RenderFillRect(renderer, &titleRect);
    
    // Draw high scores (simplified)
    float y = 250;
    for (int i = 0; i < 5; i++) {
        SDL_SetRenderDrawColor(renderer, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
        SDL_FRect scoreRect = {SCREEN_WIDTH/2 - 150, y, 300, 30};
        SDL_RenderFillRect(renderer, &scoreRect);
        y += 40;
    }
}

void Game::saveHighScore() {
    // Simplified high score saving
    // In a real implementation, you would save to a file
}

void Game::loadHighScores() {
    // Simplified high score loading
    // In a real implementation, you would load from a file
}

// Main function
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
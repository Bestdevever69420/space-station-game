#ifndef ENTITIES_HPP
#define ENTITIES_HPP

#include <cmath>

struct Bullet;

enum PowerUpType {
    POWERUP_RAPID_FIRE,
    POWERUP_SHIELD,
    POWERUP_MULTI_SHOT,    // Stacking: 1→2→3→4 bullets (NOT timer-based)
    POWERUP_SPEED_BOOST,
    POWERUP_SPREAD_SHOT,   // Shoots bullets in 5 directions
    POWERUP_INVINCIBILITY, // Full invulnerability, lasts longer than shield
    POWERUP_SLOW_MOTION,   // Slows down debris and enemies
    POWERUP_AUTO_TARGET,   // Auto-targets nearest asteroid
    POWERUP_COUNT
};

struct PowerUp {
    float x, y;
    float vx, vy;
    float radius;
    bool active;
    float lifetime;
    float pulseTimer;
    PowerUpType type;
    int claimedBy; // 0 = unclaimed (any player), 1 = P1, 2 = P2

    PowerUp();
    PowerUp(float startX, float startY, PowerUpType powerType, int owner = 0);
    void update(float deltaTime);
};

struct Player {
    float x, y;
    float vx, vy;
    float angle;
    bool alive;
    bool thrusting;
    bool rotatingLeft;
    bool rotatingRight;
    bool invulnerable;
    float shootCooldown;
    bool useRecoil; // true = shoot-to-move (recoil), false = classic (no recoil)
    int score;      // Individual player score for co-op
    int lives;      // Individual player lives for co-op
    
    // Power-up states
    float rapidFireTimer;
    float shieldTimer;
    int multiShotLevel;      // 0=off, 1=1-bullet, 2=2-bullet, 3=3-bullet, 4=4-bullet (stacks, NOT timer-based)
    float speedBoostTimer;
    float spreadShotTimer;
    float invincibilityTimer;
    float slowMotionTimer;
    float autoTargetTimer;   // Auto-target nearest asteroid

    Player();
    void reset(float startX, float startY);
    void update(float deltaTime);
    void setThrust(bool t);
    void setRotateLeft(bool t);
    void setRotateRight(bool t);
    void setInvulnerable(bool i);
    bool isDead() const;
    Bullet shoot();
    void setUseRecoil(bool use) { useRecoil = use; }
    
    // Power-up activation
    void activatePowerUp(PowerUpType type);
    void updatePowerUps(float deltaTime);
    int getMultiShotLevel() const { return multiShotLevel; }
    bool hasAutoTarget() const { return autoTargetTimer > 0; }
    bool hasSpreadShot() const { return spreadShotTimer > 0; }
    bool isShielded() const { return shieldTimer > 0; }
    bool isInvincible() const { return invincibilityTimer > 0; }
    bool isSlowMotion() const { return slowMotionTimer > 0; }
    float getShootCooldown() const;
};

struct Bullet {
    float x, y;
    float vx, vy;
    bool active;
    float lifetime;
    float trailTimer;
    int owner; // 0 = player 1, 1 = player 2

    Bullet();
    Bullet(float startX, float startY, float angle, int playerOwner = 0);
    void update(float deltaTime);
};

// Asteroid removed - using Debris struct instead for station debris theme

struct Particle {
    float x, y;
    float vx, vy;
    bool active;
    float lifetime;
    float maxLifetime;

    Particle();
    Particle(float startX, float startY, float angle, float speed);
    void update(float deltaTime);
};

struct Debris {
    float x, y;
    float vx, vy;
    float radius;
    int size;
    bool active;
    int type;
    int vertices[16];
    int vertexCount;

    Debris();
    Debris(float startX, float startY, float angle, float speed, int sz, int debrisType);
    void update(float deltaTime);
};

struct Secret {
    float x, y;
    float radius;
    bool active;
    bool collected;
    float pulseTimer;
    int type;
    int claimedBy; // 0 = unclaimed (any player), 1 = P1, 2 = P2

    Secret();
    Secret(float startX, float startY, int secretType, int owner = 0);
    void update(float deltaTime);
};

struct Boss {
    float x, y;
    float vx, vy;
    float radius;
    int health;
    int maxHealth;
    bool active;
    float angle;
    float shootTimer;
    float moveTimer;
    int type;
    int vertexCount;
    int vertices[20];

    Boss();
    Boss(float startX, float startY, int bossType, int bossHealth);
    void update(float deltaTime);
    bool isDead() const { return health <= 0; }
    float getShootAngle(float targetX, float targetY) const;
};

struct BossBullet {
    float x, y;
    float vx, vy;
    bool active;
    float lifetime;

    BossBullet();
    BossBullet(float startX, float startY, float angle, float speed);
    void update(float deltaTime);
};

#endif
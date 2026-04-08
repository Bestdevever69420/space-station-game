#include "entities.hpp"
#include <SDL2/SDL.h>
#include <cstdlib>

// Screen dimensions constants - must be defined before used
const float SCREEN_WIDTH = 1024.0f;
const float SCREEN_HEIGHT = 768.0f;

PowerUp::PowerUp() : x(0), y(0), vx(0), vy(0), radius(15), active(false), lifetime(0), pulseTimer(0), type(POWERUP_RAPID_FIRE) {}

PowerUp::PowerUp(float startX, float startY, PowerUpType powerType, int owner)
    : x(startX), y(startY)
    , vx((rand() % 100 - 50) * 0.5f), vy((rand() % 100 - 50) * 0.5f)
    , radius(12), active(true), lifetime(10.0f), pulseTimer(0), type(powerType), claimedBy(owner) {}

void PowerUp::update(float deltaTime) {
    if (!active) return;
    x += vx * deltaTime;
    y += vy * deltaTime;
    lifetime -= deltaTime;
    pulseTimer += deltaTime * 4.0f;
    
    // Screen wrap
    if (x < 0) x += SCREEN_WIDTH;
    if (x > SCREEN_WIDTH) x -= SCREEN_WIDTH;
    if (y < 0) y += SCREEN_HEIGHT;
    if (y > SCREEN_HEIGHT) y -= SCREEN_HEIGHT;
    
    if (lifetime <= 0) active = false;
}

Player::Player() 
    : x(0), y(0), vx(0), vy(0), angle(0)
    , alive(true), thrusting(false), rotatingLeft(false), rotatingRight(false)
    , invulnerable(false), shootCooldown(0), useRecoil(true)
    , score(0), lives(3)
    , rapidFireTimer(0), shieldTimer(0), multiShotLevel(0), speedBoostTimer(0)
    , spreadShotTimer(0), invincibilityTimer(0), slowMotionTimer(0), autoTargetTimer(0) {}

void Player::reset(float startX, float startY) {
    x = startX;
    y = startY;
    vx = 0;
    vy = 0;
    angle = -1.5708f; // Point up
    alive = true;
    thrusting = false;
    rotatingLeft = false;
    rotatingRight = false;
    invulnerable = false;
    shootCooldown = 0;
    rapidFireTimer = 0;
    shieldTimer = 0;
    multiShotLevel = 0; // Start with no multi-shot (1 bullet default)
    speedBoostTimer = 0;
    spreadShotTimer = 0;
    invincibilityTimer = 0;
    slowMotionTimer = 0;
    autoTargetTimer = 0;
}

void Player::update(float deltaTime) {
    if (!alive) return;

    const float ROTATION_SPEED = 4.5f;
    const float THRUST_POWER = 250.0f;
    const float RECOIL_POWER = 180.0f; // Shoot-to-move: shooting pushes you opposite direction
    const float DRAG = 0.96f;

    // Apply speed boost power-up
    float speedMult = 1.0f;
    if (speedBoostTimer > 0) {
        speedMult = 1.8f; // 80% faster movement
    }

    // Rotation - still used for aiming
    if (rotatingLeft) angle -= ROTATION_SPEED * deltaTime;
    if (rotatingRight) angle += ROTATION_SPEED * deltaTime;

    // Classic thrust-based movement (when controlScheme == 0)
    if (thrusting) {
        vx += std::cos(angle) * THRUST_POWER * speedMult * deltaTime;
        vy += std::sin(angle) * THRUST_POWER * speedMult * deltaTime;
    }

    // Apply drag to slow down gradually
    vx *= DRAG;
    vy *= DRAG;

    // Update position
    x += vx * deltaTime;
    y += vy * deltaTime;

    // Screen wrap
    if (x < 0) x += SCREEN_WIDTH;
    if (x > SCREEN_WIDTH) x -= SCREEN_WIDTH;
    if (y < 0) y += SCREEN_HEIGHT;
    if (y > SCREEN_HEIGHT) y -= SCREEN_HEIGHT;

    if (shootCooldown > 0) shootCooldown -= deltaTime;
    
    // Update power-up timers
    updatePowerUps(deltaTime);
}

void Player::updatePowerUps(float deltaTime) {
    if (rapidFireTimer > 0) rapidFireTimer -= deltaTime;
    if (shieldTimer > 0) shieldTimer -= deltaTime;
    if (speedBoostTimer > 0) speedBoostTimer -= deltaTime;
    if (spreadShotTimer > 0) spreadShotTimer -= deltaTime;
    if (invincibilityTimer > 0) invincibilityTimer -= deltaTime;
    if (slowMotionTimer > 0) slowMotionTimer -= deltaTime;
    if (autoTargetTimer > 0) autoTargetTimer -= deltaTime;
    // multiShotLevel is NOT timer-based - it stacks and persists until maxed
}

void Player::activatePowerUp(PowerUpType type) {
    switch (type) {
        case POWERUP_RAPID_FIRE:
            rapidFireTimer += 8.0f;  // Stack by adding time
            break;
        case POWERUP_SHIELD:
            shieldTimer += 10.0f;    // Stack by adding time
            invulnerable = true;
            break;
        case POWERUP_MULTI_SHOT:
            // Stack the multi-shot (NOT timer-based) - cap at level 4
            if (multiShotLevel < 4) {
                multiShotLevel++;
            }
            break;
        case POWERUP_AUTO_TARGET:
            autoTargetTimer += 8.0f;   // Stack by adding time
            break;
        case POWERUP_SPEED_BOOST:
            speedBoostTimer += 8.0f;   // Stack by adding time
            break;
        case POWERUP_SPREAD_SHOT:
            spreadShotTimer += 10.0f;  // Stack by adding time
            break;
        case POWERUP_INVINCIBILITY:
            invincibilityTimer += 12.0f; // Stack by adding time
            invulnerable = true;
            break;
        case POWERUP_SLOW_MOTION:
            slowMotionTimer += 8.0f;   // Stack by adding time
            break;
        default:
            break;
    }
}

float Player::getShootCooldown() const {
    float cooldown = shootCooldown;
    if (rapidFireTimer > 0) {
        cooldown *= 0.4f; // 60% faster fire
    }
    if (speedBoostTimer > 0) {
        cooldown *= 0.7f; // 30% faster fire
    }
    return cooldown;
}

void Player::setThrust(bool t) { thrusting = t; }
void Player::setRotateLeft(bool t) { rotatingLeft = t; }
void Player::setRotateRight(bool t) { rotatingRight = t; }
void Player::setInvulnerable(bool i) { invulnerable = i; }
bool Player::isDead() const { return !alive; }

Bullet Player::shoot() {
    if (shootCooldown > 0) return Bullet();
    shootCooldown = getShootCooldown();
    if (shootCooldown < 0.08f) shootCooldown = 0.08f; // Cap at max fire rate
    
    float bx = x + std::cos(angle) * 15.0f;
    float by = y + std::sin(angle) * 15.0f;
    
    // Shoot-to-move: apply recoil force opposite to bullet direction (only when enabled)
    float recoilMult = speedBoostTimer > 0 ? 1.3f : 1.0f;
    if (useRecoil) {
        const float RECOIL_POWER = 180.0f * recoilMult;
        vx -= std::cos(angle) * RECOIL_POWER;
        vy -= std::sin(angle) * RECOIL_POWER;
    }
    
    // Return bullet - owner will be set by the calling code
    return Bullet(bx, by, angle, 0);
}

Bullet::Bullet() : x(0), y(0), vx(0), vy(0), active(false), lifetime(0), trailTimer(0) {}

Bullet::Bullet(float startX, float startY, float ang, int playerOwner) 
    : x(startX), y(startY)
    , vx(std::cos(ang) * 600.0f), vy(std::sin(ang) * 600.0f)
    , active(true), lifetime(2.0f), trailTimer(0), owner(playerOwner) {}

void Bullet::update(float deltaTime) {
    if (!active) return;
    x += vx * deltaTime;
    y += vy * deltaTime;
    lifetime -= deltaTime;
    if (lifetime <= 0) active = false;
    if (x < 0) x += SCREEN_WIDTH;
    if (x > SCREEN_WIDTH) x -= SCREEN_WIDTH;
    if (y < 0) y += SCREEN_HEIGHT;
    if (y > SCREEN_HEIGHT) y -= SCREEN_HEIGHT;
}

Particle::Particle() : x(0), y(0), vx(0), vy(0), active(false), lifetime(0), maxLifetime(1) {}

Particle::Particle(float startX, float startY, float ang, float speed) 
    : x(startX), y(startY)
    , vx(std::cos(ang) * speed), vy(std::sin(ang) * speed)
    , active(true), lifetime(0.5f), maxLifetime(0.5f) {}

void Particle::update(float deltaTime) {
    if (!active) return;
    x += vx * deltaTime;
    y += vy * deltaTime;
    lifetime -= deltaTime;
    if (lifetime <= 0) active = false;
}

const float DEBRIS_SCREEN_WIDTH = 1024.0f;
const float DEBRIS_SCREEN_HEIGHT = 768.0f;

Debris::Debris() : x(0), y(0), vx(0), vy(0), radius(20), size(1), active(false), type(0), vertexCount(0) {}

Debris::Debris(float startX, float startY, float ang, float speed, int sz, int debrisType)
    : x(startX), y(startY)
    , vx(std::cos(ang) * speed), vy(std::sin(ang) * speed)
    , size(sz), active(true), type(debrisType), vertexCount(16) {
    radius = sz * 18.0f;
    for (int i = 0; i < 16; i++) {
        vertices[i] = 60 + (i % 4) * 15 + (debrisType * 10);
    }
}

void Debris::update(float deltaTime) {
    if (!active) return;
    x += vx * deltaTime;
    y += vy * deltaTime;
    if (x < -radius) x += DEBRIS_SCREEN_WIDTH + radius * 2;
    if (x > DEBRIS_SCREEN_WIDTH + radius) x -= DEBRIS_SCREEN_WIDTH + radius * 2;
    if (y < -radius) y += DEBRIS_SCREEN_HEIGHT + radius * 2;
    if (y > DEBRIS_SCREEN_HEIGHT + radius) y -= DEBRIS_SCREEN_HEIGHT + radius * 2;
}

Secret::Secret() : x(0), y(0), radius(15), active(false), collected(false), pulseTimer(0), type(0) {}

Secret::Secret(float startX, float startY, int secretType, int owner)
    : x(startX), y(startY), radius(12), active(true), collected(false), pulseTimer(0), type(secretType), claimedBy(owner) {}

void Secret::update(float deltaTime) {
    if (!active || collected) return;
    pulseTimer += deltaTime * 3.0f;
}

Boss::Boss() : x(0), y(0), vx(0), vy(0), radius(40), health(10), maxHealth(10), active(false), angle(0), shootTimer(0), moveTimer(0), type(0) {}

Boss::Boss(float startX, float startY, int bossType, int bossHealth)
    : x(startX), y(startY), vx(0), vy(0)
    , radius(40), health(bossHealth), maxHealth(bossHealth), active(true)
    , angle(0), shootTimer(0), moveTimer(0), type(bossType), vertexCount(20) {
    for (int i = 0; i < 20; i++) {
        vertices[i] = 70 + (i % 5) * 10;
    }
}

void Boss::update(float deltaTime) {
    if (!active || health <= 0) return;
    
    shootTimer += deltaTime;
    moveTimer += deltaTime;
    angle += deltaTime * 0.5f;
    
    // Different movement based on boss type
    float targetX, targetY;
    float speedMult = 1.0f;
    
    if (type == 0) {
        // Guard type - hovers in center area
        targetX = 512 + std::sin(moveTimer * 0.7f) * 150;
        targetY = 250 + std::cos(moveTimer * 0.5f) * 80;
    } else if (type == 1) {
        // Striker type - moves around edges more
        targetX = 512 + std::sin(moveTimer * 0.5f) * 300;
        targetY = 300 + std::cos(moveTimer * 0.8f) * 150;
        speedMult = 1.3f;
    } else {
        // Tank type - slow, stays in one area
        targetX = 512 + std::sin(moveTimer * 0.3f) * 80;
        targetY = 280 + std::cos(moveTimer * 0.2f) * 40;
        speedMult = 0.6f;
    }
    
    vx += (targetX - x) * 0.5f * deltaTime * speedMult;
    vy += (targetY - y) * 0.5f * deltaTime * speedMult;
    
    vx *= 0.95f;
    vy *= 0.95f;
    
    x += vx * deltaTime;
    y += vy * deltaTime;
    
    // Keep in bounds
    if (x < 100) x = 100;
    if (x > 924) x = 924;
    if (y < 100) y = 100;
    if (y > 500) y = 500;
}

float Boss::getShootAngle(float targetX, float targetY) const {
    return std::atan2(targetY - y, targetX - x);
}

BossBullet::BossBullet() : x(0), y(0), vx(0), vy(0), active(false), lifetime(0) {}

BossBullet::BossBullet(float startX, float startY, float angle, float speed)
    : x(startX), y(startY)
    , vx(std::cos(angle) * speed), vy(std::sin(angle) * speed)
    , active(true), lifetime(3.0f) {}

void BossBullet::update(float deltaTime) {
    if (!active) return;
    x += vx * deltaTime;
    y += vy * deltaTime;
    lifetime -= deltaTime;
    if (lifetime <= 0) active = false;
    // Wrap around screen
    if (x < 0) x += 1024;
    if (x > 1024) x -= 1024;
    if (y < 0) y += 768;
    if (y > 768) y -= 768;
}
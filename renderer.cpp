#include "renderer.hpp"
#include "localization.h"  // Full translations for all 12 languages
#include <cmath>
#include <cstdio>
#include <vector>
#include <cstring>
#include <cstdlib>

Renderer::Renderer() 
    : renderer(nullptr)
    , fontSmall(nullptr)
    , fontMedium(nullptr)
    , fontLarge(nullptr)
    , shakeIntensity(0)
    , shakeDuration(0)
    , shakeTime(0)
    , flashIntensity(0)
    , flashDuration(0)
    , flashTime(0)
    , currentPalette(PALETTE_WHITE_BLACK)
    , cutscenePhase(0.0f)
    , bgStyle(0)
    , postProcessingEnabled(true)
    , screenShakeEnabled(true)
    , screenFlashEnabled(true)
    , particlesEnabled(true)
    , motionBlurEnabled(false)
    , fullscreenEnabled(false)
    , hardcoreModeEnabled(false)
    , infiniteBossesEnabled(false)
    , chaosModeEnabled(false)
    , paletteCycleEnabled(false)
    , scanlinesEnabled(false)
    , vignetteEnabled(false)
    , cutsceneMode(false)
    , previousPostProcessingState(true)
    , fadeProgress(1.0f)
    , fadeDirection(0)
    , cutsceneCharacter(0)
    , subtitleOffset(0.0f)
    , subtitleVisibleChars(0)
    , lastTypingCharCount(0)
    , cutsceneShakeIntensity(0)
    , cutsceneShakeDuration(0)
    , cutsceneShakeTime(0)
    , previewLevel(1)
    , previewHasBoss(false)
    , bootTimer(0.0f)
    , currentLanguage(0)
    {
    // Initialize SDL_ttf
    if (TTF_Init() < 0) {
        printf("TTF_Init failed: %s\n", TTF_GetError());
    }
    initFonts();
    
    previewDebrisTypes[0] = 0;
    previewDebrisTypes[1] = 1;
    previewDebrisTypes[2] = 2;
    
    // Initialize FPS history
    for (int i = 0; i < FPS_HISTORY_SIZE; i++) {
        fpsHistory[i] = 60.0f;
    }
    fpsHistoryIndex = 0;
    
    // Initialize debug level stats
    currentDebugLevel = 1;
    currentDebugSecretsFound = 0;
    currentDebugTotalSecrets = 3;
    currentDebugDifficulty = 1;
    
    // Initialize power-up debug stats
    debugP1RapidFire = 0;
    debugP1Shield = 0;
    debugP1MultiShot = 0;
    debugP1SpeedBoost = 0;
    debugP1Spread = 0;
    debugP1Invincible = 0;
    debugP1SlowMo = 0;
    debugP1AutoTarget = 0;
    debugP2RapidFire = 0;
    debugP2Shield = 0;
    debugP2MultiShot = 0;
    debugP2SpeedBoost = 0;
    debugP2Spread = 0;
    debugP2Invincible = 0;
    debugP2SlowMo = 0;
    debugP2AutoTarget = 0;
    
    // Initialize extended debug stats
    debugGameTime = 0;
    debugScoreRate = 0;
    debugShotsFired = 0;
    debugEnemiesDestroyed = 0;
    debugPowerupsCollected = 0;
    debugP1Health = 100.0f;
    debugP2Health = 100.0f;
    debugDebrisSpawned = 0;
    debugDebrisDestroyed = 0;
    debugP1Distance = 0;
    debugP2Distance = 0;
    debugSecretsCollectedTotal = 0;
    debugTimeInLevel = 0;
    // Initialize scroll offsets
    optionsScrollOffset = 0;
    devMenuScrollOffset = 0;
    omegaMenuScrollOffset = 0;
    languageScrollOffset = 0;
    
    // Initialize memory debug stats
    debugMemoryUsed = 0;
    debugMemoryPeak = 0;
    debugCollisionsPerFrame = 0;
    debugCollisionHits = 0;
    
    // Initialize input debug stats
    debugKeyUp = false;
    debugKeyDown = false;
    debugKeyLeft = false;
    debugKeyRight = false;
    debugKeySpace = false;
    debugKeyP = false;
    debugKeyQ = false;
    debugKeyH = false;
}

Renderer::~Renderer() {
    cleanupFonts();  // Clean up SDL_ttf fonts
    cleanup();
}

bool Renderer::init(SDL_Window* window) {
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        return false;
    }
    // Use current palette color for clearing
    setDrawColor();
    return true;
}

void Renderer::setDrawColor() {
    // 1-BIT THEME: Each cutscene uses exactly 2 colors - primary color
    // The currentPalette determines which 2-color theme is used
    switch(currentPalette) {
        case PALETTE_WHITE_BLACK: SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); break; // White on Black
        case PALETTE_ORANGE_BLACK: SDL_SetRenderDrawColor(renderer, 255, 160, 50, 255); break; // Orange on Black
        case PALETTE_GREEN_BLACK: SDL_SetRenderDrawColor(renderer, 50, 255, 100, 255); break; // Green on Black  
        case PALETTE_RED_BLACK: SDL_SetRenderDrawColor(renderer, 255, 60, 80, 255); break; // Red on Black
        case PALETTE_CYAN_BLACK: SDL_SetRenderDrawColor(renderer, 50, 220, 255, 255); break; // Cyan on Black
        case PALETTE_PURPLE_BLACK: SDL_SetRenderDrawColor(renderer, 180, 80, 255, 255); break; // Purple on Black
        default: SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); break;
    }
}

// REMOVED: setSecondaryColor() - TRUE 1-BIT: only PRIMARY + BLACK (2 colors per scene)

void Renderer::clear() {
    // Always clear to black background
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

void Renderer::present() {
    // Apply post-processing before presenting
    // BUT skip it during cutscenes for clean readable text
    if (postProcessingEnabled && !cutsceneMode) {
        applyPostProcessing();
    }
    SDL_RenderPresent(renderer);
}

void Renderer::cleanup() {
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
}

void Renderer::applyPostProcessing() {
    // Only apply if master post-processing is enabled
    if (!postProcessingEnabled) return;
    
    // Dev menu scanlines toggle (independent of screen flash)
    if (scanlinesEnabled) {
        drawScanlines();
    }
    
    // Screen Flash effect (scanlines) - still works as before
    if (screenFlashEnabled && !scanlinesEnabled) {
        drawScanlines();
    }
    
    // Dev menu vignette toggle (independent of screen shake)
    if (vignetteEnabled) {
        drawVignette();
    }
    
    // Screen Shake effect (vignette - can be animated for shake)
    if (screenShakeEnabled && !vignetteEnabled) {
        drawVignette();
    }
    
    // Palette cycling effect (rainbow color shift)
    if (paletteCycleEnabled) {
        // Apply subtle color cycling to the screen
        static float cycleTime = 0.0f;
        cycleTime += 0.05f;
        int r = static_cast<int>(128 + 127 * sin(cycleTime));
        int g = static_cast<int>(128 + 127 * sin(cycleTime + 2.094f));
        int b = static_cast<int>(128 + 127 * sin(cycleTime + 4.188f));
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_MOD);
        SDL_SetRenderDrawColor(renderer, r, g, b, 30);
        SDL_Rect fullScreen = {0, 0, 1024, 768};
        SDL_RenderFillRect(renderer, &fullScreen);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    
    // CRT curvature simulation
    drawCRTCurvature();
    
    // === OMEGA MODE VISUAL EFFECTS ===
    // These effects match the unique sounds for each omega mode
    
    // HARDCORE MODE: Intense alarm-like rising tone - pulsing red border
    if (hardcoreModeEnabled) {
        static float hardcorePulse = 0.0f;
        hardcorePulse += 0.08f;
        float pulse = 0.5f + 0.5f * sin(hardcorePulse * 3.0f);
        if (pulse > 0.6f) {
            // Draw pulsing red warning border
            SDL_SetRenderDrawColor(renderer, 255, 60, 80, 80);
            for (int i = 0; i < 3; i++) {
                SDL_Rect border = {10 + i * 5, 10 + i * 5, 1004 - i * 10, 748 - i * 10};
                SDL_RenderDrawRect(renderer, &border);
            }
            setDrawColor();
        }
        // Additional screen shake when hardcore is active
        if (pulse > 0.8f) {
            // Random glitch lines
            for (int i = 0; i < 5; i++) {
                int y = rand() % 768;
                SDL_RenderDrawLine(renderer, 0, y, 1024, y);
            }
        }
    }
    
    // INFINITE BOSSES MODE: Deep ominous rumble - purple pulse rings
    if (infiniteBossesEnabled) {
        static float bossPulse = 0.0f;
        bossPulse += 0.03f;
        // Draw expanding purple rings from center
        for (int r = 0; r < 3; r++) {
            float ringSize = fmod(bossPulse * 50.0f + r * 80.0f, 200.0f);
            if (ringSize > 50.0f && ringSize < 180.0f) {
                int alpha = static_cast<int>(100 * (1.0f - ringSize / 200.0f));
                SDL_SetRenderDrawColor(renderer, 180, 80, 255, alpha);
                SDL_Rect ring = {512 - static_cast<int>(ringSize), 384 - static_cast<int>(ringSize * 0.75f),
                               static_cast<int>(ringSize * 2), static_cast<int>(ringSize * 1.5f)};
                SDL_RenderDrawRect(renderer, &ring);
            }
        }
        setDrawColor();
        
        // Subtle purple tint overlay
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_MOD);
        SDL_SetRenderDrawColor(renderer, 180, 80, 255, 15);
        SDL_Rect fullScreen = {0, 0, 1024, 768};
        SDL_RenderFillRect(renderer, &fullScreen);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
    
    // CHAOS MODE: Glitchy chaos - chromatic aberration and random distortion
    if (chaosModeEnabled) {
        static float chaosTime = 0.0f;
        chaosTime += 0.1f;
        
        // Random screen offset for glitch effect
        if (fmod(chaosTime, 1.0f) < 0.1f) {
            int glitchX = (rand() % 20) - 10;
            int glitchY = (rand() % 20) - 10;
            SDL_Rect glitchViewport = {glitchX, glitchY, 1024, 768};
            SDL_RenderSetViewport(renderer, &glitchViewport);
        }
        
        // Horizontal glitch lines (random tearing)
        for (int i = 0; i < 8; i++) {
            if (rand() % 20 == 0) {
                int y = rand() % 768;
                int h = rand() % 30 + 5;
                // Draw random horizontal strips offset
                int offset = (rand() % 40) - 20;
                SDL_Rect strip = {offset, y, 1024 - offset, h};
                SDL_SetRenderDrawColor(renderer, rand() % 255, rand() % 255, rand() % 255, 30);
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
                SDL_RenderFillRect(renderer, &strip);
            }
        }
        
        // Color channel separation (chromatic aberration simulation)
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        // Red offset left
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 8);
        SDL_Rect redOffset = {-3, 0, 1024, 768};
        SDL_RenderFillRect(renderer, &redOffset);
        // Blue offset right
        SDL_SetRenderDrawColor(renderer, 0, 0, 255, 8);
        SDL_Rect blueOffset = {3, 0, 1024, 768};
        SDL_RenderFillRect(renderer, &blueOffset);
        // Green stays center
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        
        // Reset viewport
        SDL_Rect normalViewport = {0, 0, 1024, 768};
        SDL_RenderSetViewport(renderer, &normalViewport);
        
        // Static noise effect
        for (int i = 0; i < 50; i++) {
            int x = rand() % 1024;
            int y = rand() % 768;
            if (rand() % 3 == 0) {
                SDL_RenderDrawPoint(renderer, x, y);
            }
        }
        setDrawColor();
    }
}

void Renderer::drawScanlines() {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 40);
    for (int y = 0; y < 768; y += 3) {
        SDL_RenderDrawLine(renderer, 0, y, 1024, y);
    }
}

void Renderer::drawVignette() {
    // Radial gradient vignette using circles
    int cx = 512, cy = 384;
    int maxRadius = 600;
    
    for (int r = maxRadius; r > 300; r -= 30) {
        int alpha = static_cast<int>(255 * (1.0f - static_cast<float>(r - 300) / 300.0f));
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, alpha);
        
        // Draw rough circle (not perfect, for authenticity)
        for (int angle = 0; angle < 360; angle += 10) {
            float rad = angle * 3.14159f / 180.0f;
            int x = cx + static_cast<int>(std::cos(rad) * r);
            int y = cy + static_cast<int>(std::sin(rad) * r);
            if (x >= 0 && x < 1024 && y >= 0 && y < 768) {
                SDL_RenderDrawPoint(renderer, x, y);
            }
        }
    }
}

void Renderer::drawCRTCurvature() {
    // Subtle edge darkening to simulate CRT curvature
    for (int edge = 0; edge < 40; edge++) {
        int alpha = static_cast<int>(100 * (1.0f - static_cast<float>(edge) / 40.0f));
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, alpha);
        
        // Top edge
        SDL_RenderDrawLine(renderer, edge, edge, 1024 - edge, edge);
        // Bottom edge
        SDL_RenderDrawLine(renderer, edge, 768 - edge, 1024 - edge, 768 - edge);
        // Left edge
        SDL_RenderDrawLine(renderer, edge, edge, edge, 768 - edge);
        // Right edge
        SDL_RenderDrawLine(renderer, 1024 - edge, edge, 1024 - edge, 768 - edge);
    }
}

void Renderer::updateCutsceneEffects(float deltaTime) {
    // Update fade transition
    if (fadeDirection != 0) {
        fadeProgress += fadeDirection * deltaTime * 2.0f; // 0.5s fade
        if (fadeProgress >= 1.0f) {
            fadeProgress = 1.0f;
            fadeDirection = 0;
        } else if (fadeProgress <= 0.0f) {
            fadeProgress = 0.0f;
        }
    }
    
    // Update subtitle typing effect
    subtitleOffset += deltaTime * 15.0f; // Characters per second
    subtitleVisibleChars = static_cast<int>(subtitleOffset);
    
    // Update cutscene shake
    updateCutsceneShake(deltaTime);
    
    // Update cutscene particles
    updateCutsceneParticles(deltaTime);
}

void Renderer::triggerCutsceneShake(float intensity, float duration) {
    cutsceneShakeIntensity = intensity;
    cutsceneShakeDuration = duration;
    cutsceneShakeTime = 0;
}

void Renderer::updateCutsceneShake(float deltaTime) {
    if (cutsceneShakeDuration > 0) {
        cutsceneShakeTime += deltaTime;
        if (cutsceneShakeTime >= cutsceneShakeDuration) {
            cutsceneShakeDuration = 0;
            cutsceneShakeIntensity = 0;
        }
    }
}

bool Renderer::checkAndResetTypingSound() {
    // Only play typing sound every 3 characters to avoid too much noise
    int currentChars = static_cast<int>(subtitleVisibleChars);
    if (subtitleVisibleChars > lastTypingCharCount && (currentChars % 3 == 0 || currentChars == 1)) {
        lastTypingCharCount = subtitleVisibleChars;
        return true;
    }
    return false;
}

void Renderer::updateCutsceneParticles(float deltaTime) {
    // Update existing particles
    for (auto it = cutsceneParticles.begin(); it != cutsceneParticles.end(); ) {
        it->lifetime -= deltaTime;
        if (it->lifetime <= 0) {
            it = cutsceneParticles.erase(it);
            continue;
        }
        it->x += it->vx * deltaTime;
        it->y += it->vy * deltaTime;
        ++it;
    }
    
    // Spawn new particles based on cutscene character
    if (cutsceneMode && cutsceneShakeDuration > 0) {
        // Spawn particles during shake
        for (int i = 0; i < 3; i++) {
            CutsceneParticle p;
            p.x = (rand() % 1024);
            p.y = (rand() % 768);
            p.vx = (rand() % 100 - 50);
            p.vy = (rand() % 100 - 50);
            p.lifetime = 0.5f;
            p.maxLifetime = 0.5f;
            cutsceneParticles.push_back(p);
        }
    }
    
    // Character-specific particles - more variety for all 10 character types
    if (cutsceneMode) {
        // Character 0: Transmission - static glitch falling particles
        if (cutsceneCharacter == 0 && rand() % 4 == 0) {
            CutsceneParticle p;
            p.x = rand() % 1024;
            p.y = rand() % 512;
            p.vx = (rand() % 20 - 10);
            p.vy = 30 + rand() % 50;
            p.lifetime = 0.4f;
            p.maxLifetime = 0.4f;
            cutsceneParticles.push_back(p);
        }
        // Character 1: Captain's Log - nostalgic floating dust
        else if (cutsceneCharacter == 1 && rand() % 6 == 0) {
            CutsceneParticle p;
            p.x = rand() % 1024;
            p.y = rand() % 512;
            p.vx = (rand() % 10 - 5);
            p.vy = -5 - rand() % 10;
            p.lifetime = 1.0f + rand() % 100 / 100.0f;
            p.maxLifetime = p.lifetime;
            cutsceneParticles.push_back(p);
        }
        // Character 2: AI Core - digital spark/electricity
        else if (cutsceneCharacter == 2 && rand() % 3 == 0) {
            CutsceneParticle p;
            p.x = 200 + rand() % 624;
            p.y = 150 + rand() % 212;
            p.vx = (rand() % 40 - 20);
            p.vy = (rand() % 40 - 20);
            p.lifetime = 0.2f;
            p.maxLifetime = 0.2f;
            cutsceneParticles.push_back(p);
        }
        // Character 3: Warning - sparks flying outward
        else if (cutsceneCharacter == 3 && rand() % 2 == 0) {
            CutsceneParticle p;
            p.x = 300 + rand() % 424;
            p.y = 200 + rand() % 112;
            p.vx = (rand() % 60 - 30);
            p.vy = (rand() % 60 - 30);
            p.lifetime = 0.3f;
            p.maxLifetime = 0.3f;
            cutsceneParticles.push_back(p);
        }
        // Character 4: Recovered Data - data fragment particles
        else if (cutsceneCharacter == 4 && rand() % 4 == 0) {
            CutsceneParticle p;
            p.x = rand() % 1024;
            p.y = rand() % 512;
            p.vx = 20 + rand() % 20;
            p.vy = 0;
            p.lifetime = 0.5f;
            p.maxLifetime = 0.5f;
            cutsceneParticles.push_back(p);
        }
        // Character 5: Survey Drone - scanning pulse rings
        else if (cutsceneCharacter == 5 && rand() % 5 == 0) {
            CutsceneParticle p;
            p.x = 256 + rand() % 512;
            p.y = 128 + rand() % 256;
            p.vx = 0;
            p.vy = 0;
            p.lifetime = 0.6f;
            p.maxLifetime = 0.6f;
            cutsceneParticles.push_back(p);
        }
        // Character 6: Emergency Broadcast - warning strobe particles
        else if (cutsceneCharacter == 6 && rand() % 2 == 0) {
            CutsceneParticle p;
            p.x = rand() % 1024;
            p.y = rand() % 512;
            p.vx = 0;
            p.vy = (rand() % 20 - 10);
            p.lifetime = 0.25f;
            p.maxLifetime = 0.25f;
            cutsceneParticles.push_back(p);
        }
        // Character 7: Corporate - professional rising bubbles
        else if (cutsceneCharacter == 7 && rand() % 7 == 0) {
            CutsceneParticle p;
            p.x = 100 + rand() % 824;
            p.y = 500;
            p.vx = (rand() % 10 - 5);
            p.vy = -15 - rand() % 20;
            p.lifetime = 0.8f;
            p.maxLifetime = 0.8f;
            cutsceneParticles.push_back(p);
        }
        // Character 8: Unknown Signal - ethereal floating particles
        else if (cutsceneCharacter == 8 && rand() % 5 == 0) {
            CutsceneParticle p;
            p.x = rand() % 1024;
            p.y = rand() % 512;
            p.vx = (rand() % 15 - 7);
            p.vy = (rand() % 15 - 7);
            p.lifetime = 0.7f + rand() % 50 / 100.0f;
            p.maxLifetime = p.lifetime;
            cutsceneParticles.push_back(p);
        }
        // Character 9: System Log - server blink particles
        else if (cutsceneCharacter == 9 && rand() % 3 == 0) {
            CutsceneParticle p;
            p.x = 350 + rand() % 324;
            p.y = 180 + rand() % 152;
            p.vx = (rand() % 10 - 5);
            p.vy = 0;
            p.lifetime = 0.15f;
            p.maxLifetime = 0.15f;
            cutsceneParticles.push_back(p);
        }
    }
}

void Renderer::drawCutsceneParticles(float time) {
    setDrawColor();
    for (const auto& p : cutsceneParticles) {
        float alpha = p.lifetime / p.maxLifetime;
        int size = static_cast<int>(3 * alpha);
        if (size < 1) size = 1;
        
        for (int dx = 0; dx < size; dx++) {
            for (int dy = 0; dy < size; dy++) {
                SDL_RenderDrawPoint(renderer, 
                    static_cast<int>(p.x) + dx, 
                    static_cast<int>(p.y) + dy);
            }
        }
    }
    setDrawColor();
}

void Renderer::render(GameState state,
                      const Player& player,
                      const Player& player2,
                      const int* highScoresSP,
                      const int* highScoresCoOp,
                      bool showCoOpScores,
                      const std::vector<Bullet>& bullets,
                      const std::vector<PowerUp>& powerUps,
                      const std::vector<Debris>& debris,
                      const std::vector<Secret>& secrets,
                      const std::vector<Particle>& particles,
                      const std::vector<Boss>& bosses,
                      const std::vector<BossBullet>& bossBullets,
                      int score, int lives, int level, int secretsFound, int totalSecrets,
                      const std::string& currentLog, int musicVol, int sfxVol, float deltaTime,
                      int langSelect, int menuSelect, bool inOptions, int optionsSelect,
                      int controlScheme, int difficulty, int musicVolume, int sfxVolume, bool postFxEnabled,
                      int pauseSelect,
                      float p1RapidFire, float p1Shield, int p1MultiShot, float p1SpeedBoost,
                      float p1Spread, float p1Invincible, float p1SlowMo, float p1AutoTarget,
                      float p2RapidFire, float p2Shield, int p2MultiShot, float p2SpeedBoost,
                      float p2Spread, float p2Invincible, float p2SlowMo, float p2AutoTarget,
                      bool p2Joined, int p1Score, int p1Lives, int p2Score, int p2Lives,
                      int devMenuSel, int omegaMenuSel, bool coOpEnabled, bool debugInfo, bool hitboxes,
                      bool showVelocityInfo, bool showPerformanceInfo,
                      bool showMemoryInfo, bool showEntityPhysicsInfo, bool showUpdateRenderInfo,
                      bool showNetworkStatsInfo, bool showAudioDebugInfo, bool showCollisionDebugInfo,
                      float renderTime) {
    
    // Store the menu selections for rendering
    devMenuSelection = devMenuSel;
    omegaMenuSelection = omegaMenuSel;
    coOpEnabled = coOpEnabled;
    showDebugInfo = debugInfo;
    showHitboxes = hitboxes;
    showVelocity = showVelocityInfo;
    showPerformance = showPerformanceInfo;
    showMemory = showMemoryInfo;
    showEntityPhysics = showEntityPhysicsInfo;
    showUpdateRender = showUpdateRenderInfo;
    showNetworkStats = showNetworkStatsInfo;
    showAudioDebug = showAudioDebugInfo;
    showCollisionDebug = showCollisionDebugInfo;
    lastRenderTime = renderTime; // Store actual render time
    
    // Update FPS history - calculate fps from deltaTime
    float currentFps = (deltaTime > 0) ? (1.0f / deltaTime) : 60.0f;
    fpsHistory[fpsHistoryIndex] = currentFps;
    fpsHistoryIndex = (fpsHistoryIndex + 1) % FPS_HISTORY_SIZE;
    
    // Store level stats for debug display
    currentDebugLevel = level;
    currentDebugSecretsFound = secretsFound;
    currentDebugTotalSecrets = totalSecrets;
    currentDebugDifficulty = difficulty;
    
    // Store power-up stats for debug display
    debugP1RapidFire = p1RapidFire;
    debugP1Shield = p1Shield;
    debugP1MultiShot = p1MultiShot;
    debugP1SpeedBoost = p1SpeedBoost;
    debugP1Spread = p1Spread;
    debugP1Invincible = p1Invincible;
    debugP1SlowMo = p1SlowMo;
    debugP1AutoTarget = p1AutoTarget;
    debugP2RapidFire = p2RapidFire;
    debugP2Shield = p2Shield;
    debugP2MultiShot = p2MultiShot;
    debugP2SpeedBoost = p2SpeedBoost;
    debugP2Spread = p2Spread;
    debugP2Invincible = p2Invincible;
    debugP2SlowMo = p2SlowMo;
    debugP2AutoTarget = p2AutoTarget;
    
    // Update extended debug stats (only count active entities, not cumulative every frame)
    debugGameTime += deltaTime;
    if (score > 0 && debugGameTime > 0) {
        debugScoreRate = static_cast<int>(score / debugGameTime);
    }
    
    // Count active entities (only update if they exist - don't accumulate every frame)
    int activeBullets = 0, activeEnemies = 0, activePowerups = 0, activeDebris = 0;
    for (const auto& b : bullets) if (b.active) activeBullets++;
    for (const auto& e : bosses) if (e.active && e.health > 0) activeEnemies++;
    for (const auto& p : powerUps) if (p.active) activePowerups++;
    for (const auto& d : debris) if (d.active) activeDebris++;
    
    // Only increment if there are active entities (not cumulative - just current state for display)
    // Actually, these should just show current counts, not accumulate
    debugShotsFired = activeBullets;
    debugEnemiesDestroyed = activeEnemies;
    debugPowerupsCollected = activePowerups;
    
    // Calculate player health (based on lives)
    debugP1Health = (player.lives > 0) ? (player.lives / 3.0f * 100.0f) : 0.0f;
    debugP2Health = (player2.lives > 0) ? (player2.lives / 3.0f * 100.0f) : 0.0f;
    
    // Debris stats - track active debris
    debugDebrisSpawned = activeDebris;
    
    // Calculate distance traveled (approximation from velocity)
    float p1Speed = std::sqrt(player.vx * player.vx + player.vy * player.vy);
    float p2Speed = std::sqrt(player2.vx * player2.vx + player2.vy * player2.vy);
    debugP1Distance += p1Speed * deltaTime;
    debugP2Distance += p2Speed * deltaTime;
    
    // Total secrets collected
    debugSecretsCollectedTotal = secretsFound;
    
    // Time in current level (approximate)
    debugTimeInLevel += deltaTime;
    
    // Store language for use in all draw functions
    currentLanguage = langSelect;
    
    // Apply post-processing setting from game options
    if (postFxEnabled != postProcessingEnabled) {
        postProcessingEnabled = postFxEnabled;
    }
    
    // Apply screen shake offset to viewport
    int shakeX = 0, shakeY = 0;
    if (shakeDuration > 0) {
        float progress = shakeTime / shakeDuration;
        float currentIntensity = shakeIntensity * (1.0f - progress);
        shakeX = static_cast<int>((rand() % 200 - 100) / 100.0f * currentIntensity);
        shakeY = static_cast<int>((rand() % 200 - 100) / 100.0f * currentIntensity);
    }
    
    SDL_Rect viewport = {shakeX, shakeY, 1024, 768};
    SDL_RenderSetViewport(renderer, &viewport);
    
    // Draw flash effect overlay (for P2 join/respawn)
    if (flashDuration > 0) {
        float progress = flashTime / flashDuration;
        float currentFlash = flashIntensity * (1.0f - progress);
        if (currentFlash > 0.1f) {
            // Draw screen flash as concentric outlines
            setDrawColor();
            int lines = static_cast<int>(currentFlash * 10);
            for (int i = 0; i < lines; i++) {
                SDL_Rect flashRect = {100 + i * 30, 80 + i * 20, 824 - i * 60, 608 - i * 40};
                SDL_RenderDrawRect(renderer, &flashRect);
            }
        }
    }
    
    float time = SDL_GetTicks() / 1000.0f;
    
    // Update cutscene effects (fade transitions, subtitle typing)
    updateCutsceneEffects(deltaTime);
    
    setDrawColor();
    
    if (state == STATE_BOOT) {
        drawBootSequence(time);
    } else if (state == STATE_LANGUAGE) {
        drawLanguageSelect(time, langSelect);
    } else if (state == STATE_MENU) {
        drawBackground(time);
        if (inOptions) {
            drawOptionsMenu(time, optionsSelect, controlScheme, difficulty, musicVolume, sfxVolume, postFxEnabled, screenShakeEnabled, screenFlashEnabled, particlesEnabled, motionBlurEnabled);
        } else {
            drawMenu(time, menuSelect, highScoresSP, highScoresCoOp, showCoOpScores);
        }
    } else if (state == STATE_CONTROLS) {
        drawBackground(time);
        drawControlsScreen(time);
    } else if (state == STATE_DEV_MENU) {
        drawBackground(time);
        drawDevMenu(time, devMenuSelection);
    } else if (state == STATE_OMEGA_MENU) {
        drawBackground(time);
        drawOmegaMenu(time, omegaMenuSelection, coOpEnabled, hardcoreModeEnabled, infiniteBossesEnabled, chaosModeEnabled);
    } else if (state == STATE_PAUSED) {
        // Draw the game underneath, then overlay pause menu
        drawBackground(time);
        
        setDrawColor();
        
        for (const auto& s : secrets) {
            if (s.active && !s.collected) drawSecret(s);
        }
        
        // Draw power-ups
        for (const auto& p : powerUps) {
            if (p.active) drawPowerUp(p);
        }
        
        for (const auto& b : bullets) {
            if (b.active) drawBullet(b);
        }
        for (const auto& d : debris) {
            if (d.active) drawDebris(d);
        }
        // Only draw particles if particles are enabled
        if (particlesEnabled) {
            for (const auto& p : particles) {
                if (p.active) drawParticle(p);
            }
        }
        for (const auto& boss : bosses) {
            if (boss.active && boss.health > 0) drawBoss(boss);
        }
        for (const auto& bb : bossBullets) {
            if (bb.active) drawBossBullet(bb);
        }
        if (player.alive && !player.invulnerable) {
            drawPlayer(player);
        }
        
        // Draw pause menu overlay
        drawPauseMenu(time, pauseSelect);
        
        // Draw UI (score, lives, etc)
        drawUI(score, lives, level, secretsFound, totalSecrets, p1RapidFire, p1Shield, p1MultiShot, p1SpeedBoost, p1Spread, p1Invincible, p1SlowMo, p1AutoTarget, p2RapidFire, p2Shield, p2MultiShot, p2SpeedBoost, p2Spread, p2Invincible, p2SlowMo, p2AutoTarget, p2Joined, p1Score, p1Lives, p2Score, p2Lives);
    } else if (state == STATE_GAMEOVER) {
        drawBackground(time);
        drawGameOver(score, false, player.lives, player2.lives, p2Joined, player.score, player2.score);
    } else if (state == STATE_VICTORY) {
        drawBackground(time);
        drawGameOver(score, true, player.lives, player2.lives, p2Joined, player.score, player2.score);
    } else if (state == STATE_LEVEL_PREVIEW) {
        // Super Mario Bros-style level preview
        drawLevelPreview(previewLevel, previewDebrisTypes, previewHasBoss);
    } else if (state == STATE_CUTSCENE) {
        // Cutscenes have special backgrounds based on content
        if (bgStyle == 0) drawBackground(time);
        else if (bgStyle == 1) drawBackgroundStyle2(time);
        else if (bgStyle == 2) drawBackgroundStyle3(time);
        else if (bgStyle == 3) drawBackgroundStyle4(time);
        else drawBackground(time);
        drawCutscene(currentLog);
    } else {
        drawBackground(time);
        
        setDrawColor();
        
        for (const auto& s : secrets) {
            if (s.active && !s.collected) drawSecret(s);
        }
        
        for (const auto& b : bullets) {
            if (b.active) drawBullet(b);
        }
        
        for (const auto& d : debris) {
            if (d.active) drawDebris(d);
        }
        
        // Only draw particles if particles are enabled
        if (particlesEnabled) {
            for (const auto& p : particles) {
                if (p.active) drawParticle(p);
            }
        }

        for (const auto& boss : bosses) {
            if (boss.active && boss.health > 0) drawBoss(boss);
        }

        for (const auto& bb : bossBullets) {
            if (bb.active) drawBossBullet(bb);
        }
        
        // Draw Player 1
        if (player.alive && !player.invulnerable) {
            drawPlayer(player);
        } else if (player.invulnerable) {
            if (static_cast<int>(SDL_GetTicks() / 100) % 2 == 0) {
                drawPlayer(player);
            }
        }
        
        // Draw Player 2 (co-op)
        if (player2.alive && !player2.invulnerable) {
            drawPlayer(player2);
        } else if (player2.invulnerable) {
            if (static_cast<int>(SDL_GetTicks() / 100) % 2 == 0) {
                drawPlayer(player2);
            }
        }
        
        drawUI(score, lives, level, secretsFound, totalSecrets, p1RapidFire, p1Shield, p1MultiShot, p1SpeedBoost, p1Spread, p1Invincible, p1SlowMo, p1AutoTarget, p2RapidFire, p2Shield, p2MultiShot, p2SpeedBoost, p2Spread, p2Invincible, p2SlowMo, p2AutoTarget, p2Joined, p1Score, p1Lives, p2Score, p2Lives);
        drawVolumeHUD(musicVol, sfxVol);
        
        // Draw debug info if enabled
        if (showDebugInfo) {
            // Use actual entity counts from the vectors
            int counts[6];
            counts[0] = static_cast<int>(debris.size());
            counts[1] = static_cast<int>(bullets.size());
            counts[2] = static_cast<int>(powerUps.size());
            counts[3] = static_cast<int>(bosses.size());
            counts[4] = static_cast<int>(particles.size());
            counts[5] = static_cast<int>(bossBullets.size());
            // Calculate FPS from deltaTime
            float fps = (deltaTime > 0) ? (1.0f / deltaTime) : 0.0f;
            drawDebugInfo(counts, fps, player, player2, p2Joined, debris, deltaTime, musicVol, sfxVol);
        }
        
        // Draw hitboxes if enabled (outside debug info block so they show even without debug)
        if (showHitboxes) {
            // Draw player hitbox
            SDL_Rect playerBox = {static_cast<int>(player.x - 15), static_cast<int>(player.y - 15), 30, 30};
            SDL_RenderDrawRect(renderer, &playerBox);
            
            // Draw P2 hitbox when co-op is active
            if (p2Joined) {
                SDL_Rect p2Box = {static_cast<int>(player2.x - 15), static_cast<int>(player2.y - 15), 30, 30};
                SDL_RenderDrawRect(renderer, &p2Box);
            }
            
            // Draw debris hitboxes
            for (const auto& d : debris) {
                if (d.active) {
                    SDL_Rect dBox = {static_cast<int>(d.x - d.radius), static_cast<int>(d.y - d.radius), 
                                   static_cast<int>(d.radius * 2), static_cast<int>(d.radius * 2)};
                    SDL_RenderDrawRect(renderer, &dBox);
                }
            }
            
            // Draw bullet hitboxes
            for (const auto& b : bullets) {
                if (b.active) {
                    SDL_Rect bBox = {static_cast<int>(b.x - 3), static_cast<int>(b.y - 3), 6, 6};
                    SDL_RenderDrawRect(renderer, &bBox);
                }
            }
            
            // Draw powerup hitboxes
            for (const auto& p : powerUps) {
                if (p.active) {
                    SDL_Rect pBox = {static_cast<int>(p.x - p.radius), static_cast<int>(p.y - p.radius),
                                   static_cast<int>(p.radius * 2), static_cast<int>(p.radius * 2)};
                    SDL_RenderDrawRect(renderer, &pBox);
                }
            }
            
            // Draw boss hitboxes
            for (const auto& boss : bosses) {
                if (boss.active && boss.health > 0) {
                    SDL_Rect bossBox = {static_cast<int>(boss.x - boss.radius), static_cast<int>(boss.y - boss.radius),
                                       static_cast<int>(boss.radius * 2), static_cast<int>(boss.radius * 2)};
                    SDL_RenderDrawRect(renderer, &bossBox);
                }
            }
            
            // Draw boss bullet hitboxes
            for (const auto& bb : bossBullets) {
                if (bb.active) {
                    SDL_Rect bbBox = {static_cast<int>(bb.x - 5), static_cast<int>(bb.y - 5), 10, 10};
                    SDL_RenderDrawRect(renderer, &bbBox);
                }
            }
        }
        
        if (!currentLog.empty()) {
            drawLog(currentLog);
        }
    }
}

void Renderer::setScreenShake(float intensity, float duration) {
    shakeIntensity = intensity;
    shakeDuration = duration;
    shakeTime = 0;
}

void Renderer::updateScreenShake(float deltaTime) {
    if (shakeDuration > 0) {
        shakeTime += deltaTime;
        if (shakeTime >= shakeDuration) {
            shakeDuration = 0;
            shakeIntensity = 0;
        }
    }
}

void Renderer::setFlash(float intensity, float duration) {
    flashIntensity = intensity;
    flashDuration = duration;
    flashTime = 0;
}

void Renderer::updateFlash(float deltaTime) {
    if (flashDuration > 0) {
        flashTime += deltaTime;
        if (flashTime >= flashDuration) {
            flashDuration = 0;
            flashIntensity = 0;
        }
    }
}

void Renderer::drawBackground(float time) {
    // Default space background
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    setDrawColor();
    
    // Animated stars
    for (int i = 0; i < 80; i++) {
        float angle = i * 0.618033988749895f * 6.28318f;
        float dist = 100.0f + fmod(i * 37.0f + time * 3.0f, 450.0f);
        int x = 512 + static_cast<int>(std::cos(angle + time * 0.02f) * dist);
        int y = 384 + static_cast<int>(std::sin(angle + time * 0.02f) * dist);
        if (x >= 0 && x < 1024 && y >= 0 && y < 768) {
            // Vary star size
            if (i % 3 == 0) {
                SDL_RenderDrawPoint(renderer, x, y);
                SDL_RenderDrawPoint(renderer, x+1, y);
            } else {
                SDL_RenderDrawPoint(renderer, x, y);
            }
        }
    }
    
    // Orbiting elements (space station parts)
    setDrawColor();
    for (int i = 0; i < 6; i++) {
        float bx = 512 + std::sin(time * 0.25f + i * 1.2f) * 200.0f;
        float by = 384 + std::cos(time * 0.2f + i) * 120.0f;
        
        // Draw as small rectangles
        SDL_Rect ring = {static_cast<int>(bx), static_cast<int>(by), 50, 30};
        SDL_RenderDrawRect(renderer, &ring);
        SDL_Rect inner = {static_cast<int>(bx + 12), static_cast<int>(by + 8), 26, 14};
        SDL_RenderDrawRect(renderer, &inner);
    }
    
    // Central station silhouette
    setDrawColor();
    int cx = 512 + static_cast<int>(std::sin(time * 0.08f) * 20);
    int cy = 384 + static_cast<int>(std::cos(time * 0.06f) * 15);
    
    SDL_Rect station = {cx - 100, cy - 60, 200, 120};
    SDL_RenderDrawRect(renderer, &station);
    SDL_Rect core = {cx - 25, cy - 25, 50, 50};
    SDL_RenderDrawRect(renderer, &core);
    
    for (int j = 0; j < 4; j++) {
        SDL_Rect arm = {cx - 110 - j * 12, cy - 12 + j * 18, 35 + j * 6, 10};
        SDL_RenderDrawRect(renderer, &arm);
    }
    
    for (int j = 0; j < 4; j++) {
        SDL_Rect arm = {cx + 75 + j * 12, cy - 8 - j * 14, 35 + j * 6, 10};
        SDL_RenderDrawRect(renderer, &arm);
    }
}

void Renderer::drawBackgroundStyle1(float time) {
    // Same as default - space
    drawBackground(time);
}

void Renderer::drawBackgroundStyle2(float time) {
    // Station interior - more mechanical, danger feel
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    setDrawColor();
    
    // Grid lines - floor/ceiling
    for (int i = 0; i < 20; i++) {
        int y = 50 + i * 35;
        SDL_RenderDrawLine(renderer, 0, y, 1024, y);
    }
    for (int i = 0; i < 30; i++) {
        int x = i * 40;
        SDL_RenderDrawLine(renderer, x, 50, x, 718);
    }
    
    // Glowing panels
    setDrawColor();
    for (int i = 0; i < 8; i++) {
        int px = 100 + i * 120;
        SDL_Rect panel = {px, 100, 80, 40};
        SDL_RenderDrawRect(renderer, &panel);
        
        // Inner detail - consistent positioning
        SDL_Rect pInner = {px + 10, 110, 60, 20};
        SDL_RenderDrawRect(renderer, &pInner);
    }
    
    // Pipes running along ceiling/floor
    setDrawColor();
    SDL_Rect pipe1 = {0, 30, 1024, 8};
    SDL_RenderDrawRect(renderer, &pipe1);
    SDL_Rect pipe2 = {0, 730, 1024, 8};
    SDL_RenderDrawRect(renderer, &pipe2);
    
    // Flickering lights
    float flicker = (static_cast<int>(time * 10) % 3 == 0) ? 0.3f : 1.0f;
    if (flicker > 0.5f) {
        for (int i = 0; i < 5; i++) {
            int lx = 200 + i * 180;
            SDL_RenderDrawPoint(renderer, lx, 45);
            SDL_RenderDrawPoint(renderer, lx + 1, 45);
        }
    }
    
    // Warning stripes at edges
    setDrawColor();
    for (int i = 0; i < 768; i += 20) {
        SDL_RenderDrawLine(renderer, 0, i, 30, i + 10);
        SDL_RenderDrawLine(renderer, 994, i, 1024, i + 10);
    }
}

void Renderer::drawBackgroundStyle3(float time) {
    // Danger/alert - red warning aesthetic
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    setDrawColor();
    
    // Pulsing warning lights
    float pulse = 0.5f + 0.5f * std::sin(time * 4.0f);
    
    // Rotating warning beacon
    int beaconX = 512 + static_cast<int>(std::cos(time * 2.0f) * 300);
    int beaconY = 384 + static_cast<int>(std::sin(time * 2.0f) * 200);
    
    SDL_Rect beacon = {beaconX - 20, beaconY - 20, 40, 40};
    if (pulse > 0.5f) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    }
    SDL_RenderDrawRect(renderer, &beacon);
    setDrawColor();
    
    // Zigzag warning lines
    for (int y = 50; y < 718; y += 80) {
        for (int x = 0; x < 1024; x += 60) {
            SDL_RenderDrawLine(renderer, x, y, x + 30, y + 40);
            SDL_RenderDrawLine(renderer, x + 30, y + 40, x + 60, y);
        }
    }
    
    // Blinking status indicators
    if (static_cast<int>(time * 2) % 2 == 0) {
        for (int i = 0; i < 10; i++) {
            int ix = 80 + i * 100;
            SDL_RenderDrawPoint(renderer, ix, 70);
            SDL_RenderDrawPoint(renderer, ix + 1, 70);
            SDL_RenderDrawPoint(renderer, ix, 698);
            SDL_RenderDrawPoint(renderer, ix + 1, 698);
        }
    }
    
    // Cross pattern - target reticle
    SDL_RenderDrawLine(renderer, 400, 284, 400, 484);
    SDL_RenderDrawLine(renderer, 324, 384, 700, 384);
    SDL_Rect targetOuter = {300, 300, 100, 100};
    SDL_Rect targetInner = {340, 340, 20, 20};
    SDL_RenderDrawRect(renderer, &targetOuter);
    SDL_RenderDrawRect(renderer, &targetInner);
}

void Renderer::drawBackgroundStyle4(float time) {
    // Victory/success - celebratory, hopeful
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    setDrawColor();
    
    // Radiating lines from center
    for (int i = 0; i < 24; i++) {
        float angle = i * 3.14159f / 12.0f + time * 0.3f;
        int sx = 512;
        int sy = 384;
        int ex = sx + static_cast<int>(std::cos(angle) * 400);
        int ey = sy + static_cast<int>(std::sin(angle) * 400);
        
        // Vary line length
        float lenMod = 0.5f + 0.5f * std::sin(time * 2.0f + i);
        ex = sx + static_cast<int>((ex - sx) * lenMod);
        ey = sy + static_cast<int>((ey - sy) * lenMod);
        
        SDL_RenderDrawLine(renderer, sx, sy, ex, ey);
    }
    
    // Floating particles - celebration
    for (int i = 0; i < 30; i++) {
        float px = 100.0f + fmod(i * 73.0f + time * 40.0f, 824.0f);
        float py = 100.0f + fmod(i * 47.0f + time * 30.0f + i * 20.0f, 568.0f);
        SDL_RenderDrawPoint(renderer, static_cast<int>(px), static_cast<int>(py));
    }
    
    // Rising data streams
    setDrawColor();
    for (int i = 0; i < 5; i++) {
        int sx = 200 + i * 160;
        int baseY = 768 - static_cast<int>(fmod(time * 60.0f + i * 100.0f, 400.0f));
        SDL_RenderDrawLine(renderer, sx, baseY, sx, baseY + 100);
        SDL_RenderDrawLine(renderer, sx + 20, baseY + 20, sx + 20, baseY + 80);
    }
    
    // Success checkmarks
    setDrawColor();
    int checkX = 700 + static_cast<int>(std::sin(time) * 20);
    SDL_RenderDrawLine(renderer, checkX - 30, 384, checkX - 10, 404);
    SDL_RenderDrawLine(renderer, checkX - 10, 404, checkX + 30, 364);
    
    checkX = 324 + static_cast<int>(std::cos(time) * 20);
    SDL_RenderDrawLine(renderer, checkX - 30, 384, checkX - 10, 404);
    SDL_RenderDrawLine(renderer, checkX - 10, 404, checkX + 30, 364);
}

void Renderer::drawBootSequence(float time) {
    // Classic game boot sequence - using translations
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    // Increment boot timer
    bootTimer += 0.016f;
    
    // Clear to black
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    setDrawColor();
    
    // Scanline effect
    for (int y = 0; y < 768; y += 2) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderDrawLine(renderer, 0, y, 1024, y);
    }
    
    setDrawColor();
    
    // Company logo / title - TRANSLATED
    if (bootTimer > 0.5f) {
        float flicker = 0.7f + 0.3f * sin(time * 10.0f);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, static_cast<Uint8>(255 * flicker));
        drawText(512 - 120, 150, L(lang, TXT_CREATIVE_LABS_PRESENTS));
    }
    
    // System check - TRANSLATED
    if (bootTimer > 1.5f) {
        drawText(200, 250, L(lang, TXT_SYSTEM_DIAGNOSTIC));
        
        // CPU check
        if (bootTimer > 2.0f) {
            drawText(200, 290, L(lang, TXT_CPU_OK));
            for (int i = 0; i < 3; i++) {
                if (static_cast<int>(bootTimer * 2) % 3 == i) {
                    drawText(300 + i * 10, 290, ".");
                }
            }
        }
        
        // Memory check
        if (bootTimer > 2.5f) {
            drawText(200, 320, L(lang, TXT_MEMORY_640K_OK));
        }
        
        // Video check
        if (bootTimer > 3.0f) {
            drawText(200, 350, L(lang, TXT_VIDEO_CHECKING));
            if (bootTimer > 3.5f) {
                drawText(200, 350, L(lang, TXT_VIDEO_OK));
            }
        }
        
        // Audio check
        if (bootTimer > 4.0f) {
            drawText(200, 380, L(lang, TXT_AUDIO_INITIALIZING));
            if (bootTimer > 4.5f) {
                drawText(200, 380, L(lang, TXT_AUDIO_OK));
            }
        }
    }
    
    // Loading message - TRANSLATED
    if (bootTimer > 5.0f) {
        drawText(200, 450, L(lang, TXT_LOADING_GAME_DATA));
        
        float progress = (bootTimer - 5.0f) / 3.0f;
        if (progress > 1.0f) progress = 1.0f;
        
        SDL_Rect progBg = {200, 480, 400, 20};
        SDL_RenderDrawRect(renderer, &progBg);
        
        SDL_Rect progFill = {202, 482, static_cast<int>(396 * progress), 16};
        SDL_RenderFillRect(renderer, &progFill);
    }
    
    // Game title - TRANSLATED
    if (bootTimer > 7.0f) {
        setDrawColor();
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_WHATS_HIDING_IN_THERE))/2 + 20, 560, L(lang, TXT_WHATS_HIDING_IN_THERE));
        
        setDrawColor();
        drawText(512 - 60, 600, L(lang, TXT_VERSION_100));
        drawText(512 - 50, 630, L(lang, TXT_2147_EREBOS_9));
    }
    
    // Press key prompt - TRANSLATED
    if (bootTimer > 9.0f) {
        if (static_cast<int>(time * 6) % 2 == 0) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        } else {
            setDrawColor();
        }
        drawText(512 - 70, 700, L(lang, TXT_PRESS_ANY_KEY));
        
        setDrawColor();
    }
    
    setDrawColor();
}

int Renderer::calculateDynamicTextWidth(const std::string& text) {
    // Calculate dynamic width based on actual text content using TTF_SizeUTF8
    // This properly handles variable-width characters (Japanese, Chinese, Korean, etc.)
    if (!fontMedium || text.empty()) {
        return static_cast<int>(text.length()) * 7 + 40;  // Fallback
    }
    
    int w, h;
    TTF_SizeUTF8(fontMedium, text.c_str(), &w, &h);
    return w + 40;  // Add padding
}

int Renderer::calculateDynamicTextHeight(const std::string& text, int maxWidth) {
    // Calculate dynamic height based on text length and max width
    // Wraps text if it would exceed the max width
    int charsPerLine = maxWidth / 7;
    if (charsPerLine < 10) charsPerLine = 10; // Minimum chars per line
    int numLines = (text.length() + charsPerLine - 1) / charsPerLine;
    int height = numLines * 10 + 20; // Height based on number of lines
    // Cap height to prevent excessive heights from very long texts (like the Arabic crash bug)
    if (height > 200) height = 200;
    if (height < 28) height = 28; // Minimum height
    return height;
}

void Renderer::drawLanguageSelect(float time, int selectedLang) {
    // Use translations for language selection screen
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    // Clear to black
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    setDrawColor();
    
    // Title - TRANSLATED
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SELECT_LANGUAGE))/2 + 20, 80, L(lang, TXT_SELECT_LANGUAGE));
    
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_USE_UP_DOWN_ARROWS))/2 + 20, 120, L(lang, TXT_USE_UP_DOWN_ARROWS));
    
    setDrawColor();
    
    // Smooth scrolling - keep selected language centered
    int targetY = 335;  // Center of visible area
    int itemY = 200 + selectedLang * 70;
    int desiredScroll = targetY - itemY;  // Negative = scroll up (add negative to move items up)
    
    // Clamp: first item at top (desiredScroll <= 0), last item at bottom
    if (desiredScroll > 0) desiredScroll = 0;  // Can't scroll past first item
    int numItems = TOTAL_LANGUAGES;
    int maxScroll = 450 - (200 + (numItems - 1) * 70);  // Allow more scroll room
    if (desiredScroll < maxScroll) desiredScroll = maxScroll;
    
    // Smooth easing - slower for smoother feel
    if (languageScrollOffset < desiredScroll) {
        languageScrollOffset += 6;
        if (languageScrollOffset > desiredScroll) languageScrollOffset = desiredScroll;
    } else if (languageScrollOffset > desiredScroll) {
        languageScrollOffset -= 6;
        if (languageScrollOffset < desiredScroll) languageScrollOffset = desiredScroll;
    }
    
    // Calculate visible range based on scroll offset
    int startIdx = static_cast<int>((-languageScrollOffset + 200) / 70);
    if (startIdx < 0) startIdx = 0;
    int visibleCount = 6;
    if (startIdx + visibleCount > TOTAL_LANGUAGES) visibleCount = TOTAL_LANGUAGES - startIdx;
    
    for (int i = 0; i < visibleCount; i++) {
        int langIdx = startIdx + i;
        if (langIdx >= TOTAL_LANGUAGES) break;
        int y = 200 + i * 70 + languageScrollOffset;
        
        // Skip if off screen
        if (y < 150 || y > 600) continue;
        
        // Highlight selected language with toggle effect
        if (langIdx == selectedLang) {
            if (static_cast<int>(time * 8) % 2 == 0) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            } else {
                setDrawColor();
            }
            
            drawText(180, y, ">");
            drawText(800, y, "<");
        } else {
            setDrawColor();
        }
        
        // Draw language name - use native names from LANG_NAMES
        drawText(512 - calculateDynamicTextWidth(LANG_NAMES[langIdx])/2 + 20, y, LANG_NAMES[langIdx]);
        
        setDrawColor();
    }
    
    // Draw scrollbar
    if (TOTAL_LANGUAGES > 6) {
        int barX = 970;
        int barY = 180;
        int barHeight = 350;
        int thumbHeight = static_cast<int>(barHeight * 6.0f / TOTAL_LANGUAGES);
        if (thumbHeight < 20) thumbHeight = 20;
        int thumbY = barY + static_cast<int>((-languageScrollOffset / static_cast<float>(maxScroll)) * (barHeight - thumbHeight));
        if (thumbY < barY) thumbY = barY;
        if (thumbY + thumbHeight > barY + barHeight) thumbY = barY + barHeight - thumbHeight;
        
        // Draw track
        SDL_Rect track = {barX, barY, 8, barHeight};
        SDL_RenderDrawRect(renderer, &track);
        // Draw thumb
        SDL_Rect thumb = {barX - 2, thumbY, 12, thumbHeight};
        SDL_RenderDrawRect(renderer, &thumb);
    }
    
    // Navigation instructions - TRANSLATED
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_UP_DOWN_TO_SELECT))/2 + 20, 550, L(lang, TXT_UP_DOWN_TO_SELECT));
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SPACE_TO_CONFIRM))/2 + 20, 580, L(lang, TXT_SPACE_TO_CONFIRM));
    
    // Language description - TRANSLATED
    setDrawColor();
    drawText(200, 640, L(lang, TXT_LANGUAGE_AFFECTS));
    drawText(200, 670, L(lang, TXT_SUBTITLES_MENUS_MESSAGES));
    
    // Current selection indicator at bottom
    setDrawColor();
    char selBuf[64];
    snprintf(selBuf, sizeof(selBuf), "%s %s", L(lang, TXT_SELECTED), LANG_NAMES[selectedLang]);
    drawText(512 - calculateDynamicTextWidth(selBuf)/2 + 20, 720, selBuf);
    
    setDrawColor();
}

void Renderer::drawOptionsMenu(float time, int selectedItem, int controlScheme, int difficulty, int musicVol, int sfxVol, bool postFxEnabled, bool screenShake, bool screenFlash, bool particles, bool motionBlur) {
    // Options menu with translations and scrolling support
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    // Calculate scroll offset to keep selected item visible with smooth scrolling
    // Items are drawn at y = 160 + i * 55, visible area starts around y=150 and ends around y=600
    // We want selected item to be in the middle of visible area (around y=350)
    
    // Smooth scrolling - keep selected item centered at targetY
    int targetY = 350;
    int itemY = 160 + selectedItem * 55;
    int desiredScroll = targetY - itemY;  // Negative = scroll up
    
    // Clamp: first item at top, allow scrolling to show last item properly
    if (desiredScroll > 0) desiredScroll = 0;
    int numItems = 14;
    int maxScroll = 450 - (160 + (numItems - 1) * 55);  // Allow more scroll room
    if (desiredScroll < maxScroll) desiredScroll = maxScroll;
    
    // Smooth easing - slower for smoother feel
    if (optionsScrollOffset < desiredScroll) {
        optionsScrollOffset += 6;
        if (optionsScrollOffset > desiredScroll) optionsScrollOffset = desiredScroll;
    } else if (optionsScrollOffset > desiredScroll) {
        optionsScrollOffset -= 6;
        if (optionsScrollOffset < desiredScroll) optionsScrollOffset = desiredScroll;
    }
    
    setDrawColor();
    
    // Title - TRANSLATED
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_OPTIONS_TITLE))/2 + 20, 80, L(lang, TXT_OPTIONS_TITLE));
    
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_USE_UP_DOWN))/2 + 20, 110, L(lang, TXT_USE_UP_DOWN));
    
    setDrawColor();
    
    // Options items - 12 items total (0-11) with scrolling
    const char* optionLabels[14];
    const char* optionValues[14];
    
    // Control Scheme
    optionLabels[0] = L(lang, TXT_CONTROL_SCHEME);
    optionValues[0] = controlScheme == 0 ? L(lang, TXT_CLASSIC_THRUST) : L(lang, TXT_SHOOT_TO_MOVE);
    
    // Difficulty
    optionLabels[1] = L(lang, TXT_DIFFICULTY);
    if (difficulty == 0) optionValues[1] = L(lang, TXT_EASY);
    else if (difficulty == 1) optionValues[1] = L(lang, TXT_NORMAL);
    else optionValues[1] = L(lang, TXT_HARD);
    
    // Music Volume
    optionLabels[2] = L(lang, TXT_MUSIC_VOL);
    static char musicBuf[16];
    snprintf(musicBuf, sizeof(musicBuf), "%d%%", musicVol);
    optionValues[2] = musicBuf;
    
    // SFX Volume
    optionLabels[3] = L(lang, TXT_SFX_VOL);
    static char sfxBuf[16];
    snprintf(sfxBuf, sizeof(sfxBuf), "%d%%", sfxVol);
    optionValues[3] = sfxBuf;
    
    // Post Processing
    optionLabels[4] = L(lang, TXT_POST_FX);
    optionValues[4] = postFxEnabled ? L(lang, TXT_ON) : L(lang, TXT_OFF);
    
    // Screen Shake
    optionLabels[5] = "SCREEN SHAKE:";
    optionValues[5] = screenShake ? L(lang, TXT_ON) : L(lang, TXT_OFF);
    
    // Screen Flash
    optionLabels[6] = "SCREEN FLASH:";
    optionValues[6] = screenFlash ? L(lang, TXT_ON) : L(lang, TXT_OFF);
    
    // Particle Effects
    optionLabels[7] = "PARTICLES:";
    optionValues[7] = particles ? L(lang, TXT_ON) : L(lang, TXT_OFF);
    
    // Motion Blur
    optionLabels[8] = "MOTION BLUR:";
    optionValues[8] = motionBlur ? L(lang, TXT_ON) : L(lang, TXT_OFF);
    
    // DEV MENU (selectable)
    optionLabels[9] = "> DEV MENU";
    optionValues[9] = "[SELECT]";
    
    // OMEGA MENU (with warning)
    optionLabels[10] = "!!! OMEGA MENU !!!";
    optionValues[10] = "[SELECT]";
    
    // AUDIO OPTIONS (selectable)
    optionLabels[11] = "> AUDIO OPTIONS";
    optionValues[11] = "[SELECT]";
    
    // Fullscreen
    optionLabels[12] = "FULLSCREEN:";
    optionValues[12] = fullscreenEnabled ? L(lang, TXT_ON) : L(lang, TXT_OFF);
    
    // Back
    optionLabels[13] = L(lang, TXT_BACK);
    optionValues[13] = "[SELECT]";
    
    // Draw options with scroll offset applied
    for (int i = 0; i < 14; i++) {
        int y = 160 + i * 55 + optionsScrollOffset;
        
        // Highlight selected item
        if (i == selectedItem) {
            if (static_cast<int>(time * 8) % 2 == 0) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            } else {
                setDrawColor();
            }
            
            drawText(80, y, ">");
            drawText(900, y, "<");
        } else {
            setDrawColor();
        }
        
        // Draw label
        if (optionLabels[i] && strlen(optionLabels[i]) > 0) {
            drawText(120, y, optionLabels[i]);
            
            // Draw value
            if (optionValues[i] && strlen(optionValues[i]) > 0) {
                // Adjustable values have arrows
                if (i >= 2 && i <= 4) {
                    drawText(512 - 30, y, "<");
                    drawText(512 + calculateDynamicTextWidth(optionValues[i])/2 + 40, y, ">");
                }
                drawText(512 - calculateDynamicTextWidth(optionValues[i])/2 + 20, y, optionValues[i]);
            }
        } else if (i == 7) {
            // Back option
            drawText(512 - calculateDynamicTextWidth(optionValues[7])/2 + 20, y, optionValues[7]);
        }
        
        setDrawColor();
    }
    
    // Show current values info at bottom
    setDrawColor();
    if (selectedItem == 0) {
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_CONTROL_SCHEME_INFO))/2 + 20, 600, L(lang, TXT_CONTROL_SCHEME_INFO));
    } else if (selectedItem == 1) {
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_DIFFICULTY_INFO))/2 + 20, 600, L(lang, TXT_DIFFICULTY_INFO));
    }
    
    // Navigation hint
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_LEFT_RIGHT))/2 + 20, 680, L(lang, TXT_LEFT_RIGHT));
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_ESC_BACK))/2 + 20, 710, L(lang, TXT_ESC_BACK));
    
    // Draw scrollbar
    int totalOpts = 14;
    int visibleOpts = 8;
    if (totalOpts > visibleOpts) {
        int barX = 970;
        int barY = 150;
        int barHeight = 400;
        int maxScroll = 450 - (160 + (totalOpts - 1) * 55);
        int thumbHeight = static_cast<int>(barHeight * visibleOpts / totalOpts);
        if (thumbHeight < 20) thumbHeight = 20;
        int thumbY = barY + static_cast<int>((-optionsScrollOffset / static_cast<float>(maxScroll)) * (barHeight - thumbHeight));
        if (thumbY < barY) thumbY = barY;
        if (thumbY + thumbHeight > barY + barHeight) thumbY = barY + barHeight - thumbHeight;
        
        SDL_Rect track = {barX, barY, 8, barHeight};
        SDL_RenderDrawRect(renderer, &track);
        SDL_Rect thumb = {barX - 2, thumbY, 12, thumbHeight};
        SDL_RenderDrawRect(renderer, &thumb);
    }
}

void Renderer::drawDevMenu(float time, int selection) {
    // Dev/Debug menu with scrolling
    setDrawColor();
    
    // Title
    drawText(512 - calculateDynamicTextWidth("DEV MENU")/2 + 20, 80, "DEV MENU");
    
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth("ESC TO GO BACK")/2 + 20, 120, "ESC TO GO BACK");
    
    setDrawColor();
    
    // Calculate scroll offset to keep selected item visible with smooth scrolling
    
    // Smooth scrolling - keep selected item centered
    int targetY = 384;
    int itemY = 220 + selection * 50;
    int desiredScroll = targetY - itemY;  // Negative = scroll up
    
    // Clamp: first item at top, allow more scroll room for 68 items
    if (desiredScroll > 0) desiredScroll = 0;
    int numItems = 68;
    int maxScroll = 450 - (220 + (numItems - 1) * 50);  // Allow more scroll room
    if (desiredScroll < maxScroll) desiredScroll = maxScroll;
    
    // Smooth easing - slower for smoother feel
    if (devMenuScrollOffset < desiredScroll) {
        devMenuScrollOffset += 6;
        if (devMenuScrollOffset > desiredScroll) devMenuScrollOffset = desiredScroll;
    } else if (devMenuScrollOffset > desiredScroll) {
        devMenuScrollOffset -= 6;
        if (devMenuScrollOffset < desiredScroll) devMenuScrollOffset = desiredScroll;
    }
    
    // Menu options
    int y = 220 + devMenuScrollOffset;
    const char* options[] = {
        "GOD MODE", "INFINITE LIVES", "MAX POWERUPS", 
        "LEVEL SKIP", "SCORE BOOST", "INSTANT WIN",
        "SPAWN BOSS", "SPAWN POWERUPS", "CLEAR DEBRIS",
        "ALWAYS SLOW-MO", "ADD TIME (+30s)", "CHANGE DIFFICULTY",
        "SUPER SPEED", "SUPER DAMAGE", "TELEPORT",
        "AUTO COLLECT", "SUPER SHIELD", "KILL ALL ENEMIES",
        "SAVE GAME", "LOAD GAME", "DEBUG INFO",
        "GRAVITY MODE", "BULLET RAIN", "SUPER DEBRIS",
        "FREEZE ENEMIES", "SPAWN AT PLAYER", "INFINITE AMMO",
        "SHOW HITBOXES", "TIME SCALE", "NO CLIP",
        "SHOW VELOCITY", "PERFORMANCE",
        "MEMORY DEBUG", "ENTITY PHYSICS", "UPDATE VS RENDER",
        "NETWORK STATS", "AUDIO DEBUG", "COLLISION DEBUG",
        // New dev options (38-51)
        "LEVEL ADVANCE", "SPAWN POWERUP", "MUTE MUSIC", "MUTE SFX",
        "PALETTE CYCLE", "FRAME TIME", "RESET OMEGA", "DUMP STATE",
        "SCANLINES", "VIGNETTE", "FORCE BOSS", "TRIGGER CUTSCENE",
        "RANDOMIZE DEBRIS", "HEAL PLAYER",
        // More new dev options (52-67)
        "V-SYNC (N/A)", "ENTITY COUNT", "INSTANT KILL", "2X SCORE",
        "SPAWN SECRET", "CLEAR POWERUPS", "EXPLODE ALL",
        "SLOW MOTION", "FAST FORWARD", "TELEPORT RANDOM", "P2 GOD MODE",
        "UNLOCK LEVELS", "KILL PLAYER", "RESPAWN DEBRIS", "MAX POWERUPS", "INVULNERABLE"
    };
    
    for (int i = 0; i < 68; i++) {
        if (i == selection) {
            setDrawColor();  // Highlight selected (white)
            drawText(512 - calculateDynamicTextWidth(options[i])/2 + 20, y + i * 50, options[i]);
            drawText(512 - calculateDynamicTextWidth("> ")/2 + 20 - 80, y + i * 50, "> ");
            drawText(512 - calculateDynamicTextWidth(" <")/2 + 20 + calculateDynamicTextWidth(options[i]) + 40, y + i * 50, " <");
            setDrawColor();
        } else {
            drawText(512 - calculateDynamicTextWidth(options[i])/2 + 20, y + i * 50, options[i]);
        }
    }
    
    // Info text
    drawText(512 - calculateDynamicTextWidth("WARNING: DEV OPTIONS MAY CRASH GAME")/2 + 20, 400, "WARNING: DEV OPTIONS MAY CRASH GAME");
    
    // Draw scrollbar
    int totalOpts = 68;
    int visibleOpts = 12;
    if (totalOpts > visibleOpts) {
        int barX = 970;
        int barY = 180;
        int barHeight = 400;
        int maxScroll = 450 - (220 + (totalOpts - 1) * 50);
        int thumbHeight = static_cast<int>(barHeight * visibleOpts / totalOpts);
        if (thumbHeight < 15) thumbHeight = 15;
        int thumbY = barY + static_cast<int>((-devMenuScrollOffset / static_cast<float>(maxScroll)) * (barHeight - thumbHeight));
        if (thumbY < barY) thumbY = barY;
        if (thumbY + thumbHeight > barY + barHeight) thumbY = barY + barHeight - thumbHeight;
        
        SDL_Rect track = {barX, barY, 6, barHeight};
        SDL_RenderDrawRect(renderer, &track);
        SDL_Rect thumb = {barX - 1, thumbY, 8, thumbHeight};
        SDL_RenderDrawRect(renderer, &thumb);
    }
}

void Renderer::drawOmegaMenu(float time, int selection, bool coOpEnabled, bool hardcoreEnabled, bool infiniteBosses, bool chaosMode) {
    // Omega warning menu - dangerous features with scrolling
    setDrawColor();
    
    // Title with warning
    drawText(512 - calculateDynamicTextWidth("!!! OMEGA MENU !!!")/2 + 20, 60, "!!! OMEGA MENU !!!");
    
    setDrawColor();  // Red warning - keep white for now
    drawText(512 - calculateDynamicTextWidth("DANGER: UNSTABLE FEATURES")/2 + 20, 100, "DANGER: UNSTABLE FEATURES");
    setDrawColor();
    
    drawText(512 - calculateDynamicTextWidth("ESC TO GO BACK")/2 + 20, 140, "ESC TO GO BACK");
    
    setDrawColor();
    
    // Calculate scroll offset (now 5 options)
    
    // Smooth scrolling - keep selected item centered
    int targetY = 384;
    int itemY = 220 + selection * 70;
    int desiredScroll = targetY - itemY;  // Negative = scroll up
    
    // Clamp: first item at top, last item at bottom
    if (desiredScroll > 0) desiredScroll = 0;
    int numItems = 5;
    int maxScroll = 450 - (220 + (numItems - 1) * 70);  // Allow more scroll room
    if (desiredScroll < maxScroll) desiredScroll = maxScroll;
    
    // Smooth easing - slower for smoother feel
    if (omegaMenuScrollOffset < desiredScroll) {
        omegaMenuScrollOffset += 6;
        if (omegaMenuScrollOffset > desiredScroll) omegaMenuScrollOffset = desiredScroll;
    } else if (omegaMenuScrollOffset > desiredScroll) {
        omegaMenuScrollOffset -= 6;
        if (omegaMenuScrollOffset < desiredScroll) omegaMenuScrollOffset = desiredScroll;
    }
    
    // Menu options (5 options now) - show actual toggle states
    const char* options[5];
    options[0] = coOpEnabled ? "CO-OP MODE: ON (WARNING)" : "CO-OP MODE: OFF";
    options[1] = hardcoreEnabled ? "HARDCORE MODE: ON (ALPHA)" : "HARDCORE MODE: OFF (ALPHA)";
    options[2] = infiniteBosses ? "INFINITE BOSSES: ON" : "INFINITE BOSSES: OFF";
    options[3] = chaosMode ? "CHAOS MODE: ON" : "CHAOS MODE: OFF";
    options[4] = "BACK";
    
    int y = 220 + omegaMenuScrollOffset;
    
    for (int i = 0; i < 5; i++) {
        if (i == selection) {
            setDrawColor();
            drawText(512 - calculateDynamicTextWidth(options[i])/2 + 20, y, options[i]);
            drawText(512 - calculateDynamicTextWidth("> ")/2 + 20 - 80, y, "> ");
            drawText(512 - calculateDynamicTextWidth(" <")/2 + 20 + calculateDynamicTextWidth(options[i]) + 40, y, " <");
            setDrawColor();
        } else {
            drawText(512 - calculateDynamicTextWidth(options[i])/2 + 20, y, options[i]);
        }
        y += 70;
    }
    
    // Warning text
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth("WARNING: UNSTABLE FEATURES")/2 + 20, 620, "WARNING: UNSTABLE FEATURES");
    
    // Draw scrollbar (only 5 items so likely not visible but added for consistency)
    int totalOpts = 5;
    int visibleOpts = 5;
    if (totalOpts > visibleOpts) {
        int barX = 970;
        int barY = 180;
        int barHeight = 350;
        int maxScroll = 450 - (220 + (totalOpts - 1) * 70);
        int thumbHeight = static_cast<int>(barHeight * visibleOpts / totalOpts);
        if (thumbHeight < 20) thumbHeight = 20;
        int thumbY = barY + static_cast<int>((-omegaMenuScrollOffset / static_cast<float>(maxScroll)) * (barHeight - thumbHeight));
        if (thumbY < barY) thumbY = barY;
        if (thumbY + thumbHeight > barY + barHeight) thumbY = barY + barHeight - thumbHeight;
        
        SDL_Rect track = {barX, barY, 6, barHeight};
        SDL_RenderDrawRect(renderer, &track);
        SDL_Rect thumb = {barX - 1, thumbY, 8, thumbHeight};
        SDL_RenderDrawRect(renderer, &thumb);
    }
}

void Renderer::drawControlsScreen(float time) {
    // Full controls display screen
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    setDrawColor();
    
    // Title
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_CONTROLS_MENU))/2 + 20, 80, L(lang, TXT_CONTROLS_MENU));
    
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_ESC_BACK))/2 + 20, 120, L(lang, TXT_ESC_BACK));
    
    setDrawColor();
    
    // Movement controls
    int y = 180;
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_MOVEMENT))/2 + 20, y, L(lang, TXT_MOVEMENT));
    
    y += 50;
    setDrawColor();
    drawText(120, y, L(lang, TXT_THRUST));
    drawText(512 - calculateDynamicTextWidth("W")/2 + 20, y, "W");
    drawText(900, y, "/ UP");
    
    y += 40;
    setDrawColor();
    drawText(120, y, L(lang, TXT_ROTATE_LEFT));
    drawText(512 - calculateDynamicTextWidth("A")/2 + 20, y, "A");
    drawText(900, y, "/ LEFT");
    
    y += 40;
    setDrawColor();
    drawText(120, y, L(lang, TXT_ROTATE_RIGHT));
    drawText(512 - calculateDynamicTextWidth("D")/2 + 20, y, "D");
    drawText(900, y, "/ RIGHT");
    
    // Shooting
    y += 70;
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SHOOT_SELECT))/2 + 20, y, L(lang, TXT_SHOOT_SELECT));
    
    y += 50;
    setDrawColor();
    drawText(120, y, "SPACE");
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SHOOT))/2 + 20, y, L(lang, TXT_SHOOT));
    
    // Menu controls
    y += 70;
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_MENU_CONTROLS))/2 + 20, y, L(lang, TXT_MENU_CONTROLS));
    
    y += 50;
    setDrawColor();
    drawText(120, y, "UP / DOWN");
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SELECT))/2 + 20, y, L(lang, TXT_SELECT));
    
    y += 40;
    setDrawColor();
    drawText(120, y, "LEFT / RIGHT");
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_ADJUST))/2 + 20, y, L(lang, TXT_ADJUST));
    
    y += 40;
    setDrawColor();
    drawText(120, y, "SPACE");
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_CONFIRM))/2 + 20, y, L(lang, TXT_CONFIRM));
    
    y += 40;
    setDrawColor();
    drawText(120, y, "ESC");
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_BACK))/2 + 20, y, L(lang, TXT_BACK));
    
    // System controls
    y += 70;
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SYSTEM_CONTROLS))/2 + 20, y, L(lang, TXT_SYSTEM_CONTROLS));
    
    y += 50;
    setDrawColor();
    drawText(120, y, "P");
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_PAUSE))/2 + 20, y, L(lang, TXT_PAUSE));
    
    y += 40;
    setDrawColor();
    drawText(120, y, "Q");
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_QUIT_GAME))/2 + 20, y, L(lang, TXT_QUIT_GAME));
}

void Renderer::drawMenu(float time, int selectedItem, const int* highScoresSP, const int* highScoresCoOp, bool showCoOp) {
    // Menu system with translations
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    setDrawColor();
    
    // Title - TRANSLATED
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_WHATS_HIDING_IN_THERE))/2 + 20, 120, L(lang, TXT_WHATS_HIDING_IN_THERE));
    
    // Subtitle - TRANSLATED
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_STATION_DEBRIS_MYSTERY))/2 + 20, 170, L(lang, TXT_STATION_DEBRIS_MYSTERY));
    
    setDrawColor();
    
    // Menu items - TRANSLATED - 5 items now (added Controls as separate option)
    const char* menuItems[5];
    menuItems[0] = L(lang, TXT_START_GAME);
    menuItems[1] = L(lang, TXT_LANGUAGE);
    menuItems[2] = L(lang, TXT_OPTIONS);
    menuItems[3] = L(lang, TXT_CONTROLS_MENU);  // Controls info
    menuItems[4] = L(lang, TXT_QUIT);
    
    for (int i = 0; i < 5; i++) {
        int y = 280 + i * 70;
        
        // Highlight selected menu item
        if (i == selectedItem) {
            if (static_cast<int>(time * 8) % 2 == 0) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            } else {
                setDrawColor();
            }
            
            drawText(200, y, ">");
            drawText(780, y, "<");
        } else {
            setDrawColor();
        }
        
        drawText(512 - calculateDynamicTextWidth(menuItems[i])/2 + 20, y, menuItems[i]);
        
        setDrawColor();
    }
    
    // Controls section - TRANSLATED
    setDrawColor();
    drawText(512 - 50, 560, L(lang, TXT_CONTROLS));
    drawText(512 - 80, 590, L(lang, TXT_THRUST));
    drawText(512 - 90, 620, L(lang, TXT_ROTATE_LEFT));
    drawText(512 - 90, 650, L(lang, TXT_ROTATE_RIGHT));
    drawText(512 - 90, 680, L(lang, TXT_SHOOT_SELECT));
    drawText(512 - 60, 710, L(lang, TXT_PAUSE_KEY));
    drawText(512 - 80, 740, L(lang, TXT_TOGGLE_FX));
    
    // Draw high scores at bottom - TRANSLATED
    setDrawColor();
    char buffer[64];
    drawText(40, 740, L(lang, TXT_HIGH));
    
    // Use passed high scores arrays if provided, otherwise load from file
    int hscores[5] = {0};
    int hscoresCoOp[5] = {0};
    
    if (highScoresSP != nullptr) {
        for (int i = 0; i < 5; i++) hscores[i] = highScoresSP[i];
    }
    if (highScoresCoOp != nullptr) {
        for (int i = 0; i < 5; i++) hscoresCoOp[i] = highScoresCoOp[i];
    }
    
    // Display based on toggle state
    if (showCoOp) {
        // Show co-op high scores with label
        snprintf(buffer, sizeof(buffer), "CO-OP TOP:");
        drawText(100, 740, buffer);
        for (int i = 0; i < 3; i++) {
            snprintf(buffer, sizeof(buffer), "%d:%05d", i+1, hscoresCoOp[i]);
            drawText(250 + i * 80, 740, buffer);
        }
        // Show hint to toggle
        drawText(550, 740, "<SP>");
    } else {
        // Show single player high scores
        for (int i = 0; i < 3; i++) {
            snprintf(buffer, sizeof(buffer), "%d:%05d", i+1, hscores[i]);
            drawText(100 + i * 80, 740, buffer);
        }
        // Show hint to toggle
        drawText(350, 740, "<CO-OP>");
    }
}

void Renderer::drawGameOver(int score, bool victory, int p1Lives, int p2Lives, bool p2Joined, int p1Score, int p2Score) {
    // Translations for game over screen
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    if (victory) {
        currentPalette = PALETTE_GREEN_BLACK;
    } else {
        currentPalette = PALETTE_RED_BLACK;
    }
    setDrawColor();
    
    // Victory/Game Over text - TRANSLATED
    if (victory) {
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_MISSION_COMPLETE))/2 + 20, 220, L(lang, TXT_MISSION_COMPLETE));
        setDrawColor();
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_EVIDENCE_RECOVERED))/2 + 20, 290, L(lang, TXT_EVIDENCE_RECOVERED));
        setDrawColor();
    } else {
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SIGNAL_LOST))/2 + 20, 220, L(lang, TXT_SIGNAL_LOST));
        setDrawColor();
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SECRETS_REMAIN_BURIED))/2 + 20, 290, L(lang, TXT_SECRETS_REMAIN_BURIED));
        setDrawColor();
    }
    
    // Final score - TRANSLATED
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%s %d", L(lang, TXT_FINAL_SCORE), score);
    drawText(512 - calculateDynamicTextWidth(buffer)/2 + 20, 380, buffer);
    
    // Display both players' lives and individual scores in game over (co-op)
    if (p2Joined) {
        snprintf(buffer, sizeof(buffer), "P1 LIVES: %d  SCORE: %06d", p1Lives, p1Score);
        drawText(250, 420, buffer);
        snprintf(buffer, sizeof(buffer), "P2 LIVES: %d  SCORE: %06d", p2Lives, p2Score);
        drawText(500, 420, buffer);
        // Combined score
        snprintf(buffer, sizeof(buffer), "COMBINED: %06d", score);
        drawText(400, 450, buffer);
    }
    
    // Retry prompt - TRANSLATED
    if (static_cast<int>(SDL_GetTicks() / 500) % 2 == 0) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    } else {
        setDrawColor();
    }
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_PRESS_SPACE_TO_RETRY))/2 + 20, 480, L(lang, TXT_PRESS_SPACE_TO_RETRY));
    
    currentPalette = PALETTE_WHITE_BLACK;
    setDrawColor();
}

void Renderer::drawLog(const std::string& text) {
    // DYNAMIC TEXT BOX: Use calculateDynamicTextWidth/Height functions
    // This handles languages like Arabic that can have characters that don't fit
    // in fixed-size boxes - inspired by the iPhone text crash bug with Arabic
    int boxWidth = calculateDynamicTextWidth(text);
    int boxHeight = calculateDynamicTextHeight(text, 800);
    
    // Calculate position - centered
    int textWidth = static_cast<int>(text.length()) * 7;
    int x = (1024 - textWidth) / 2;
    int y = 680 - boxHeight / 2;
    
    // 1-BIT COMPLIANT: Use outline only, no transparent fill
    // This prevents the gray issue where we have PRIMARY + BLACK + GRAY
    SDL_Rect bg = {x - 20, y - 10, boxWidth, boxHeight};
    
    // Draw box outline in primary color
    setDrawColor();
    SDL_RenderDrawRect(renderer, &bg);
    
    // Draw inner decorative line for depth
    SDL_Rect innerBg = {x - 15, y - 5, boxWidth - 10, boxHeight - 10};
    SDL_RenderDrawRect(renderer, &innerBg);
    
    // Text in primary color
    setDrawColor();
    drawText(x, y, text.c_str());
}

void Renderer::drawCutscene(const std::string& text) {
    // Translations for cutscene
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    float time = SDL_GetTicks() / 1000.0f;
    
    // Apply screen shake to entire cutscene viewport
    int shakeX = 0, shakeY = 0;
    if (cutsceneShakeDuration > 0) {
        shakeX = (rand() % 20 - 10) * cutsceneShakeIntensity;
        shakeY = (rand() % 20 - 10) * cutsceneShakeIntensity;
    }
    
    // Shift entire rendering by shake amount
    SDL_Rect shakeViewport = {shakeX, shakeY, 1024, 768};
    SDL_RenderSetViewport(renderer, &shakeViewport);
    
    // Zero Wing-style: More visual area, larger text panel
    // Top 400px = visual area (larger than before)
    // Bottom 368px = text panel (much larger for full text display)
    
    // Clear visual area to black
    SDL_Rect visualArea = {0, 0, 1024, 400};
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderFillRect(renderer, &visualArea);
    
    // Draw animated character/speaker in visual area (MGS-style)
    // 1-BIT COMPLIANT: No fill backgrounds - outline only
    drawCutsceneCharacter(time);
    
    // Draw cutscene particles
    drawCutsceneParticles(time);
    
    // DYNAMIC TEXT BOX: Calculate size based on actual text content
    // This handles variable-length text from different languages properly
    int boxWidth = calculateDynamicTextWidth(text);
    int boxHeight = calculateDynamicTextHeight(text, 900);
    
    // Adjust text panel height dynamically based on content
    int panelHeight = 368;
    if (boxHeight + 60 > panelHeight) panelHeight = boxHeight + 60;
    if (panelHeight > 400) panelHeight = 400; // Cap at max reasonable height
    
    // 1-BIT COMPLIANT: Text panel uses OUTLINE only (no fill that creates gray)
    // Box outline drawn below with setDrawColor() - primary color border
    SDL_Rect textPanel = {0, 768 - panelHeight, 1024, panelHeight};
    
    // 1-BIT COMPLIANT: Panel border outline - top edge of text area
    setDrawColor();
    SDL_RenderDrawLine(renderer, 0, 768 - panelHeight, 1024, 768 - panelHeight);
    
    // Decorative corners on text panel - DYNAMIC based on panel height
    SDL_Rect cornerTL = {20, 768 - panelHeight + 20, 30, 4};
    SDL_Rect cornerTR = {974, 768 - panelHeight + 20, 30, 4};
    SDL_Rect cornerBL = {20, 760, 30, 4};
    SDL_Rect cornerBR = {974, 760, 30, 4};
    SDL_RenderDrawRect(renderer, &cornerTL);
    SDL_RenderDrawRect(renderer, &cornerTR);
    SDL_RenderDrawRect(renderer, &cornerBL);
    SDL_RenderDrawRect(renderer, &cornerBR);
    
    // Additional decorative lines - DYNAMIC
    SDL_RenderDrawLine(renderer, 50, 768 - panelHeight, 50, 768);
    SDL_RenderDrawLine(renderer, 974, 768 - panelHeight, 974, 768);
    
    // TEXT IS THE STAR - Large, readable, centered in panel
    setDrawColor();
    
    // DYNAMIC: Calculate text position based on dynamic box size
    int textWidth = static_cast<int>(text.length()) * 7;
    int textX = (1024 - textWidth) / 2;
    int textY = 768 - panelHeight + 30; // Dynamic position based on panel height
    
    // MGS-style subtitle: show characters incrementally
    std::string visibleText = text.substr(0, std::min(subtitleVisibleChars, (int)text.length()));
    
    // Draw text with heavy outline for maximum readability
    // Thick black outline (3 passes)
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    for (int ox = -2; ox <= 2; ox++) {
        for (int oy = -2; oy <= 2; oy++) {
            if (ox == 0 && oy == 0) continue;
            if (ox == -1 || ox == 1 || oy == -1 || oy == 1) {
                drawText(textX + ox, textY + oy, visibleText.c_str());
            }
        }
    }
    
    // Main text - bigger scale for readability
    // Draw text twice slightly offset for bold effect
    setDrawColor();
    drawText(textX, textY, visibleText.c_str());
    drawText(textX + 1, textY, visibleText.c_str());
    
    // Decorative line under text - adjusted for new panel position
    setDrawColor();
    int lineStart = 400 - static_cast<int>(text.length() * 4);
    int lineEnd = 400 + static_cast<int>(text.length() * 4);
    SDL_RenderDrawLine(renderer, lineStart, 520, lineEnd, 520);
    
    // Animated indicator dots - DYNAMIC based on panel height
    setDrawColor();
    for (int i = 0; i < 3; i++) {
        float dotOffset = fmod(time * 1.5f + i * 0.5f, 1.5f);
        int dotSize = static_cast<int>(dotOffset * 4);
        if (dotSize > 4) dotSize = 4;
        int dotX = 480 + i * 20;
        int dotY = 768 - panelHeight + 80;
        for (int dx = 0; dx < dotSize; dx++) {
            for (int dy = 0; dy < dotSize; dy++) {
                SDL_RenderDrawPoint(renderer, dotX + dx, dotY + dy);
            }
        }
    }
    
    // Continue prompt - TRANSLATED
    if (static_cast<int>(time * 5) % 2 == 0) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    } else {
        setDrawColor();
    }
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_PRESS_SPACE))/2 + 20, 768 - panelHeight + 120, L(lang, TXT_PRESS_SPACE));
    
    // Small scene info in corner - show actual speaker type - TRANSLATED
    setDrawColor();
    const char* cornerLabel = L(lang, TXT_TRANSMISSION_HEADER);
    if (cutsceneCharacter == 1) cornerLabel = L(lang, TXT_CAPTAINS_LOG_HEADER);
    else if (cutsceneCharacter == 2) cornerLabel = L(lang, TXT_STATION_AI_HEADER);
    else if (cutsceneCharacter == 3) cornerLabel = L(lang, TXT_WARNING_SYSTEM_HEADER);
    else if (cutsceneCharacter == 4) cornerLabel = L(lang, TXT_RECOVERED_DATA_HEADER);
    else if (cutsceneCharacter == 5) cornerLabel = L(lang, TXT_SURVEY_DRONE_HEADER);
    else if (cutsceneCharacter == 6) cornerLabel = L(lang, TXT_EMERGENCY_BCAST_HEADER);
    else if (cutsceneCharacter == 7) cornerLabel = L(lang, TXT_CORPORATE_REP_HEADER);
    else if (cutsceneCharacter == 8) cornerLabel = L(lang, TXT_UNKNOWN_SIGNAL_HEADER);
    else if (cutsceneCharacter == 9) cornerLabel = L(lang, TXT_SYSTEM_LOG_HEADER);
    drawText(80, 700, cornerLabel);
    
    setDrawColor();
    
    // 1-BIT COMPLIANT: Fade effect uses outline/pattern instead of transparent fill
    // Using dithering pattern for fade effect
    if (fadeProgress < 1.0f && fadeDirection != 0) {
        int alpha = static_cast<int>(255 * (1.0f - fadeProgress));
        if (alpha > 50) { // Only draw pattern when significantly visible
            // Draw fading border pattern - using lines instead of fill
            setDrawColor();
            for (int i = 0; i < 20; i++) {
                int y = i * 40;
                int alphaMod = alpha - (i * alpha / 20);
                if (alphaMod > 30) {
                    SDL_RenderDrawLine(renderer, 0, y, 1024, y);
                }
            }
        }
    }
    
    // Reset viewport to full screen after shake
    SDL_Rect normalViewport = {0, 0, 1024, 768};
    SDL_RenderSetViewport(renderer, &normalViewport);
}

void Renderer::drawCutsceneBgEffects(float time) {
    // Draw character-specific background effects for cutscenes
    // These add atmosphere based on who is speaking
    
    switch (cutsceneCharacter) {
        case 0: // TRANSMISSION - static/noise background
            {
                // Scan lines - adjusted for new 400px visual area
                setDrawColor();
                for (int y = 0; y < 400; y += 4) {
                    if (static_cast<int>(time * 8 + y) % 8 < 4) {
                        SDL_RenderDrawLine(renderer, 0, y, 1024, y);
                    }
                }
                
                // Random static dots - adjusted for new visual area
                setDrawColor();
                for (int i = 0; i < 50; i++) {
                    int sx = static_cast<int>(fmod(i * 137.0f + time * 50.0f, 1024.0f));
                    int sy = static_cast<int>(fmod(i * 89.0f + time * 30.0f, 400.0f));
                    if (rand() % 3 == 0) {
                        SDL_RenderDrawPoint(renderer, sx, sy);
                    }
                }
                
                // Horizontal glitch lines
                for (int i = 0; i < 3; i++) {
                    int lineY = 100 + i * 150 + static_cast<int>(sin(time * 3.0f + i) * 20);
                    if (lineY > 0 && lineY < 400) {
                        setDrawColor();
                        SDL_RenderDrawLine(renderer, 100, lineY, 900, lineY);
                    }
                }
            }
            break;
            
        case 1: // CAPTAIN'S LOG - old tape/recording aesthetic
            {
                // Worn tape lines
                setDrawColor();
                for (int i = 0; i < 20; i++) {
                    int y = 50 + i * 25;
                    float wave = sin(time * 0.5f + i * 0.3f) * 3.0f;
                    SDL_RenderDrawLine(renderer, 50 + static_cast<int>(wave), y, 974 - static_cast<int>(wave), y);
                }
                
                // Recording indicator
                setDrawColor();
                float recBlink = sin(time * 2.0f);
                if (recBlink > 0) {
                    SDL_Rect recDot = {80, 40, 8, 8};
                    SDL_RenderDrawRect(renderer, &recDot);
                    drawText(95, 38, "REC");
                }
                
                // Date stamp
                drawText(800, 40, "2147.XXX.XX");
            }
            break;
            
        case 2: // STATION AI - computer terminal aesthetic
            {
                // Grid background
                setDrawColor();
                for (int x = 0; x < 1024; x += 40) {
                    SDL_RenderDrawLine(renderer, x, 0, x, 400);
                }
                for (int y = 0; y < 400; y += 40) {
                    SDL_RenderDrawLine(renderer, 0, y, 1024, y);
                }
                
                // Scrolling data streams
                setDrawColor();
                for (int i = 0; i < 5; i++) {
                    int sx = 100 + i * 180;
                    int offset = static_cast<int>(fmod(time * 80.0f + i * 50.0f, 400.0f));
                    SDL_RenderDrawLine(renderer, sx, offset, sx, offset + 50);
                    SDL_RenderDrawLine(renderer, sx + 10, offset + 20, sx + 10, offset + 70);
                }
                
                // Terminal cursor
                float cursorBlink = sin(time * 8.0f);
                if (cursorBlink > 0) {
                    SDL_RenderDrawPoint(renderer, 950, 480);
                }
            }
            break;
            
        case 3: // WARNING SYSTEM - alert/danger aesthetic
            {
                // 1-BIT COMPLIANT: Pulse effect uses outline instead of transparent fill
                float pulse = 0.3f + 0.3f * sin(time * 4.0f);
                if (pulse > 0.4f) {
                    // Draw pulsing border outline instead of transparent fill
                    setDrawColor();
                    SDL_Rect alertBorder = {10, 10, 1004, 492};
                    SDL_RenderDrawRect(renderer, &alertBorder);
                    SDL_Rect innerAlert = {20, 20, 984, 472};
                    SDL_RenderDrawRect(renderer, &innerAlert);
                }
                
                // Warning stripes
                setDrawColor();
                for (int y = 0; y < 400; y += 30) {
                    float offset = fmod(time * 20.0f, 60.0f);
                    SDL_RenderDrawLine(renderer, 0, y + static_cast<int>(offset), 100, y + static_cast<int>(offset) + 15);
                    SDL_RenderDrawLine(renderer, 924, y + static_cast<int>(offset), 1024, y + static_cast<int>(offset) + 15);
                }
                
                // Rotating warning beacon
                setDrawColor();
                for (int i = 0; i < 8; i++) {
                    float angle = time * 2.0f + i * 0.785f;
                    int bx = 512 + static_cast<int>(cos(angle) * 350);
                    int by = 256 + static_cast<int>(sin(angle) * 180);
                    SDL_RenderDrawPoint(renderer, bx, by);
                }
            }
            break;
            
        case 4: // RECOVERED DATA - classified/secure aesthetic
            {
                // Paper/documents background
                setDrawColor();
                for (int i = 0; i < 8; i++) {
                    float docX = fmod(i * 150.0f + time * 5.0f, 900.0f) + 50;
                    float docY = fmod(i * 80.0f + time * 3.0f, 350.0f) + 50;
                    SDL_Rect doc = {static_cast<int>(docX), static_cast<int>(docY), 60, 80};
                    SDL_RenderDrawRect(renderer, &doc);
                }
                
                // Classified stamp - drawn as box outline (red will show in palette color)
                setDrawColor();
                float stampPulse = 0.7f + 0.3f * sin(time * 1.0f);
                if (stampPulse > 0.8f) {
                    // Stamp box
                    SDL_Rect stampBox = {420, 180, 184, 40};
                    SDL_RenderDrawRect(renderer, &stampBox);
                    // Diagonal cross
                    SDL_RenderDrawLine(renderer, 420, 180, 604, 220);
                    SDL_RenderDrawLine(renderer, 604, 180, 420, 220);
                }
                
                // Redaction lines
                for (int i = 0; i < 10; i++) {
                    int ry = 100 + i * 40;
                    int rlen = 100 + rand() % 300;
                    setDrawColor();
                    SDL_RenderDrawLine(renderer, 200, ry, 200 + rlen, ry);
                }
            }
            break;
            
        case 5: // SURVEY DRONE - scanning/tech aesthetic
            {
                // Scanning grid lines
                setDrawColor();
                for (int x = 0; x < 1024; x += 60) {
                    SDL_RenderDrawLine(renderer, x, 0, x, 400);
                }
                for (int y = 0; y < 400; y += 60) {
                    SDL_RenderDrawLine(renderer, 0, y, 1024, y);
                }
                
                // Moving scan line
                float scanY = fmod(time * 100.0f, 512.0f);
                setDrawColor();
                SDL_RenderDrawLine(renderer, 0, static_cast<int>(scanY), 1024, static_cast<int>(scanY));
                
                // Ping circles
                for (int i = 0; i < 3; i++) {
                    float pingSize = fmod(time * 40.0f + i * 30.0f, 100.0f);
                    int px = 200 + i * 250;
                    int py = 256;
                    SDL_Rect ping = {px - static_cast<int>(pingSize/2), py - static_cast<int>(pingSize/2), 
                                    static_cast<int>(pingSize), static_cast<int>(pingSize)};
                    SDL_RenderDrawRect(renderer, &ping);
                }
            }
            break;
            
        case 6: // EMERGENCY BROADCAST - red alert aesthetic
            {
                // 1-BIT COMPLIANT: Flash effect uses outline border instead of transparent fill
                float flash = sin(time * 8.0f);
                if (flash > 0.5f) {
                    // Draw flashing border outline
                    setDrawColor();
                    for (int i = 0; i < 5; i++) {
                        SDL_Rect flashBorder = {i * 20, i * 15, 1024 - i * 40, 512 - i * 30};
                        SDL_RenderDrawRect(renderer, &flashBorder);
                    }
                }
                
                // Warning chevrons
                setDrawColor();
                for (int i = 0; i < 5; i++) {
                    int cx = 150 + i * 180;
                    SDL_RenderDrawLine(renderer, cx - 20, 100, cx, 130);
                    SDL_RenderDrawLine(renderer, cx, 130, cx + 20, 100);
                    SDL_RenderDrawLine(renderer, cx - 20, 412, cx, 382);
                    SDL_RenderDrawLine(renderer, cx, 382, cx + 20, 412);
                }
                
                // Countdown numbers
                setDrawColor();
                int countdown = static_cast<int>(time) % 10;
                char buf[8];
                snprintf(buf, sizeof(buf), "%d", countdown);
                drawText(500, 240, buf);
            }
            break;
            
        case 7: // CORPORATE REP - professional/clean aesthetic
            {
                // Subtle gradient lines
                setDrawColor();
                for (int i = 0; i < 15; i++) {
                    int y = 80 + i * 30;
                    SDL_RenderDrawLine(renderer, 100, y, 924, y);
                }
                
                // Logo placeholder
                setDrawColor();
                SDL_Rect logo = {450, 180, 124, 50};
                SDL_RenderDrawRect(renderer, &logo);
                
                // Checkmark
                SDL_RenderDrawLine(renderer, 470, 205, 490, 225);
                SDL_RenderDrawLine(renderer, 490, 225, 560, 185);
                
                // Progress bar
                setDrawColor();
                SDL_Rect progBg = {300, 400, 424, 20};
                SDL_RenderDrawRect(renderer, &progBg);
                setDrawColor();
                SDL_Rect progFill = {302, 402, static_cast<int>(200 + sin(time) * 100), 16};
                SDL_RenderFillRect(renderer, &progFill);
            }
            break;
            
        case 8: // UNKNOWN SIGNAL - mysterious space aesthetic
            {
                // Starfield with strange colors
                for (int i = 0; i < 60; i++) {
                    float sx = fmod(i * 97.0f + time * 10.0f, 1024.0f);
                    float sy = fmod(i * 61.0f + time * 5.0f, 512.0f);
                    setDrawColor();
                    SDL_RenderDrawPoint(renderer, static_cast<int>(sx), static_cast<int>(sy));
                    
                    // Some stars have color
                    if (i % 5 == 0) {
                        setDrawColor();
                        SDL_RenderDrawPoint(renderer, static_cast<int>(sx) + 1, static_cast<int>(sy));
                        setDrawColor();
                    }
                }
                
                // Nebula clouds
                for (int i = 0; i < 3; i++) {
                    float nx = 200 + i * 300 + sin(time * 0.3f + i) * 50;
                    float ny = 200 + cos(time * 0.2f + i) * 100;
                    SDL_Rect nebula = {static_cast<int>(nx), static_cast<int>(ny), 100, 80};
                    setDrawColor();
                    SDL_RenderDrawRect(renderer, &nebula);
                }
                
                // Signal waves from center
                setDrawColor();
                for (int i = 0; i < 4; i++) {
                    float waveR = 30.0f + fmod(time * 60.0f + i * 25.0f, 150.0f);
                    SDL_Rect wave = {512 - static_cast<int>(waveR), 256 - static_cast<int>(waveR), 
                                   static_cast<int>(waveR) * 2, static_cast<int>(waveR) * 2};
                    SDL_RenderDrawRect(renderer, &wave);
                }
            }
            break;
            
        case 9: // SYSTEM LOG - server room aesthetic
            {
                // Server rack lines
                setDrawColor();
                for (int i = 0; i < 20; i++) {
                    int x = 50 + i * 50;
                    SDL_RenderDrawLine(renderer, x, 0, x, 400);
                }
                
                // Blinking server lights
                setDrawColor();
                for (int i = 0; i < 8; i++) {
                    for (int j = 0; j < 5; j++) {
                        int sx = 70 + i * 50;
                        int sy = 50 + j * 90;
                        float blink = sin(time * 5.0f + i + j);
                        if (blink > 0) {
                            SDL_RenderDrawPoint(renderer, sx, sy);
                        }
                    }
                }
                
                // Data streams
                for (int i = 0; i < 4; i++) {
                    int sx = 150 + i * 200;
                    int offset = static_cast<int>(fmod(time * 100.0f + i * 40.0f, 300.0f));
                    setDrawColor();
                    SDL_RenderDrawLine(renderer, sx, offset, sx, offset + 30);
                    SDL_RenderDrawLine(renderer, sx + 10, offset + 15, sx + 10, offset + 45);
                }
            }
            break;
            
        default:
            break;
    }
    
    setDrawColor();
}

void Renderer::drawCutsceneCharacter(float time) {
    // Apply screen shake offset if shaking
    int shakeX = 0, shakeY = 0;
    if (cutsceneShakeDuration > 0) {
        shakeX = (rand() % 20 - 10) * cutsceneShakeIntensity;
        shakeY = (rand() % 20 - 10) * cutsceneShakeIntensity;
    }
    
    // Draw animated character/speaker in the visual area - MGS style
    // Character based on cutsceneCharacter type (with shake applied)
    int charX = 512 + shakeX;
    int charY = 280 + shakeY;
    
    // Draw character-specific background effects first
    drawCutsceneBgEffects(time);
    
    // Different character designs based on type
    switch (cutsceneCharacter) {
        case 0: // Default - transmission icon
            {
                // Animated transmission symbol with static/glitch effect
                float pulse = 0.7f + 0.3f * std::sin(time * 3.0f);
                int size = static_cast<int>(60 * pulse);
                
                // Outer ring with glitch
                SDL_Rect outer = {charX - size/2, charY - size/2, size, size};
                SDL_RenderDrawRect(renderer, &outer);
                
                // Inner rotating elements
                for (int i = 0; i < 4; i++) {
                    float angle = time * 2.0f + i * 1.5708f;
                    int ex = charX + static_cast<int>(std::cos(angle) * size * 0.4f);
                    int ey = charY + static_cast<int>(std::sin(angle) * size * 0.4f);
                    SDL_RenderDrawPoint(renderer, ex, ey);
                }
                
                // Static noise lines
                if (static_cast<int>(time * 15) % 4 == 0) {
                    for (int i = 0; i < 5; i++) {
                        int nx = charX - 40 + rand() % 80;
                        int ny = charY - 30 + rand() % 60;
                        SDL_RenderDrawPoint(renderer, nx, ny);
                    }
                }
                
                // Center dot
                setDrawColor();
                SDL_RenderDrawPoint(renderer, charX, charY);
                setDrawColor();
            }
            break;
            
        case 1: // Captain - silhouette
            {
                // Person silhouette
                // Head
                SDL_Rect head = {charX - 15, charY - 60, 30, 25};
                SDL_RenderDrawRect(renderer, &head);
                
                // Body
                SDL_Rect body = {charX - 25, charY - 35, 50, 50};
                SDL_RenderDrawRect(renderer, &body);
                
                // Shoulders
                SDL_RenderDrawLine(renderer, charX - 25, charY - 30, charX - 40, charY - 20);
                SDL_RenderDrawLine(renderer, charX + 25, charY - 30, charX + 40, charY - 20);
                
                // Animated breathing effect
                float breathe = std::sin(time * 2.0f) * 3.0f;
                SDL_Rect chest = {charX - 20, charY - 25 + static_cast<int>(breathe), 40, 35};
                SDL_RenderDrawRect(renderer, &chest);
            }
            break;
            
        case 2: // AI Core - computer interface
            {
                // Computer/AI representation
                // Main box
                SDL_Rect aiBox = {charX - 40, charY - 40, 80, 80};
                SDL_RenderDrawRect(renderer, &aiBox);
                
                // Screen lines (scrolling data)
                for (int i = 0; i < 6; i++) {
                    int lineY = charY - 30 + i * 12;
                    int offset = static_cast<int>(fmod(time * 100.0f + i * 20.0f, 30.0f));
                    SDL_RenderDrawLine(renderer, charX - 30 + offset, lineY, charX + 20 + offset, lineY);
                }
                
                // Eye/scan line
                float scanY = charY - 30 + fmod(time * 60.0f, 60.0f);
                SDL_RenderDrawLine(renderer, charX - 35, static_cast<int>(scanY), charX + 35, static_cast<int>(scanY));
                
                // Corner indicators
                setDrawColor();
                SDL_RenderDrawPoint(renderer, charX - 35, charY - 35);
                SDL_RenderDrawPoint(renderer, charX + 35, charY - 35);
                SDL_RenderDrawPoint(renderer, charX - 35, charY + 35);
                SDL_RenderDrawPoint(renderer, charX + 35, charY + 35);
                setDrawColor();
            }
            break;
            
        case 3: // Warning - alert icon
            {
                // Exclamation mark with warning
                // Triangle warning shape
                SDL_Point tri[3];
                tri[0].x = charX; tri[0].y = charY - 50;
                tri[1].x = charX - 40; tri[1].y = charY + 30;
                tri[2].x = charX + 40; tri[2].y = charY + 30;
                SDL_RenderDrawLines(renderer, tri, 3);
                SDL_RenderDrawLine(renderer, tri[2].x, tri[2].y, tri[0].x, tri[0].y);
                
                // Pulsing center
                float pulse = 0.5f + 0.5f * std::sin(time * 5.0f);
                if (pulse > 0.7f) {
                    SDL_Rect center = {charX - 8, charY - 10, 16, 16};
                    SDL_RenderDrawRect(renderer, &center);
                }
                
                // Animated caution stripes
                setDrawColor();
                for (int i = 0; i < 3; i++) {
                    int stripeY = charY + 10 + i * 15;
                    SDL_RenderDrawLine(renderer, charX - 25 + i * 5, stripeY, charX + 15 - i * 5, stripeY);
                }
                setDrawColor();
            }
            break;
            
        case 4: // Data/Evidence - document icon
            {
                // Document/paper representation
                SDL_Rect doc = {charX - 30, charY - 50, 60, 80};
                SDL_RenderDrawRect(renderer, &doc);
                
                // Lines representing text (animated)
                for (int i = 0; i < 5; i++) {
                    int lineY = charY - 35 + i * 15;
                    int lineLen = 40 - i * 5;
                    SDL_RenderDrawLine(renderer, charX - lineLen/2, lineY, charX + lineLen/2, lineY);
                }
                
                // Stamp/seal
                float rotation = time * 0.5f;
                int sealX = charX + 20;
                int sealY = charY + 20;
                SDL_Rect seal = {sealX - 12, sealY - 12, 24, 24};
                SDL_RenderDrawRect(renderer, &seal);
                
                // Seal content
                setDrawColor();
                SDL_RenderDrawPoint(renderer, sealX, sealY);
                setDrawColor();
            }
            break;
            
        default: // Generic - radio tower
            {
                // Radio tower / antenna
                SDL_Rect tower = {charX - 5, charY - 50, 10, 70};
                SDL_RenderDrawRect(renderer, &tower);
                
                // Dish
                SDL_Rect dish = {charX - 25, charY - 45, 50, 15};
                SDL_RenderDrawRect(renderer, &dish);
                
                // Signal waves (animated)
                for (int i = 0; i < 3; i++) {
                    float waveSize = 10.0f + fmod(time * 80.0f + i * 25.0f, 40.0f);
                    int wx = charX + static_cast<int>(waveSize);
                    int wy = charY - 40 + i * 10;
                    SDL_Rect wave = {wx - 3, wy - 3, 6, 6};
                    SDL_RenderDrawRect(renderer, &wave);
                }
                
                // Base
                SDL_Rect base = {charX - 20, charY + 15, 40, 10};
                SDL_RenderDrawRect(renderer, &base);
            }
            break;
    }
    
    // Speaker name label below character
    setDrawColor();
    const char* speakerName = "TRANSMISSION";
    if (cutsceneCharacter == 1) speakerName = "CAPTAIN'S LOG";
    else if (cutsceneCharacter == 2) speakerName = "STATION AI";
    else if (cutsceneCharacter == 3) speakerName = "WARNING SYSTEM";
    else if (cutsceneCharacter == 4) speakerName = "RECOVERED DATA";
    else if (cutsceneCharacter >= 5) {
        // Call extra character handler
        drawExtraCutsceneCharacters(time);
    }
    
    if (cutsceneCharacter < 5) {
        drawText(charX - 55, charY + 70, speakerName);
    }
    setDrawColor();
}

void Renderer::drawExtraCutsceneCharacters(float time) {
    // Extra character types 5-9 for more variety
    int charX = 512;
    int charY = 280;
    
    switch (cutsceneCharacter) {
        case 5: // Survey Drone - robotic probe
            {
                // Drone body - circular with antennas
                SDL_Rect body = {charX - 25, charY - 25, 50, 50};
                SDL_RenderDrawRect(renderer, &body);
                
                // Rotating scanner dish
                float dishAngle = time * 3.0f;
                int dx = charX + static_cast<int>(std::cos(dishAngle) * 20);
                int dy = charY + static_cast<int>(std::sin(dishAngle) * 20);
                SDL_Rect dish = {dx - 10, dy - 5, 20, 10};
                SDL_RenderDrawRect(renderer, &dish);
                
                // Eye/sensor
                setDrawColor();
                SDL_RenderDrawPoint(renderer, charX, charY);
                setDrawColor();
                
                // Antennas
                SDL_RenderDrawLine(renderer, charX - 20, charY - 25, charX - 25, charY - 35);
                SDL_RenderDrawLine(renderer, charX + 20, charY - 25, charX + 25, charY - 35);
                
                drawText(charX - 50, charY + 70, "SURVEY DRONE");
            }
            break;
            
        case 6: // Emergency Broadcast - warning siren
            {
                // Siren dome
                SDL_Rect dome = {charX - 30, charY - 40, 60, 40};
                SDL_RenderDrawRect(renderer, &dome);
                
                // Rotating lights
                for (int i = 0; i < 4; i++) {
                    float angle = time * 4.0f + i * 1.5708f;
                    int lx = charX + static_cast<int>(std::cos(angle) * 25);
                    int ly = charY - 20 + static_cast<int>(std::sin(angle) * 15);
                    if (i % 2 == 0) {
                        setDrawColor();
                    } else {
                        setDrawColor();
                    }
                    SDL_RenderDrawPoint(renderer, lx, ly);
                }
                
                // Base
                SDL_Rect base = {charX - 35, charY + 10, 70, 15};
                SDL_RenderDrawRect(renderer, &base);
                
                // Sound waves
                for (int i = 0; i < 3; i++) {
                    float waveSize = 10.0f + fmod(time * 100.0f + i * 30.0f, 50.0f);
                    SDL_Rect wave = {charX - 50 - static_cast<int>(waveSize), charY - 5, 
                                    static_cast<int>(waveSize) * 2, 10};
                    SDL_RenderDrawRect(renderer, &wave);
                }
                
                setDrawColor();
                drawText(charX - 75, charY + 70, "EMERGENCY BROADCAST");
            }
            break;
            
        case 7: // Corporate Exec - suit silhouette
            {
                // Head
                SDL_Rect head = {charX - 12, charY - 55, 24, 20};
                SDL_RenderDrawRect(renderer, &head);
                
                // Suit body - broad shoulders
                SDL_Rect suit = {charX - 30, charY - 35, 60, 45};
                SDL_RenderDrawRect(renderer, &suit);
                
                // Tie
                setDrawColor();
                SDL_RenderDrawLine(renderer, charX, charY - 30, charX, charY - 5);
                setDrawColor();
                
                // Lapels
                SDL_RenderDrawLine(renderer, charX - 25, charY - 35, charX - 15, charY - 10);
                SDL_RenderDrawLine(renderer, charX + 25, charY - 35, charX + 15, charY - 10);
                
                // Briefcase
                SDL_Rect briefcase = {charX + 35, charY - 5, 20, 15};
                SDL_RenderDrawRect(renderer, &briefcase);
                
                drawText(charX - 55, charY + 70, "CORPORATE REPR");
            }
            break;
            
        case 8: // Alien Signal - mysterious
            {
                // Mysterious symbol/orb
                float pulse = 0.6f + 0.4f * std::sin(time * 2.0f);
                int size = static_cast<int>(40 * pulse);
                
                SDL_Rect orb = {charX - size/2, charY - size/2, size, size};
                SDL_RenderDrawRect(renderer, &orb);
                
                // Inner glow rings
                for (int i = 0; i < 3; i++) {
                    float ringSize = size * 0.3f * (i + 1);
                    int rx = charX - static_cast<int>(ringSize/2);
                    int ry = charY - static_cast<int>(ringSize/2);
                    SDL_Rect ring = {rx, ry, static_cast<int>(ringSize), static_cast<int>(ringSize)};
                    setDrawColor();
                    SDL_RenderDrawRect(renderer, &ring);
                }
                
                // Strange glyphs around
                for (int i = 0; i < 6; i++) {
                    float angle = time * 0.5f + i * 1.047f;
                    int gx = charX + static_cast<int>(std::cos(angle) * 60);
                    int gy = charY + static_cast<int>(std::sin(angle) * 50);
                    SDL_Rect glyph = {gx - 5, gy - 5, 10, 10};
                    SDL_RenderDrawRect(renderer, &glyph);
                }
                
                setDrawColor();
                drawText(charX - 50, charY + 70, "UNKNOWN SIGNAL");
            }
            break;
            
        case 9: // System Log - automated recording
            {
                // Tape recorder / server rack
                SDL_Rect server = {charX - 40, charY - 35, 80, 70};
                SDL_RenderDrawRect(renderer, &server);
                
                // Server lights (blinking)
                for (int i = 0; i < 4; i++) {
                    int lx = charX - 30 + i * 20;
                    float blink = sin(time * 3.0f + i);
                    if (blink > 0) {
                        setDrawColor();
                    } else {
                        setDrawColor();
                    }
                    SDL_RenderDrawPoint(renderer, lx, charY - 25);
                }
                
                // Display screen
                setDrawColor();
                SDL_Rect screen = {charX - 25, charY - 10, 50, 30};
                SDL_RenderDrawRect(renderer, &screen);
                
                // Scrolling text lines
                for (int i = 0; i < 3; i++) {
                    int offset = static_cast<int>(fmod(time * 30.0f + i * 10.0f, 30.0f));
                    SDL_RenderDrawLine(renderer, charX - 20 + offset, charY - 5 + i * 10, 
                                      charX + 10 + offset, charY - 5 + i * 10);
                }
                
                // Play button
                setDrawColor();
                SDL_Rect playBtn = {charX - 15, charY + 25, 10, 10};
                SDL_RenderDrawRect(renderer, &playBtn);
                
                setDrawColor();
                drawText(charX - 50, charY + 70, "SYSTEM LOG");
            }
            break;
            
        default:
            break;
    }
}



void Renderer::drawPlayer(const Player& player) {
    static const int shipVerts[10] = {15, 0, -10, -10, -5, -5, -10, 10, 15, 0};
    
    // Draw shield effect if player is shielded
    if (player.isShielded()) {
        float pulse = 0.7f + 0.3f * std::sin(SDL_GetTicks() / 150.0f);
        int shieldRadius = static_cast<int>(20 * pulse);
        
        // Draw pulsing shield circle around player
        SDL_Point shieldPoints[12];
        for (int i = 0; i < 12; i++) {
            float a = i * 3.14159f * 2.0f / 12.0f;
            shieldPoints[i].x = static_cast<int>(player.x + std::cos(a) * shieldRadius);
            shieldPoints[i].y = static_cast<int>(player.y + std::sin(a) * shieldRadius);
        }
        SDL_RenderDrawLines(renderer, shieldPoints, 12);
        SDL_RenderDrawLine(renderer, shieldPoints[11].x, shieldPoints[11].y, shieldPoints[0].x, shieldPoints[0].y);
        
        // Inner shield detail
        SDL_Rect innerShield = {
            static_cast<int>(player.x - 10),
            static_cast<int>(player.y - 10),
            20, 20
        };
        SDL_RenderDrawRect(renderer, &innerShield);
        
        // Shield timer arc - shows remaining time
        if (player.shieldTimer > 0) {
            float timerPercent = player.shieldTimer / 10.0f; // Max 10 seconds
            if (timerPercent > 0) {
                int arcPoints = static_cast<int>(timerPercent * 8);
                for (int i = 0; i < arcPoints; i++) {
                    float a = i * 3.14159f / 4.0f - 3.14159f * 0.75f;
                    int px = static_cast<int>(player.x + std::cos(a) * 25);
                    int py = static_cast<int>(player.y + std::sin(a) * 25);
                    SDL_RenderDrawPoint(renderer, px, py);
                }
            }
        }
    }
    
    // Speed boost trail effect - trailing particles behind player
    if (player.speedBoostTimer > 0) {
        for (int i = 0; i < 4; i++) {
            float trailOffset = fmod(SDL_GetTicks() / 50.0f + i * 0.5f, 30.0f);
            float tx = player.x - std::cos(player.angle) * (15.0f + trailOffset);
            float ty = player.y - std::sin(player.angle) * (15.0f + trailOffset);
            // Limit trail length based on remaining boost time
            float lengthMult = player.speedBoostTimer / 8.0f; // Max 8 seconds
            if (lengthMult > 0) {
                SDL_RenderDrawLine(renderer, 
                    static_cast<int>(tx - std::cos(player.angle) * 5 * lengthMult),
                    static_cast<int>(ty - std::sin(player.angle) * 5 * lengthMult),
                    static_cast<int>(tx), static_cast<int>(ty));
            }
        }
    }
    
    // Weapon cooldown indicator - small gauge on ship
    if (player.shootCooldown > 0) {
        // Calculate max cooldown accounting for rapid fire and speed boost
        float maxCooldown = 0.2f;
        if (player.rapidFireTimer > 0) maxCooldown = 0.12f;
        else if (player.speedBoostTimer > 0) maxCooldown = 0.14f;
        
        float cooldownPercent = player.shootCooldown / maxCooldown;
        if (cooldownPercent > 0 && cooldownPercent < 1.0f) {
            // Draw cooldown bar under ship
            int barWidth = 20;
            int barHeight = 3;
            int barX = static_cast<int>(player.x - barWidth/2);
            int barY = static_cast<int>(player.y + 15);
            
            // Background
            SDL_Rect barBg = {barX, barY, barWidth, barHeight};
            SDL_RenderDrawRect(renderer, &barBg);
            
            // Fill (showing remaining cooldown)
            int fillWidth = static_cast<int>(barWidth * (1.0f - cooldownPercent));
            if (fillWidth > 0) {
                SDL_Rect barFill = {barX + 1, barY + 1, fillWidth, barHeight - 2};
                SDL_RenderDrawRect(renderer, &barFill);
            }
        }
    }
    
    // Power-up active indicators around ship
    // Rapid fire - orange glow at nose
    if (player.rapidFireTimer > 0) {
        float pulse = 0.5f + 0.5f * std::sin(SDL_GetTicks() / 80.0f);
        int nx = static_cast<int>(player.x + std::cos(player.angle) * 18);
        int ny = static_cast<int>(player.y + std::sin(player.angle) * 18);
        // Draw rapid fire indicator dot
        SDL_RenderDrawPoint(renderer, nx, ny);
        if (pulse > 0.6f) {
            SDL_RenderDrawPoint(renderer, nx + 1, ny);
            SDL_RenderDrawPoint(renderer, nx - 1, ny);
        }
    }
    
    // Multi-shot level indicator - shows bullets at ship nose (stacking, NOT timer-based)
    int p1Multi = player.getMultiShotLevel();
    if (p1Multi > 0) {
        int nx = static_cast<int>(player.x + std::cos(player.angle) * 18);
        int ny = static_cast<int>(player.y + std::sin(player.angle) * 18);
        // Draw more visible bullets based on multi-shot level (1-4)
        for (int i = 0; i < p1Multi && i < 4; i++) {
            float offsetAngle = player.angle + (i - (p1Multi-1)/2.0f) * 0.2f;
            int bx = nx + static_cast<int>(std::cos(offsetAngle) * 6);
            int by = ny + static_cast<int>(std::sin(offsetAngle) * 6);
            // Draw a cross for each bullet to make it more visible
            SDL_RenderDrawPoint(renderer, bx, by);
            SDL_RenderDrawPoint(renderer, bx-1, by);
            SDL_RenderDrawPoint(renderer, bx+1, by);
            SDL_RenderDrawPoint(renderer, bx, by-1);
            SDL_RenderDrawPoint(renderer, bx, by+1);
        }
    }
    
    // Speed boost indicator - arrow at nose
    if (player.speedBoostTimer > 0) {
        float pulse = 0.7f + 0.3f * std::sin(SDL_GetTicks() / 100.0f);
        int nx = static_cast<int>(player.x + std::cos(player.angle) * (20 + pulse * 3));
        int ny = static_cast<int>(player.y + std::sin(player.angle) * (20 + pulse * 3));
        SDL_RenderDrawPoint(renderer, nx, ny);
    }
    
    // Spread shot indicator - 5 dots in fan pattern
    if (player.spreadShotTimer > 0) {
        int nx = static_cast<int>(player.x + std::cos(player.angle) * 16);
        int ny = static_cast<int>(player.y + std::sin(player.angle) * 16);
        // Center
        SDL_RenderDrawPoint(renderer, nx, ny);
        // Fan pattern - 4 more dots
        for (int i = 1; i <= 4; i++) {
            float angle = player.angle + (i - 2.5f) * 0.25f;
            SDL_RenderDrawPoint(renderer, 
                nx + static_cast<int>(std::cos(angle) * 5),
                ny + static_cast<int>(std::sin(angle) * 5));
        }
    }
    
    // Invincibility effect - rainbow rotating shield
    if (player.invincibilityTimer > 0) {
        float rotAngle = SDL_GetTicks() / 200.0f;
        int shieldRadius = 22;
        // Draw rotating hexagon shield
        SDL_Point invShield[6];
        for (int i = 0; i < 6; i++) {
            float a = i * 3.14159f * 2.0f / 6.0f + rotAngle;
            invShield[i].x = static_cast<int>(player.x + std::cos(a) * shieldRadius);
            invShield[i].y = static_cast<int>(player.y + std::sin(a) * shieldRadius);
        }
        SDL_RenderDrawLines(renderer, invShield, 6);
        SDL_RenderDrawLine(renderer, invShield[5].x, invShield[5].y, invShield[0].x, invShield[0].y);
        
        // Inner rotating triangle
        float innerAngle = -rotAngle * 2.0f;
        SDL_Point innerTri[3];
        for (int i = 0; i < 3; i++) {
            float a = i * 3.14159f * 2.0f / 3.0f + innerAngle;
            innerTri[i].x = static_cast<int>(player.x + std::cos(a) * 12);
            innerTri[i].y = static_cast<int>(player.y + std::sin(a) * 12);
        }
        SDL_RenderDrawLines(renderer, innerTri, 3);
        SDL_RenderDrawLine(renderer, innerTri[2].x, innerTri[2].y, innerTri[0].x, innerTri[0].y);
    }
    
    // Slow motion effect - time distortion rings around player
    if (player.slowMotionTimer > 0) {
        float pulse = SDL_GetTicks() / 300.0f;
        // Draw expanding/contracting rings
        for (int r = 0; r < 3; r++) {
            float ringSize = 25.0f + fmod(pulse * 30.0f + r * 10.0f, 20.0f);
            SDL_Rect ring = {
                static_cast<int>(player.x - ringSize),
                static_cast<int>(player.y - ringSize),
                static_cast<int>(ringSize * 2),
                static_cast<int>(ringSize * 2)
            };
            SDL_RenderDrawRect(renderer, &ring);
        }
    }
    
    SDL_Point points[5];
    for (int i = 0; i < 5; i++) {
        float px = shipVerts[i * 2];
        float py = shipVerts[i * 2 + 1];
        points[i].x = static_cast<int>(player.x + px * std::cos(player.angle) - py * std::sin(player.angle));
        points[i].y = static_cast<int>(player.y + px * std::sin(player.angle) + py * std::cos(player.angle));
    }
    SDL_RenderDrawLines(renderer, points, 5);
    
    if (player.thrusting) {
        // Thrust flame
        float flamePulse = 0.8f + 0.4f * std::sin(SDL_GetTicks() / 50.0f);
        
        SDL_Point flame[4];
        flame[0].x = static_cast<int>(player.x - 12 * std::cos(player.angle));
        flame[0].y = static_cast<int>(player.y - 12 * std::sin(player.angle));
        flame[1].x = static_cast<int>(player.x - (18 + 5 * flamePulse) * std::cos(player.angle) - 6 * std::sin(player.angle));
        flame[1].y = static_cast<int>(player.y - (18 + 5 * flamePulse) * std::sin(player.angle) + 6 * std::cos(player.angle));
        flame[2].x = static_cast<int>(player.x - (14 + 3 * flamePulse) * std::cos(player.angle));
        flame[2].y = static_cast<int>(player.y - (14 + 3 * flamePulse) * std::sin(player.angle));
        flame[3].x = static_cast<int>(player.x - (18 + 5 * flamePulse) * std::cos(player.angle) + 6 * std::sin(player.angle));
        flame[3].y = static_cast<int>(player.y - (18 + 5 * flamePulse) * std::sin(player.angle) - 6 * std::cos(player.angle));
        SDL_RenderDrawLines(renderer, flame, 4);
    }
}

void Renderer::drawBullet(const Bullet& bullet) {
    // Bullet with trail effect
    SDL_Rect rect;
    rect.x = static_cast<int>(bullet.x - 2);
    rect.y = static_cast<int>(bullet.y - 2);
    rect.w = 4;
    rect.h = 4;
    SDL_RenderDrawRect(renderer, &rect);
    
    // Inner dot
    SDL_RenderDrawPoint(renderer, static_cast<int>(bullet.x), static_cast<int>(bullet.y));
}

void Renderer::drawDebris(const Debris& debris) {
    // Irregular polygon shape
    SDL_Point points[16];
    float baseRadius = debris.radius;
    for (int i = 0; i < 16; i++) {
        float a = i * 3.14159f * 2.0f / 16.0f;
        float r = baseRadius * (0.6f + 0.4f * ((debris.vertices[i] % 30) / 30.0f));
        points[i].x = static_cast<int>(debris.x + std::cos(a) * r);
        points[i].y = static_cast<int>(debris.y + std::sin(a) * r);
    }
    SDL_RenderDrawLines(renderer, points, 16);
    SDL_RenderDrawLine(renderer, points[15].x, points[15].y, points[0].x, points[0].y);
    
    // Type-based interior details
    if (debris.type == 1 || debris.type == 2) {
        SDL_Rect innerRect;
        innerRect.x = static_cast<int>(debris.x - debris.radius * 0.3f);
        innerRect.y = static_cast<int>(debris.y - debris.radius * 0.3f);
        innerRect.w = static_cast<int>(debris.radius * 0.6f);
        innerRect.h = static_cast<int>(debris.radius * 0.6f);
        SDL_RenderDrawRect(renderer, &innerRect);
    }
    
    // Type 3 - tech debris - extra details
    if (debris.type == 3) {
        SDL_RenderDrawPoint(renderer, static_cast<int>(debris.x), static_cast<int>(debris.y));
    }
}

void Renderer::drawPowerUp(const PowerUp& powerUp) {
    // Pulsing diamond shape with type-specific inner design
    float pulse = 0.7f + 0.3f * std::sin(powerUp.pulseTimer);
    int radius = static_cast<int>(powerUp.radius * pulse);
    
    // Draw diamond shape
    SDL_Point points[4];
    points[0].x = static_cast<int>(powerUp.x);
    points[0].y = static_cast<int>(powerUp.y - radius);
    points[1].x = static_cast<int>(powerUp.x + radius);
    points[1].y = static_cast<int>(powerUp.y);
    points[2].x = static_cast<int>(powerUp.x);
    points[2].y = static_cast<int>(powerUp.y + radius);
    points[3].x = static_cast<int>(powerUp.x - radius);
    points[3].y = static_cast<int>(powerUp.y);
    SDL_RenderDrawLines(renderer, points, 4);
    SDL_RenderDrawLine(renderer, points[3].x, points[3].y, points[0].x, points[0].y);
    
    // Draw ownership indicator (if claimed by a specific player) - LARGER MORE VISIBLE
    if (powerUp.claimedBy == 1) {
        // P1 owns this - draw bigger "1" marker (left side, pulsing)
        float pulse = 0.7f + 0.3f * std::sin(powerUp.pulseTimer * 2.0f);
        // Draw "P1" text-like marker
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x - 6), static_cast<int>(powerUp.y - radius - 4));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x - 5), static_cast<int>(powerUp.y - radius - 4));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x - 4), static_cast<int>(powerUp.y - radius - 4));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x - 6), static_cast<int>(powerUp.y - radius - 2));
        // Bracket indicator
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x - radius - 2), static_cast<int>(powerUp.y));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x - radius - 3), static_cast<int>(powerUp.y - 1));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x - radius - 3), static_cast<int>(powerUp.y + 1));
    } else if (powerUp.claimedBy == 2) {
        // P2 owns this - draw bigger "2" marker (right side, pulsing)
        float pulse = 0.7f + 0.3f * std::sin(powerUp.pulseTimer * 2.0f);
        // Draw "P2" text-like marker
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y - radius - 4));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x + 5), static_cast<int>(powerUp.y - radius - 4));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x + 6), static_cast<int>(powerUp.y - radius - 4));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x + 6), static_cast<int>(powerUp.y - radius - 2));
        // Bracket indicator
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x + radius + 2), static_cast<int>(powerUp.y));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x + radius + 3), static_cast<int>(powerUp.y - 1));
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x + radius + 3), static_cast<int>(powerUp.y + 1));
    }
    
    // Inner design based on power-up type
    if (powerUp.type == POWERUP_RAPID_FIRE) {
        // Lightning bolt / speed lines
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x), static_cast<int>(powerUp.y - 6),
                          static_cast<int>(powerUp.x + 3), static_cast<int>(powerUp.y));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x + 3), static_cast<int>(powerUp.y),
                          static_cast<int>(powerUp.x - 2), static_cast<int>(powerUp.y + 4));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x - 2), static_cast<int>(powerUp.y + 4),
                          static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y + 6));
    } else if (powerUp.type == POWERUP_SHIELD) {
        // Shield circle
        SDL_Rect innerCircle = {static_cast<int>(powerUp.x - 5), static_cast<int>(powerUp.y - 5), 10, 10};
        SDL_RenderDrawRect(renderer, &innerCircle);
    } else if (powerUp.type == POWERUP_MULTI_SHOT) {
        // Triple lines (3 bullets)
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x), static_cast<int>(powerUp.y - 5),
                          static_cast<int>(powerUp.x), static_cast<int>(powerUp.y + 5));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x - 4), static_cast<int>(powerUp.y - 3),
                          static_cast<int>(powerUp.x - 4), static_cast<int>(powerUp.y + 3));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y - 3),
                          static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y + 3));
    } else if (powerUp.type == POWERUP_SPEED_BOOST) {
        // Arrow / boost indicator
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x), static_cast<int>(powerUp.y - 5),
                          static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y + 2));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y + 2),
                          static_cast<int>(powerUp.x - 4), static_cast<int>(powerUp.y + 2));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x - 4), static_cast<int>(powerUp.y + 2),
                          static_cast<int>(powerUp.x), static_cast<int>(powerUp.y + 5));
    } else if (powerUp.type == POWERUP_SPREAD_SHOT) {
        // 5-way spread pattern
        for (int i = 0; i < 5; i++) {
            float angle = -0.4f + i * 0.2f; // 5 directions
            int ex = static_cast<int>(powerUp.x + std::cos(angle) * 6);
            int ey = static_cast<int>(powerUp.y + std::sin(angle) * 6);
            SDL_RenderDrawPoint(renderer, ex, ey);
        }
    } else if (powerUp.type == POWERUP_INVINCIBILITY) {
        // Star / shield symbol
        for (int i = 0; i < 5; i++) {
            float angle = i * 1.2566f; // 72 degrees
            int ex = static_cast<int>(powerUp.x + std::cos(angle) * 6);
            int ey = static_cast<int>(powerUp.y + std::sin(angle) * 6);
            SDL_RenderDrawPoint(renderer, ex, ey);
        }
        SDL_RenderDrawPoint(renderer, static_cast<int>(powerUp.x), static_cast<int>(powerUp.y));
    } else if (powerUp.type == POWERUP_SLOW_MOTION) {
        // Hourglass / clock symbol
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x - 4), static_cast<int>(powerUp.y - 5),
                          static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y - 5));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x - 4), static_cast<int>(powerUp.y + 5),
                          static_cast<int>(powerUp.x + 4), static_cast<int>(powerUp.y + 5));
        SDL_RenderDrawLine(renderer, static_cast<int>(powerUp.x), static_cast<int>(powerUp.y - 5),
                          static_cast<int>(powerUp.x), static_cast<int>(powerUp.y + 5));
    }
}

void Renderer::drawSecret(const Secret& secret) {
    // Pulsing rotating hexagon
    float pulse = 0.7f + 0.3f * std::sin(secret.pulseTimer);
    int radius = static_cast<int>(secret.radius * pulse);
    
    SDL_Point points[6];
    for (int i = 0; i < 6; i++) {
        float a = i * 3.14159f * 2.0f / 6.0f + secret.pulseTimer * 0.5f;
        points[i].x = static_cast<int>(secret.x + std::cos(a) * radius);
        points[i].y = static_cast<int>(secret.y + std::sin(a) * radius);
    }
    SDL_RenderDrawLines(renderer, points, 6);
    SDL_RenderDrawLine(renderer, points[5].x, points[5].y, points[0].x, points[0].y);
    
    // Draw ownership indicator (if claimed by a specific player) - LARGER MORE VISIBLE
    if (secret.claimedBy == 1) {
        // P1 owns this - draw bigger marker with pulsing effect
        float pulse = 0.7f + 0.3f * std::sin(secret.pulseTimer * 2.0f);
        // Left bracket indicator
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x - radius - 2), static_cast<int>(secret.y));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x - radius - 3), static_cast<int>(secret.y - 1));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x - radius - 3), static_cast<int>(secret.y + 1));
        // Top marker
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x - 3), static_cast<int>(secret.y - radius - 3));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x - 2), static_cast<int>(secret.y - radius - 3));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x - 1), static_cast<int>(secret.y - radius - 3));
    } else if (secret.claimedBy == 2) {
        // P2 owns this - draw bigger marker with pulsing effect
        float pulse = 0.7f + 0.3f * std::sin(secret.pulseTimer * 2.0f);
        // Right bracket indicator
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x + radius + 2), static_cast<int>(secret.y));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x + radius + 3), static_cast<int>(secret.y - 1));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x + radius + 3), static_cast<int>(secret.y + 1));
        // Top marker
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x + 1), static_cast<int>(secret.y - radius - 3));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x + 2), static_cast<int>(secret.y - radius - 3));
        SDL_RenderDrawPoint(renderer, static_cast<int>(secret.x + 3), static_cast<int>(secret.y - radius - 3));
    }
    
    // Inner details based on type
    if (secret.type == 0) {
        // Data chip
        SDL_Point inner[4];
        inner[0].x = static_cast<int>(secret.x - 5);
        inner[0].y = static_cast<int>(secret.y - 5);
        inner[1].x = static_cast<int>(secret.x + 5);
        inner[1].y = static_cast<int>(secret.y - 5);
        inner[2].x = static_cast<int>(secret.x + 5);
        inner[2].y = static_cast<int>(secret.y + 5);
        inner[3].x = static_cast<int>(secret.x - 5);
        inner[3].y = static_cast<int>(secret.y + 5);
        SDL_RenderDrawLines(renderer, inner, 4);
    } else if (secret.type == 1) {
        // Keycard - cross
        SDL_RenderDrawLine(renderer, static_cast<int>(secret.x - 4), static_cast<int>(secret.y),
                          static_cast<int>(secret.x + 4), static_cast<int>(secret.y));
        SDL_RenderDrawLine(renderer, static_cast<int>(secret.x), static_cast<int>(secret.y - 4),
                          static_cast<int>(secret.x), static_cast<int>(secret.y + 4));
    } else if (secret.type == 2) {
        // Evidence - folder shape
        SDL_Rect folder = {static_cast<int>(secret.x - 6), static_cast<int>(secret.y - 5), 12, 10};
        SDL_RenderDrawRect(renderer, &folder);
        SDL_RenderDrawLine(renderer, static_cast<int>(secret.x - 6), static_cast<int>(secret.y - 5),
                          static_cast<int>(secret.x - 2), static_cast<int>(secret.y - 8));
    }
}

void Renderer::drawParticle(const Particle& particle) {
    // Size based on remaining lifetime
    float alpha = particle.lifetime / particle.maxLifetime;
    int size = static_cast<int>(4 * alpha);
    if (size < 1) size = 1;
    
    int px = static_cast<int>(particle.x);
    int py = static_cast<int>(particle.y);
    
    // Draw particle with glow effect
    SDL_RenderDrawPoint(renderer, px, py);
    if (size >= 2) {
        SDL_RenderDrawPoint(renderer, px - 1, py);
        SDL_RenderDrawPoint(renderer, px + 1, py);
    }
    if (size >= 3) {
        SDL_RenderDrawPoint(renderer, px, py - 1);
        SDL_RenderDrawPoint(renderer, px, py + 1);
    }
    if (size >= 4) {
        SDL_RenderDrawPoint(renderer, px - 1, py - 1);
        SDL_RenderDrawPoint(renderer, px + 1, py - 1);
        SDL_RenderDrawPoint(renderer, px - 1, py + 1);
        SDL_RenderDrawPoint(renderer, px + 1, py + 1);
    }
}

void Renderer::drawBoss(const Boss& boss) {
    SDL_Point points[20];
    float baseRadius = boss.radius;
    
    // Health bar
    setDrawColor();
    SDL_Rect hpBg = {static_cast<int>(boss.x - 50), static_cast<int>(boss.y - boss.radius - 25), 100, 10};
    SDL_RenderDrawRect(renderer, &hpBg);
    
    float hpPercent = static_cast<float>(boss.health) / boss.maxHealth;
    int hpWidth = static_cast<int>(98 * hpPercent);
    if (hpWidth > 0) {
        SDL_Rect hpFill = {static_cast<int>(boss.x - 49), static_cast<int>(boss.y - boss.radius - 24), hpWidth, 8};
        SDL_RenderDrawRect(renderer, &hpFill);
    }
    
    // Size variation based on boss type
    float sizeMultiplier = 1.0f;
    if (boss.type == 1) {
        sizeMultiplier = 0.75f;  // Striker - smaller, faster
    } else if (boss.type == 2) {
        sizeMultiplier = 1.5f;  // Tank - larger
    }
    baseRadius = boss.radius * sizeMultiplier;
    
    // Main body - rotating polygon
    for (int i = 0; i < 20; i++) {
        float a = i * 3.14159f * 2.0f / 20.0f + boss.angle;
        float r = baseRadius * (0.7f + 0.3f * ((boss.vertices[i] % 30) / 30.0f));
        points[i].x = static_cast<int>(boss.x + std::cos(a) * r);
        points[i].y = static_cast<int>(boss.y + std::sin(a) * r);
    }
    SDL_RenderDrawLines(renderer, points, 20);
    SDL_RenderDrawLine(renderer, points[19].x, points[19].y, points[0].x, points[0].y);
    
    // Inner detail ring
    setDrawColor();
    SDL_Rect inner = {
        static_cast<int>(boss.x - 18),
        static_cast<int>(boss.y - 18),
        36, 36
    };
    SDL_RenderDrawRect(renderer, &inner);
    
    // Core - eye/center
    setDrawColor();
    SDL_Rect eye = {
        static_cast<int>(boss.x - 6),
        static_cast<int>(boss.y - 6),
        12, 12
    };
    SDL_RenderDrawRect(renderer, &eye);
    
    // Extra details based on type
    if (boss.type == 0) {
        // Guard - antenna/probe
        SDL_RenderDrawLine(renderer, static_cast<int>(boss.x), static_cast<int>(boss.y - baseRadius),
                          static_cast<int>(boss.x), static_cast<int>(boss.y - baseRadius - 15));
    } else if (boss.type == 1) {
        // Striker - side fins
        SDL_RenderDrawLine(renderer, static_cast<int>(boss.x - baseRadius), static_cast<int>(boss.y),
                          static_cast<int>(boss.x - baseRadius - 12), static_cast<int>(boss.y));
        SDL_RenderDrawLine(renderer, static_cast<int>(boss.x + baseRadius), static_cast<int>(boss.y),
                          static_cast<int>(boss.x + baseRadius + 12), static_cast<int>(boss.y));
    } else if (boss.type == 2) {
        // Tank - heavy plating marks
        SDL_Rect plating1 = {static_cast<int>(boss.x - 25), static_cast<int>(boss.y - 8), 15, 5};
        SDL_RenderDrawRect(renderer, &plating1);
        SDL_Rect plating2 = {static_cast<int>(boss.x + 10), static_cast<int>(boss.y - 8), 15, 5};
        SDL_RenderDrawRect(renderer, &plating2);
    }
}

void Renderer::drawBossBullet(const BossBullet& bb) {
    setDrawColor();
    
    int size = 5;
    SDL_Rect rect = {
        static_cast<int>(bb.x - size/2),
        static_cast<int>(bb.y - size/2),
        size, size
    };
    SDL_RenderDrawRect(renderer, &rect);
    
    // Inner core
    SDL_RenderDrawPoint(renderer, static_cast<int>(bb.x), static_cast<int>(bb.y));
    SDL_RenderDrawPoint(renderer, static_cast<int>(bb.x) - 1, static_cast<int>(bb.y));
    SDL_RenderDrawPoint(renderer, static_cast<int>(bb.x) + 1, static_cast<int>(bb.y));
    SDL_RenderDrawPoint(renderer, static_cast<int>(bb.x), static_cast<int>(bb.y) - 1);
    SDL_RenderDrawPoint(renderer, static_cast<int>(bb.x), static_cast<int>(bb.y) + 1);
}void Renderer::drawUI(int score, int lives, int level, int secretsFound, int totalSecrets,
                float p1RapidFire, float p1Shield, int p1MultiShot, float p1SpeedBoost,
                float p1Spread, float p1Invincible, float p1SlowMo, float p1AutoTarget,
                float p2RapidFire, float p2Shield, int p2MultiShot, float p2SpeedBoost,
                float p2Spread, float p2Invincible, float p2SlowMo, float p2AutoTarget,
                bool p2Joined, int p1Score, int p1Lives, int p2Score, int p2Lives) {
    // Translations for UI
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    char buffer[32];
    
    setDrawColor();
    
    // Draw lives as small ships
    for (int i = 0; i < lives; i++) {
        int lx = 20 + i * 28;
        int ly = 28;
        
        // Mini ship shape
        SDL_RenderDrawLine(renderer, lx + 12, ly, lx, ly + 6);
        SDL_RenderDrawLine(renderer, lx, ly + 6, lx + 4, ly + 3);
        SDL_RenderDrawLine(renderer, lx + 4, ly + 3, lx, ly - 6);
        SDL_RenderDrawLine(renderer, lx, ly - 6, lx + 12, ly);
    }
    
    // Score display - TRANSLATED
    snprintf(buffer, sizeof(buffer), "%06d", score);
    drawText(470, 22, L(lang, TXT_SCORE));
    drawText(530, 22, buffer);
    
    // P2 Score and Lives display (co-op)
    if (p2Joined) {
        // Draw P2 lives as small ships (below P2 score)
        for (int i = 0; i < p2Lives; i++) {
            int lx = 780 + i * 28;
            int ly = 38;
            SDL_RenderDrawLine(renderer, lx + 12, ly, lx, ly + 6);
            SDL_RenderDrawLine(renderer, lx, ly + 6, lx + 4, ly + 3);
            SDL_RenderDrawLine(renderer, lx + 4, ly + 3, lx, ly - 6);
            SDL_RenderDrawLine(renderer, lx, ly - 6, lx + 12, ly);
        }
        // P2 score
        snprintf(buffer, sizeof(buffer), "P2: %06d", p2Score);
        drawText(780, 22, buffer);
    }
    
    // Level - TRANSLATED
    snprintf(buffer, sizeof(buffer), "%s %d", L(lang, TXT_LVL), level);
    drawText(910, 22, buffer);
    
    // Secrets counter - TRANSLATED
    snprintf(buffer, sizeof(buffer), "%d/%d", secretsFound, totalSecrets);
    drawText(520, 746, buffer);
    drawText(455, 746, L(lang, TXT_SECRETS));
    
    // === POWER-UP UI INDICATORS ===
    
    // Player 1 Power-up indicators (right side, below level)
    int p1Y = 50;
    int p1X = 860;
    
    // Rapid Fire indicator
    if (p1RapidFire > 0) {
        float pulse = 0.5f + 0.5f * std::sin(SDL_GetTicks() / 100.0f);
        snprintf(buffer, sizeof(buffer), "R:%.0f", p1RapidFire);
        drawText(p1X, p1Y, buffer);
    }
    
    // Shield indicator
    if (p1Shield > 0) {
        // Draw shield icon as pulsing circle
        float pulse = 0.7f + 0.3f * std::sin(SDL_GetTicks() / 150.0f);
        int shieldSize = static_cast<int>(8 * pulse);
        SDL_Rect shield = {p1X + 60, p1Y + 2, shieldSize, shieldSize};
        SDL_RenderDrawRect(renderer, &shield);
        snprintf(buffer, sizeof(buffer), "S:%.0f", p1Shield);
        drawText(p1X, p1Y + 12, buffer);
    }
    
    // Triple Shot indicator
    if (p1MultiShot > 0) {
        char multiText[24];
        snprintf(multiText, sizeof(multiText), "MULTI x%d", p1MultiShot);
        drawText(p1X, p1Y + 24, multiText);
    }
    
    // Speed Boost indicator
    // Auto-Target indicator (shows target reticle)
    if (p1AutoTarget > 0) {
        snprintf(buffer, sizeof(buffer), "AUTO:%.0f", p1AutoTarget);
        drawText(p1X, p1Y + 36, buffer);
    }
    
    // Speed Boost indicator
    if (p1SpeedBoost > 0) {
        snprintf(buffer, sizeof(buffer), ">>:%.0f", p1SpeedBoost);
        drawText(p1X, p1Y + 48, buffer);
    }
    
    // Spread Shot indicator
    if (p1Spread > 0) {
        snprintf(buffer, sizeof(buffer), "SPREAD:%.0f", p1Spread);
        drawText(p1X, p1Y + 60, buffer);
    }
    
    // Invincibility indicator
    if (p1Invincible > 0) {
        snprintf(buffer, sizeof(buffer), "INVINC:%.0f", p1Invincible);
        drawText(p1X, p1Y + 60, buffer);
    }
    
    // Slow Motion indicator
    if (p1SlowMo > 0) {
        snprintf(buffer, sizeof(buffer), "SLOW:%.0f", p1SlowMo);
        drawText(p1X, p1Y + 72, buffer);
    }
    
    // Player 2 Power-up indicators (if joined)
    if (p2Joined) {
        int p2Y = 140;
        int p2X = 860;
        
        // P2 label
        drawText(p2X, p2Y, "P2:");
        
        // Rapid Fire
        if (p2RapidFire > 0) {
            snprintf(buffer, sizeof(buffer), "R:%.0f", p2RapidFire);
            drawText(p2X, p2Y + 14, buffer);
        }
        
        // Shield
        if (p2Shield > 0) {
            snprintf(buffer, sizeof(buffer), "S:%.0f", p2Shield);
            drawText(p2X, p2Y + 26, buffer);
        }
        
        // Triple Shot
        if (p2MultiShot > 0) {
            char multiText[24];
            snprintf(multiText, sizeof(multiText), "MULTI x%d", p2MultiShot);
            drawText(p2X, p2Y + 38, multiText);
        }
        
        // Auto-Target indicator for P2
        if (p2AutoTarget > 0) {
            snprintf(buffer, sizeof(buffer), "AUTO:%.0f", p2AutoTarget);
            drawText(p2X, p2Y + 50, buffer);
        }
        
        // Speed Boost
        if (p2SpeedBoost > 0) {
            snprintf(buffer, sizeof(buffer), ">>:%.0f", p2SpeedBoost);
            drawText(p2X, p2Y + 62, buffer);
        }
        
        // Spread Shot
        if (p2Spread > 0) {
            snprintf(buffer, sizeof(buffer), "SPREAD:%.0f", p2Spread);
            drawText(p2X, p2Y + 62, buffer);
        }
        
        // Invincibility
        if (p2Invincible > 0) {
            snprintf(buffer, sizeof(buffer), "INVINC:%.0f", p2Invincible);
            drawText(p2X, p2Y + 74, buffer);
        }
        
        // Slow Motion
        if (p2SlowMo > 0) {
            snprintf(buffer, sizeof(buffer), "SLOW:%.0f", p2SlowMo);
            drawText(p2X, p2Y + 86, buffer);
        }
    }
}

void Renderer::drawPauseMenu(float time, int selectedItem) {
    // Pause menu with translations and navigation
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    // Semi-transparent overlay effect - 1-BIT COMPLIANT: use outline pattern
    setDrawColor();
    SDL_Rect border = {50, 50, 924, 668};
    SDL_RenderDrawRect(renderer, &border);
    SDL_Rect innerBorder = {60, 60, 904, 648};
    SDL_RenderDrawRect(renderer, &innerBorder);
    
    // Title box
    SDL_Rect titleBox = {350, 80, 324, 60};
    SDL_RenderDrawRect(renderer, &titleBox);
    
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_PAUSED))/2 + 20, 100, L(lang, TXT_PAUSED));
    
    // Menu items - Resume, Restart, Options, Quit to Menu
    const char* pauseItems[5];
    pauseItems[0] = L(lang, TXT_RESUME);
    pauseItems[1] = L(lang, TXT_RESTART);
    pauseItems[2] = L(lang, TXT_OPTIONS);
    pauseItems[3] = "DEV MENU";
    pauseItems[4] = L(lang, TXT_QUIT_TO_MENU);
    
    for (int i = 0; i < 5; i++) {
        int y = 200 + i * 80;
        
        // Highlight selected item
        if (i == selectedItem) {
            if (static_cast<int>(time * 8) % 2 == 0) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            } else {
                setDrawColor();
            }
            
            drawText(200, y, ">");
            drawText(780, y, "<");
        } else {
            setDrawColor();
        }
        
        drawText(512 - calculateDynamicTextWidth(pauseItems[i])/2 + 20, y, pauseItems[i]);
        
        setDrawColor();
    }
    
    // Controls hint
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_UP_DOWN))/2 + 20, 550, L(lang, TXT_UP_DOWN));
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_SPACE_SELECT))/2 + 20, 580, L(lang, TXT_SPACE_SELECT));
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_ESC_RESUME))/2 + 20, 610, L(lang, TXT_ESC_RESUME));
}

void Renderer::drawDebugInfo(int entityCounts[6], float fps, const Player& player, const Player& player2, bool p2Joined, const std::vector<Debris>& debris, float deltaTime, int musicVol, int sfxVol) {
    // Draw debug info overlay in top-left corner
    setDrawColor();
    
    char debugText[64];
    int y = 20;
    
    // Calculate background height based on what we're showing
    int bgHeight = 550;  // Increased to accommodate all new debug stats
    if (showVelocity) bgHeight += 60;  // Player + debris velocity
    if (showPerformance) bgHeight += 50;  // More detailed performance info
    if (showMemory) bgHeight += 40;
    if (showEntityPhysics) bgHeight += 60;
    if (showUpdateRender) bgHeight += 40;
    if (showNetworkStats) bgHeight += 40;
    if (showAudioDebug) bgHeight += 40;
    if (showCollisionDebug) bgHeight += 40;
    
    // Draw semi-transparent background
    SDL_Rect bg = {10, 10, 200, bgHeight};
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_RenderDrawRect(renderer, &bg);
    
    setDrawColor();
    
    // FPS at top
    snprintf(debugText, sizeof(debugText), "FPS: %.1f", fps);
    drawText(20, y, debugText);
    y += 22;
    
    // Player position
    snprintf(debugText, sizeof(debugText), "P1 Pos: %.0f, %.0f", player.x, player.y);
    drawText(20, y, debugText);
    y += 18;
    
    snprintf(debugText, sizeof(debugText), "P1 Angle: %.1f", player.angle * 180.0f / 3.14159f);
    drawText(20, y, debugText);
    y += 18;
    
    // P2 position when joined
    if (p2Joined) {
        snprintf(debugText, sizeof(debugText), "P2 Pos: %.0f, %.0f", player2.x, player2.y);
        drawText(20, y, debugText);
        y += 18;
        
        snprintf(debugText, sizeof(debugText), "P2 Angle: %.1f", player2.angle * 180.0f / 3.14159f);
        drawText(20, y, debugText);
        y += 18;
    }
    
    // Velocity info
    if (showVelocity) {
        // Calculate velocity magnitude
        float p1Vel = std::sqrt(player.vx * player.vx + player.vy * player.vy);
        snprintf(debugText, sizeof(debugText), "P1 Vel: %.1f", p1Vel);
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "P1 VX: %.1f VY: %.1f", player.vx, player.vy);
        drawText(20, y, debugText);
        y += 18;
        
        if (p2Joined) {
            float p2Vel = std::sqrt(player2.vx * player2.vx + player2.vy * player2.vy);
            snprintf(debugText, sizeof(debugText), "P2 Vel: %.1f", p2Vel);
            drawText(20, y, debugText);
            y += 18;
            snprintf(debugText, sizeof(debugText), "P2 VX: %.1f VY: %.1f", player2.vx, player2.vy);
            drawText(20, y, debugText);
            y += 18;
        }
        
        // Debris velocity info - show average debris velocity
        if (!debris.empty()) {
            float totalDebrisVel = 0.0f;
            int activeCount = 0;
            for (const auto& d : debris) {
                if (d.active) {
                    totalDebrisVel += std::sqrt(d.vx * d.vx + d.vy * d.vy);
                    activeCount++;
                }
            }
            float avgDebrisVel = activeCount > 0 ? totalDebrisVel / activeCount : 0.0f;
            snprintf(debugText, sizeof(debugText), "Debris Avg: %.1f (%d)", avgDebrisVel, activeCount);
            drawText(20, y, debugText);
            y += 18;
        }
    }
    
    // Performance info
    if (showPerformance) {
        snprintf(debugText, sizeof(debugText), "PERFORMANCE");
        drawText(20, y, debugText);
        y += 18;
        // Real render time tracking - actual measured render time
        snprintf(debugText, sizeof(debugText), "Render: %.2fms", lastRenderTime * 1000.0f);
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "FPS: %.1f (%.2fms)", fps, 1000.0f / fps);
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Frame: %.4fs", deltaTime);
        drawText(20, y, debugText);
        y += 18;
        // Show target vs actual
        snprintf(debugText, sizeof(debugText), "Target: 60fps (16.7ms)");
        drawText(20, y, debugText);
        y += 18;
    }
    
    // Memory debug info - use entity counts from parameters
    if (showMemory) {
        snprintf(debugText, sizeof(debugText), "MEMORY");
        drawText(20, y, debugText);
        y += 18;
        // Use entity counts for memory estimation
        size_t estimatedMemory = (entityCounts[0] * 64) + (entityCounts[1] * 32) +
            (entityCounts[2] * 48) + (entityCounts[4] * 24) + (entityCounts[3] * 256) + (entityCounts[5] * 32);
        snprintf(debugText, sizeof(debugText), "Entities: ~%zu bytes", estimatedMemory);
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Debris:%d Bullets:%d", entityCounts[0], entityCounts[1]);
        drawText(20, y, debugText);
        y += 18;
    }
    
    // Entity physics debug
    if (showEntityPhysics) {
        snprintf(debugText, sizeof(debugText), "ENTITY PHYSICS");
        drawText(20, y, debugText);
        y += 18;
        // Show player collision info
        snprintf(debugText, sizeof(debugText), "P1 Radius: 15, Mass: 1.0");
        drawText(20, y, debugText);
        y += 18;
        // Show debris physics info
        if (!debris.empty()) {
            const Debris& d = debris[0];
            snprintf(debugText, sizeof(debugText), "Debris R: %.0f, Mass: %.1f", d.radius, d.size * 0.5f);
            drawText(20, y, debugText);
            y += 18;
            // Only show friction when gravity mode is enabled
            if (false) { // gravityMode would need to be passed in, showing static for now
                snprintf(debugText, sizeof(debugText), "Debris Friction: 0.98");
            } else {
                snprintf(debugText, sizeof(debugText), "Friction: N/A (gravity off)");
            }
            drawText(20, y, debugText);
            y += 18;
        }
    }
    
    // Update vs Render debug
    if (showUpdateRender) {
        snprintf(debugText, sizeof(debugText), "UPDATE VS RENDER");
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Update: %.2fms", updateTime * 1000.0f);
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Render: %.2fms", lastRenderTime * 1000.0f);
        drawText(20, y, debugText);
        y += 18;
        float total = updateTime + lastRenderTime;
        if (total > 0.0001f) {
            snprintf(debugText, sizeof(debugText), "Total: %.2fms (%.0f%%)", total * 1000.0f, (updateTime/total)*100.0f);
        } else {
            snprintf(debugText, sizeof(debugText), "Total: N/A (timing error)");
        }
        drawText(20, y, debugText);
        y += 18;
    }
    
    // Network stats (simulated since this is single player)
    if (showNetworkStats) {
        snprintf(debugText, sizeof(debugText), "NETWORK STATS");
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Mode: Single Player");
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Packets/sec: 0 (offline)");
        drawText(20, y, debugText);
        y += 18;
    }
    
    // Audio debug - pass actual volumes as parameters
    if (showAudioDebug) {
        snprintf(debugText, sizeof(debugText), "AUDIO DEBUG");
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Active SFX: %d", soundEffectsPlaying);
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Music Vol: %d, SFX Vol: %d", musicVol, sfxVol);
        drawText(20, y, debugText);
        y += 18;
    }
    
    // Collision debug
    if (showCollisionDebug) {
        snprintf(debugText, sizeof(debugText), "COLLISION DEBUG");
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Checks/frame: %d", collisionChecks);
        drawText(20, y, debugText);
        y += 18;
        snprintf(debugText, sizeof(debugText), "Method: Circle-Circle");
        drawText(20, y, debugText);
        y += 18;
    }
    y += 4;
    
    // Entity counts: [0]=debris, [1]=bullets, [2]=powerups, [3]=bosses, [4]=particles, [5]=bossBullets
    snprintf(debugText, sizeof(debugText), "DEBUG INFO");
    drawText(20, y, debugText);
    y += 20;
    
    snprintf(debugText, sizeof(debugText), "Debris: %d", entityCounts[0]);
    drawText(20, y, debugText);
    y += 18;
    
    snprintf(debugText, sizeof(debugText), "Bullets: %d", entityCounts[1]);
    drawText(20, y, debugText);
    y += 18;
    
    snprintf(debugText, sizeof(debugText), "Powerups: %d", entityCounts[2]);
    drawText(20, y, debugText);
    y += 18;
    
    snprintf(debugText, sizeof(debugText), "Bosses: %d", entityCounts[3]);
    drawText(20, y, debugText);
    y += 18;
    
    snprintf(debugText, sizeof(debugText), "Particles: %d", entityCounts[4]);
    drawText(20, y, debugText);
    y += 18;
    
    snprintf(debugText, sizeof(debugText), "BossBullets: %d", entityCounts[5]);
    drawText(20, y, debugText);
    y += 20;
    
    // === FPS GRAPH ===
    // Draw a simple ASCII-style FPS graph
    snprintf(debugText, sizeof(debugText), "FPS GRAPH (last 60)");
    drawText(20, y, debugText);
    y += 18;
    
    // Draw graph bars using characters
    for (int i = 0; i < FPS_HISTORY_SIZE; i++) {
        int idx = (fpsHistoryIndex + i) % FPS_HISTORY_SIZE;
        float f = fpsHistory[idx];
        // Scale: 0-120 FPS -> 0-8 bars
        int bars = static_cast<int>((f / 120.0f) * 8.0f);
        if (bars > 8) bars = 8;
        if (bars < 0) bars = 0;
        
        // Draw bar using dots
        for (int b = 0; b < bars; b++) {
            // Draw dot at position
            int px = 20 + i * 3;
            int py = y + b;
            if (px < 200 && py < 750) {
                SDL_RenderDrawPoint(renderer, px, py);
            }
        }
    }
    y += 10;
    
    // Show min/max/avg FPS
    float minFps = fpsHistory[0], maxFps = fpsHistory[0], avgFps = 0;
    for (int i = 0; i < FPS_HISTORY_SIZE; i++) {
        if (fpsHistory[i] < minFps) minFps = fpsHistory[i];
        if (fpsHistory[i] > maxFps) maxFps = fpsHistory[i];
        avgFps += fpsHistory[i];
    }
    avgFps /= FPS_HISTORY_SIZE;
    snprintf(debugText, sizeof(debugText), "Min:%.0f Max:%.0f Avg:%.0f", minFps, maxFps, avgFps);
    drawText(20, y, debugText);
    y += 20;
    
    // === LEVEL STATS ===
    snprintf(debugText, sizeof(debugText), "LEVEL STATS");
    drawText(20, y, debugText);
    y += 18;
    snprintf(debugText, sizeof(debugText), "Level: %d", currentDebugLevel);
    drawText(20, y, debugText);
    y += 18;
    snprintf(debugText, sizeof(debugText), "Secrets: %d/%d", currentDebugSecretsFound, currentDebugTotalSecrets);
    drawText(20, y, debugText);
    y += 18;
    const char* diffStr = (currentDebugDifficulty == 0) ? "EASY" : (currentDebugDifficulty == 1 ? "NORMAL" : "HARD");
    snprintf(debugText, sizeof(debugText), "Difficulty: %s", diffStr);
    drawText(20, y, debugText);
    y += 20;
    
    // === POWER-UP STATS P1 ===
    snprintf(debugText, sizeof(debugText), "P1 POWER-UPS");
    drawText(20, y, debugText);
    y += 18;
    if (debugP1RapidFire > 0) {
        snprintf(debugText, sizeof(debugText), "RapidFire: %.1fs", debugP1RapidFire);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP1Shield > 0) {
        snprintf(debugText, sizeof(debugText), "Shield: %.1fs", debugP1Shield);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP1MultiShot > 0) {
        snprintf(debugText, sizeof(debugText), "MultiShot: x%d", debugP1MultiShot);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP1SpeedBoost > 0) {
        snprintf(debugText, sizeof(debugText), "SpeedBoost: %.1fs", debugP1SpeedBoost);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP1Spread > 0) {
        snprintf(debugText, sizeof(debugText), "Spread: %.1fs", debugP1Spread);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP1Invincible > 0) {
        snprintf(debugText, sizeof(debugText), "Invincible: %.1fs", debugP1Invincible);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP1SlowMo > 0) {
        snprintf(debugText, sizeof(debugText), "SlowMo: %.1fs", debugP1SlowMo);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP1AutoTarget > 0) {
        snprintf(debugText, sizeof(debugText), "AutoTarget: %.1fs", debugP1AutoTarget);
        drawText(20, y, debugText);
        y += 16;
    }
    
    // If no power-ups active, show "None"
    if (y < 700 && debugP1RapidFire <= 0 && debugP1Shield <= 0 && debugP1MultiShot <= 0 &&
        debugP1SpeedBoost <= 0 && debugP1Spread <= 0 && debugP1Invincible <= 0 && 
        debugP1SlowMo <= 0 && debugP1AutoTarget <= 0) {
        snprintf(debugText, sizeof(debugText), "None active");
        drawText(20, y, debugText);
        y += 16;
    }
    y += 4;
    
    // === POWER-UP STATS P2 ===
    snprintf(debugText, sizeof(debugText), "P2 POWER-UPS");
    drawText(20, y, debugText);
    y += 18;
    if (debugP2RapidFire > 0) {
        snprintf(debugText, sizeof(debugText), "RapidFire: %.1fs", debugP2RapidFire);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP2Shield > 0) {
        snprintf(debugText, sizeof(debugText), "Shield: %.1fs", debugP2Shield);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP2MultiShot > 0) {
        snprintf(debugText, sizeof(debugText), "MultiShot: x%d", debugP2MultiShot);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP2SpeedBoost > 0) {
        snprintf(debugText, sizeof(debugText), "SpeedBoost: %.1fs", debugP2SpeedBoost);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP2Spread > 0) {
        snprintf(debugText, sizeof(debugText), "Spread: %.1fs", debugP2Spread);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP2Invincible > 0) {
        snprintf(debugText, sizeof(debugText), "Invincible: %.1fs", debugP2Invincible);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP2SlowMo > 0) {
        snprintf(debugText, sizeof(debugText), "SlowMo: %.1fs", debugP2SlowMo);
        drawText(20, y, debugText);
        y += 16;
    }
    if (debugP2AutoTarget > 0) {
        snprintf(debugText, sizeof(debugText), "AutoTarget: %.1fs", debugP2AutoTarget);
        drawText(20, y, debugText);
        y += 16;
    }
    
    // If no power-ups active for P2, show "None" or "N/A" (if P2 not joined)
    if (y < 750 && debugP2RapidFire <= 0 && debugP2Shield <= 0 && debugP2MultiShot <= 0 &&
        debugP2SpeedBoost <= 0 && debugP2Spread <= 0 && debugP2Invincible <= 0 && 
        debugP2SlowMo <= 0 && debugP2AutoTarget <= 0) {
        if (p2Joined) {
            snprintf(debugText, sizeof(debugText), "None active");
        } else {
            snprintf(debugText, sizeof(debugText), "P2 not joined");
        }
        drawText(20, y, debugText);
    }
    y += 20;
    
    // === EXTENDED STATS ===
    snprintf(debugText, sizeof(debugText), "EXTENDED STATS");
    drawText(20, y, debugText);
    y += 18;
    
    // Game time
    int gameMins = static_cast<int>(debugGameTime) / 60;
    int gameSecs = static_cast<int>(debugGameTime) % 60;
    snprintf(debugText, sizeof(debugText), "Game Time: %dm %ds", gameMins, gameSecs);
    drawText(20, y, debugText);
    y += 16;
    
    // Score rate
    snprintf(debugText, sizeof(debugText), "Score Rate: %d pts/sec", debugScoreRate);
    drawText(20, y, debugText);
    y += 16;
    
    // Shots fired (approximation from bullet count)
    snprintf(debugText, sizeof(debugText), "Shots Fired: %d", debugShotsFired);
    drawText(20, y, debugText);
    y += 16;
    
    // Enemies destroyed
    snprintf(debugText, sizeof(debugText), "Enemies Killed: %d", debugEnemiesDestroyed);
    drawText(20, y, debugText);
    y += 16;
    
    // Power-ups collected
    snprintf(debugText, sizeof(debugText), "Powerups: %d", debugPowerupsCollected);
    drawText(20, y, debugText);
    y += 16;
    
    // Total secrets
    snprintf(debugText, sizeof(debugText), "Total Secrets: %d", debugSecretsCollectedTotal);
    drawText(20, y, debugText);
    y += 16;
    
    // Time in level
    int levelMins = static_cast<int>(debugTimeInLevel) / 60;
    int levelSecs = static_cast<int>(debugTimeInLevel) % 60;
    snprintf(debugText, sizeof(debugText), "Level Time: %dm %ds", levelMins, levelSecs);
    drawText(20, y, debugText);
    y += 20;
    
    // === PLAYER HEALTH ===
    snprintf(debugText, sizeof(debugText), "PLAYER HEALTH");
    drawText(20, y, debugText);
    y += 18;
    
    // P1 Health
    snprintf(debugText, sizeof(debugText), "P1: %.0f%%", debugP1Health);
    drawText(20, y, debugText);
    y += 16;
    
    // P1 Distance traveled
    if (debugP1Distance > 1000) {
        snprintf(debugText, sizeof(debugText), "P1 Dist: %.1f km", debugP1Distance / 1000.0f);
    } else {
        snprintf(debugText, sizeof(debugText), "P1 Dist: %.0f m", debugP1Distance);
    }
    drawText(20, y, debugText);
    y += 16;
    
    // P2 Health (if joined)
    if (p2Joined) {
        snprintf(debugText, sizeof(debugText), "P2: %.0f%%", debugP2Health);
        drawText(20, y, debugText);
        y += 16;
        
        if (debugP2Distance > 1000) {
            snprintf(debugText, sizeof(debugText), "P2 Dist: %.1f km", debugP2Distance / 1000.0f);
        } else {
            snprintf(debugText, sizeof(debugText), "P2 Dist: %.0f m", debugP2Distance);
        }
        drawText(20, y, debugText);
        y += 16;
    }
    y += 4;
    
    // === DEBRIS STATS ===
    snprintf(debugText, sizeof(debugText), "DEBRIS STATS");
    drawText(20, y, debugText);
    y += 18;
    snprintf(debugText, sizeof(debugText), "Spawned: %d", debugDebrisSpawned);
    drawText(20, y, debugText);
    y += 16;
    snprintf(debugText, sizeof(debugText), "Active: %d", entityCounts[0]);
    drawText(20, y, debugText);
    y += 20;
    
    // === INPUT DEBUG ===
    snprintf(debugText, sizeof(debugText), "INPUT STATE");
    drawText(20, y, debugText);
    y += 18;
    
    // Player 1 controls (WASD/Arrows)
    snprintf(debugText, sizeof(debugText), "P1: U=%d D=%d L=%d R=%d", 
        debugKeyUp, debugKeyDown, debugKeyLeft, debugKeyRight);
    drawText(20, y, debugText);
    y += 16;
    
    // Action keys
    snprintf(debugText, sizeof(debugText), "SPACE=%d P=%d Q=%d H=%d", 
        debugKeySpace, debugKeyP, debugKeyQ, debugKeyH);
    drawText(20, y, debugText);
    y += 20;
    
    // === MEMORY DEBUG ===
    snprintf(debugText, sizeof(debugText), "MEMORY DEBUG");
    drawText(20, y, debugText);
    y += 18;
    
    // Estimate memory from entity counts
    int estimatedMem = (entityCounts[0] * 64) + (entityCounts[1] * 32) +
        (entityCounts[2] * 48) + (entityCounts[4] * 24) + (entityCounts[3] * 256) + (entityCounts[5] * 32);
    debugMemoryUsed = estimatedMem + 1024; // Add base memory
    if (debugMemoryUsed > debugMemoryPeak) debugMemoryPeak = debugMemoryUsed;
    
    if (debugMemoryUsed < 1024) {
        snprintf(debugText, sizeof(debugText), "Current: %d bytes", debugMemoryUsed);
    } else {
        snprintf(debugText, sizeof(debugText), "Current: %.1f KB", debugMemoryUsed / 1024.0f);
    }
    drawText(20, y, debugText);
    y += 16;
    
    if (debugMemoryPeak < 1024) {
        snprintf(debugText, sizeof(debugText), "Peak: %d bytes", debugMemoryPeak);
    } else {
        snprintf(debugText, sizeof(debugText), "Peak: %.1f KB", debugMemoryPeak / 1024.0f);
    }
    drawText(20, y, debugText);
    y += 16;
    
    // Entities breakdown
    snprintf(debugText, sizeof(debugText), "Entities: %d total", 
        entityCounts[0] + entityCounts[1] + entityCounts[2] + entityCounts[3] + entityCounts[4] + entityCounts[5]);
    drawText(20, y, debugText);
    y += 20;
    
    // === COLLISION DEBUG ===
    snprintf(debugText, sizeof(debugText), "COLLISION DEBUG");
    drawText(20, y, debugText);
    y += 18;
    
    snprintf(debugText, sizeof(debugText), "Checks/frame: %d", collisionChecks);
    drawText(20, y, debugText);
    y += 16;
    
    // Estimate hits from entity overlap (simplified)
    int estHits = 0;
    if (entityCounts[0] > 0 && entityCounts[1] > 0) estHits += 1; // bullets hit debris
    if (entityCounts[0] > 0 && entityCounts[3] > 0) estHits += 1; // debris hit boss
    if (entityCounts[5] > 0) estHits += entityCounts[5] / 2; // boss bullets
    snprintf(debugText, sizeof(debugText), "Est. Hits: %d", estHits);
    drawText(20, y, debugText);
    y += 16;
    
    snprintf(debugText, sizeof(debugText), "Method: Circle-Circle");
    drawText(20, y, debugText);
    y += 16;
    
    // Performance summary
    snprintf(debugText, sizeof(debugText), "Optimization: Spatial");
    drawText(20, y, debugText);
}

void Renderer::drawVolumeHUD(int musicVol, int sfxVol) {
    // Volume HUD with translations
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    char buffer[16];
    
    setDrawColor();
    
    // Music volume - TRANSLATED
    snprintf(buffer, sizeof(buffer), "%s:%d", L(lang, TXT_MUSIC), musicVol);
    drawText(25, 48, buffer);
    
    // 1-BIT COMPLIANT: Volume bar using outline only
    SDL_Rect barBg = {80, 50, 65, 10};
    SDL_RenderDrawRect(renderer, &barBg);
    
    setDrawColor();
    // Draw filled portion as outline pattern instead of solid fill
    int fillWidth = static_cast<int>(63 * musicVol / 100.0);
    for (int i = 0; i < fillWidth; i += 3) {
        SDL_RenderDrawLine(renderer, 81 + i, 52, 81 + i, 57);
    }
    
    // SFX volume - TRANSLATED
    setDrawColor();
    snprintf(buffer, sizeof(buffer), "%s:%d", L(lang, TXT_SFX), sfxVol);
    drawText(25, 66, buffer);
    
    SDL_Rect sfxBarBg = {80, 68, 65, 10};
    SDL_RenderDrawRect(renderer, &sfxBarBg);
    
    setDrawColor();
    // Draw filled portion as outline pattern instead of solid fill
    int sfxFillWidth = static_cast<int>(63 * sfxVol / 100.0);
    for (int i = 0; i < sfxFillWidth; i += 3) {
        SDL_RenderDrawLine(renderer, 81 + i, 70, 81 + i, 75);
    }
}

void Renderer::drawHighScores(const int* scores) {
    char buffer[32];
    setDrawColor();
    drawText(512 - 70, 550, "HIGH SCORES:");
    
    for (int i = 0; i < 5; i++) {
        snprintf(buffer, sizeof(buffer), "%d. %06d", i + 1, scores[i]);
        drawText(512 - 60, 580 + i * 25, buffer);
    }
}

void Renderer::setLevelPreview(int level, int debrisTypes[3], bool hasBoss) {
    previewLevel = level;
    previewDebrisTypes[0] = debrisTypes[0];
    previewDebrisTypes[1] = debrisTypes[1];
    previewDebrisTypes[2] = debrisTypes[2];
    previewHasBoss = hasBoss;
}

void Renderer::drawLevelPreview(int level, const int* debrisTypes, bool hasBoss) {
    // Level preview with translations
    int lang = (currentLanguage >= 0 && currentLanguage < LANG_COUNT) ? currentLanguage : LANG_ENGLISH;
    
    float time = SDL_GetTicks() / 1000.0f;
    
    SDL_Rect visualArea = {0, 0, 1024, 512};
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderFillRect(renderer, &visualArea);
    
    SDL_Rect textPanel = {0, 512, 1024, 256};
    
    setDrawColor();
    SDL_RenderDrawLine(renderer, 0, 512, 1024, 512);
    SDL_RenderDrawLine(renderer, 0, 512, 0, 768);
    SDL_RenderDrawLine(renderer, 1023, 512, 1023, 768);
    
    SDL_Rect cornerTL = {20, 530, 30, 4};
    SDL_Rect cornerTR = {974, 530, 30, 4};
    SDL_Rect cornerBL = {20, 740, 30, 4};
    SDL_Rect cornerBR = {974, 740, 30, 4};
    SDL_RenderDrawRect(renderer, &cornerTL);
    SDL_RenderDrawRect(renderer, &cornerTR);
    SDL_RenderDrawRect(renderer, &cornerBL);
    SDL_RenderDrawRect(renderer, &cornerBR);
    
    setDrawColor();
    
    // Animated background elements
    for (int i = 0; i < 30; i++) {
        float bx = 100.0f + fmod(i * 73.0f + time * 20.0f, 824.0f);
        float by = 80.0f + fmod(i * 47.0f + time * 15.0f, 352.0f);
        if (i % 4 == 0) {
            SDL_RenderDrawPoint(renderer, static_cast<int>(bx), static_cast<int>(by));
        }
    }
    
    // Draw debris types - TRANSLATED labels
    for (int i = 0; i < 3; i++) {
        int dType = debrisTypes[i];
        int dx = 200 + i * 250;
        int dy = 250 + static_cast<int>(sin(time * 2.0f + i) * 20);
        
        setDrawColor();
        
        if (dType == 0) {
            SDL_Point rock[8];
            for (int j = 0; j < 8; j++) {
                float a = j * 3.14159f * 2.0f / 8.0f;
                int r = 25;
                rock[j].x = dx + static_cast<int>(cos(a) * r);
                rock[j].y = dy + static_cast<int>(sin(a) * r);
            }
            SDL_RenderDrawLines(renderer, rock, 8);
            SDL_RenderDrawLine(renderer, rock[7].x, rock[7].y, rock[0].x, rock[0].y);
        } else if (dType == 1) {
            SDL_Rect hull = {dx - 20, dy - 15, 40, 30};
            SDL_RenderDrawRect(renderer, &hull);
            SDL_Rect inner = {dx - 10, dy - 8, 20, 16};
            SDL_RenderDrawRect(renderer, &inner);
        } else if (dType == 2) {
            SDL_Rect tech = {dx - 18, dy - 18, 36, 36};
            SDL_RenderDrawRect(renderer, &tech);
            SDL_RenderDrawLine(renderer, dx - 18, dy, dx + 18, dy);
            SDL_RenderDrawLine(renderer, dx, dy - 18, dx, dy + 18);
            SDL_RenderDrawPoint(renderer, dx, dy);
        } else {
            SDL_Rect panel = {dx - 22, dy - 12, 44, 24};
            SDL_RenderDrawRect(renderer, &panel);
            SDL_Rect pInner = {dx - 12, dy - 6, 24, 12};
            SDL_RenderDrawRect(renderer, &pInner);
        }
        
        // Label for debris type - TRANSLATED
        setDrawColor();
        if (dType == 0) drawText(dx - calculateDynamicTextWidth(L(lang, TXT_ROCK))/2 + 20, dy + 40, L(lang, TXT_ROCK));
        else if (dType == 1) drawText(dx - calculateDynamicTextWidth(L(lang, TXT_HULL))/2 + 20, dy + 40, L(lang, TXT_HULL));
        else if (dType == 2) drawText(dx - calculateDynamicTextWidth(L(lang, TXT_TECH))/2 + 20, dy + 40, L(lang, TXT_TECH));
        else drawText(dx - calculateDynamicTextWidth(L(lang, TXT_PANEL))/2 + 20, dy + 40, L(lang, TXT_PANEL));
    }
    
    // Draw boss indicator - TRANSLATED
    if (hasBoss) {
        setDrawColor();
        int bx = 512;
        int by = 120 + static_cast<int>(sin(time * 1.5f) * 10);
        
        SDL_Point boss[12];
        for (int j = 0; j < 12; j++) {
            float a = j * 3.14159f * 2.0f / 12.0f + time * 0.5f;
            int r = 35;
            boss[j].x = bx + static_cast<int>(cos(a) * r);
            boss[j].y = by + static_cast<int>(sin(a) * r);
        }
        SDL_RenderDrawLines(renderer, boss, 12);
        SDL_RenderDrawLine(renderer, boss[11].x, boss[11].y, boss[0].x, boss[0].y);
        
        SDL_Rect inner = {bx - 15, by - 15, 30, 30};
        SDL_RenderDrawRect(renderer, &inner);
        
        setDrawColor();
        drawText(bx - calculateDynamicTextWidth(L(lang, TXT_WARNING))/2 + 20, by + 50, L(lang, TXT_WARNING));
        drawText(bx - calculateDynamicTextWidth(L(lang, TXT_BOSS))/2 + 20, by + 65, L(lang, TXT_BOSS));
    }
    
    // Level number - TRANSLATED
    setDrawColor();
    char lvlBuf[32];
    snprintf(lvlBuf, sizeof(lvlBuf), "%s %d", L(lang, TXT_LEVEL), level);
    drawText(40, 40, lvlBuf);
    
    // Zone description - TRANSLATED
    setDrawColor();
    const char* zoneText;
    if (level <= 3) zoneText = L(lang, TXT_ZONE_OUTER_RING);
    else if (level <= 6) zoneText = L(lang, TXT_ZONE_MID_DECKS);
    else if (level <= 9) zoneText = L(lang, TXT_ZONE_LOWER_DECKS);
    else if (level <= 12) zoneText = L(lang, TXT_ZONE_CORE_ACCESS);
    else if (level <= 15) zoneText = L(lang, TXT_ZONE_CENTRAL_CORE);
    else zoneText = L(lang, TXT_ZONE_DATA_ARCHIVE);
    drawText(40, 65, zoneText);
    
    // Level preview title - TRANSLATED
    setDrawColor();
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_LEVEL_PREVIEW))/2 + 20, 560, L(lang, TXT_LEVEL_PREVIEW));
    
    setDrawColor();
    // Debris info - TRANSLATED
    char info[64];
    snprintf(info, sizeof(info), "%s: %d %s", L(lang, TXT_DEBRIS), 3, L(lang, TXT_TYPES));
    drawText(512 - calculateDynamicTextWidth(info)/2 + 20, 600, info);
    
    if (hasBoss) {
        setDrawColor();
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_BOSS_YES))/2 + 20, 625, L(lang, TXT_BOSS_YES));
    } else {
        setDrawColor();
        drawText(512 - calculateDynamicTextWidth(L(lang, TXT_BOSS_NO))/2 + 20, 625, L(lang, TXT_BOSS_NO));
    }
    
    // Continue prompt - TRANSLATED
    if (static_cast<int>(time * 5) % 2 == 0) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    } else {
        setDrawColor();
    }
    drawText(512 - calculateDynamicTextWidth(L(lang, TXT_PRESS_SPACE))/2 + 20, 680, L(lang, TXT_PRESS_SPACE));
    
    setDrawColor();
}

// drawWireframe removed - not used

void Renderer::initFonts() {
    // Load bundled Unifont for multilingual support (including Japanese, Chinese, Korean, Arabic, Hindi, Russian)
    // Font is bundled in game directory for portability
    fontSmall = TTF_OpenFont("./unifont.otf", 12);
    fontMedium = TTF_OpenFont("./unifont.otf", 16);
    fontLarge = TTF_OpenFont("./unifont.otf", 24);
    
    if (!fontSmall) printf("Warning: Failed to load small font: %s\n", TTF_GetError());
    if (!fontMedium) printf("Warning: Failed to load medium font: %s\n", TTF_GetError());
    if (!fontLarge) printf("Warning: Failed to load large font: %s\n", TTF_GetError());
}

void Renderer::cleanupFonts() {
    if (fontSmall) { TTF_CloseFont(fontSmall); fontSmall = nullptr; }
    if (fontMedium) { TTF_CloseFont(fontMedium); fontMedium = nullptr; }
    if (fontLarge) { TTF_CloseFont(fontLarge); fontLarge = nullptr; }
}

// UTF-8 safe text rendering using SDL_ttf with Unifont
// This properly handles multi-byte characters (Japanese, Chinese, Korean, Arabic, Hindi, Russian)
// Uses current 1-bit palette color for theme compliance
void Renderer::drawText(int x, int y, const char* text) {
    if (!text || !fontMedium) return;
    
    // Get current palette color for 1-bit theme compliance
    Uint8 r, g, b, a;
    SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
    SDL_Color fgColor = {r, g, b, 255};  // Use current palette color
    SDL_Color bgColor = {0, 0, 0, 0};   // Transparent background
    
    SDL_Surface* textSurface = TTF_RenderUTF8_Blended(fontMedium, text, fgColor);
    if (!textSurface) return;
    
    // Convert surface to texture for rendering
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    if (!textTexture) {
        SDL_FreeSurface(textSurface);
        return;
    }
    
    // Calculate text dimensions for proper centering
    int textW = textSurface->w;
    int textH = textSurface->h;
    
    // Create destination rect
    SDL_Rect dstRect = {x, y, textW, textH};
    
    // Render the text texture
    SDL_RenderCopy(renderer, textTexture, nullptr, &dstRect);
    
    // Cleanup
    SDL_DestroyTexture(textTexture);
    SDL_FreeSurface(textSurface);
}

void Renderer::drawTextInverted(int x, int y, const char* text) {
    // For inverted text (dark on light) - use black text
    if (!text || !fontMedium) return;
    
    SDL_Color fgColor = {0, 0, 0, 255};  // Black text for inverted
    
    SDL_Surface* textSurface = TTF_RenderUTF8_Blended(fontMedium, text, fgColor);
    if (!textSurface) return;
    
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    if (!textTexture) {
        SDL_FreeSurface(textSurface);
        return;
    }
    
    SDL_Rect dstRect = {x, y, textSurface->w, textSurface->h};
    SDL_RenderCopy(renderer, textTexture, nullptr, &dstRect);
    
    SDL_DestroyTexture(textTexture);
    SDL_FreeSurface(textSurface);
}
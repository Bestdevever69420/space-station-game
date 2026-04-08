#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include <vector>
#include "entities.hpp"

class Game;

enum GameState {
    STATE_BOOT,        // New boot sequence state
    STATE_LANGUAGE,    // Language select screen
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,      // Pause menu
    STATE_CONTROLS,     // Controls display screen
    STATE_GAMEOVER,
    STATE_VICTORY,
    STATE_CUTSCENE,
    STATE_LEVEL_PREVIEW,
    STATE_DEV_MENU,     // Dev/Debug menu (hidden)
    STATE_OMEGA_MENU    // Omega warning menu (dangerous features like co-op)
};

// Color palette system for 1-bit style with different color pairs
enum ColorPalette {
    PALETTE_WHITE_BLACK,    // Classic white on black
    PALETTE_ORANGE_BLACK,   // Warning/danger - orange on black
    PALETTE_GREEN_BLACK,    // Success/terminal - green on black  
    PALETTE_RED_BLACK,      // Danger/alert - red on black
    PALETTE_CYAN_BLACK,     // Sci-fi/tech - cyan on black
    PALETTE_PURPLE_BLACK    // Mystery/odd - purple on black
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool init(SDL_Window* window);
    void clear();
    void present();
    void cleanup();

    void render(GameState state,
                const Player& player, 
                const Player& player2,
                const int* highScoresSP = nullptr,
                const int* highScoresCoOp = nullptr,
                bool showCoOpScores = false,
                const std::vector<Bullet>& bullets = {},
                const std::vector<PowerUp>& powerUps = {},
                const std::vector<Debris>& debris = {},
                const std::vector<Secret>& secrets = {},
                const std::vector<Particle>& particles = {},
                const std::vector<Boss>& bosses = {},
                const std::vector<BossBullet>& bossBullets = {},
                int score = 0, int lives = 3, int level = 1, int secretsFound = 0, int totalSecrets = 0,
                const std::string& currentLog = "", int musicVol = 100, int sfxVol = 100,
                float deltaTime = 0.016f, int langSelect = 0, int menuSelect = 0,
                bool inOptions = false, int optionsSelect = 0, int controlScheme = 1,
                int difficulty = 1, int musicVolume = 50, int sfxVolume = 50,
                bool postFxEnabled = true, int pauseSelect = 0,
                float p1RapidFire = 0, float p1Shield = 0, int p1MultiShot = 0, float p1SpeedBoost = 0,
                float p1Spread = 0, float p1Invincible = 0, float p1SlowMo = 0, float p1AutoTarget = 0,
                float p2RapidFire = 0, float p2Shield = 0, int p2MultiShot = 0, float p2SpeedBoost = 0,
                float p2Spread = 0, float p2Invincible = 0, float p2SlowMo = 0, float p2AutoTarget = 0,
                bool p2Joined = false, int p1Score = 0, int p1Lives = 3, int p2Score = 0, int p2Lives = 3,
                int devMenuSelection = 0, int omegaMenuSelection = 0, bool coOpEnabled = false,
                bool debugInfo = false, bool hitboxes = false,
                bool showVelocity = false, bool showPerformance = false,
                bool showMemory = false, bool showEntityPhysics = false,
                bool showUpdateRender = false, bool showNetworkStats = false,
                bool showAudioDebug = false, bool showCollisionDebug = false,
                float renderTime = 0.0f);
    
    void setScreenShake(float intensity, float duration);
    void updateScreenShake(float deltaTime);
    void setFlash(float intensity, float duration);
    void updateFlash(float deltaTime);
    void setUpdateTime(float time) { updateTime = time; }
    void setSoundEffectsPlaying(int count) { soundEffectsPlaying = count; }
    void setCollisionChecks(int count) { collisionChecks = count; }
    void setMemoryStats(int used, int peak) { debugMemoryUsed = used; if (used > debugMemoryPeak) debugMemoryPeak = used; }
    void setInputState(bool up, bool down, bool left, bool right, bool space, bool p, bool q, bool h) {
        debugKeyUp = up; debugKeyDown = down; debugKeyLeft = left; debugKeyRight = right;
        debugKeySpace = space; debugKeyP = p; debugKeyQ = q; debugKeyH = h;
    }
    void setCollisionStats(int checks, int hits) { debugCollisionsPerFrame = checks; debugCollisionHits = hits; }
    void drawPauseMenu(float time = 0.0f, int selectedItem = 0);
    void drawVolumeHUD(int musicVol, int sfxVol);
    void drawHighScores(const int* scores);
    void drawDebugInfo(int entityCounts[6], float fps, const Player& player, const Player& player2, bool p2Joined, const std::vector<Debris>& debris, float deltaTime, int musicVol, int sfxVol);
    
    // Color palette control
    void setColorPalette(ColorPalette palette) { currentPalette = palette; }
    ColorPalette getColorPalette() const { return currentPalette; }
    
    // Cutscene transition effects
    void setCutscenePhase(float phase) { cutscenePhase = phase; } // 0.0 to 1.0
    float getCutscenePhase() const { return cutscenePhase; }
    void setCutsceneBgStyle(int style) { bgStyle = style; }
    
    // Level preview for transitions
    void setLevelPreview(int level, int debrisTypes[3], bool hasBoss);
    void drawLevelPreview(int level, const int* debrisTypes, bool hasBoss);
    
    // Post-processing toggle
    void setPostProcessing(bool enabled) { postProcessingEnabled = enabled; }
    bool isPostProcessingEnabled() const { return postProcessingEnabled; }
    
    void setFullscreen(bool enabled) { fullscreenEnabled = enabled; }
    bool isFullscreenEnabled() const { return fullscreenEnabled; }
    
    void setPaletteCycle(bool enabled) { paletteCycleEnabled = enabled; }
    bool isPaletteCycleEnabled() const { return paletteCycleEnabled; }
    
    void setScanlines(bool enabled) { scanlinesEnabled = enabled; }
    bool isScanlinesEnabled() const { return scanlinesEnabled; }
    
    void setVignette(bool enabled) { vignetteEnabled = enabled; }
    bool isVignetteEnabled() const { return vignetteEnabled; }
    
    void setHardcoreMode(bool enabled) { hardcoreModeEnabled = enabled; }
    bool isHardcoreModeEnabled() const { return hardcoreModeEnabled; }
    void setInfiniteBosses(bool enabled) { infiniteBossesEnabled = enabled; }
    bool isInfiniteBossesEnabled() const { return infiniteBossesEnabled; }
    void setChaosMode(bool enabled) { chaosModeEnabled = enabled; }
    bool isChaosModeEnabled() const { return chaosModeEnabled; }
    
    // Cutscene mode - disables post-processing for clean text
    void setCutsceneMode(bool enabled) { 
        if (enabled) {
            // Entering cutscene - store current state and disable FX
            previousPostProcessingState = postProcessingEnabled;
            postProcessingEnabled = false;
            cutsceneMode = true;
            fadeProgress = 0.0f; // Start fade in
            fadeDirection = 1;   // Fading in
        } else {
            // Exiting cutscene - restore user's previous FX setting
            postProcessingEnabled = previousPostProcessingState;
            cutsceneMode = false;
            fadeProgress = 1.0f; // Start fade out
            fadeDirection = -1;  // Fading out
        }
    }
    bool isInCutsceneMode() const { return cutsceneMode; }
    
    // Cutscene character for visual area
    void setCutsceneCharacter(int charType) { cutsceneCharacter = charType; }
    int getCutsceneCharacter() const { return cutsceneCharacter; }
    void resetSubtitleTyping() { subtitleOffset = 0.0f; subtitleVisibleChars = 0; lastTypingCharCount = 0; }
    void updateCutsceneEffects(float deltaTime);
    
    // Check if new character was typed (for sound effect) - returns true once per new char
    bool checkAndResetTypingSound();
    
    // Check if typing is currently in progress
    bool isTypingInProgress(int totalChars) const {
        return subtitleVisibleChars < totalChars;
    }
    
    // Cutscene particles
    void updateCutsceneParticles(float deltaTime);
    void drawCutsceneParticles(float time);
    
    // Dramatic cutscene effects - screen shake and particles
    void triggerCutsceneShake(float intensity, float duration);
    bool isCutsceneShaking() const { return cutsceneShakeDuration > 0; }
    void updateCutsceneShake(float deltaTime);
    
    // Level preview state
    int previewLevel;
    int previewDebrisTypes[3];
    bool previewHasBoss;
    
    // Boot sequence timer
    float bootTimer;
    void resetBootTimer() { bootTimer = 0.0f; }
    float getBootTimer() const { return bootTimer; }
    
    // Language selection with dynamic text sizing
    static const int TOTAL_LANGUAGES = 12;
    
    // Store current language for all draw functions to access
    int currentLanguage;
    
    // Dynamic text box sizing functions - calculates size based on actual text content
    // This handles languages with variable-width characters (Arabic, etc.)
    int calculateDynamicTextWidth(const std::string& text);
    int calculateDynamicTextHeight(const std::string& text, int maxWidth);
    
    void drawLanguageSelect(float time, int selectedLang);

private:
    SDL_Renderer* renderer;
    float shakeIntensity;
    float shakeDuration;
    float shakeTime;
    float flashIntensity;  // For P2 join/respawn flash effect
    float flashDuration;
    float flashTime;
    
    // Color palette system
    ColorPalette currentPalette;
    void setDrawColor();
    // REMOVED: setSecondaryColor() - TRUE 1-BIT: only PRIMARY + BLACK
    
    // Cutscene effects
    float cutscenePhase;
    int bgStyle;
    bool postProcessingEnabled;
    bool screenShakeEnabled;
    bool screenFlashEnabled;
    bool particlesEnabled;
    bool motionBlurEnabled;
    bool fullscreenEnabled;
    bool hardcoreModeEnabled;
    bool infiniteBossesEnabled;
    bool chaosModeEnabled;
    bool paletteCycleEnabled;
    bool scanlinesEnabled;
    bool vignetteEnabled;
    bool cutsceneMode;
    bool previousPostProcessingState;
    
    // Menu selections for new menu scenes
    int devMenuSelection;
    int omegaMenuSelection;
    bool coOpEnabled;
    bool showDebugInfo;
    bool showHitboxes;
    bool showVelocity;
    bool showPerformance;
    bool showMemory;
    bool showEntityPhysics;
    bool showUpdateRender;
    bool showNetworkStats;
    bool showAudioDebug;
    bool showCollisionDebug;
    
    // Debug counters
    int collisionChecks;
    int soundEffectsPlaying;
    
    // Performance tracking
    float lastRenderTime;
    float frameTime;
    float updateTime;
    
    // FPS history for graph (last 60 frames)
    static const int FPS_HISTORY_SIZE = 60;
    float fpsHistory[FPS_HISTORY_SIZE];
    int fpsHistoryIndex;
    
    // Current level for debug display
    int currentDebugLevel;
    int currentDebugSecretsFound;
    int currentDebugTotalSecrets;
    int currentDebugDifficulty;
    
    // Power-up stats for debug display
    float debugP1RapidFire;
    float debugP1Shield;
    int debugP1MultiShot;
    float debugP1SpeedBoost;
    float debugP1Spread;
    float debugP1Invincible;
    float debugP1SlowMo;
    float debugP1AutoTarget;
    float debugP2RapidFire;
    float debugP2Shield;
    int debugP2MultiShot;
    float debugP2SpeedBoost;
    float debugP2Spread;
    float debugP2Invincible;
    float debugP2SlowMo;
    float debugP2AutoTarget;
    
    // Extended debug stats
    float debugGameTime;       // Total game time in seconds
    int debugScoreRate;        // Points per second (calculated)
    int debugShotsFired;       // Total bullets fired
    int debugEnemiesDestroyed; // Total enemies killed
    int debugPowerupsCollected; // Total power-ups collected
    float debugP1Health;       // Player 1 health percentage
    float debugP2Health;       // Player 2 health percentage
    int debugDebrisSpawned;    // Total debris spawned this level
    int debugDebrisDestroyed;  // Total debris destroyed this level
    float debugP1Distance;     // Player 1 total distance traveled
    float debugP2Distance;     // Player 2 total distance traveled
    int debugSecretsCollectedTotal; // Total secrets collected all levels
    int debugTimeInLevel;      // Time spent in current level
    int optionsScrollOffset;    // Scroll offset for options menu
    int devMenuScrollOffset;    // Scroll offset for dev menu
    int omegaMenuScrollOffset;  // Scroll offset for omega menu
    int languageScrollOffset;   // Scroll offset for language menu
    
    // Memory debug stats
    int debugMemoryUsed;       // Estimated memory usage in bytes
    int debugMemoryPeak;       // Peak memory usage
    int debugCollisionsPerFrame; // Collision checks this frame
    int debugCollisionHits;    // Actual collision hits this frame
    
    // Input debug stats
    bool debugKeyUp;           // W/Up arrow pressed
    bool debugKeyDown;         // S/Down arrow pressed
    bool debugKeyLeft;         // A/Left arrow pressed
    bool debugKeyRight;        // D/Right arrow pressed
    bool debugKeySpace;        // Space pressed
    bool debugKeyP;            // P pressed
    bool debugKeyQ;            // Q pressed
    bool debugKeyH;            // H pressed (dev menu)
    
    // Fade transition effects
    float fadeProgress;
    int fadeDirection;
    
    // Cutscene character/speaker
    int cutsceneCharacter;
    float subtitleOffset; // For typing effect
    int subtitleVisibleChars;
    int lastTypingCharCount; // Track for typing sound
    
    // Cutscene particles
    struct CutsceneParticle {
        float x, y, vx, vy, lifetime, maxLifetime;
    };
    std::vector<CutsceneParticle> cutsceneParticles;
    
    // Dramatic cutscene effects
    float cutsceneShakeIntensity;
    float cutsceneShakeDuration;
    float cutsceneShakeTime;
    
    // Extra cutscene character types (5-9)
    void drawExtraCutsceneCharacters(float time);
    
    // Post-processing
    void applyPostProcessing();
    void drawScanlines();
    void drawVignette();
    void drawCRTCurvature();
    
    void drawBackground(float time);
    void drawBackgroundStyle1(float time); // Space/stars
    void drawBackgroundStyle2(float time); // Station interior
    void drawBackgroundStyle3(float time); // Danger/alert
    void drawBackgroundStyle4(float time); // Victory/success
    void drawBootSequence(float time);
    void drawMenu(float time, int selectedItem, const int* highScoresSP = nullptr, const int* highScoresCoOp = nullptr, bool showCoOp = false);
    void drawOptionsMenu(float time, int selectedItem, int controlScheme, int difficulty, int musicVol, int sfxVol, bool postFxEnabled, bool screenShake, bool screenFlash, bool particles, bool motionBlur);
    void drawControlsScreen(float time);
    void drawDevMenu(float time, int selection);
    void drawOmegaMenu(float time, int selection, bool coOpEnabled, bool hardcoreEnabled, bool infiniteBosses, bool chaosMode);
    void drawGameOver(int score, bool victory, int p1Lives = 3, int p2Lives = 0, bool p2Joined = false, int p1Score = 0, int p2Score = 0);
    void drawLog(const std::string& text);
    void drawCutscene(const std::string& text);
    void drawCutsceneCharacter(float time);
    void drawCutsceneBgEffects(float time);
    // drawWireframe removed - not used
    void drawPlayer(const Player& player);
    void drawBullet(const Bullet& bullet);
    void drawDebris(const Debris& debris);
    void drawSecret(const Secret& secret);
    void drawPowerUp(const PowerUp& powerUp);
    void drawParticle(const Particle& particle);
    void drawBoss(const Boss& boss);
    void drawBossBullet(const BossBullet& bb);
    void drawUI(int score, int lives, int level, int secretsFound, int totalSecrets,
                float p1RapidFire = 0, float p1Shield = 0, int p1MultiShot = 0, float p1SpeedBoost = 0,
                float p1Spread = 0, float p1Invincible = 0, float p1SlowMo = 0, float p1AutoTarget = 0,
                float p2RapidFire = 0, float p2Shield = 0, int p2MultiShot = 0, float p2SpeedBoost = 0,
                float p2Spread = 0, float p2Invincible = 0, float p2SlowMo = 0, float p2AutoTarget = 0,
                bool p2Joined = false, int p1Score = 0, int p1Lives = 3, int p2Score = 0, int p2Lives = 3);
    // Text rendering with Unifont for multilingual support
    TTF_Font* fontSmall;   // Small font (12pt) for UI elements
    TTF_Font* fontMedium;  // Medium font (16pt) for menus
    TTF_Font* fontLarge;   // Large font (24pt) for titles
    
    void initFonts();      // Load Unifont fonts
    void cleanupFonts();   // Free font resources
    void drawText(int x, int y, const char* text);
    void drawTextInverted(int x, int y, const char* text);
};

#endif
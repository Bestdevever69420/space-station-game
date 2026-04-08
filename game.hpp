#ifndef GAME_HPP
#define GAME_HPP

#include <SDL2/SDL.h>
#include <vector>
#include <memory>
#include <string>
#include "entities.hpp"
#include "renderer.hpp"
#include "audio.hpp"

class Game {
public:
    Game();
    ~Game();

    bool init();
    void run();
    void cleanup();

private:
    void update(float deltaTime);
    void handleInput();
    void spawnDebris();
    void spawnSecret();
    void spawnBoss();
    void spawnPowerUp(float x, float y, int owner = 0);
    void checkCollisions();
    void startGame();
    void showLog(const char* text, float duration);

    SDL_Window* window;
    Renderer renderer;
    Audio audio;
    Player player;
    Player player2;  // Co-op: Player 2
    bool coOpEnabled;
    bool player2Joined;  // Has P2 pressed start to join?
    std::vector<Bullet> bullets;
    std::vector<PowerUp> powerUps;
    std::vector<Debris> debris;
    std::vector<Secret> secrets;
    std::vector<Particle> particles;
    std::vector<Boss> bosses;
    std::vector<BossBullet> bossBullets;
    bool bossActive;

    bool running;
    GameState state;
    float debrisSpawnTimer;
    int score;
    int lives;
    int level;
    float invulnerabilityTimer;
    int secretsFound;
    int totalSecrets;
    int totalSecretsCollected;
    float logTimer;
    std::string currentLog;
    int logsShown;
    GameState lastState;
    
    // Pause and high scores
    bool paused;
    int highScores[5];        // Single player high scores
    int highScoresCoOp[5];    // Co-op high scores
    int highScoresCoOpP1[5];  // P1 scores in co-op
    int highScoresCoOpP2[5];  // P2 scores in co-op
    bool showCoOpHighScores;  // Toggle for menu display
    void loadHighScores();
    void saveHighScores();
    void addHighScore(int score);
    
    // Co-op input handling
    void handleCoOpInput();
    
    // Language selection - now with navigation support
    static const int TOTAL_LANGUAGES = 12;
    int selectedLanguage; // 0-11 for different languages
    int menuSelection; // For up/down menu navigation
    
    // Game settings for replayability
    int controlScheme; // 0 = classic (thrust), 1 = shoot-to-move
    int difficulty; // 0 = easy, 1 = normal, 2 = hard
    bool postProcessingEnabled;
    bool screenShakeEnabled;
    bool screenFlashEnabled;
    bool particlesEnabled;
    bool motionBlurEnabled;
    bool fullscreenEnabled;
    bool hardcoreModeEnabled;
    bool infiniteBossesEnabled;
    bool chaosModeEnabled;
    int musicVolume;
    int sfxVolume;
    
    // Options menu state
    int optionsSelection; // Which option is currently selected
    int optionsValueSelection; // For adjusting values (volume, difficulty, etc.)
    bool inOptionsMenu; // Are we in the options submenu?
    
    // Dev menu selection
    int devMenuSelection;
    
    // Omega menu selection
    int omegaMenuSelection;
    
    // Dev mode flags
    bool godMode;
    bool infiniteLives;
    bool maxPowerups;
    bool levelSkip;
    bool scoreBoost;
    bool instantWin;
    bool devSpawnBoss;
    bool devSpawnPowerups;
    bool devClearDebris;
    bool alwaysSlowMo;
    bool addTime;
    bool changeDifficulty;
    bool superSpeed;
    bool superDamage;
    bool teleport;
    bool autoCollect;
    bool superShield;
    bool killAllEnemies;
    bool saveGame;
    bool loadGame;
    bool showDebugInfo;
    bool gravityMode;
    bool bulletRain;
    bool superDebris;
    bool freezeEnemies;
    bool spawnAtPlayer;
    bool infiniteAmmo;
    bool showHitboxes;
    float timeScaleDev;
    bool noClip;
    bool showVelocity;
    bool showPerformance;
    bool showMemory;
    bool showEntityPhysics;
    bool showUpdateRender;
    bool showNetworkStats;
    bool showAudioDebug;
    bool showCollisionDebug;
    // Additional dev options
    bool devTriggerLevelAdvance;
    bool devSpawnSpecificPowerup;
    bool devMuteMusic;
    bool devMuteSfx;
    bool devCyclePalette;
    bool devShowFrameTime;
    bool devResetOmegaModes;
    bool devDumpState;
    bool devToggleScanlines;
    bool devToggleVignette;
    bool devForceBossSpawn;
    bool devTriggerCutscene;
    bool devRandomizeDebris;
    bool devHealPlayer;
    bool devMaxScore;
    bool devRevealSecrets;
    bool devToggleVsync;
    bool devShowEntityCount;
    bool devInstantKill;
    bool devDoubleScore;
    bool devSpawnSecret;
    bool devClearPowerups;
    bool devExplodeAll;
    bool devSlowMotion;
    bool devFastForward;
    bool devTeleportRandom;
    bool devGodModeP2;
    bool devUnlockAllLevels;
    bool devKillPlayer;
    bool devRespawnDebris;
    bool devMaxPowerups;
    bool devInvulnerable;
    
    // Pause menu state
    int pauseSelection; // Which pause menu item is selected
    bool wasPaused; // Track previous paused state for state management
    bool optionsFromPause; // Track if we went to options from pause menu
    
    // Game over/victory state
    Uint32 gameOverStartTime; // Timestamp when game over/victory started
    void setLanguage(int lang) { selectedLanguage = lang; }
    int getLanguage() const { return selectedLanguage; }
    
    // Cutscene support
    bool inCutscene;
    float cutsceneTimer;
    float cutsceneDuration;
    std::vector<std::string> cutsceneLines;
    int currentCutsceneLine;
    int cutsceneCharacter; // Track current speaker type for audio
    void startCutscene(const char* lines[], int lineCount, float durationPerLine);
    void updateCutscene(float deltaTime);
    bool isTypingInProgress() const; // Check if typing effect is still showing
    
    // Level preview and story cutscenes
    void showStoryCutsceneForLevel();
    void proceedFromLevelPreview();
};

#endif
#include "game.hpp"
#include "localization.h"
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>

Game::Game() 
    : window(nullptr)
    , running(false)
    , state(STATE_BOOT)
    , selectedLanguage(0)
    , menuSelection(0)
    , coOpEnabled(false)  // Co-op disabled - single player only
    , player2Joined(false)
    , debrisSpawnTimer(0.0f)
    , score(0)
    , lives(3)
    , level(1)
    , invulnerabilityTimer(0.0f)
    , secretsFound(0)
    , totalSecrets(0)
    , totalSecretsCollected(0)
    , logTimer(0.0f)
    , logsShown(0)
    , lastState(STATE_MENU)
    , paused(false)
    , inCutscene(false)
    , cutsceneTimer(0.0f)
    , cutsceneDuration(4.0f)
    , currentCutsceneLine(0)
    , cutsceneCharacter(0)
    , controlScheme(1) // Default to shoot-to-move
    , difficulty(1) // Normal difficulty
    , postProcessingEnabled(true)
    , screenShakeEnabled(true)
    , screenFlashEnabled(true)
    , particlesEnabled(true)
    , motionBlurEnabled(false)
    , fullscreenEnabled(false)
    , hardcoreModeEnabled(false)
    , infiniteBossesEnabled(false)
    , chaosModeEnabled(false)
    , musicVolume(50)
    , sfxVolume(50)
    , optionsSelection(0)
    , optionsValueSelection(0)
    , inOptionsMenu(false)
    , devMenuSelection(0)
    , omegaMenuSelection(0)
    , godMode(false)
    , infiniteLives(false)
    , maxPowerups(false)
    , levelSkip(false)
    , scoreBoost(false)
    , instantWin(false)
    , devSpawnBoss(false)
    , devSpawnPowerups(false)
    , devClearDebris(false)
    , alwaysSlowMo(false)
    , addTime(false)
    , changeDifficulty(false)
    , superSpeed(false)
    , superDamage(false)
    , teleport(false)
    , autoCollect(false)
    , superShield(false)
    , killAllEnemies(false)
    , saveGame(false)
    , loadGame(false)
    , showDebugInfo(false)
    , gravityMode(false)
    , bulletRain(false)
    , superDebris(false)
    , freezeEnemies(false)
    , spawnAtPlayer(false)
    , infiniteAmmo(false)
    , showHitboxes(false)
    , timeScaleDev(1.0f)
    , noClip(false)
    , showVelocity(false)
    , showPerformance(false)
    , showMemory(false)
    , showEntityPhysics(false)
    , showUpdateRender(false)
    , showNetworkStats(false)
    , showAudioDebug(false)
    , showCollisionDebug(false)
    , devTriggerLevelAdvance(false)
    , devSpawnSpecificPowerup(false)
    , devMuteMusic(false)
    , devMuteSfx(false)
    , devCyclePalette(false)
    , devShowFrameTime(false)
    , devResetOmegaModes(false)
    , devDumpState(false)
    , devToggleScanlines(false)
    , devToggleVignette(false)
    , devForceBossSpawn(false)
    , devTriggerCutscene(false)
    , devRandomizeDebris(false)
    , devHealPlayer(false)
    , devMaxScore(false)
    , devRevealSecrets(false)
    , devToggleVsync(false)
    , devShowEntityCount(false)
    , devInstantKill(false)
    , devDoubleScore(false)
    , devSpawnSecret(false)
    , devClearPowerups(false)
    , devExplodeAll(false)
    , devSlowMotion(false)
    , devFastForward(false)
    , devTeleportRandom(false)
    , devGodModeP2(false)
    , devUnlockAllLevels(false)
    , devKillPlayer(false)
    , devRespawnDebris(false)
    , devMaxPowerups(false)
    , devInvulnerable(false)
    , pauseSelection(0)
    , wasPaused(false)
    , optionsFromPause(false)
    , gameOverStartTime(0) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    for (int i = 0; i < 5; i++) {
        highScores[i] = 0;
        highScoresCoOp[i] = 0;
        highScoresCoOpP1[i] = 0;
        highScoresCoOpP2[i] = 0;
    }
    showCoOpHighScores = false; // Start with single player scores
    loadHighScores();
}

Game::~Game() {
    cleanup();
}

bool Game::init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL init failed: " << SDL_GetError() << std::endl;
        return false;
    }

    window = SDL_CreateWindow("WHAT'S HIDING IN THERE - Station Debris", 
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1024, 768, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }

    if (!renderer.init(window)) {
        std::cerr << "Renderer init failed" << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }

    if (!audio.init()) {
        std::cerr << "Audio init failed - continuing without sound" << std::endl;
    } else {
        audio.playMusic();
    }

    player.reset(512, 384);
    player2.reset(256, 384);  // Player 2 starts at different position
    player2.useRecoil = (controlScheme == 1);
    player.alive = true;
    player2.alive = true;
    player2.invulnerable = false;
    bullets.clear();
    powerUps.clear();
    debris.clear();
    secrets.clear();
    particles.clear();
    bosses.clear();
    bossActive = false;
    secretsFound = 0;
    totalSecrets = 3;
    player2Joined = false;

    for (int i = 0; i < 7; i++) {
        spawnDebris();
    }
    for (int i = 0; i < 3; i++) {
        spawnSecret();
    }

    running = true;
    state = STATE_BOOT; // Start with boot sequence
    return true;
}

void Game::run() {
    const float TARGET_FPS = 60.0f;
    const float FRAME_TIME = 1.0f / TARGET_FPS;
    Uint32 lastTime = SDL_GetTicks();

    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

        if (deltaTime > 0.1f) deltaTime = 0.1f;

        handleInput();
        Uint32 updateStart = SDL_GetTicks();
        update(deltaTime);
        float updateTime = (SDL_GetTicks() - updateStart) / 1000.0f;
        renderer.setUpdateTime(updateTime);
        // Update input debug state
        const Uint8* keyState = SDL_GetKeyboardState(nullptr);
        renderer.setInputState(
            keyState[SDL_SCANCODE_UP] || keyState[SDL_SCANCODE_W],
            keyState[SDL_SCANCODE_DOWN] || keyState[SDL_SCANCODE_S],
            keyState[SDL_SCANCODE_LEFT] || keyState[SDL_SCANCODE_A],
            keyState[SDL_SCANCODE_RIGHT] || keyState[SDL_SCANCODE_D],
            keyState[SDL_SCANCODE_SPACE],
            keyState[SDL_SCANCODE_P],
            keyState[SDL_SCANCODE_Q],
            keyState[SDL_SCANCODE_H]
        );
        renderer.clear();
        Uint32 renderStart = SDL_GetTicks();
        renderer.render(state, player, player2, highScores, highScoresCoOp, showCoOpHighScores, bullets, powerUps, debris, secrets, particles, bosses, bossBullets, score, lives, level, secretsFound, totalSecrets, currentLog, audio.getMusicVolume(), audio.getSfxVolume(), deltaTime, selectedLanguage, menuSelection, inOptionsMenu, optionsSelection, controlScheme, difficulty, musicVolume, sfxVolume, postProcessingEnabled, pauseSelection, player.rapidFireTimer, player.shieldTimer, player.multiShotLevel, player.speedBoostTimer, player.spreadShotTimer, player.invincibilityTimer, player.slowMotionTimer, player.autoTargetTimer, player2.rapidFireTimer, player2.shieldTimer, player2.multiShotLevel, player2.speedBoostTimer, player2.spreadShotTimer, player2.invincibilityTimer, player2.slowMotionTimer, player2.autoTargetTimer, player2Joined, player.score, player.lives, player2.score, player2.lives, devMenuSelection, omegaMenuSelection, coOpEnabled, showDebugInfo, showHitboxes, showVelocity, showPerformance, showMemory, showEntityPhysics, showUpdateRender, showNetworkStats, showAudioDebug, showCollisionDebug);
        float renderTime = (SDL_GetTicks() - renderStart) / 1000.0f; // Convert to seconds
        renderer.present();
    }
    
    // Reset music when returning to menu
    if (state == STATE_MENU && lastState != STATE_MENU) {
        audio.setMusicIntensity(1);
    }
    lastState = state;
}

void Game::cleanup() {
    running = false;
    audio.stopMusic();
    audio.cleanup();
    renderer.cleanup();
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
}

void Game::handleInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = false;
        } else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                if (state == STATE_CONTROLS) {
                    state = STATE_MENU;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_PLAYING && !paused) {
                    paused = true;
                    pauseSelection = 0;
                    state = STATE_PAUSED;
                    audio.stopMusic();
                } else if (state == STATE_PAUSED) {
                    paused = false;
                    state = STATE_PLAYING;
                    audio.playMusic();
                } else if (state == STATE_MENU || state == STATE_GAMEOVER || state == STATE_VICTORY) {
                    running = false;
                }
            } else if (event.key.keysym.sym == SDLK_q) {
                running = false;
            } else if (event.key.keysym.sym == SDLK_p) {
                if (state == STATE_PLAYING) {
                    paused = true;
                    pauseSelection = 0;
                    state = STATE_PAUSED;
                    audio.stopMusic();
                } else if (state == STATE_PAUSED) {
                    paused = false;
                    state = STATE_PLAYING;
                    audio.playMusic();
                }
            } else if (event.key.keysym.sym == SDLK_h) {
                // DEV MENU SHORTCUT - press H during gameplay to open dev menu (was D, conflicted with movement)
                if (state == STATE_PLAYING || state == STATE_PAUSED) {
                    paused = false;
                    state = STATE_DEV_MENU;
                    devMenuSelection = 0;
                    showLog("DEV MENU OPENED", 1.5f);
                    audio.playSound(SOUND_POWERUP);
                }
            } else if (event.key.keysym.sym == SDLK_o) {
                // OMEGA MENU SHORCT - press O during gameplay to open omega menu
                if (state == STATE_PLAYING || state == STATE_PAUSED) {
                    paused = false;
                    state = STATE_OMEGA_MENU;
                    omegaMenuSelection = 0;
                    showLog("OMEGA MENU OPENED", 1.5f);
                    audio.playSound(SOUND_POWERUP);
                }
            } else if (event.key.keysym.sym == SDLK_UP) {
                if (state == STATE_LANGUAGE) {
                    // Move selection up with wrapping
                    selectedLanguage = (selectedLanguage - 1 + 12) % 12;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_MENU) {
                    // Menu navigation up
                    if (inOptionsMenu) {
                        optionsSelection = (optionsSelection - 1 + 14) % 14;
                    } else {
                        menuSelection = (menuSelection - 1 + 5) % 5;
                    }
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_PAUSED) {
                    // Pause menu navigation up
                    pauseSelection = (pauseSelection - 1 + 5) % 5;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_DEV_MENU) {
                    // Dev menu navigation up - now 68 options
                    devMenuSelection = (devMenuSelection - 1 + 68) % 68;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_OMEGA_MENU) {
                    // Omega menu navigation up (5 options now)
                    omegaMenuSelection = (omegaMenuSelection - 1 + 5) % 5;
                    audio.playSound(SOUND_POWERUP);
                }
            } else if (event.key.keysym.sym == SDLK_LEFT) {
                if (state == STATE_MENU && !inOptionsMenu) {
                    // Toggle high score display in menu
                    showCoOpHighScores = !showCoOpHighScores;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_MENU && inOptionsMenu) {
                    // Adjust options values - LEFT decreases/cycles backward
                    if (optionsSelection == 0) {
                        // Control scheme
                        controlScheme = (controlScheme - 1 + 2) % 2;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 1) {
                        // Difficulty
                        difficulty = (difficulty - 1 + 3) % 3;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 2) {
                        // Music volume
                        musicVolume = (musicVolume - 10);
                        if (musicVolume < 0) musicVolume = 0;
                        audio.setMusicVolume(musicVolume);
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 3) {
                        // SFX volume
                        sfxVolume = (sfxVolume - 10);
                        if (sfxVolume < 0) sfxVolume = 0;
                        audio.setSfxVolume(sfxVolume);
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 4) {
                        // Post Processing toggle - master switch
                        postProcessingEnabled = !postProcessingEnabled;
                        renderer.setPostProcessing(postProcessingEnabled);
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 5) {
                        // Screen Shake toggle
                        screenShakeEnabled = !screenShakeEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 6) {
                        // Screen Flash toggle
                        screenFlashEnabled = !screenFlashEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 7) {
                        // Particles toggle
                        particlesEnabled = !particlesEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 8) {
                        // Motion Blur toggle
                        motionBlurEnabled = !motionBlurEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 12) {
                        // Fullscreen toggle
                        fullscreenEnabled = !fullscreenEnabled;
                        renderer.setFullscreen(fullscreenEnabled);
                        if (window) {
                            if (fullscreenEnabled) {
                                SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN);
                            } else {
                                SDL_SetWindowFullscreen(window, 0);
                            }
                        }
                        audio.playSound(SOUND_POWERUP);
                    }
                } else if (state == STATE_DEV_MENU) {
                    // Dev menu - toggle options off
                    if (devMenuSelection == 0) {
                        godMode = false;
                        showLog("GOD MODE: OFF", 1.5f);
                    } else if (devMenuSelection == 1) {
                        infiniteLives = false;
                        showLog("INFINITE LIVES: OFF", 1.5f);
                    } else if (devMenuSelection == 2) {
                        maxPowerups = false;
                        showLog("MAX POWERUPS: OFF", 1.5f);
                    } else if (devMenuSelection == 3) {
                        levelSkip = false;
                        showLog("LEVEL SKIP: OFF", 1.5f);
                    } else if (devMenuSelection == 4) {
                        scoreBoost = false;
                        showLog("SCORE BOOST: OFF", 1.5f);
                    } else if (devMenuSelection == 5) {
                        instantWin = false;
                        showLog("INSTANT WIN: OFF", 1.5f);
                    } else if (devMenuSelection == 6) {
                        devSpawnBoss = false;
                        showLog("SPAWN BOSS: OFF", 1.5f);
                    } else if (devMenuSelection == 7) {
                        devSpawnPowerups = false;
                        showLog("SPAWN POWERUPS: OFF", 1.5f);
                    } else if (devMenuSelection == 8) {
                        devClearDebris = false;
                        showLog("CLEAR DEBRIS: OFF", 1.5f);
                    } else if (devMenuSelection == 9) {
                        alwaysSlowMo = false;
                        showLog("ALWAYS SLOW-MO: OFF", 1.5f);
                    } else if (devMenuSelection == 10) {
                        addTime = false;
                        showLog("ADD TIME: OFF", 1.5f);
                    } else if (devMenuSelection == 11) {
                        changeDifficulty = false;
                        showLog("CHANGE DIFFICULTY: OFF", 1.5f);
                    } else if (devMenuSelection == 12) {
                        superSpeed = false;
                        showLog("SUPER SPEED: OFF", 1.5f);
                    } else if (devMenuSelection == 13) {
                        superDamage = false;
                        showLog("SUPER DAMAGE: OFF", 1.5f);
                    } else if (devMenuSelection == 14) {
                        teleport = false;
                        showLog("TELEPORT: OFF", 1.5f);
                    } else if (devMenuSelection == 15) {
                        autoCollect = false;
                        showLog("AUTO COLLECT: OFF", 1.5f);
                    } else if (devMenuSelection == 16) {
                        superShield = false;
                        showLog("SUPER SHIELD: OFF", 1.5f);
                    } else if (devMenuSelection == 17) {
                        killAllEnemies = false;
                        showLog("KILL ALL ENEMIES: OFF", 1.5f);
                    } else if (devMenuSelection == 18) {
                        saveGame = false;
                        showLog("SAVE GAME: OFF", 1.5f);
                    } else if (devMenuSelection == 19) {
                        loadGame = false;
                        showLog("LOAD GAME: OFF", 1.5f);
                    } else if (devMenuSelection == 20) {
                        showDebugInfo = false;
                        showLog("DEBUG INFO: OFF", 1.5f);
                    } else if (devMenuSelection == 21) {
                        gravityMode = false;
                        showLog("GRAVITY MODE: OFF", 1.5f);
                    } else if (devMenuSelection == 22) {
                        bulletRain = false;
                        showLog("BULLET RAIN: OFF", 1.5f);
                    } else if (devMenuSelection == 23) {
                        superDebris = false;
                        showLog("SUPER DEBRIS: OFF", 1.5f);
                    } else if (devMenuSelection == 24) {
                        freezeEnemies = false;
                        showLog("FREEZE ENEMIES: OFF", 1.5f);
                    } else if (devMenuSelection == 25) {
                        spawnAtPlayer = false;
                        showLog("SPAWN AT PLAYER: OFF", 1.5f);
                    } else if (devMenuSelection == 26) {
                        infiniteAmmo = false;
                        showLog("INFINITE AMMO: OFF", 1.5f);
                    } else if (devMenuSelection == 27) {
                        showHitboxes = false;
                        showLog("SHOW HITBOXES: OFF", 1.5f);
                    } else if (devMenuSelection == 28) {
                        timeScaleDev = 1.0f;
                        showLog("TIME SCALE: 1.0x", 1.5f);
                    } else if (devMenuSelection == 29) {
                        noClip = false;
                        showLog("NO CLIP: OFF", 1.5f);
                    } else if (devMenuSelection == 30) {
                        showVelocity = false;
                        showLog("SHOW VELOCITY: OFF", 1.5f);
                    } else if (devMenuSelection == 31) {
                        showPerformance = false;
                        showLog("PERFORMANCE: OFF", 1.5f);
                    } else if (devMenuSelection == 32) {
                        showMemory = false;
                        showLog("MEMORY DEBUG: OFF", 1.5f);
                    } else if (devMenuSelection == 33) {
                        showEntityPhysics = false;
                        showLog("ENTITY PHYSICS: OFF", 1.5f);
                    } else if (devMenuSelection == 34) {
                        showUpdateRender = false;
                        showLog("UPDATE VS RENDER: OFF", 1.5f);
                    } else if (devMenuSelection == 35) {
                        showNetworkStats = false;
                        showLog("NETWORK STATS: OFF", 1.5f);
                    } else if (devMenuSelection == 36) {
                        showAudioDebug = false;
                        showLog("AUDIO DEBUG: OFF", 1.5f);
                    } else if (devMenuSelection == 37) {
                        showCollisionDebug = false;
                        showLog("COLLISION DEBUG: OFF", 1.5f);
                    } else if (devMenuSelection == 38) {
                        devTriggerLevelAdvance = false;
                        showLog("LEVEL ADVANCE: OFF", 1.5f);
                    } else if (devMenuSelection == 39) {
                        devSpawnSpecificPowerup = false;
                        showLog("SPAWN POWERUP: OFF", 1.5f);
                    } else if (devMenuSelection == 40) {
                        devMuteMusic = false;
                        audio.setMusicVolume(musicVolume);
                        showLog("MUSIC MUTE: OFF", 1.5f);
                    } else if (devMenuSelection == 41) {
                        devMuteSfx = false;
                        audio.setSfxVolume(sfxVolume);
                        showLog("SFX MUTE: OFF", 1.5f);
                    } else if (devMenuSelection == 42) {
                        devCyclePalette = false;
                        showLog("PALETTE CYCLE: OFF", 1.5f);
                    } else if (devMenuSelection == 43) {
                        devShowFrameTime = false;
                        showLog("FRAME TIME: OFF", 1.5f);
                    } else if (devMenuSelection == 44) {
                        devResetOmegaModes = false;
                        showLog("RESET OMEGA: OFF", 1.5f);
                    } else if (devMenuSelection == 45) {
                        devDumpState = false;
                        showLog("DUMP STATE: OFF", 1.5f);
                    } else if (devMenuSelection == 46) {
                        devToggleScanlines = false;
                        showLog("SCANLINES: OFF", 1.5f);
                    } else if (devMenuSelection == 47) {
                        devToggleVignette = false;
                        showLog("VIGNETTE: OFF", 1.5f);
                    } else if (devMenuSelection == 48) {
                        devForceBossSpawn = false;
                        showLog("FORCE BOSS: OFF", 1.5f);
                    } else if (devMenuSelection == 49) {
                        devTriggerCutscene = false;
                        showLog("CUTSCENE: OFF", 1.5f);
                    } else if (devMenuSelection == 50) {
                        devRandomizeDebris = false;
                        showLog("RANDOMIZE: OFF", 1.5f);
                    } else if (devMenuSelection == 51) {
                        devHealPlayer = false;
                        showLog("HEAL PLAYER: OFF", 1.5f);
                    } else if (devMenuSelection == 52) {
                        devToggleVsync = false;
                        showLog("V-SYNC: OFF", 1.5f);
                    } else if (devMenuSelection == 53) {
                        devShowEntityCount = false;
                        showLog("ENTITY COUNT: OFF", 1.5f);
                    } else if (devMenuSelection == 54) {
                        devInstantKill = false;
                        showLog("INSTANT KILL: OFF", 1.5f);
                    } else if (devMenuSelection == 55) {
                        devDoubleScore = false;
                        showLog("2X SCORE: OFF", 1.5f);
                    } else if (devMenuSelection == 56) {
                        devSpawnSecret = false;
                        showLog("SPAWN SECRET: OFF", 1.5f);
                    } else if (devMenuSelection == 57) {
                        devClearPowerups = false;
                        showLog("CLEAR POWERUPS: OFF", 1.5f);
                    } else if (devMenuSelection == 58) {
                        devExplodeAll = false;
                        showLog("EXPLODE ALL: OFF", 1.5f);
                    } else if (devMenuSelection == 59) {
                        devSlowMotion = false;
                        showLog("SLOW MOTION: OFF", 1.5f);
                    } else if (devMenuSelection == 60) {
                        devFastForward = false;
                        showLog("FAST FORWARD: OFF", 1.5f);
                    } else if (devMenuSelection == 61) {
                        devTeleportRandom = false;
                        showLog("TELEPORT RANDOM: OFF", 1.5f);
                    } else if (devMenuSelection == 62) {
                        devGodModeP2 = false;
                        showLog("P2 GOD MODE: OFF", 1.5f);
                    } else if (devMenuSelection == 63) {
                        devUnlockAllLevels = false;
                        showLog("UNLOCK LEVELS: OFF", 1.5f);
                    } else if (devMenuSelection == 64) {
                        devKillPlayer = false;
                        showLog("KILL PLAYER: OFF", 1.5f);
                    } else if (devMenuSelection == 65) {
                        devRespawnDebris = false;
                        showLog("RESPAWN DEBRIS: OFF", 1.5f);
                    } else if (devMenuSelection == 66) {
                        devMaxPowerups = false;
                        showLog("MAX POWERUPS: OFF", 1.5f);
                    } else if (devMenuSelection == 67) {
                        devInvulnerable = false;
                        showLog("INVULNERABLE: OFF", 1.5f);
                    }
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_OMEGA_MENU) {
                    // Omega menu - handle based on selection
                    if (omegaMenuSelection == 0) {
                        // Toggle co-op
                        coOpEnabled = !coOpEnabled;
                        char msg[64];
                        snprintf(msg, sizeof(msg), "CO-OP: %s", coOpEnabled ? "ON" : "OFF");
                        showLog(msg, 2.0f);
                    } else if (omegaMenuSelection == 1) {
                        // Toggle Hardcore Mode
                        hardcoreModeEnabled = !hardcoreModeEnabled;
                        renderer.setHardcoreMode(hardcoreModeEnabled);
                        audio.playSound(SOUND_OMEGA_HARDCORE);
                        showLog(hardcoreModeEnabled ? "HARDCORE: ON" : "HARDCORE: OFF", 2.0f);
                    } else if (omegaMenuSelection == 2) {
                        // Toggle Infinite Bosses
                        infiniteBossesEnabled = !infiniteBossesEnabled;
                        renderer.setInfiniteBosses(infiniteBossesEnabled);
                        audio.playSound(SOUND_OMEGA_INFINITE_BOSSES);
                        showLog(infiniteBossesEnabled ? "INFINITE BOSSES: ON" : "INFINITE BOSSES: OFF", 2.0f);
                    } else if (omegaMenuSelection == 3) {
                        // Toggle Chaos Mode
                        chaosModeEnabled = !chaosModeEnabled;
                        renderer.setChaosMode(chaosModeEnabled);
                        audio.playSound(SOUND_OMEGA_CHAOS);
                        showLog(chaosModeEnabled ? "CHAOS MODE: ON" : "CHAOS MODE: OFF", 2.0f);
                    } else if (omegaMenuSelection == 4) {
                        // Back to options
                        state = STATE_MENU;
                        inOptionsMenu = true;
                    }
                    audio.playSound(SOUND_POWERUP);
                }
            } else if (event.key.keysym.sym == SDLK_RIGHT) {
                if (state == STATE_MENU && !inOptionsMenu) {
                    // Toggle high score display in menu
                    showCoOpHighScores = !showCoOpHighScores;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_MENU && inOptionsMenu) {
                    // Adjust options values - RIGHT increases/cycles forward
                    if (optionsSelection == 0) {
                        // Control scheme
                        controlScheme = (controlScheme + 1) % 2;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 1) {
                        // Difficulty
                        difficulty = (difficulty + 1) % 3;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 2) {
                        // Music volume
                        musicVolume = std::min(100, musicVolume + 10);
                        audio.setMusicVolume(musicVolume);
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 3) {
                        // SFX volume
                        sfxVolume = std::min(100, sfxVolume + 10);
                        audio.setSfxVolume(sfxVolume);
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 4) {
                        // Post Processing toggle - master switch
                        postProcessingEnabled = !postProcessingEnabled;
                        renderer.setPostProcessing(postProcessingEnabled);
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 5) {
                        // Screen Shake toggle
                        screenShakeEnabled = !screenShakeEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 6) {
                        // Screen Flash toggle
                        screenFlashEnabled = !screenFlashEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 7) {
                        // Particles toggle
                        particlesEnabled = !particlesEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 8) {
                        // Motion Blur toggle
                        motionBlurEnabled = !motionBlurEnabled;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 12) {
                        // Fullscreen toggle
                        fullscreenEnabled = !fullscreenEnabled;
                        renderer.setFullscreen(fullscreenEnabled);
                        if (window) {
                            if (fullscreenEnabled) {
                                SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN);
                            } else {
                                SDL_SetWindowFullscreen(window, 0);
                            }
                        }
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 13) {
                        // Back
                        inOptionsMenu = false;
                        optionsSelection = 0;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 9) {
                        // DEV MENU - go to dev menu scene
                        state = STATE_DEV_MENU;
                        devMenuSelection = 0;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 10) {
                        // OMEGA MENU - go to omega menu scene
                        state = STATE_OMEGA_MENU;
                        omegaMenuSelection = 0;
                        audio.playSound(SOUND_POWERUP);
                    } else if (optionsSelection == 11) {
                        // Back to main menu
                        inOptionsMenu = false;
                        optionsSelection = 0;
                        audio.playSound(SOUND_POWERUP);
                    }
                } else if (state == STATE_DEV_MENU) {
                    // Dev menu - toggle options on
                    if (devMenuSelection == 0) {
                        godMode = true;
                        showLog("GOD MODE: ON", 1.5f);
                    } else if (devMenuSelection == 1) {
                        infiniteLives = true;
                        showLog("INFINITE LIVES: ON", 1.5f);
                    } else if (devMenuSelection == 2) {
                        maxPowerups = true;
                        showLog("MAX POWERUPS: ON", 1.5f);
                    } else if (devMenuSelection == 3) {
                        levelSkip = true;
                        showLog("LEVEL SKIP: ON", 1.5f);
                    } else if (devMenuSelection == 4) {
                        scoreBoost = true;
                        showLog("SCORE BOOST: ON", 1.5f);
                    } else if (devMenuSelection == 5) {
                        instantWin = true;
                        showLog("INSTANT WIN: ON", 1.5f);
                    } else if (devMenuSelection == 6) {
                        devSpawnBoss = true;
                        showLog("SPAWN BOSS: ON", 1.5f);
                    } else if (devMenuSelection == 7) {
                        devSpawnPowerups = true;
                        showLog("SPAWN POWERUPS: ON", 1.5f);
                    } else if (devMenuSelection == 8) {
                        devClearDebris = true;
                        showLog("CLEAR DEBRIS: ON", 1.5f);
                    } else if (devMenuSelection == 9) {
                        alwaysSlowMo = true;
                        showLog("ALWAYS SLOW-MO: ON", 1.5f);
                    } else if (devMenuSelection == 10) {
                        addTime = true;
                        showLog("ADD TIME: ON", 1.5f);
                    } else if (devMenuSelection == 11) {
                        changeDifficulty = true;
                        showLog("CHANGE DIFFICULTY: ON", 1.5f);
                    } else if (devMenuSelection == 12) {
                        superSpeed = true;
                        showLog("SUPER SPEED: ON", 1.5f);
                    } else if (devMenuSelection == 13) {
                        superDamage = true;
                        showLog("SUPER DAMAGE: ON", 1.5f);
                    } else if (devMenuSelection == 14) {
                        teleport = true;
                        showLog("TELEPORT: ON", 1.5f);
                    } else if (devMenuSelection == 15) {
                        autoCollect = true;
                        showLog("AUTO COLLECT: ON", 1.5f);
                    } else if (devMenuSelection == 16) {
                        superShield = true;
                        showLog("SUPER SHIELD: ON", 1.5f);
                    } else if (devMenuSelection == 17) {
                        killAllEnemies = true;
                        showLog("KILL ALL ENEMIES: ON", 1.5f);
                    } else if (devMenuSelection == 18) {
                        saveGame = true;
                        showLog("SAVE GAME: ON", 1.5f);
                    } else if (devMenuSelection == 19) {
                        loadGame = true;
                        showLog("LOAD GAME: ON", 1.5f);
                    } else if (devMenuSelection == 20) {
                        showDebugInfo = true;
                        showLog("DEBUG INFO: ON", 1.5f);
                    } else if (devMenuSelection == 21) {
                        gravityMode = true;
                        showLog("GRAVITY MODE: ON", 1.5f);
                    } else if (devMenuSelection == 22) {
                        bulletRain = true;
                        showLog("BULLET RAIN: ON", 1.5f);
                    } else if (devMenuSelection == 23) {
                        superDebris = true;
                        showLog("SUPER DEBRIS: ON", 1.5f);
                    } else if (devMenuSelection == 24) {
                        freezeEnemies = true;
                        showLog("FREEZE ENEMIES: ON", 1.5f);
                    } else if (devMenuSelection == 25) {
                        spawnAtPlayer = true;
                        showLog("SPAWN AT PLAYER: ON", 1.5f);
                    } else if (devMenuSelection == 26) {
                        infiniteAmmo = true;
                        showLog("INFINITE AMMO: ON", 1.5f);
                    } else if (devMenuSelection == 27) {
                        showHitboxes = true;
                        showLog("SHOW HITBOXES: ON", 1.5f);
                    } else if (devMenuSelection == 28) {
                        timeScaleDev = 2.0f;
                        showLog("TIME SCALE: 2.0x", 1.5f);
                    } else if (devMenuSelection == 29) {
                        noClip = true;
                        showLog("NO CLIP: ON (PASS THROUGH)", 1.5f);
                    } else if (devMenuSelection == 30) {
                        showVelocity = true;
                        showLog("SHOW VELOCITY: ON", 1.5f);
                    } else if (devMenuSelection == 31) {
                        showPerformance = true;
                        showLog("PERFORMANCE: ON", 1.5f);
                    } else if (devMenuSelection == 32) {
                        showMemory = true;
                        showLog("MEMORY DEBUG: ON", 1.5f);
                    } else if (devMenuSelection == 33) {
                        showEntityPhysics = true;
                        showLog("ENTITY PHYSICS: ON", 1.5f);
                    } else if (devMenuSelection == 34) {
                        showUpdateRender = true;
                        showLog("UPDATE VS RENDER: ON", 1.5f);
                    } else if (devMenuSelection == 35) {
                        showNetworkStats = true;
                        showLog("NETWORK STATS: ON", 1.5f);
                    } else if (devMenuSelection == 36) {
                        showAudioDebug = true;
                        showLog("AUDIO DEBUG: ON", 1.5f);
                    } else if (devMenuSelection == 37) {
                        showCollisionDebug = true;
                        showLog("COLLISION DEBUG: ON", 1.5f);
                    } else if (devMenuSelection == 38) {
                        devTriggerLevelAdvance = true;
                        showLog("LEVEL ADVANCE: ON", 1.5f);
                    } else if (devMenuSelection == 39) {
                        devSpawnSpecificPowerup = true;
                        showLog("SPAWN POWERUP: ON", 1.5f);
                    } else if (devMenuSelection == 40) {
                        devMuteMusic = true;
                        audio.setMusicVolume(0);
                        showLog("MUSIC MUTED", 1.5f);
                    } else if (devMenuSelection == 41) {
                        devMuteSfx = true;
                        audio.setSfxVolume(0);
                        showLog("SFX MUTED", 1.5f);
                    } else if (devMenuSelection == 42) {
                        devCyclePalette = true;
                        showLog("PALETTE CYCLE: ON", 1.5f);
                    } else if (devMenuSelection == 43) {
                        devShowFrameTime = true;
                        showLog("FRAME TIME: ON", 1.5f);
                    } else if (devMenuSelection == 44) {
                        devResetOmegaModes = true;
                        showLog("RESET OMEGA: ON", 1.5f);
                    } else if (devMenuSelection == 45) {
                        devDumpState = true;
                        showLog("DUMP STATE: ON", 1.5f);
                    } else if (devMenuSelection == 46) {
                        devToggleScanlines = true;
                        showLog("SCANLINES: ON", 1.5f);
                    } else if (devMenuSelection == 47) {
                        devToggleVignette = true;
                        showLog("VIGNETTE: ON", 1.5f);
                    } else if (devMenuSelection == 48) {
                        devForceBossSpawn = true;
                        showLog("FORCE BOSS: ON", 1.5f);
                    } else if (devMenuSelection == 49) {
                        devTriggerCutscene = true;
                        showLog("CUTSCENE: ON", 1.5f);
                    } else if (devMenuSelection == 50) {
                        devRandomizeDebris = true;
                        showLog("RANDOMIZE: ON", 1.5f);
                    } else if (devMenuSelection == 51) {
                        devHealPlayer = true;
                        showLog("HEAL PLAYER: ON", 1.5f);
                    } else if (devMenuSelection == 52) {
                        devToggleVsync = true;
                        showLog("V-SYNC: ON", 1.5f);
                    } else if (devMenuSelection == 53) {
                        devShowEntityCount = true;
                        showLog("ENTITY COUNT: ON", 1.5f);
                    } else if (devMenuSelection == 54) {
                        devInstantKill = true;
                        showLog("INSTANT KILL: ON", 1.5f);
                    } else if (devMenuSelection == 55) {
                        devDoubleScore = true;
                        showLog("2X SCORE: ON", 1.5f);
                    } else if (devMenuSelection == 56) {
                        devSpawnSecret = true;
                        showLog("SPAWN SECRET: ON", 1.5f);
                    } else if (devMenuSelection == 57) {
                        devClearPowerups = true;
                        showLog("CLEAR POWERUPS: ON", 1.5f);
                    } else if (devMenuSelection == 58) {
                        devExplodeAll = true;
                        showLog("EXPLODE ALL: ON", 1.5f);
                    } else if (devMenuSelection == 59) {
                        devSlowMotion = true;
                        showLog("SLOW MOTION: ON", 1.5f);
                    } else if (devMenuSelection == 60) {
                        devFastForward = true;
                        showLog("FAST FORWARD: ON", 1.5f);
                    } else if (devMenuSelection == 61) {
                        devTeleportRandom = true;
                        showLog("TELEPORT RANDOM: ON", 1.5f);
                    } else if (devMenuSelection == 62) {
                        devGodModeP2 = true;
                        showLog("P2 GOD MODE: ON", 1.5f);
                    } else if (devMenuSelection == 63) {
                        devUnlockAllLevels = true;
                        showLog("UNLOCK LEVELS: ON", 1.5f);
                    } else if (devMenuSelection == 64) {
                        devKillPlayer = true;
                        showLog("KILL PLAYER: ON", 1.5f);
                    } else if (devMenuSelection == 65) {
                        devRespawnDebris = true;
                        showLog("RESPAWN DEBRIS: ON", 1.5f);
                    } else if (devMenuSelection == 66) {
                        devMaxPowerups = true;
                        showLog("MAX POWERUPS: ON", 1.5f);
                    } else if (devMenuSelection == 67) {
                        devInvulnerable = true;
                        showLog("INVULNERABLE: ON", 1.5f);
                    }
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_OMEGA_MENU) {
                    // Omega menu - handle based on selection (same as LEFT)
                    if (omegaMenuSelection == 0) {
                        coOpEnabled = !coOpEnabled;
                        char msg[64];
                        snprintf(msg, sizeof(msg), "CO-OP: %s", coOpEnabled ? "ON" : "OFF");
                        showLog(msg, 2.0f);
                    } else if (omegaMenuSelection == 1) {
                        hardcoreModeEnabled = !hardcoreModeEnabled;
                        renderer.setHardcoreMode(hardcoreModeEnabled);
                        audio.playSound(SOUND_OMEGA_HARDCORE);
                        showLog(hardcoreModeEnabled ? "HARDCORE: ON" : "HARDCORE: OFF", 2.0f);
                    } else if (omegaMenuSelection == 2) {
                        infiniteBossesEnabled = !infiniteBossesEnabled;
                        renderer.setInfiniteBosses(infiniteBossesEnabled);
                        audio.playSound(SOUND_OMEGA_INFINITE_BOSSES);
                        showLog(infiniteBossesEnabled ? "INFINITE BOSSES: ON" : "INFINITE BOSSES: OFF", 2.0f);
                    } else if (omegaMenuSelection == 3) {
                        chaosModeEnabled = !chaosModeEnabled;
                        renderer.setChaosMode(chaosModeEnabled);
                        audio.playSound(SOUND_OMEGA_CHAOS);
                        showLog(chaosModeEnabled ? "CHAOS MODE: ON" : "CHAOS MODE: OFF", 2.0f);
                    } else if (omegaMenuSelection == 4) {
                        state = STATE_MENU;
                        inOptionsMenu = true;
                    }
                    audio.playSound(SOUND_POWERUP);
                }
            } else if (event.key.keysym.sym == SDLK_DOWN) {
                if (state == STATE_LANGUAGE) {
                    // Move selection down with wrapping
                    selectedLanguage = (selectedLanguage + 1) % 12;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_MENU) {
                    // Menu navigation down
                    if (inOptionsMenu) {
                        optionsSelection = (optionsSelection + 1) % 14;
                    } else {
                        menuSelection = (menuSelection + 1) % 5;
                    }
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_PAUSED) {
                    // Pause menu navigation down
                    pauseSelection = (pauseSelection + 1) % 5;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_DEV_MENU) {
                    // Dev menu navigation down - now 68 options
                    devMenuSelection = (devMenuSelection + 1) % 68;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_OMEGA_MENU) {
                    // Omega menu navigation down (5 options now)
                    omegaMenuSelection = (omegaMenuSelection + 1) % 5;
                    audio.playSound(SOUND_POWERUP);
                }
            } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                if (state == STATE_MENU && inOptionsMenu) {
                    // Exit options menu - go back to pause or main menu
                    inOptionsMenu = false;
                    optionsSelection = 0;
                    if (optionsFromPause) {
                        // Return to pause menu (stay silent)
                        optionsFromPause = false;
                        state = STATE_PAUSED;
                        paused = true;
                        pauseSelection = 0;
                        // Don't call playMusic() - pause menu stays silent
                    }
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_DEV_MENU) {
                    // Exit dev menu - go back to options
                    state = STATE_MENU;
                    inOptionsMenu = true;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_OMEGA_MENU) {
                    // Exit omega menu - go back to options
                    state = STATE_MENU;
                    inOptionsMenu = true;
                    audio.playSound(SOUND_POWERUP);
                }
            } else if (event.key.keysym.sym == SDLK_SPACE) {
                if (state == STATE_BOOT) {
                    // Skip boot sequence and go to language select
                    renderer.resetBootTimer();
                    state = STATE_LANGUAGE;
                    selectedLanguage = 0; // Reset to first language
                } else if (state == STATE_LANGUAGE) {
                    // Confirm language selection and go to menu
                    // Dynamic text sizing is now automatic based on actual text content
                    renderer.resetBootTimer();
                    state = STATE_MENU;
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_PAUSED) {
                    // Pause menu selection
                    if (pauseSelection == 0) {
                        // Resume
                        paused = false;
                        audio.playMusic();
                    } else if (pauseSelection == 1) {
                        // Restart
                        paused = false;
                        startGame();
                    } else if (pauseSelection == 2) {
                        // Options - go to options menu while paused
                        paused = false;
                        state = STATE_MENU;
                        inOptionsMenu = true;
                        optionsSelection = 0;
                        optionsFromPause = true;
                        audio.playSound(SOUND_POWERUP);
                    } else if (pauseSelection == 3) {
                        // Dev Menu - go directly to dev menu while paused
                        paused = false;
                        state = STATE_DEV_MENU;
                        devMenuSelection = 0;
                        showLog("DEV MENU OPENED", 1.5f);
                        audio.playSound(SOUND_POWERUP);
                    } else if (pauseSelection == 4) {
                        // Quit to menu
                        paused = false;
                        state = STATE_MENU;
                    }
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_DEV_MENU) {
                    // Dev menu - toggle selected option
                    if (devMenuSelection == 0) {
                        godMode = !godMode;
                        showLog(godMode ? "GOD MODE: ON" : "GOD MODE: OFF", 1.5f);
                    } else if (devMenuSelection == 1) {
                        infiniteLives = !infiniteLives;
                        showLog(infiniteLives ? "INFINITE LIVES: ON" : "INFINITE LIVES: OFF", 1.5f);
                    } else if (devMenuSelection == 2) {
                        maxPowerups = !maxPowerups;
                        showLog(maxPowerups ? "MAX POWERUPS: ON" : "MAX POWERUPS: OFF", 1.5f);
                        if (maxPowerups) {
                            // Give all power-ups to player
                            player.activatePowerUp(POWERUP_RAPID_FIRE);
                            player.activatePowerUp(POWERUP_MULTI_SHOT);
                            player.activatePowerUp(POWERUP_MULTI_SHOT);
                            player.activatePowerUp(POWERUP_MULTI_SHOT);
                            player.activatePowerUp(POWERUP_SPEED_BOOST);
                            player.activatePowerUp(POWERUP_SPREAD_SHOT);
                            player.activatePowerUp(POWERUP_SHIELD);
                            showLog("ALL POWERUPS ACTIVATED!", 2.0f);
                        }
                    } else if (devMenuSelection == 3) {
                        levelSkip = !levelSkip;
                        showLog(levelSkip ? "LEVEL SKIP: ON" : "LEVEL SKIP: OFF", 1.5f);
                    } else if (devMenuSelection == 4) {
                        scoreBoost = !scoreBoost;
                        showLog(scoreBoost ? "SCORE BOOST: ON (2X POINTS)" : "SCORE BOOST: OFF", 1.5f);
                    } else if (devMenuSelection == 5) {
                        instantWin = !instantWin;
                        showLog(instantWin ? "INSTANT WIN: ON" : "INSTANT WIN: OFF", 1.5f);
                        if (instantWin && state == STATE_PLAYING) {
                            // Trigger instant victory cutscene
                            state = STATE_CUTSCENE;
                            inCutscene = true;
                            cutsceneCharacter = 4; // RECOVERED DATA
                            renderer.setCutsceneMode(true);
                            renderer.setColorPalette(PALETTE_GREEN_BLACK);
                            renderer.setCutsceneBgStyle(3);
                            renderer.setCutsceneCharacter(4);
                            audio.playSound(SOUND_CUTSCENE_DATA);
                            
                            const char* victoryLines[6];
                            victoryLines[0] = L(selectedLanguage, TXT_VICTORY_1);
                            victoryLines[1] = L(selectedLanguage, TXT_VICTORY_2);
                            victoryLines[2] = L(selectedLanguage, TXT_VICTORY_3);
                            victoryLines[3] = L(selectedLanguage, TXT_VICTORY_4);
                            victoryLines[4] = L(selectedLanguage, TXT_VICTORY_5);
                            victoryLines[5] = L(selectedLanguage, TXT_VICTORY_6);
                            startCutscene(victoryLines, 6, 4.0f);
                            audio.setMusicIntensity(7);
                            showLog("VICTORY!", 3.0f);
                            instantWin = false;
                        }
                    } else if (devMenuSelection == 6) {
                        devSpawnBoss = !devSpawnBoss;
                        showLog(devSpawnBoss ? "SPAWN BOSS: ON" : "SPAWN BOSS: OFF", 1.5f);
                        if (devSpawnBoss && state == STATE_PLAYING) {
                            spawnBoss();
                            bossActive = true;
                            showLog("BOSS SPAWNED!", 2.0f);
                            devSpawnBoss = false;
                        }
                    } else if (devMenuSelection == 7) {
                        devSpawnPowerups = !devSpawnPowerups;
                        showLog(devSpawnPowerups ? "SPAWN POWERUPS: ON" : "SPAWN POWERUPS: OFF", 1.5f);
                        if (devSpawnPowerups && state == STATE_PLAYING) {
                            // Spawn random powerups around the player
                            for (int i = 0; i < 5; i++) {
                                float angle = static_cast<float>(i) * 3.14159f * 2.0f / 5.0f;
                                float dist = 100.0f + static_cast<float>(rand() % 100);
                                PowerUpType type = static_cast<PowerUpType>(rand() % POWERUP_COUNT);
                                powerUps.push_back(PowerUp(player.x + cos(angle) * dist, player.y + sin(angle) * dist, type, 0));
                            }
                            showLog("POWERUPS SPAWNED!", 2.0f);
                            devSpawnPowerups = false;
                        }
                    } else if (devMenuSelection == 8) {
                        devClearDebris = !devClearDebris;
                        showLog(devClearDebris ? "CLEAR DEBRIS: ON" : "CLEAR DEBRIS: OFF", 1.5f);
                        if (devClearDebris && state == STATE_PLAYING) {
                            // Clear all debris
                            for (auto& d : debris) {
                                d.active = false;
                            }
                            showLog("ALL DEBRIS CLEARED!", 2.0f);
                            devClearDebris = false;
                        }
                    } else if (devMenuSelection == 9) {
                        alwaysSlowMo = !alwaysSlowMo;
                        showLog(alwaysSlowMo ? "ALWAYS SLOW-MO: ON" : "ALWAYS SLOW-MO: OFF", 1.5f);
                        if (alwaysSlowMo && state == STATE_PLAYING) {
                            // Give player slow motion powerup
                            player.activatePowerUp(POWERUP_SLOW_MOTION);
                            showLog("SLOW MOTION ACTIVATED!", 2.0f);
                            alwaysSlowMo = false;
                        }
                    } else if (devMenuSelection == 10) {
                        addTime = !addTime;
                        showLog(addTime ? "ADD TIME: +30s ADDED" : "ADD TIME: OFF", 1.5f);
                        if (addTime && state == STATE_PLAYING) {
                            // Extend cutscene timers by 30 seconds worth of updates
                            cutsceneTimer += 30.0f;
                            showLog("+30 SECONDS ADDED!", 2.0f);
                            addTime = false;
                        }
                    } else if (devMenuSelection == 11) {
                        changeDifficulty = !changeDifficulty;
                        // Cycle through difficulty
                        difficulty = (difficulty + 1) % 3;
                        const char* diffName = difficulty == 0 ? "EASY" : (difficulty == 1 ? "NORMAL" : "HARD");
                        showLog(diffName, 2.0f);
                        changeDifficulty = false;
                    } else if (devMenuSelection == 12) {
                        superSpeed = !superSpeed;
                        showLog(superSpeed ? "SUPER SPEED: ON (2X SPEED)" : "SUPER SPEED: OFF", 1.5f);
                        if (superSpeed && state == STATE_PLAYING) {
                            // Give speed boost powerup
                            player.activatePowerUp(POWERUP_SPEED_BOOST);
                            player.speedBoostTimer = 999.0f; // Make it last practically forever
                            showLog("SPEED BOOST ACTIVATED!", 2.0f);
                            superSpeed = false;
                        }
                    } else if (devMenuSelection == 13) {
                        superDamage = !superDamage;
                        showLog(superDamage ? "SUPER DAMAGE: ON (1-HIT KILL)" : "SUPER DAMAGE: OFF", 1.5f);
                        if (superDamage && state == STATE_PLAYING) {
                            // Super damage - give all weapon powerups
                            player.activatePowerUp(POWERUP_RAPID_FIRE);
                            player.activatePowerUp(POWERUP_MULTI_SHOT);
                            player.activatePowerUp(POWERUP_MULTI_SHOT);
                            player.activatePowerUp(POWERUP_MULTI_SHOT);
                            player.activatePowerUp(POWERUP_SPREAD_SHOT);
                            showLog("SUPER WEAPONS ACTIVATED!", 2.0f);
                            superDamage = false;
                        }
                    } else if (devMenuSelection == 14) {
                        teleport = !teleport;
                        showLog(teleport ? "TELEPORT: ON" : "TELEPORT: OFF", 1.5f);
                        if (teleport && state == STATE_PLAYING) {
                            // Teleport player to random position
                            player.x = 100.0f + static_cast<float>(rand() % 824);
                            player.y = 100.0f + static_cast<float>(rand() % 568);
                            showLog("TELEPORTED!", 2.0f);
                            // Spawn teleport VFX at new position
                            for (int i = 0; i < 20; i++) {
                                float angle = static_cast<float>(i) * 3.14159f * 2.0f / 20.0f;
                                particles.push_back(Particle(player.x, player.y, angle, 100.0f));
                            }
                            renderer.setScreenShake(5.0f, 0.2f);
                            teleport = false;
                        }
                    } else if (devMenuSelection == 15) {
                        autoCollect = !autoCollect;
                        showLog(autoCollect ? "AUTO COLLECT: ON (ALL POWERUPS)" : "AUTO COLLECT: OFF", 1.5f);
                        if (autoCollect && state == STATE_PLAYING) {
                            // Collect all nearby powerups and secrets
                            int collected = 0;
                            for (auto& p : powerUps) {
                                if (p.active) {
                                    float dx = player.x - p.x;
                                    float dy = player.y - p.y;
                                    float dist = sqrt(dx*dx + dy*dy);
                                    if (dist < 300.0f) {
                                        p.active = false;
                                        player.activatePowerUp(p.type);
                                        collected++;
                                    }
                                }
                            }
                            for (auto& s : secrets) {
                                if (s.active && !s.collected) {
                                    float dx = player.x - s.x;
                                    float dy = player.y - s.y;
                                    float dist = sqrt(dx*dx + dy*dy);
                                    if (dist < 300.0f) {
                                        s.collected = true;
                                        secretsFound++;
                                        totalSecretsCollected++;
                                        score += 500;
                                        collected++;
                                    }
                                }
                            }
                            if (collected > 0) {
                                char msg[32];
                                snprintf(msg, sizeof(msg), "COLLECTED %d ITEMS!", collected);
                                showLog(msg, 2.0f);
                            } else {
                                showLog("NO ITEMS NEARBY", 1.5f);
                            }
                            autoCollect = false;
                        }
                    } else if (devMenuSelection == 16) {
                        superShield = !superShield;
                        showLog(superShield ? "SUPER SHIELD: ON (INVINCIBLE)" : "SUPER SHIELD: OFF", 1.5f);
                        if (superShield && state == STATE_PLAYING) {
                            player.activatePowerUp(POWERUP_SHIELD);
                            player.activatePowerUp(POWERUP_INVINCIBILITY);
                            showLog("INVINCIBLE SHIELD ACTIVATED!", 2.0f);
                            superShield = false;
                        }
                    } else if (devMenuSelection == 17) {
                        killAllEnemies = !killAllEnemies;
                        showLog(killAllEnemies ? "KILL ALL ENEMIES: ON" : "KILL ALL ENEMIES: OFF", 1.5f);
                        if (killAllEnemies && state == STATE_PLAYING) {
                            // Kill all debris
                            int killed = 0;
                            for (auto& d : debris) {
                                if (d.active) {
                                    d.active = false;
                                    score += 100 * d.size;
                                    killed++;
                                    // Spawn particles
                                    for (int i = 0; i < 8; i++) {
                                        float angle = static_cast<float>(i) * 3.14159f / 4.0f;
                                        particles.push_back(Particle(d.x, d.y, angle, 100.0f));
                                    }
                                }
                            }
                            // Also kill boss if active
                            for (auto& b : bosses) {
                                if (b.active && b.health > 0) {
                                    b.health = 0;
                                    score += 1000;
                                    killed++;
                                    for (int i = 0; i < 40; i++) {
                                        float angle = static_cast<float>(i) * 3.14159f / 20.0f;
                                        particles.push_back(Particle(b.x, b.y, angle, 150.0f));
                                    }
                                }
                            }
                            char msg[32];
                            snprintf(msg, sizeof(msg), "DESTROYED %d TARGETS!", killed);
                            showLog(msg, 2.0f);
                            renderer.setScreenShake(15.0f, 0.5f);
                            killAllEnemies = false;
                        }
                    } else if (devMenuSelection == 18) {
                        saveGame = !saveGame;
                        showLog(saveGame ? "SAVE GAME: ON" : "SAVE GAME: OFF", 1.5f);
                        if (saveGame && state == STATE_PLAYING) {
                            // Save game state to file
                            FILE* f = fopen("savegame.txt", "w");
                            if (f) {
                                fprintf(f, "level=%d\n", level);
                                fprintf(f, "score=%d\n", score);
                                fprintf(f, "lives=%d\n", lives);
                                fprintf(f, "secrets=%d\n", secretsFound);
                                fprintf(f, "totalSecrets=%d\n", totalSecretsCollected);
                                fprintf(f, "difficulty=%d\n", difficulty);
                                fprintf(f, "coOp=%d\n", coOpEnabled ? 1 : 0);
                                fclose(f);
                                showLog("GAME SAVED!", 2.0f);
                            } else {
                                showLog("SAVE FAILED!", 1.5f);
                            }
                            saveGame = false;
                        }
                    } else if (devMenuSelection == 19) {
                        loadGame = !loadGame;
                        showLog(loadGame ? "LOAD GAME: ON" : "LOAD GAME: OFF", 1.5f);
                        if (loadGame && state == STATE_PLAYING) {
                            // Load game state from file
                            FILE* f = fopen("savegame.txt", "r");
                            if (f) {
                                int loadedLevel = 1, loadedScore = 0, loadedLives = 3;
                                int loadedSecrets = 0, loadedTotalSecrets = 0, loadedDiff = 1, loadedCoop = 0;
                                fscanf(f, "level=%d\n", &loadedLevel);
                                fscanf(f, "score=%d\n", &loadedScore);
                                fscanf(f, "lives=%d\n", &loadedLives);
                                fscanf(f, "secrets=%d\n", &loadedSecrets);
                                fscanf(f, "totalSecrets=%d\n", &loadedTotalSecrets);
                                fscanf(f, "difficulty=%d\n", &loadedDiff);
                                fscanf(f, "coOp=%d\n", &loadedCoop);
                                fclose(f);
                                
                                level = loadedLevel;
                                score = loadedScore;
                                lives = loadedLives;
                                secretsFound = loadedSecrets;
                                totalSecretsCollected = loadedTotalSecrets;
                                difficulty = loadedDiff;
                                coOpEnabled = (loadedCoop == 1);
                                
                                showLog("GAME LOADED!", 2.0f);
                            } else {
                                showLog("NO SAVE FOUND!", 1.5f);
                            }
                            loadGame = false;
                        }
                    } else if (devMenuSelection == 20) {
                        showDebugInfo = !showDebugInfo;
                        showLog(showDebugInfo ? "DEBUG INFO: SHOWN" : "DEBUG INFO: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 21) {
                        gravityMode = !gravityMode;
                        showLog(gravityMode ? "GRAVITY: ON" : "GRAVITY: OFF", 1.5f);
                        if (gravityMode && state == STATE_PLAYING) {
                            showLog("GRAVITY ENABLED!", 2.0f);
                        }
                    } else if (devMenuSelection == 22) {
                        bulletRain = !bulletRain;
                        showLog(bulletRain ? "BULLET RAIN: ON" : "BULLET RAIN: OFF", 1.5f);
                        if (bulletRain && state == STATE_PLAYING) {
                            // Spawn lots of bullets
                            for (int i = 0; i < 20; i++) {
                                Bullet b(100 + rand() % 824, -20 - rand() * 50, 1.5708f, rand() % 2);
                                b.vx = 0;
                                b.vy = 300 + rand() % 200;
                                bullets.push_back(b);
                            }
                            showLog("BULLET RAIN!", 2.0f);
                            bulletRain = false;
                        }
                    } else if (devMenuSelection == 23) {
                        superDebris = !superDebris;
                        showLog(superDebris ? "SUPER DEBRIS: ON" : "SUPER DEBRIS: OFF", 1.5f);
                        if (superDebris && state == STATE_PLAYING) {
                            // Spawn lots of debris
                            for (int i = 0; i < 30; i++) {
                                debris.push_back(Debris(100 + rand() % 824, -20 - rand() * 100, 0, 50 + rand() % 100, 1 + rand() % 3, rand() % 4));
                            }
                            showLog("SUPER DEBRIS STORM!", 2.0f);
                            superDebris = false;
                        }
                    } else if (devMenuSelection == 24) {
                        freezeEnemies = !freezeEnemies;
                        showLog(freezeEnemies ? "ENEMIES FROZEN!" : "ENEMIES UNFROZEN", 1.5f);
                    } else if (devMenuSelection == 25) {
                        spawnAtPlayer = !spawnAtPlayer;
                        showLog(spawnAtPlayer ? "SPAWN AT PLAYER: ON" : "SPAWN AT PLAYER: OFF", 1.5f);
                        if (spawnAtPlayer && state == STATE_PLAYING) {
                            // Spawn debris at player position
                            for (int i = 0; i < 5; i++) {
                                debris.push_back(Debris(player.x + rand() % 100 - 50, player.y + rand() % 100 - 50, rand() * 6.28f, 30 + rand() % 50, 1 + rand() % 2, rand() % 4));
                            }
                            showLog("DEBRIS AT PLAYER!", 2.0f);
                            spawnAtPlayer = false;
                        }
                    } else if (devMenuSelection == 26) {
                        infiniteAmmo = !infiniteAmmo;
                        showLog(infiniteAmmo ? "INFINITE AMMO: ON" : "INFINITE AMMO: OFF", 1.5f);
                        if (infiniteAmmo && state == STATE_PLAYING) {
                            player.shootCooldown = 0;
                            player2.shootCooldown = 0;
                            showLog("NO COOLDOWN FOR ALL!", 2.0f);
                            infiniteAmmo = false;
                        }
                    } else if (devMenuSelection == 27) {
                        showHitboxes = !showHitboxes;
                        showLog(showHitboxes ? "HITBOXES VISIBLE" : "HITBOXES HIDDEN", 1.5f);
                    } else if (devMenuSelection == 28) {
                        // Cycle time scale: 0.25x -> 0.5x -> 1.0x -> 2.0x -> 4.0x
                        if (timeScaleDev >= 4.0f) timeScaleDev = 0.25f;
                        else timeScaleDev *= 2.0f;
                        char buf[32];
                        snprintf(buf, sizeof(buf), "TIME SCALE: %.2fx", timeScaleDev);
                        showLog(buf, 1.5f);
                        if (state == STATE_PLAYING) {
                            showLog(buf, 2.0f);
                        }
                    } else if (devMenuSelection == 29) {
                        noClip = !noClip;
                        showLog(noClip ? "NO CLIP: ON (PASS THROUGH)" : "NO CLIP: OFF", 1.5f);
                    } else if (devMenuSelection == 30) {
                        showVelocity = !showVelocity;
                        showLog(showVelocity ? "VELOCITY: SHOWN" : "VELOCITY: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 31) {
                        showPerformance = !showPerformance;
                        showLog(showPerformance ? "PERFORMANCE: SHOWN" : "PERFORMANCE: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 32) {
                        showMemory = !showMemory;
                        showLog(showMemory ? "MEMORY: SHOWN" : "MEMORY: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 33) {
                        showEntityPhysics = !showEntityPhysics;
                        showLog(showEntityPhysics ? "ENTITY PHYSICS: SHOWN" : "ENTITY PHYSICS: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 34) {
                        showUpdateRender = !showUpdateRender;
                        showLog(showUpdateRender ? "UPDATE VS RENDER: SHOWN" : "UPDATE VS RENDER: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 35) {
                        showNetworkStats = !showNetworkStats;
                        showLog(showNetworkStats ? "NETWORK: SHOWN" : "NETWORK: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 36) {
                        showAudioDebug = !showAudioDebug;
                        showLog(showAudioDebug ? "AUDIO: SHOWN" : "AUDIO: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 37) {
                        showCollisionDebug = !showCollisionDebug;
                        showLog(showCollisionDebug ? "COLLISION: SHOWN" : "COLLISION: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 38) {
                        devTriggerLevelAdvance = !devTriggerLevelAdvance;
                        if (devTriggerLevelAdvance && state == STATE_PLAYING) {
                            // Trigger level advance
                            debris.clear();
                            level++;
                            for (int i = 0; i < 5 + level * 2; i++) spawnDebris();
                            for (int i = 0; i < 3; i++) spawnSecret();
                            showLog("LEVEL ADVANCED!", 2.0f);
                            devTriggerLevelAdvance = false;
                        }
                        showLog(devTriggerLevelAdvance ? "LEVEL ADVANCE: READY" : "LEVEL ADVANCE: OFF", 1.5f);
                    } else if (devMenuSelection == 39) {
                        devSpawnSpecificPowerup = !devSpawnSpecificPowerup;
                        if (devSpawnSpecificPowerup && state == STATE_PLAYING) {
                            // Spawn all powerups
                            for (int i = 0; i < POWERUP_COUNT; i++) {
                                float x = 100.0f + rand() % 824;
                                float y = 100.0f + rand() % 568;
                                powerUps.push_back(PowerUp(x, y, static_cast<PowerUpType>(i), 0));
                            }
                            showLog("ALL POWERUPS SPAWNED!", 2.0f);
                            devSpawnSpecificPowerup = false;
                        }
                        showLog(devSpawnSpecificPowerup ? "POWERUP SPAWN: READY" : "SPAWN POWERUP: OFF", 1.5f);
                    } else if (devMenuSelection == 40) {
                        devMuteMusic = !devMuteMusic;
                        audio.setMusicVolume(devMuteMusic ? 0 : musicVolume);
                        showLog(devMuteMusic ? "MUSIC MUTED" : "MUSIC UNMUTED", 1.5f);
                    } else if (devMenuSelection == 41) {
                        devMuteSfx = !devMuteSfx;
                        audio.setSfxVolume(devMuteSfx ? 0 : sfxVolume);
                        showLog(devMuteSfx ? "SFX MUTED" : "SFX UNMUTED", 1.5f);
                    } else if (devMenuSelection == 42) {
                        devCyclePalette = !devCyclePalette;
                        renderer.setPaletteCycle(devCyclePalette);
                        showLog(devCyclePalette ? "PALETTE CYCLE: ON" : "PALETTE CYCLE: OFF", 1.5f);
                    } else if (devMenuSelection == 43) {
                        devShowFrameTime = !devShowFrameTime;
                        showPerformance = devShowFrameTime;
                        showLog(devShowFrameTime ? "FRAME TIME: SHOWN" : "FRAME TIME: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 44) {
                        devResetOmegaModes = !devResetOmegaModes;
                        if (devResetOmegaModes) {
                            hardcoreModeEnabled = false;
                            infiniteBossesEnabled = false;
                            chaosModeEnabled = false;
                            renderer.setHardcoreMode(false);
                            renderer.setInfiniteBosses(false);
                            renderer.setChaosMode(false);
                            showLog("OMEGA MODES RESET!", 2.0f);
                            devResetOmegaModes = false;
                        }
                        showLog(devResetOmegaModes ? "RESET OMEGA: READY" : "RESET OMEGA: OFF", 1.5f);
                    } else if (devMenuSelection == 45) {
                        devDumpState = !devDumpState;
                        if (devDumpState && state == STATE_PLAYING) {
                            // Dump game state to file
                            FILE* f = fopen("dev_state_dump.txt", "w");
                            if (f) {
                                fprintf(f, "=== GAME STATE DUMP ===\n");
                                fprintf(f, "Level: %d\n", level);
                                fprintf(f, "Score: %d\n", score);
                                fprintf(f, "Lives: %d\n", lives);
                                fprintf(f, "Secrets Found: %d/%d\n", secretsFound, totalSecrets);
                                fprintf(f, "Debris Count: %zu\n", debris.size());
                                fprintf(f, "Bullets: %zu\n", bullets.size());
                                fprintf(f, "Powerups: %zu\n", powerUps.size());
                                fprintf(f, "Players: P1(%.0f,%.0f) P2(%.0f,%.0f)\n", player.x, player.y, player2.x, player2.y);
                                fprintf(f, "Omega Modes: HC=%d IB=%d CM=%d\n", hardcoreModeEnabled, infiniteBossesEnabled, chaosModeEnabled);
                                fclose(f);
                                showLog("STATE DUMPED!", 2.0f);
                            }
                            devDumpState = false;
                        }
                        showLog(devDumpState ? "DUMP STATE: READY" : "DUMP STATE: OFF", 1.5f);
                    } else if (devMenuSelection == 46) {
                        devToggleScanlines = !devToggleScanlines;
                        renderer.setScanlines(devToggleScanlines);
                        showLog(devToggleScanlines ? "SCANLINES: ON" : "SCANLINES: OFF", 1.5f);
                    } else if (devMenuSelection == 47) {
                        devToggleVignette = !devToggleVignette;
                        renderer.setVignette(devToggleVignette);
                        showLog(devToggleVignette ? "VIGNETTE: ON" : "VIGNETTE: OFF", 1.5f);
                    } else if (devMenuSelection == 48) {
                        devForceBossSpawn = !devForceBossSpawn;
                        if (devForceBossSpawn && state == STATE_PLAYING) {
                            spawnBoss();
                            bossActive = true;
                            showLog("BOSS FORCED!", 2.0f);
                            devForceBossSpawn = false;
                        }
                        showLog(devForceBossSpawn ? "FORCE BOSS: READY" : "FORCE BOSS: OFF", 1.5f);
                    } else if (devMenuSelection == 49) {
                        devTriggerCutscene = !devTriggerCutscene;
                        if (devTriggerCutscene && state == STATE_PLAYING) {
                            state = STATE_CUTSCENE;
                            inCutscene = true;
                            showLog("CUTSCENE TRIGGERED!", 2.0f);
                            devTriggerCutscene = false;
                        }
                        showLog(devTriggerCutscene ? "CUTSCENE: READY" : "CUTSCENE: OFF", 1.5f);
                    } else if (devMenuSelection == 50) {
                        devRandomizeDebris = !devRandomizeDebris;
                        if (devRandomizeDebris && state == STATE_PLAYING) {
                            for (auto& d : debris) {
                                d.x = 100.0f + rand() % 824;
                                d.y = 100.0f + rand() % 568;
                                d.vx = (rand() % 200 - 100) * 1.0f;
                                d.vy = (rand() % 200 - 100) * 1.0f;
                            }
                            showLog("DEBRIS RANDOMIZED!", 2.0f);
                            devRandomizeDebris = false;
                        }
                        showLog(devRandomizeDebris ? "RANDOMIZE: READY" : "RANDOMIZE: OFF", 1.5f);
                    } else if (devMenuSelection == 51) {
                        devHealPlayer = !devHealPlayer;
                        if (devHealPlayer && state == STATE_PLAYING) {
                            player.lives = 3;
                            player.reset(player.x, player.y);
                            player.invulnerable = true;
                            player.invincibilityTimer = 5.0f;
                            if (coOpEnabled && player2Joined) {
                                player2.lives = 3;
                                player2.alive = true;
                                player2.reset(player2.x, player2.y);
                            }
                            showLog("PLAYER HEALED!", 2.0f);
                            devHealPlayer = false;
                        }
                        showLog(devHealPlayer ? "HEAL: READY" : "HEAL PLAYER: OFF", 1.5f);
                    } else if (devMenuSelection == 52) {
                        devToggleVsync = !devToggleVsync;
                        showLog(devToggleVsync ? "V-SYNC: ON (N/A)" : "V-SYNC: OFF", 1.5f);
                    } else if (devMenuSelection == 53) {
                        devShowEntityCount = !devShowEntityCount;
                        showLog(devShowEntityCount ? "ENTITY COUNT: SHOWN" : "ENTITY COUNT: HIDDEN", 1.5f);
                    } else if (devMenuSelection == 54) {
                        devInstantKill = !devInstantKill;
                        if (devInstantKill && state == STATE_PLAYING) {
                            for (auto& d : debris) {
                                if (d.active) {
                                    d.active = false;
                                    score += 200;
                                    for (int i = 0; i < 10; i++) {
                                        float angle = static_cast<float>(i) * 3.14159f / 5.0f;
                                        particles.push_back(Particle(d.x, d.y, angle, 100.0f));
                                    }
                                }
                            }
                            showLog("ALL DESTROYED!", 2.0f);
                            devInstantKill = false;
                        }
                        showLog(devInstantKill ? "INSTANT KILL: READY" : "INSTANT KILL: OFF", 1.5f);
                    } else if (devMenuSelection == 55) {
                        devDoubleScore = !devDoubleScore;
                        showLog(devDoubleScore ? "2X SCORE: ON" : "2X SCORE: OFF", 1.5f);
                    } else if (devMenuSelection == 56) {
                        devSpawnSecret = !devSpawnSecret;
                        if (devSpawnSecret && state == STATE_PLAYING) {
                            for (int i = 0; i < 5; i++) {
                                secrets.push_back(Secret(100 + rand() % 824, 100 + rand() % 568, rand() % 3, 0));
                            }
                            showLog("SECRETS SPAWNED!", 2.0f);
                            devSpawnSecret = false;
                        }
                        showLog(devSpawnSecret ? "SPAWN SECRET: READY" : "SPAWN SECRET: OFF", 1.5f);
                    } else if (devMenuSelection == 57) {
                        devClearPowerups = !devClearPowerups;
                        if (devClearPowerups && state == STATE_PLAYING) {
                            powerUps.clear();
                            showLog("POWERUPS CLEARED!", 2.0f);
                            devClearPowerups = false;
                        }
                        showLog(devClearPowerups ? "CLEAR POWERUPS: READY" : "CLEAR POWERUPS: OFF", 1.5f);
                    } else if (devMenuSelection == 58) {
                        devExplodeAll = !devExplodeAll;
                        if (devExplodeAll && state == STATE_PLAYING) {
                            for (auto& d : debris) {
                                d.active = false;
                                for (int i = 0; i < 8; i++) {
                                    float angle = static_cast<float>(i) * 3.14159f / 4.0f;
                                    particles.push_back(Particle(d.x, d.y, angle, 120.0f));
                                }
                            }
                            showLog("ALL EXPLODED!", 2.0f);
                            devExplodeAll = false;
                        }
                        showLog(devExplodeAll ? "EXPLODE ALL: READY" : "EXPLODE ALL: OFF", 1.5f);
                    } else if (devMenuSelection == 59) {
                        devSlowMotion = !devSlowMotion;
                        timeScaleDev = devSlowMotion ? 0.3f : 1.0f;
                        showLog(devSlowMotion ? "SLOW MOTION: ON" : "SLOW MOTION: OFF", 1.5f);
                    } else if (devMenuSelection == 60) {
                        devFastForward = !devFastForward;
                        timeScaleDev = devFastForward ? 3.0f : 1.0f;
                        showLog(devFastForward ? "FAST FORWARD: ON" : "FAST FORWARD: OFF", 1.5f);
                    } else if (devMenuSelection == 61) {
                        devTeleportRandom = !devTeleportRandom;
                        if (devTeleportRandom && state == STATE_PLAYING) {
                            player.x = 100.0f + rand() % 824;
                            player.y = 100.0f + rand() % 568;
                            showLog("TELEPORTED!", 2.0f);
                            devTeleportRandom = false;
                        }
                        showLog(devTeleportRandom ? "TELEPORT: READY" : "TELEPORT RANDOM: OFF", 1.5f);
                    } else if (devMenuSelection == 62) {
                        devGodModeP2 = !devGodModeP2;
                        showLog(devGodModeP2 ? "P2 GOD MODE: ON" : "P2 GOD MODE: OFF", 1.5f);
                    } else if (devMenuSelection == 63) {
                        devUnlockAllLevels = !devUnlockAllLevels;
                        showLog(devUnlockAllLevels ? "LEVELS UNLOCKED!" : "UNLOCK LEVELS: OFF", 1.5f);
                    } else if (devMenuSelection == 64) {
                        devKillPlayer = !devKillPlayer;
                        if (devKillPlayer && state == STATE_PLAYING && !player.isDead()) {
                            player.alive = false;
                            lives--;
                            showLog("PLAYER KILLED!", 2.0f);
                            devKillPlayer = false;
                        }
                        showLog(devKillPlayer ? "KILL: READY" : "KILL PLAYER: OFF", 1.5f);
                    } else if (devMenuSelection == 65) {
                        devRespawnDebris = !devRespawnDebris;
                        if (devRespawnDebris && state == STATE_PLAYING) {
                            for (int i = 0; i < 10; i++) spawnDebris();
                            showLog("DEBRIS RESPAWNED!", 2.0f);
                            devRespawnDebris = false;
                        }
                        showLog(devRespawnDebris ? "RESPAWN: READY" : "RESPAWN DEBRIS: OFF", 1.5f);
                    } else if (devMenuSelection == 66) {
                        devMaxPowerups = !devMaxPowerups;
                        if (devMaxPowerups && state == STATE_PLAYING) {
                            for (int i = 0; i < 5; i++) {
                                PowerUpType t = static_cast<PowerUpType>(rand() % POWERUP_COUNT);
                                powerUps.push_back(PowerUp(player.x + rand() % 100 - 50, player.y + rand() % 100 - 50, t, 0));
                            }
                            showLog("POWERUPS MAXED!", 2.0f);
                            devMaxPowerups = false;
                        }
                        showLog(devMaxPowerups ? "MAX PWR: READY" : "MAX POWERUPS: OFF", 1.5f);
                    } else if (devMenuSelection == 67) {
                        devInvulnerable = !devInvulnerable;
                        player.invincibilityTimer = devInvulnerable ? 999.0f : 0.0f;
                        showLog(devInvulnerable ? "INVULNERABLE: ON" : "INVULNERABLE: OFF", 1.5f);
                    }
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_OMEGA_MENU) {
                    // Omega menu - toggle co-op LIVE during gameplay
                    coOpEnabled = !coOpEnabled;
                    char msg[64];
                    
                    if (coOpEnabled) {
                        // Enable co-op live during game
                        if (state == STATE_PLAYING && !player2Joined) {
                            player2Joined = true;
                            player2.alive = true;
                            player2.reset(256, 384);
                            player2.useRecoil = (controlScheme == 1);
                            player2.lives = lives;
                            
                            // P2 JOIN EFFECT
                            renderer.setScreenShake(8.0f, 0.5f);
                            renderer.setFlash(1.0f, 0.5f);
                            for (int i = 0; i < 25; i++) {
                                float angle = static_cast<float>(i) * 3.14159f * 2.0f / 25.0f;
                                particles.push_back(Particle(256, 384, angle, 150.0f));
                            }
                            // Make drops available to both
                            for (auto& p : powerUps) p.claimedBy = 0;
                            for (auto& s : secrets) s.claimedBy = 0;
                            
                            showLog("P2 JOINED LIVE!", 2.0f);
                            audio.playSound(SOUND_P2_JOIN);
                            snprintf(msg, sizeof(msg), "CO-OP: ON (LIVE)");
                        } else {
                            snprintf(msg, sizeof(msg), "CO-OP: ON (WILL JOIN)");
                        }
                    } else {
                        // Disable co-op live during game
                        if (state == STATE_PLAYING && player2Joined) {
                            player2Joined = false;
                            player2.alive = false;
                            showLog("P2 REMOVED!", 2.0f);
                            snprintf(msg, sizeof(msg), "CO-OP: OFF (REMOVED)");
                        } else {
                            snprintf(msg, sizeof(msg), "CO-OP: OFF");
                        }
                    }
                    showLog(msg, 2.0f);
                    audio.playSound(SOUND_POWERUP);
                } else if (state == STATE_MENU) {
                    // Handle menu selection
                    if (inOptionsMenu) {
                        // In options menu - check if selecting BACK
                        if (optionsSelection == 7) {
                            inOptionsMenu = false;
                            optionsSelection = 0;
                            audio.playSound(SOUND_POWERUP);
                        }
                    } else {
                        if (menuSelection == 0) {
                            startGame(); // Start game
                        } else if (menuSelection == 1) {
                            state = STATE_LANGUAGE; // Language select
                            selectedLanguage = 0;
                        } else if (menuSelection == 2) {
                            // Options - enter options menu
                            inOptionsMenu = true;
                            optionsSelection = 0;
                            audio.playSound(SOUND_POWERUP);
                        } else if (menuSelection == 3) {
                            // Controls - show proper controls screen
                            state = STATE_CONTROLS;
                            audio.playSound(SOUND_POWERUP);
                        } else if (menuSelection == 4) {
                            // Dev/Debug menu (hidden)
                            audio.playSound(SOUND_POWERUP);
                        } else if (menuSelection == 5) {
                            // OMEGA MENU - WARNING: DANGEROUS/BROKEN
                            // Enable co-op (currently broken/janky)
                            coOpEnabled = !coOpEnabled;
                            char msg[64];
                            snprintf(msg, sizeof(msg), "CO-OP: %s", coOpEnabled ? "ON" : "OFF");
                            showLog(msg, 2.0f);
                        } else if (menuSelection == 6) {
                            running = false; // Quit
                        }
                    }
                } else if (state == STATE_CUTSCENE) {
                    // Skip to end of cutscene
                    currentCutsceneLine = static_cast<int>(cutsceneLines.size());
                    cutsceneTimer = 0;
                } else if (state == STATE_LEVEL_PREVIEW) {
                    // Proceed to level from preview
                    proceedFromLevelPreview();
                } else if (state == STATE_GAMEOVER || state == STATE_VICTORY) {
                    // Retry - restart game directly (with 1 second delay to prevent accidents)
                    if (SDL_GetTicks() - gameOverStartTime > 1000) {
                        addHighScore(score);
                        startGame();
                        audio.playSound(SOUND_POWERUP);
                    }
                } else if (state == STATE_PLAYING && !player.isDead()) {
                    // Player 1 shooting with power-up handling
                    int p1Multi = player.getMultiShotLevel();
                    if (p1Multi >= 1) {
                        // Multi-shot: 1-4 bullets based on level (NOT timer-based, stacks)
                        Bullet b1 = player.shoot();
                        if (b1.active) {
                            b1.vx = std::cos(player.angle) * 600.0f;
                            b1.vy = std::sin(player.angle) * 600.0f;
                            bullets.push_back(b1);
                            
                            // Multi-shot: level 2 = +2 bullets (spread), level 3 = +3, level 4 = +4
                            if (p1Multi >= 2) {
                                Bullet b2 = Bullet(player.x, player.y, player.angle - 0.25f, 0);
                                b2.vx = std::cos(player.angle - 0.25f) * 600.0f;
                                b2.vy = std::sin(player.angle - 0.25f) * 600.0f;
                                bullets.push_back(b2);
                            }
                            if (p1Multi >= 3) {
                                Bullet b3 = Bullet(player.x, player.y, player.angle + 0.25f, 0);
                                b3.vx = std::cos(player.angle + 0.25f) * 600.0f;
                                b3.vy = std::sin(player.angle + 0.25f) * 600.0f;
                                bullets.push_back(b3);
                            }
                            if (p1Multi >= 4) {
                                Bullet b4 = Bullet(player.x, player.y, player.angle - 0.5f, 0);
                                b4.vx = std::cos(player.angle - 0.5f) * 600.0f;
                                b4.vy = std::sin(player.angle - 0.5f) * 600.0f;
                                bullets.push_back(b4);
                                Bullet b5 = Bullet(player.x, player.y, player.angle + 0.5f, 0);
                                b5.vx = std::cos(player.angle + 0.5f) * 600.0f;
                                b5.vy = std::sin(player.angle + 0.5f) * 600.0f;
                                bullets.push_back(b5);
                            }
                            
                            audio.playSoundVaried(SOUND_SHOOT);
                        }
                    } else if (player.hasAutoTarget()) {
                        // Auto-target: find nearest debris OR boss and shoot at it
                        float targetAngle = player.angle;
                        float closestDist = 99999.0f;
                        // Check debris
                        for (const auto& d : debris) {
                            if (!d.active) continue;
                            float dx = d.x - player.x;
                            float dy = d.y - player.y;
                            float dist = std::sqrt(dx*dx + dy*dy);
                            if (dist < closestDist) {
                                closestDist = dist;
                                targetAngle = std::atan2(dy, dx);
                            }
                        }
                        // Also check bosses (they take priority if closer)
                        for (const auto& b : bosses) {
                            if (!b.active || b.health <= 0) continue;
                            float dx = b.x - player.x;
                            float dy = b.y - player.y;
                            float dist = std::sqrt(dx*dx + dy*dy);
                            if (dist < closestDist) {
                                closestDist = dist;
                                targetAngle = std::atan2(dy, dx);
                            }
                        }
                        Bullet b = Bullet(player.x, player.y, targetAngle, 0);
                        b.vx = std::cos(targetAngle) * 600.0f;
                        b.vy = std::sin(targetAngle) * 600.0f;
                        bullets.push_back(b);
                        audio.playSoundVaried(SOUND_SHOOT);
                    } else if (player.hasSpreadShot()) {
                        // Spread shot - 5 bullets in wide fan
                        for (int i = 0; i < 5; i++) {
                            float angle = player.angle + (i - 2) * 0.25f; // -0.5, -0.25, 0, +0.25, +0.5
                            Bullet b = Bullet(player.x, player.y, angle, 0);
                            bullets.push_back(b);
                        }
                        audio.playSoundVaried(SOUND_SHOOT);
                    } else {
                        Bullet b = player.shoot();
                        if (b.active) {
                            bullets.push_back(b);
                            audio.playSoundVaried(SOUND_SHOOT);
                        }
                    }
                }
            } else if (event.key.keysym.sym >= SDLK_a && event.key.keysym.sym <= SDLK_z) {
                // Any letter key skips boot sequence
                if (state == STATE_BOOT) {
                    state = STATE_LANGUAGE;
                }
            }
        }
    }

    if (state != STATE_PLAYING) return;

    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    
    // Apply control scheme setting
    if (controlScheme == 0) {
        // Classic - use thrust, no recoil
        player.setThrust(keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]);
        player.setUseRecoil(false);
    } else {
        // Shoot-to-move - thrust is disabled, shooting provides movement (recoil)
        player.setThrust(false);
        player.setUseRecoil(true);
    }
    player.setRotateLeft(keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]);
    player.setRotateRight(keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]);
    
    // Handle P2 joining and respawning - OUTSIDE of alive check so it works when dead
    if (coOpEnabled && state == STATE_PLAYING && !player.isDead()) {
        // Enter/Return to join or respawn P2
        if (keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER]) {
            if (!player2Joined) {
                // P2 joining for first time
                player2Joined = true;
                player2.alive = true;
                player2.reset(256, 384);
                player2.useRecoil = (controlScheme == 1);
                player2.lives = lives; // Initialize P2 lives when joining
                
                // P2 JOIN EFFECT - screen shake, flash and particle burst!
                renderer.setScreenShake(8.0f, 0.5f);
                renderer.setFlash(1.0f, 0.5f);
                for (int i = 0; i < 25; i++) {
                    float angle = static_cast<float>(i) * 3.14159f * 2.0f / 25.0f;
                    particles.push_back(Particle(256, 384, angle, 150.0f));
                }
                
                // Make all existing drops available to both players
                for (auto& p : powerUps) p.claimedBy = 0;
                for (auto& s : secrets) s.claimedBy = 0;
                
                showLog("P2 JOINED!", 2.0f);
                audio.playSound(SOUND_P2_JOIN);
            } else if (player2.isDead() && player2.lives > 0) {
                // P2 respawning after death (only if they have lives left)
                player2.alive = true;
                player2.reset(256, 384);
                player2.useRecoil = (controlScheme == 1);
                
                // Respawn effect
                // P2 RESPAWN EFFECT - screen shake, flash and particle burst!
                renderer.setScreenShake(5.0f, 0.3f);
                renderer.setFlash(0.8f, 0.3f);
                for (int i = 0; i < 15; i++) {
                    float angle = static_cast<float>(i) * 3.14159f * 2.0f / 15.0f;
                    particles.push_back(Particle(256, 384, angle, 100.0f));
                }
                
                showLog("P2 RESPAWNED!", 1.5f);
                audio.playSound(SOUND_P2_RESPAWN);
            }
        }
    }
    
    // P2 controls - only when alive
    if (coOpEnabled && player2Joined && !player2.isDead()) {
        // Apply control scheme to player 2
        if (controlScheme == 0) {
            // Scheme 0: NumPad for rotation, W/Up for thrust (no recoil)
            player2.setThrust(keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_KP_8]);
            player2.setUseRecoil(false);
        } else {
            // Scheme 1: Arrow keys for all controls (with recoil)
            player2.setThrust(keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_KP_8]);
            player2.setUseRecoil(true);
        }
        player2.setRotateLeft(keys[SDL_SCANCODE_KP_4] || keys[SDL_SCANCODE_J]);
        player2.setRotateRight(keys[SDL_SCANCODE_KP_6] || keys[SDL_SCANCODE_L]);
        
        // P2 shooting - Right Shift or Right Ctrl
        if (keys[SDL_SCANCODE_RSHIFT] || keys[SDL_SCANCODE_RCTRL]) {
            int p2Multi = player2.getMultiShotLevel();
            if (p2Multi >= 1) {
                // Multi-shot: 1-4 bullets based on level (NOT timer-based, stacks)
                Bullet b1 = player2.shoot();
                if (b1.active) {
                    b1.owner = 1;
                    b1.vx = std::cos(player2.angle) * 600.0f;
                    b1.vy = std::sin(player2.angle) * 600.0f;
                    bullets.push_back(b1);
                    
                    // Multi-shot: level 2 = +2 bullets (spread), level 3 = +3, level 4 = +4
                    if (p2Multi >= 2) {
                        Bullet b2 = Bullet(player2.x, player2.y, player2.angle - 0.25f, 1);
                        b2.vx = std::cos(player2.angle - 0.25f) * 600.0f;
                        b2.vy = std::sin(player2.angle - 0.25f) * 600.0f;
                        bullets.push_back(b2);
                    }
                    if (p2Multi >= 3) {
                        Bullet b3 = Bullet(player2.x, player2.y, player2.angle + 0.25f, 1);
                        b3.vx = std::cos(player2.angle + 0.25f) * 600.0f;
                        b3.vy = std::sin(player2.angle + 0.25f) * 600.0f;
                        bullets.push_back(b3);
                    }
                    if (p2Multi >= 4) {
                        Bullet b4 = Bullet(player2.x, player2.y, player2.angle - 0.5f, 1);
                        b4.vx = std::cos(player2.angle - 0.5f) * 600.0f;
                        b4.vy = std::sin(player2.angle - 0.5f) * 600.0f;
                        bullets.push_back(b4);
                        Bullet b5 = Bullet(player2.x, player2.y, player2.angle + 0.5f, 1);
                        b5.vx = std::cos(player2.angle + 0.5f) * 600.0f;
                        b5.vy = std::sin(player2.angle + 0.5f) * 600.0f;
                        bullets.push_back(b5);
                    }
                    
                    audio.playSoundVaried(SOUND_SHOOT);
                }
            } else if (player2.hasAutoTarget()) {
                // Auto-target: find nearest debris OR boss and shoot at it
                float targetAngle = player2.angle;
                float closestDist = 99999.0f;
                // Check debris
                for (const auto& d : debris) {
                    if (!d.active) continue;
                    float dx = d.x - player2.x;
                    float dy = d.y - player2.y;
                    float dist = std::sqrt(dx*dx + dy*dy);
                    if (dist < closestDist) {
                        closestDist = dist;
                        targetAngle = std::atan2(dy, dx);
                    }
                }
                // Also check bosses (they take priority if closer)
                for (const auto& b : bosses) {
                    if (!b.active || b.health <= 0) continue;
                    float dx = b.x - player2.x;
                    float dy = b.y - player2.y;
                    float dist = std::sqrt(dx*dx + dy*dy);
                    if (dist < closestDist) {
                        closestDist = dist;
                        targetAngle = std::atan2(dy, dx);
                    }
                }
                Bullet b = Bullet(player2.x, player2.y, targetAngle, 1);
                b.vx = std::cos(targetAngle) * 600.0f;
                b.vy = std::sin(targetAngle) * 600.0f;
                b.owner = 1;
                bullets.push_back(b);
                audio.playSoundVaried(SOUND_SHOOT);
            } else if (player2.hasSpreadShot()) {
                // Spread shot - 5 bullets in wide fan
                for (int i = 0; i < 5; i++) {
                    float angle = player2.angle + (i - 2) * 0.25f;
                    Bullet b = Bullet(player2.x, player2.y, angle, 1);
                    bullets.push_back(b);
                }
                audio.playSoundVaried(SOUND_SHOOT);
            } else {
                Bullet b = player2.shoot();
                if (b.active) {
                    b.owner = 1; // Mark as player 2's bullet
                    bullets.push_back(b);
                    audio.playSoundVaried(SOUND_SHOOT);
                }
            }
        }
    }
}

void Game::spawnPowerUp(float x, float y, int owner) {
    // 25% chance to spawn a power-up when debris is destroyed
    if (rand() % 100 < 25) {
        PowerUpType type = static_cast<PowerUpType>(rand() % POWERUP_COUNT);
        powerUps.push_back(PowerUp(x, y, type, owner));
    }
}

void Game::handleCoOpInput() {
    // This is handled inline in handleInput for simplicity
}

void Game::startGame() {
    score = 0;
    // Reset individual player scores
    player.score = 0;
    player.lives = lives;
    player2.score = 0;
    player2.lives = lives;
    
    // Reset omega modes at game start (or keep enabled based on preference)
    // Currently keeping them enabled so players can use across games
    // But reset the renderer states to match
    renderer.setHardcoreMode(hardcoreModeEnabled);
    renderer.setInfiniteBosses(infiniteBossesEnabled);
    renderer.setChaosMode(chaosModeEnabled);
    
    // Apply omega mode effects at game start
    if (hardcoreModeEnabled) {
        // Hardcore: start with 1 life instead of 3
        player.lives = 1;
        lives = 1;
        showLog("HARDCORE: 1 LIFE!", 2.0f);
        // Hardcore visual: red flash
        renderer.setFlash(0.5f, 0.3f);
        renderer.setColorPalette(PALETTE_RED_BLACK);
    }
    if (chaosModeEnabled) {
        // Chaos: spawn extra debris immediately
        for (int i = 0; i < 15; i++) {
            float angle = static_cast<float>(rand() % 360) * 3.14159f / 180.0f;
            float dist = 100.0f + static_cast<float>(rand() % 200);
            debris.push_back(Debris(256 + cos(angle) * dist, 384 + sin(angle) * dist, angle, 50.0f + rand() % 50, 1 + rand() % 2, rand() % 4));
        }
        showLog("CHAOS: EXTRA DEBRIS!", 2.0f);
        // Chaos visual: screen shake
        renderer.setScreenShake(10.0f, 0.5f);
        renderer.setColorPalette(PALETTE_ORANGE_BLACK);
    }
    if (infiniteBossesEnabled) {
        // Infinite Bosses visual: purple tint
        renderer.setColorPalette(PALETTE_PURPLE_BLACK);
    }
    
    // Reset color palette to normal for regular gameplay after omega mode effects
    renderer.setColorPalette(PALETTE_WHITE_BLACK);
    
    // Reset options state
    optionsFromPause = false;
    
    // Apply difficulty settings
    if (difficulty == 0) {
        // Easy - 5 lives, handled below
        lives = 5;
    } else if (difficulty == 1) {
        // Normal - 3 lives
        lives = 3;
    } else {
        // Hard - 1 life
        lives = 1;
    }
    level = 1;
    secretsFound = 0;
    totalSecrets = 3;
    totalSecretsCollected = 0;
    logsShown = 0;
    player.reset(512, 384);
    bullets.clear();
    debris.clear();
    secrets.clear();
    particles.clear();
    bossBullets.clear();
    bosses.clear();
    
    for (int i = 0; i < 7; i++) {
        spawnDebris();
    }
    for (int i = 0; i < 3; i++) {
        spawnSecret();
    }
    
    // INTRO CUTSCENE - Story setup with cinematic effects
    state = STATE_CUTSCENE;
    inCutscene = true;
    cutsceneCharacter = 0; // Track speaker type
    
    // Disable post-processing during cutscene for clean text
    renderer.setCutsceneMode(true);
    
    // Set mystery-themed palette and background for intro
    renderer.setColorPalette(PALETTE_CYAN_BLACK);
    renderer.setCutsceneBgStyle(1); // Station interior style
    renderer.setCutsceneCharacter(0); // Transmission icon
    
    // Play cutscene transmission sound
    audio.playSound(SOUND_CUTSCENE_TRANSMISSION);
    
    // Use translated intro lines based on selected language
    const char* introLines[6];
    introLines[0] = L(selectedLanguage, TXT_INTRO_YEAR_2147);
    introLines[1] = L(selectedLanguage, TXT_INTRO_FORGOTTEN_STATION);
    introLines[2] = L(selectedLanguage, TXT_INTRO_847_CREW);
    introLines[3] = L(selectedLanguage, TXT_INTRO_COMPANY_SEALED);
    introLines[4] = L(selectedLanguage, TXT_INTRO_SOMEONE_KNOW);
    introLines[5] = L(selectedLanguage, TXT_INTRO_MISSION);
    startCutscene(introLines, 6, 3.5f);
    
    // Play intense music for intro
    audio.setMusicIntensity(7);
}

void Game::showLog(const char* text, float duration) {
    currentLog = text;
    logTimer = duration;
}

void Game::startCutscene(const char* lines[], int lineCount, float durationPerLine) {
    inCutscene = true;
    cutsceneLines.clear();
    for (int i = 0; i < lineCount; i++) {
        cutsceneLines.push_back(lines[i]);
    }
    currentCutsceneLine = 0;
    cutsceneTimer = durationPerLine;
    cutsceneDuration = durationPerLine;
    currentLog = cutsceneLines[0];
    audio.stopMusic();
    
    // Reset subtitle typing effect for new cutscene
    renderer.resetSubtitleTyping();
}

void Game::showStoryCutsceneForLevel() {
    // Show story as proper cutscene instead of log
    state = STATE_CUTSCENE;
    inCutscene = true;
    renderer.setCutsceneMode(true);
    
    // Set character based on story type and track it (using types 0-9 for variety)
    // Types 0-4: transmission, captain, AI, warning, data
    // Types 5-9: drone, emergency, corporate, alien, system
    if (level >= 16) {
        renderer.setCutsceneCharacter(9); // System Log
        cutsceneCharacter = 9;
    } else if (level >= 13) {
        renderer.setCutsceneCharacter(8); // Unknown Alien Signal
        cutsceneCharacter = 8;
    } else if (level >= 10 && level <= 12) {
        renderer.setCutsceneCharacter(2); // AI Core
        cutsceneCharacter = 2;
    } else if (level >= 8) {
        renderer.setCutsceneCharacter(7); // Corporate Rep
        cutsceneCharacter = 7;
    } else if (level >= 6) {
        renderer.setCutsceneCharacter(6); // Emergency Broadcast
        cutsceneCharacter = 6;
    } else if (level >= 4) {
        renderer.setCutsceneCharacter(5); // Survey Drone
        cutsceneCharacter = 5;
    } else if (level >= 3) {
        renderer.setCutsceneCharacter(1); // Captain's log
        cutsceneCharacter = 1;
    } else if (level >= 2) {
        renderer.setCutsceneCharacter(3); // Warning System
        cutsceneCharacter = 3;
        // Trigger shake for warning
        renderer.triggerCutsceneShake(10.0f, 0.3f);
    } else {
        renderer.setCutsceneCharacter(0); // General transmission
        cutsceneCharacter = 0;
    }
    
    // Play cutscene sound based on character type
    if (cutsceneCharacter == 1) audio.playSound(SOUND_CUTSCENE_LOG);
    else if (cutsceneCharacter == 2) audio.playSound(SOUND_CUTSCENE_AI);
    else if (cutsceneCharacter == 3) audio.playSound(SOUND_CUTSCENE_WARNING);
    else if (cutsceneCharacter == 4) audio.playSound(SOUND_CUTSCENE_DATA);
    else if (cutsceneCharacter == 5) audio.playSound(SOUND_CUTSCENE_DRONE);
    else if (cutsceneCharacter == 6) audio.playSound(SOUND_CUTSCENE_EMERGENCY);
    else if (cutsceneCharacter == 7) audio.playSound(SOUND_CUTSCENE_CORPORATE);
    else if (cutsceneCharacter == 8) audio.playSound(SOUND_CUTSCENE_ALIEN);
    else if (cutsceneCharacter == 9) audio.playSound(SOUND_CUTSCENE_SYSTEM);
    else audio.playSound(SOUND_CUTSCENE_TRANSMISSION);
    
    // Set palette based on level depth
    if (level <= 3) {
        renderer.setColorPalette(PALETTE_CYAN_BLACK);
    } else if (level <= 6) {
        renderer.setColorPalette(PALETTE_ORANGE_BLACK);
    } else if (level <= 9) {
        renderer.setColorPalette(PALETTE_RED_BLACK);
    } else if (level <= 12) {
        renderer.setColorPalette(PALETTE_PURPLE_BLACK);
    } else {
        renderer.setColorPalette(PALETTE_WHITE_BLACK);
    }
    
    const char** lines = new const char*[3];
    int numLines = 0;
    float duration = 3.5f;
    
    // Use translations for story content based on level
    if (level == 2) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL2_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL2_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL2_3);
        numLines = 3;
    } else if (level == 3) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL3_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL3_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL3_3);
        numLines = 3;
    } else if (level == 4) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL4_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL4_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL4_3);
        numLines = 3;
    } else if (level == 5) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL5_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL5_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL5_3);
        numLines = 3;
    } else if (level == 6) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL6_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL6_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL6_3);
        numLines = 3;
    } else if (level == 7) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL7_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL7_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL7_3);
        numLines = 3;
    } else if (level == 8) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL8_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL8_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL8_3);
        numLines = 3;
    } else if (level == 9) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL9_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL9_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL9_3);
        numLines = 3;
    } else if (level == 10) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL10_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL10_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL10_3);
        numLines = 3;
    } else if (level == 11) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL11_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL11_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL11_3);
        numLines = 3;
    } else if (level == 12) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL12_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL12_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL12_3);
        numLines = 3;
    } else if (level == 13) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL13_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL13_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL13_3);
        numLines = 3;
    } else if (level == 14) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL14_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL14_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL14_3);
        numLines = 3;
    } else if (level == 15) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL15_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL15_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL15_3);
        numLines = 3;
    } else if (level == 16) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL16_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL16_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL16_3);
        numLines = 3;
    } else if (level == 17) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL17_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL17_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL17_3);
        numLines = 3;
    } else if (level == 18) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL18_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL18_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL18_3);
        numLines = 3;
    } else if (level == 19) {
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL19_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL19_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL19_3);
        numLines = 3;
    } else {
        // Level 20+ - victory path
        lines[0] = L(selectedLanguage, TXT_STORY_LEVEL20_1);
        lines[1] = L(selectedLanguage, TXT_STORY_LEVEL20_2);
        lines[2] = L(selectedLanguage, TXT_STORY_LEVEL20_3);
        numLines = 3;
    }
    
    startCutscene(lines, numLines, duration);
    logsShown = level;
    
    // Update music intensity
    int musicIntensity = 1;
    if (level >= 2) musicIntensity = 2;
    if (level >= 4) musicIntensity = 3;
    if (level >= 6) musicIntensity = 4;
    if (level >= 9) musicIntensity = 5;
    if (level >= 12) musicIntensity = 6;
    if (level >= 15) musicIntensity = 7;
    audio.setMusicIntensity(musicIntensity);
    
    delete[] lines;
}

void Game::proceedFromLevelPreview() {
    // Start the actual level
    level++;
    for (int i = 0; i < 5 + level * 2; i++) {
        spawnDebris();
    }
    for (int i = 0; i < 3; i++) {
        spawnSecret();
    }

    // Check for boss - if boss, spawnBoss will handle the cutscene state
    if (level % 3 == 0 && level > 0) {
        spawnBoss();
        bossActive = true;
        // spawnBoss already sets up the cutscene state properly
    } else if (infiniteBossesEnabled && level > 0) {
        // Infinite Bosses mode: spawn boss on every level!
        spawnBoss();
        bossActive = true;
    } else {
        // Show story cutscene for non-boss levels
        // IMPORTANT: Don't reset cutscene mode here - showStoryCutsceneForLevel()
        // starts a new cutscene that needs to play out before transitioning to gameplay
        showStoryCutsceneForLevel();
        // Cutscene will automatically transition to STATE_PLAYING when finished
        // in updateCutscene() - no manual intervention needed
    }
}

bool Game::isTypingInProgress() const {
    // Check if typing effect is still showing characters
    const std::string& text = currentLog;
    return renderer.isTypingInProgress(text.length());
}

void Game::updateCutscene(float deltaTime) {
    if (!inCutscene) return;
    
    // Check if typing is still in progress - don't advance cutscene while typing
    if (isTypingInProgress()) {
        return; // Wait for typing to complete
    }
    
    cutsceneTimer -= deltaTime;
    if (cutsceneTimer <= 0) {
        currentCutsceneLine++;
        if (currentCutsceneLine >= static_cast<int>(cutsceneLines.size())) {
            // Cutscene ended - re-enable post-processing for gameplay
            inCutscene = false;
            renderer.setCutsceneMode(false);
            
            // Determine what comes after cutscene
            if (level >= 20 && totalSecretsCollected >= 40) {
                state = STATE_VICTORY;
                gameOverStartTime = SDL_GetTicks();
            } else if (lives <= 0) {
                state = STATE_GAMEOVER;
                gameOverStartTime = SDL_GetTicks();
            } else {
                // Resume gameplay
                renderer.setColorPalette(PALETTE_WHITE_BLACK);
                renderer.setCutsceneBgStyle(0);
                
                state = STATE_PLAYING;
                currentLog = L(selectedLanguage, TXT_SALVAGE_CONTRACT);
                logTimer = 4.0f;
                audio.playMusic();
                
                int musicIntensity = 1;
                if (level >= 2) musicIntensity = 2;
                if (level >= 4) musicIntensity = 3;
                if (level >= 6) musicIntensity = 4;
                if (level >= 9) musicIntensity = 5;
                if (level >= 12) musicIntensity = 6;
                if (level >= 15) musicIntensity = 7;
                audio.setMusicIntensity(musicIntensity);
            }
        } else {
            currentLog = cutsceneLines[currentCutsceneLine];
            cutsceneTimer = cutsceneDuration;
            // Reset subtitle typing effect for new line
            renderer.resetSubtitleTyping();
        }
    }
}

void Game::loadHighScores() {
    // Load single player high scores
    FILE* f = fopen("highscores.txt", "r");
    if (f) {
        for (int i = 0; i < 5; i++) {
            if (fscanf(f, "%d", &highScores[i]) != 1) highScores[i] = 0;
        }
        fclose(f);
    }
    // Load co-op high scores
    FILE* fc = fopen("highscores_coop.txt", "r");
    if (fc) {
        for (int i = 0; i < 5; i++) {
            if (fscanf(fc, "%d", &highScoresCoOp[i]) != 1) highScoresCoOp[i] = 0;
        }
        fclose(fc);
    }
    // Load co-op individual player scores
    FILE* fp1 = fopen("highscores_coop_p1.txt", "r");
    if (fp1) {
        for (int i = 0; i < 5; i++) {
            if (fscanf(fp1, "%d", &highScoresCoOpP1[i]) != 1) highScoresCoOpP1[i] = 0;
        }
        fclose(fp1);
    }
    FILE* fp2 = fopen("highscores_coop_p2.txt", "r");
    if (fp2) {
        for (int i = 0; i < 5; i++) {
            if (fscanf(fp2, "%d", &highScoresCoOpP2[i]) != 1) highScoresCoOpP2[i] = 0;
        }
        fclose(fp2);
    }
}

void Game::saveHighScores() {
    // Save single player high scores
    FILE* f = fopen("highscores.txt", "w");
    if (f) {
        for (int i = 0; i < 5; i++) {
            fprintf(f, "%d\n", highScores[i]);
        }
        fclose(f);
    }
    // Save co-op high scores
    FILE* fc = fopen("highscores_coop.txt", "w");
    if (fc) {
        for (int i = 0; i < 5; i++) {
            fprintf(fc, "%d\n", highScoresCoOp[i]);
        }
        fclose(fc);
    }
    // Save co-op individual player scores
    FILE* fp1 = fopen("highscores_coop_p1.txt", "w");
    if (fp1) {
        for (int i = 0; i < 5; i++) {
            fprintf(fp1, "%d\n", highScoresCoOpP1[i]);
        }
        fclose(fp1);
    }
    FILE* fp2 = fopen("highscores_coop_p2.txt", "w");
    if (fp2) {
        for (int i = 0; i < 5; i++) {
            fprintf(fp2, "%d\n", highScoresCoOpP2[i]);
        }
        fclose(fp2);
    }
}

void Game::addHighScore(int newScore) {
    if (newScore <= 0) return;
    
    // Add to single player high scores
    for (int i = 0; i < 5; i++) {
        if (newScore > highScores[i]) {
            for (int j = 4; j > i; j--) {
                highScores[j] = highScores[j-1];
            }
            highScores[i] = newScore;
            break;
        }
    }
    
    // Add to co-op high scores if co-op was active
    if (coOpEnabled && player2Joined) {
        // Combined score
        for (int i = 0; i < 5; i++) {
            if (newScore > highScoresCoOp[i]) {
                for (int j = 4; j > i; j--) {
                    highScoresCoOp[j] = highScoresCoOp[j-1];
                }
                highScoresCoOp[i] = newScore;
                break;
            }
        }
        // P1 individual score
        for (int i = 0; i < 5; i++) {
            if (player.score > highScoresCoOpP1[i]) {
                for (int j = 4; j > i; j--) {
                    highScoresCoOpP1[j] = highScoresCoOpP1[j-1];
                }
                highScoresCoOpP1[i] = player.score;
                break;
            }
        }
        // P2 individual score
        for (int i = 0; i < 5; i++) {
            if (player2.score > highScoresCoOpP2[i]) {
                for (int j = 4; j > i; j--) {
                    highScoresCoOpP2[j] = highScoresCoOpP2[j-1];
                }
                highScoresCoOpP2[i] = player2.score;
                break;
            }
        }
    }
    
    saveHighScores();
}

void Game::update(float deltaTime) {
    // Handle boot sequence auto-complete
    if (state == STATE_BOOT) {
        // After boot sequence completes, auto-transition to language select
        if (renderer.getBootTimer() > 9.0f) {
            renderer.resetBootTimer();
            state = STATE_LANGUAGE;
        }
        return;
    }
    
    // Handle cutscene state
    if (state == STATE_CUTSCENE) {
        // Check for typing sound - play subtle click when new characters appear
        // Only play when actually typing (not during pause between lines)
        if (isTypingInProgress() && renderer.checkAndResetTypingSound()) {
            audio.playSound(SOUND_TYPING);
        }
        updateCutscene(deltaTime);
        return;
    }
    
    if (state == STATE_LEVEL_PREVIEW) {
        // Level preview is handled via space key in handleInput
        return;
    }
    
    if (state != STATE_PLAYING) return;
    if (player.isDead() && (!coOpEnabled || !player2Joined || player2.isDead())) return;
    if (paused) return;

    player.update(deltaTime);
    
    // Update player 2 if co-op is active
    if (coOpEnabled && player2Joined && !player2.isDead()) {
        player2.update(deltaTime);
    }
    
    // Update power-ups
    for (auto& p : powerUps) {
        p.update(deltaTime);
    }
    
    // Remove inactive power-ups
    powerUps.erase(
        std::remove_if(powerUps.begin(), powerUps.end(),
            [](const PowerUp& p) { return !p.active; }),
        powerUps.end());
    
    // Play thrust sound and spawn thrust particles when thrusting
    static float thrustSoundTimer = 0.0f;
    if (player.thrusting) {
        thrustSoundTimer += deltaTime;
        if (thrustSoundTimer > 0.2f) {
            audio.playSound(SOUND_THRUST);
            thrustSoundTimer = 0.0f;
        }
        // Spawn thrust particles
        for (int i = 0; i < 2; i++) {
            float angle = player.angle + 3.14159f + (static_cast<float>(std::rand() % 40 - 20) / 20.0f * 0.3f);
            float speed = 40.0f + static_cast<float>(std::rand() % 60);
            particles.push_back(Particle(
                player.x - std::cos(player.angle) * 10.0f,
                player.y - std::sin(player.angle) * 10.0f,
                angle, speed));
        }
    } else {
        thrustSoundTimer = 0.2f;
    }

    for (auto& b : bullets) {
        if (b.active) {
            b.update(deltaTime);
            
            b.trailTimer += deltaTime;
            if (b.trailTimer > 0.02f) {
                b.trailTimer = 0;
                float angle = std::atan2(b.vy, b.vx) + 3.14159f + (static_cast<float>(std::rand() % 60 - 30) / 60.0f * 0.5f);
                float speed = 30.0f + static_cast<float>(std::rand() % 40);
                particles.push_back(Particle(b.x, b.y, angle, speed));
            }
        }
    }

    // Apply slow motion if player has it active
    float timeScale = timeScaleDev;
    if (player.isSlowMotion() || (coOpEnabled && player2Joined && player2.isSlowMotion())) {
        timeScale = 0.3f; // Slow down to 30% speed
    }
    
    for (auto& d : debris) {
        // Apply gravity mode - pull debris down
        if (gravityMode) {
            d.vy += 50.0f * deltaTime;
            // Also slow horizontal movement
            d.vx *= 0.98f;
        }
        // Apply freeze enemies - stop all movement
        if (freezeEnemies) {
            d.vx = 0;
            d.vy = 0;
        }
        d.update(deltaTime * timeScale);
    }

    for (auto& s : secrets) {
        s.update(deltaTime);
    }

    for (auto& p : particles) {
        p.update(deltaTime);
    }

    for (auto& boss : bosses) {
        // Apply freeze enemies - stop all movement
        if (freezeEnemies) {
            boss.vx = 0;
            boss.vy = 0;
            boss.angle += 0.5f * deltaTime; // Still rotate but don't move
        }
        boss.update(deltaTime * timeScale);
        
        if (boss.active && boss.health > 0) {
            boss.shootTimer += deltaTime * timeScale; // Use scaled time for slow motion
            
            float baseInterval = 1.5f - (level * 0.1f);
            if (baseInterval < 0.5f) baseInterval = 0.5f;
            
            if (boss.type == 0) {
                if (boss.shootTimer > baseInterval) {
                    boss.shootTimer = 0;
                    float angle = boss.getShootAngle(player.x, player.y);
                    float speed = 200.0f + level * 15.0f;
                    bossBullets.push_back(BossBullet(boss.x, boss.y, angle, speed));
                    audio.playSoundVaried(SOUND_SHOOT);
                }
            } else if (boss.type == 1) {
                float burstInterval = 0.2f;
                if (boss.shootTimer > baseInterval && boss.shootTimer < baseInterval + burstInterval * 3) {
                    if (fmod(boss.shootTimer, burstInterval) < deltaTime) {
                        float angle = boss.getShootAngle(player.x, player.y);
                        float speed = 250.0f + level * 20.0f;
                        bossBullets.push_back(BossBullet(boss.x, boss.y, angle, speed));
                        audio.playSoundVaried(SOUND_SHOOT);
                    }
                } else if (boss.shootTimer > baseInterval + burstInterval * 3) {
                    boss.shootTimer = 0;
                }
            } else {
                float tankInterval = 2.0f - (level * 0.1f);
                if (tankInterval < 0.8f) tankInterval = 0.8f;
                if (boss.shootTimer > tankInterval) {
                    boss.shootTimer = 0;
                    float baseAngle = boss.getShootAngle(player.x, player.y);
                    float speed = 180.0f + level * 10.0f;
                    bossBullets.push_back(BossBullet(boss.x, boss.y, baseAngle, speed));
                    bossBullets.push_back(BossBullet(boss.x, boss.y, baseAngle - 0.3f, speed));
                    bossBullets.push_back(BossBullet(boss.x, boss.y, baseAngle + 0.3f, speed));
                    audio.playSoundVaried(SOUND_SHOOT);
                }
            }
        }
    }

    for (auto& bb : bossBullets) {
        // Apply freeze enemies - stop all movement
        if (freezeEnemies) {
            bb.vx = 0;
            bb.vy = 0;
        }
        bb.update(deltaTime * timeScale);
    }

    bullets.erase(
        std::remove_if(bullets.begin(), bullets.end(), 
            [](const Bullet& b) { return !b.active; }),
        bullets.end());

    debris.erase(
        std::remove_if(debris.begin(), debris.end(),
            [](const Debris& d) { return !d.active; }),
        debris.end());

    secrets.erase(
        std::remove_if(secrets.begin(), secrets.end(),
            [](const Secret& s) { return !s.active || s.collected; }),
        secrets.end());

    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return !p.active; }),
        particles.end());

    bossBullets.erase(
        std::remove_if(bossBullets.begin(), bossBullets.end(),
            [](const BossBullet& b) { return !b.active; }),
        bossBullets.end());

    bosses.erase(
        std::remove_if(bosses.begin(), bosses.end(),
            [](const Boss& b) { return !b.active || b.health <= 0; }),
        bosses.end());

    if (bosses.empty()) {
        bossActive = false;
    }

    // Check for level completion - show SMB-style level preview
    // Skip level if levelSkip dev flag is enabled
    if ((!bossActive && debris.empty()) || (levelSkip && !bossActive)) {
        if (levelSkip) {
            showLog("LEVEL SKIP!", 1.5f);
            levelSkip = false; // Reset after use
        }
        int previewDebris[3];
        previewDebris[0] = level % 4;
        previewDebris[1] = (level + 1) % 4;
        previewDebris[2] = (level + 2) % 4;
        bool hasBoss = (level % 3 == 0);
        
        renderer.setLevelPreview(level + 1, previewDebris, hasBoss);
        state = STATE_LEVEL_PREVIEW;
        inCutscene = true;
        renderer.setCutsceneMode(true);
        // Reset subtitle typing for level preview
        renderer.resetSubtitleTyping();
        char levelBuf[32];
        snprintf(levelBuf, sizeof(levelBuf), "%s %d", L(selectedLanguage, TXT_LEVEL_PREVIEW_LABEL), level + 1);
        currentLog = levelBuf;
        return;
    }

    if (debrisSpawnTimer > 0) {
        debrisSpawnTimer -= deltaTime;
    }

    if (invulnerabilityTimer > 0) {
        invulnerabilityTimer -= deltaTime;
        player.setInvulnerable(invulnerabilityTimer > 0);
    }

    checkCollisions();
    renderer.updateScreenShake(deltaTime);
    renderer.updateFlash(deltaTime);

    if (logTimer > 0) {
        logTimer -= deltaTime;
    }
}

void Game::spawnDebris() {
    float x, y;
    int edge = std::rand() % 4;
    switch (edge) {
        case 0: x = -50; y = std::rand() % 768; break;
        case 1: x = 1074; y = std::rand() % 768; break;
        case 2: x = std::rand() % 1024; y = -50; break;
        default: x = std::rand() % 1024; y = 818; break;
    }

    // Difficulty affects debris speed
    float baseSpeed = 40.0f;
    if (difficulty == 2) {
        // Hard - faster debris
        baseSpeed = 70.0f + static_cast<float>(std::rand() % 50);
    } else if (difficulty == 1) {
        // Normal - medium speed
        baseSpeed = 50.0f + static_cast<float>(std::rand() % 50);
    } else {
        // Easy - slower debris
        baseSpeed = 30.0f + static_cast<float>(std::rand() % 30);
    }
    
    float angle = static_cast<float>(std::rand() % 360) * 3.14159f / 180.0f;
    int debrisType = std::rand() % 4;
    debris.push_back(Debris(x, y, angle, baseSpeed, 3, debrisType));
}

void Game::spawnSecret() {
    // Secrets now spawn from destroyed asteroids - don't spawn them in the open
    // This function is kept for compatibility but secrets come from debris drops
}

void Game::spawnBoss() {
    float x = 512;
    float y = -80;
    int bossType = (level / 3) % 3;
    int bossHealth = 3 + level; // Reduced boss health for jam build
    bosses.push_back(Boss(x, y, bossType, bossHealth));
    
    // Boss encounter cutscene - dramatic warning!
    state = STATE_CUTSCENE;
    inCutscene = true;
    cutsceneCharacter = 3; // Track speaker type
    renderer.setCutsceneMode(true);
    renderer.setColorPalette(PALETTE_ORANGE_BLACK);
    renderer.setCutsceneBgStyle(2);
    renderer.setCutsceneCharacter(3); // Warning/al icon
    
    // Play warning sound for boss with screen shake
    audio.playSound(SOUND_CUTSCENE_WARNING);
    renderer.triggerCutsceneShake(15.0f, 0.5f); // Dramatic shake on boss encounter
    
    const char* bossIntroLines[5];
    int numLines = 0;
    
    // Use translations for boss intros
    if (level == 3) {
        bossIntroLines[0] = L(selectedLanguage, TXT_BOSS_INTRO_3_1);
        bossIntroLines[1] = L(selectedLanguage, TXT_BOSS_INTRO_3_2);
        bossIntroLines[2] = L(selectedLanguage, TXT_BOSS_INTRO_3_3);
        bossIntroLines[3] = L(selectedLanguage, TXT_BOSS_INTRO_3_4);
        numLines = 4;
    } else if (level == 6) {
        bossIntroLines[0] = L(selectedLanguage, TXT_BOSS_INTRO_6_1);
        bossIntroLines[1] = L(selectedLanguage, TXT_BOSS_INTRO_6_2);
        bossIntroLines[2] = L(selectedLanguage, TXT_BOSS_INTRO_6_3);
        bossIntroLines[3] = L(selectedLanguage, TXT_BOSS_INTRO_6_4);
        numLines = 4;
    } else if (level == 9) {
        bossIntroLines[0] = L(selectedLanguage, TXT_BOSS_INTRO_9_1);
        bossIntroLines[1] = L(selectedLanguage, TXT_BOSS_INTRO_9_2);
        bossIntroLines[2] = L(selectedLanguage, TXT_BOSS_INTRO_9_3);
        bossIntroLines[3] = L(selectedLanguage, TXT_BOSS_INTRO_9_4);
        numLines = 4;
    } else if (level == 12) {
        bossIntroLines[0] = L(selectedLanguage, TXT_BOSS_INTRO_12_1);
        bossIntroLines[1] = L(selectedLanguage, TXT_BOSS_INTRO_12_2);
        bossIntroLines[2] = L(selectedLanguage, TXT_BOSS_INTRO_12_3);
        bossIntroLines[3] = L(selectedLanguage, TXT_BOSS_INTRO_12_4);
        numLines = 4;
    } else if (level == 15) {
        bossIntroLines[0] = L(selectedLanguage, TXT_BOSS_INTRO_15_1);
        bossIntroLines[1] = L(selectedLanguage, TXT_BOSS_INTRO_15_2);
        bossIntroLines[2] = L(selectedLanguage, TXT_BOSS_INTRO_15_3);
        bossIntroLines[3] = L(selectedLanguage, TXT_BOSS_INTRO_15_4);
        numLines = 4;
    } else {
        bossIntroLines[0] = L(selectedLanguage, TXT_BOSS_INTRO_DEFAULT_1);
        bossIntroLines[1] = L(selectedLanguage, TXT_BOSS_INTRO_DEFAULT_2);
        bossIntroLines[2] = L(selectedLanguage, TXT_BOSS_INTRO_DEFAULT_3);
        numLines = 3;
    }
    
    startCutscene(bossIntroLines, numLines, 3.0f);
    audio.playSound(SOUND_POWERUP);
    renderer.setScreenShake(15.0f, 0.5f);
}

void Game::checkCollisions() {
    for (auto& b : bullets) {
        if (!b.active) continue;

        for (auto& d : debris) {
            if (!d.active) continue;
            float dx = b.x - d.x;
            float dy = b.y - d.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < d.radius) {
                b.active = false;
                d.active = false;
                int points = 100 * d.size;
                // Apply score boost if enabled
                int finalPoints = scoreBoost ? points * 2 : points;
                score += finalPoints;
                // Add to individual player score
                if (b.owner == 0) player.score += finalPoints;
                else if (coOpEnabled) player2.score += finalPoints;
                audio.playSoundVaried(SOUND_EXPLODE);
                renderer.setScreenShake(8.0f, 0.15f);

                for (int i = 0; i < 8; i++) {
                    float pa = static_cast<float>(i) * 3.14159f / 4.0f;
                    particles.push_back(Particle(d.x, d.y, pa, 100.0f));
                }

                if (d.size > 1) {
                    float angle = static_cast<float>(std::rand() % 360) * 3.14159f / 180.0f;
                    debris.push_back(Debris(d.x, d.y, angle, 80.0f, d.size - 1, d.type));
                    debris.push_back(Debris(d.x, d.y, angle + 3.14159f, 80.0f, d.size - 1, d.type));
                }
                
                // Spawn power-up from destroyed debris - give to the player who shot
                // In single player, drops are unclaimed (available to anyone)
                int dropOwner = coOpEnabled ? ((b.owner == 0) ? 1 : 2) : 0; // 0 = unclaimed in single player
                spawnPowerUp(d.x, d.y, dropOwner);
                
                // Also spawn secret from destroyed debris (small chance)
                // Secrets now come from asteroids, not placed in the open
                // Give to the player who shot the asteroid (or unclaimed in single player)
                if (rand() % 100 < 15) { // 15% chance
                    int secretType = std::rand() % 3;
                    secrets.push_back(Secret(d.x, d.y, secretType, dropOwner));
                }
                break;
            }
        }

        for (auto& s : secrets) {
            if (!s.active || s.collected) continue;
            // Only the player who destroyed the asteroid can collect this secret
            // Or if unclaimed (claimedBy == 0), anyone can collect
            int shooterPlayer = (b.owner == 0) ? 1 : 2;
            if (s.claimedBy != 0 && s.claimedBy != shooterPlayer) continue;
            
            float dx = b.x - s.x;
            float dy = b.y - s.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < s.radius + 5.0f) {
                b.active = false;
                s.collected = true;
                secretsFound++;
                totalSecretsCollected++;
                // Apply score boost if enabled
                int bonusPoints = scoreBoost ? 1000 : 500;
                score += bonusPoints;
                // Add to individual player score
                int shooterPlayer = (b.owner == 0) ? 1 : 2;
                if (shooterPlayer == 1) player.score += bonusPoints;
                else if (coOpEnabled) player2.score += bonusPoints;
                audio.playSoundVaried(SOUND_COLLECT);

                for (int i = 0; i < 12; i++) {
                    float pa = static_cast<float>(i) * 3.14159f / 6.0f;
                    particles.push_back(Particle(s.x, s.y, pa, 80.0f));
                }
            }
        }

        for (auto& boss : bosses) {
            if (!boss.active || boss.health <= 0) continue;
            float dx = b.x - boss.x;
            float dy = b.y - boss.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < boss.radius) {
                b.active = false;
                boss.health--;
                score += 50;
                audio.playSound(SOUND_HIT);
                renderer.setScreenShake(5.0f, 0.1f);

                for (int i = 0; i < 15; i++) {
                    float angle = static_cast<float>(std::rand() % 360) * 3.14159f / 180.0f;
                    float speed = 50.0f + static_cast<float>(std::rand() % 150);
                    particles.push_back(Particle(boss.x, boss.y, angle, speed));
                }

                if (boss.health <= 0) {
                    boss.active = false;
                    // Apply score boost if enabled
                int bossPoints = scoreBoost ? 2000 : 1000;
                score += bossPoints;
                    if (b.owner == 0) player.score += bossPoints;
                    else if (coOpEnabled) player2.score += bossPoints;
                    audio.playSoundVaried(SOUND_EXPLODE);
                    renderer.setScreenShake(25.0f, 0.6f);

                    for (int i = 0; i < 40; i++) {
                        float angle = static_cast<float>(i) * 3.14159f / 20.0f;
                        float speed = 80.0f + static_cast<float>(std::rand() % 200);
                        particles.push_back(Particle(boss.x, boss.y, angle, speed));
                    }

                    showLog(L(selectedLanguage, TXT_DEFENSE_SYSTEM_DESTROYED), 3.0f);
                    
                    // Check for victory after boss
                    if (level >= 20 && totalSecretsCollected >= 40) {
                        state = STATE_CUTSCENE;
                        inCutscene = true;
                        cutsceneCharacter = 4; // RECOVERED DATA
                        renderer.setCutsceneMode(true);
                        renderer.setColorPalette(PALETTE_GREEN_BLACK);
                        renderer.setCutsceneBgStyle(3);
                        renderer.setCutsceneCharacter(4);
                        audio.playSound(SOUND_CUTSCENE_DATA);
                        
                        // Use translations for victory
                        const char* victoryLines[6];
                        victoryLines[0] = L(selectedLanguage, TXT_VICTORY_1);
                        victoryLines[1] = L(selectedLanguage, TXT_VICTORY_2);
                        victoryLines[2] = L(selectedLanguage, TXT_VICTORY_3);
                        victoryLines[3] = L(selectedLanguage, TXT_VICTORY_4);
                        victoryLines[4] = L(selectedLanguage, TXT_VICTORY_5);
                        victoryLines[5] = L(selectedLanguage, TXT_VICTORY_6);
                        startCutscene(victoryLines, 6, 4.0f);
                        audio.setMusicIntensity(7);
                    }
                }
            }
        }
    }

    // Check power-up collection (with ownership - only owner can pick up)
    for (auto& p : powerUps) {
        if (!p.active) continue;
        
        // Player 1 picks up power-up (only if unclaimed or owned by P1)
        float dx = player.x - p.x;
        float dy = player.y - p.y;
        float dist = std::sqrt(dx*dx + dy*dy);
        if (dist < p.radius + 15.0f && (p.claimedBy == 0 || p.claimedBy == 1)) {
            p.active = false;
            
            // Special handling for AUTO_TARGET power-up: 50% chance for auto-aim, 50% for extra life
            if (p.type == POWERUP_AUTO_TARGET) {
                if (rand() % 2 == 0) {
                    // Give auto-aim
                    player.activatePowerUp(POWERUP_AUTO_TARGET);
                    showLog("AUTO TARGET!", 1.5f);
                } else {
                    // Give extra life
                    player.lives++;
                    showLog("EXTRA LIFE!", 2.0f);
                    audio.playSound(SOUND_POWERUP);
                    // Extra life VFX
                    for (int i = 0; i < 20; i++) {
                        float pa = static_cast<float>(i) * 3.14159f / 10.0f;
                        particles.push_back(Particle(p.x, p.y, pa, 80.0f));
                    }
                }
                // Apply score boost if enabled
                int asteroidPoints = scoreBoost ? 200 : 100;
                score += asteroidPoints;
                player.score += asteroidPoints;
                
                // Common VFX for both
                for (int i = 0; i < 12; i++) {
                    float pa = static_cast<float>(i) * 3.14159f / 6.0f;
                    particles.push_back(Particle(p.x, p.y, pa, 60.0f));
                }
                continue; // Skip the switch below
            }
            
            player.activatePowerUp(p.type);
            // Apply score boost if enabled
            int powerupPoints = scoreBoost ? 200 : 100;
            score += powerupPoints;
            player.score += powerupPoints;
            
            // Play specific sound based on power-up type
            const char* powerupName;
            switch (p.type) {
                case POWERUP_RAPID_FIRE:
                    audio.playSound(SOUND_POWERUP_RAPID_FIRE);
                    powerupName = "RAPID FIRE!";
                    break;
                case POWERUP_SHIELD:
                    audio.playSound(SOUND_POWERUP_SHIELD);
                    powerupName = "SHIELD!";
                    // Extra shield VFX - expanding ring
                    for (int i = 0; i < 24; i++) {
                        float pa = static_cast<float>(i) * 3.14159f / 12.0f;
                        particles.push_back(Particle(p.x, p.y, pa, 80.0f));
                    }
                    break;
                case POWERUP_MULTI_SHOT:
                    audio.playSoundVaried(SOUND_POWERUP_MULTI);
                    powerupName = "MULTI-SHOT!";
                    if (player.multiShotLevel > 1) {
                        char levelMsg[32];
                        snprintf(levelMsg, sizeof(levelMsg), "LEVEL %d!", player.multiShotLevel);
                        powerupName = levelMsg;
                    }
                    // Triple shot VFX - star burst
                    for (int i = 0; i < 16; i++) {
                        float pa = static_cast<float>(i) * 3.14159f / 8.0f;
                        particles.push_back(Particle(p.x, p.y, pa, 100.0f));
                    }
                    break;
                case POWERUP_SPEED_BOOST:
                    audio.playSoundVaried(SOUND_POWERUP_SPEED);
                    powerupName = "SPEED BOOST!";
                    // Speed VFX - trail lines
                    for (int i = 0; i < 12; i++) {
                        float pa = static_cast<float>(i) * 3.14159f / 6.0f;
                        particles.push_back(Particle(p.x, p.y, pa, 120.0f));
                    }
                    break;
                case POWERUP_SPREAD_SHOT:
                    audio.playSoundVaried(SOUND_POWERUP_SPREAD);
                    powerupName = "SPREAD SHOT!";
                    // Spread VFX - 5-way burst
                    for (int i = 0; i < 20; i++) {
                        float pa = static_cast<float>(i) * 3.14159f / 10.0f;
                        particles.push_back(Particle(p.x, p.y, pa, 90.0f));
                    }
                    break;
                case POWERUP_INVINCIBILITY:
                    audio.playSoundVaried(SOUND_POWERUP_INVINCIBLE);
                    powerupName = "INVINCIBLE!";
                    // Invincibility VFX - golden shimmer
                    for (int i = 0; i < 30; i++) {
                        float pa = static_cast<float>(i) * 3.14159f / 15.0f;
                        particles.push_back(Particle(p.x, p.y, pa, 70.0f));
                    }
                    break;
                case POWERUP_SLOW_MOTION:
                    audio.playSoundVaried(SOUND_POWERUP_SLOWMO);
                    powerupName = "SLOW MO!";
                    // Slow motion VFX - clock-like spiral
                    for (int i = 0; i < 18; i++) {
                        float pa = static_cast<float>(i) * 3.14159f / 9.0f;
                        particles.push_back(Particle(p.x, p.y, pa, 60.0f));
                    }
                    break;
                default:
                    audio.playSound(SOUND_POWERUP);
                    powerupName = "POWER UP!";
            }
            showLog(powerupName, 1.5f);
            
            // Base particles for all power-ups
            for (int i = 0; i < 10; i++) {
                float pa = static_cast<float>(i) * 3.14159f / 5.0f;
                particles.push_back(Particle(p.x, p.y, pa, 60.0f));
            }
            renderer.setScreenShake(3.0f, 0.1f);
        }
        
        // Player 2 picks up power-up (only if unclaimed or owned by P2)
        if (p.active && coOpEnabled && player2Joined && !player2.isDead()) {
            float dx2 = player2.x - p.x;
            float dy2 = player2.y - p.y;
            float dist2 = std::sqrt(dx2*dx2 + dy2*dy2);
            if (dist2 < p.radius + 15.0f && (p.claimedBy == 0 || p.claimedBy == 2)) {
                p.active = false;
                player2.activatePowerUp(p.type);
                score += 100;
                player2.score += 100;
                
                // Play specific sound based on power-up type (varied for P2)
                const char* powerupName;
                switch (p.type) {
                    case POWERUP_RAPID_FIRE:
                        audio.playSoundVaried(SOUND_POWERUP_RAPID_FIRE);
                        powerupName = "P2 RAPID FIRE!";
                        break;
                    case POWERUP_SHIELD:
                        audio.playSoundVaried(SOUND_POWERUP_SHIELD);
                        powerupName = "P2 SHIELD!";
                        for (int i = 0; i < 24; i++) {
                            float pa = static_cast<float>(i) * 3.14159f / 12.0f;
                            particles.push_back(Particle(p.x, p.y, pa, 80.0f));
                        }
                        break;
                    case POWERUP_MULTI_SHOT:
                        audio.playSoundVaried(SOUND_POWERUP_MULTI);
                        powerupName = "P2 MULTI-SHOT!";
                    if (player2.multiShotLevel > 1) {
                        char levelMsg[32];
                        snprintf(levelMsg, sizeof(levelMsg), "P2 LEVEL %d!", player2.multiShotLevel);
                        powerupName = levelMsg;
                    }
                        for (int i = 0; i < 16; i++) {
                            float pa = static_cast<float>(i) * 3.14159f / 8.0f;
                            particles.push_back(Particle(p.x, p.y, pa, 100.0f));
                        }
                        break;
                    case POWERUP_SPEED_BOOST:
                        audio.playSoundVaried(SOUND_POWERUP_SPEED);
                        powerupName = "P2 SPEED BOOST!";
                        for (int i = 0; i < 12; i++) {
                            float pa = static_cast<float>(i) * 3.14159f / 6.0f;
                            particles.push_back(Particle(p.x, p.y, pa, 120.0f));
                        }
                        break;
                    case POWERUP_SPREAD_SHOT:
                        audio.playSoundVaried(SOUND_POWERUP_SPREAD);
                        powerupName = "P2 SPREAD SHOT!";
                        for (int i = 0; i < 20; i++) {
                            float pa = static_cast<float>(i) * 3.14159f / 10.0f;
                            particles.push_back(Particle(p.x, p.y, pa, 90.0f));
                        }
                        break;
                    case POWERUP_INVINCIBILITY:
                        audio.playSoundVaried(SOUND_POWERUP_INVINCIBLE);
                        powerupName = "P2 INVINCIBLE!";
                        for (int i = 0; i < 30; i++) {
                            float pa = static_cast<float>(i) * 3.14159f / 15.0f;
                            particles.push_back(Particle(p.x, p.y, pa, 70.0f));
                        }
                        break;
                    case POWERUP_SLOW_MOTION:
                        audio.playSoundVaried(SOUND_POWERUP_SLOWMO);
                        powerupName = "P2 SLOW MO!";
                        for (int i = 0; i < 18; i++) {
                            float pa = static_cast<float>(i) * 3.14159f / 9.0f;
                            particles.push_back(Particle(p.x, p.y, pa, 60.0f));
                        }
                        break;
                    default:
                        audio.playSound(SOUND_POWERUP);
                        powerupName = "P2 POWER UP!";
                }
                showLog(powerupName, 1.5f);
                
                for (int i = 0; i < 10; i++) {
                    float pa = static_cast<float>(i) * 3.14159f / 5.0f;
                    particles.push_back(Particle(p.x, p.y, pa, 60.0f));
                }
                renderer.setScreenShake(3.0f, 0.1f);
            }
        }
    }
    
    // Check player 1 collision with shield or invincibility protection
    // NO CLIP: Skip player-debris collision when noClip is enabled
    if (invulnerabilityTimer <= 0 && !player.isShielded() && !player.isInvincible() && !noClip) {
        for (auto& d : debris) {
            if (!d.active) continue;
            float dx = player.x - d.x;
            float dy = player.y - d.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < d.radius + 10.0f) {
                // Check god mode and infinite lives dev flags
                if (!godMode) {
                    if (infiniteLives) {
                        // Infinite lives - just respawn without losing life
                        player.reset(512, 384);
                        player.invulnerable = true;
                        player.invincibilityTimer = 3.0f;
                        showLog("RESPAWNED (INFINITE LIVES)", 1.5f);
                    } else {
                        lives--;
                        audio.playSound(SOUND_HIT);
                    }
                }
                if (lives <= 0 && !godMode) {
                    state = STATE_CUTSCENE;
                    inCutscene = true;
                    cutsceneCharacter = 0; // TRANSMISSION (signal loss)
                    renderer.setCutsceneMode(true);
                    renderer.setColorPalette(PALETTE_RED_BLACK);
                    renderer.setCutsceneBgStyle(2);
                    renderer.setCutsceneCharacter(0);
                    audio.playSound(SOUND_CUTSCENE_TRANSMISSION);
                    
                    // Use translations for game over
                    const char* gameOverLines[5];
                    gameOverLines[0] = L(selectedLanguage, TXT_GAMEOVER_1);
                    gameOverLines[1] = L(selectedLanguage, TXT_GAMEOVER_2);
                    gameOverLines[2] = L(selectedLanguage, TXT_GAMEOVER_3);
                    gameOverLines[3] = L(selectedLanguage, TXT_GAMEOVER_4);
                    gameOverLines[4] = L(selectedLanguage, TXT_GAMEOVER_5);
                    startCutscene(gameOverLines, 5, 4.0f);
                    audio.playSoundVaried(SOUND_EXPLODE);
                    renderer.setScreenShake(20.0f, 0.5f);
                } else {
                    player.reset(512, 384);
                    invulnerabilityTimer = 3.0f;
                    player.setInvulnerable(true);
                }

                for (int i = 0; i < 20; i++) {
                    float angle = static_cast<float>(i) * 3.14159f / 10.0f;
                    particles.push_back(Particle(player.x, player.y, angle, 150.0f));
                }
                if (lives > 0) {
                    break;
                }
            }
        }

        for (auto& boss : bosses) {
            if (!boss.active || boss.health <= 0) continue;
            float dx = player.x - boss.x;
            float dy = player.y - boss.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            // NO CLIP: Skip boss collision when noClip is enabled
            if (dist < boss.radius + 15.0f && !player.isShielded() && !noClip) {
                // Check god mode and infinite lives dev flags
                if (!godMode) {
                    if (infiniteLives) {
                        player.reset(512, 384);
                        player.invulnerable = true;
                        player.invincibilityTimer = 3.0f;
                        showLog("RESPAWNED (INFINITE LIVES)", 1.5f);
                    } else {
                        lives--;
                        audio.playSound(SOUND_HIT);
                    }
                }
                if (lives <= 0 && !godMode && (!coOpEnabled || !player2Joined || player2.isDead())) {
                    state = STATE_CUTSCENE;
                    inCutscene = true;
                    cutsceneCharacter = 0;
                    renderer.setCutsceneMode(true);
                    renderer.setColorPalette(PALETTE_RED_BLACK);
                    renderer.setCutsceneBgStyle(2);
                    renderer.setCutsceneCharacter(0);
                    audio.playSound(SOUND_CUTSCENE_TRANSMISSION);
                    
                    const char* gameOverLines[5];
                    gameOverLines[0] = L(selectedLanguage, TXT_GAMEOVER_1);
                    gameOverLines[1] = L(selectedLanguage, TXT_GAMEOVER_2);
                    gameOverLines[2] = L(selectedLanguage, TXT_GAMEOVER_3);
                    gameOverLines[3] = L(selectedLanguage, TXT_GAMEOVER_4);
                    gameOverLines[4] = L(selectedLanguage, TXT_GAMEOVER_5);
                    startCutscene(gameOverLines, 5, 4.0f);
                    audio.playSoundVaried(SOUND_EXPLODE);
                    renderer.setScreenShake(25.0f, 0.6f);
                } else {
                    player.reset(512, 384);
                    invulnerabilityTimer = 3.0f;
                    player.setInvulnerable(true);
                }
                break;
            }
        }

        for (auto& bb : bossBullets) {
            if (!bb.active) continue;
            float dx = player.x - bb.x;
            float dy = player.y - bb.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            // NO CLIP: Skip boss bullet collision when noClip is enabled
            if (dist < 10.0f && !player.isShielded() && !noClip) {
                bb.active = false;
                // Check god mode and infinite lives dev flags
                if (!godMode) {
                    if (infiniteLives) {
                        player.reset(512, 384);
                        player.invulnerable = true;
                        player.invincibilityTimer = 3.0f;
                        showLog("RESPAWNED (INFINITE LIVES)", 1.5f);
                    } else {
                        lives--;
                        audio.playSound(SOUND_HIT);
                        renderer.setScreenShake(8.0f, 0.2f);
                    }
                }
                if (lives <= 0 && !godMode && (!coOpEnabled || !player2Joined || player2.isDead())) {
                    state = STATE_CUTSCENE;
                    inCutscene = true;
                    renderer.setCutsceneMode(true);
                    renderer.setColorPalette(PALETTE_RED_BLACK);
                    renderer.setCutsceneBgStyle(2);
                    
                    const char* gameOverLines[5];
                    gameOverLines[0] = L(selectedLanguage, TXT_GAMEOVER_1);
                    gameOverLines[1] = L(selectedLanguage, TXT_GAMEOVER_2);
                    gameOverLines[2] = L(selectedLanguage, TXT_GAMEOVER_3);
                    gameOverLines[3] = L(selectedLanguage, TXT_GAMEOVER_4);
                    gameOverLines[4] = L(selectedLanguage, TXT_GAMEOVER_5);
                    startCutscene(gameOverLines, 5, 4.0f);
                    audio.playSoundVaried(SOUND_EXPLODE);
                    renderer.setScreenShake(25.0f, 0.6f);
                } else {
                    player.reset(512, 384);
                    invulnerabilityTimer = 3.0f;
                    player.setInvulnerable(true);
                }
                break;
            }
        }
    }
    
    // Player 2 collision detection (co-op) - protected by shield or invincibility
    // NO CLIP: Skip collision when noClip is enabled
    if (coOpEnabled && player2Joined && !player2.isDead() && !player2.isShielded() && !player2.isInvincible() && !noClip) {
        for (auto& d : debris) {
            if (!d.active) continue;
            float dx = player2.x - d.x;
            float dy = player2.y - d.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < d.radius + 10.0f) {
                player2.alive = false;
                player2.lives--;
                audio.playSound(SOUND_HIT);
                if (player2.lives > 0) {
                    showLog("P2 DOWN! Press ENTER to respawn", 2.0f);
                } else {
                    showLog("P2 ELIMINATED!", 2.0f);
                }
                for (int i = 0; i < 20; i++) {
                    float angle = static_cast<float>(i) * 3.14159f / 10.0f;
                    particles.push_back(Particle(player2.x, player2.y, angle, 150.0f));
                }
                // Player 2 can respawn with Enter if they have lives left
                break;
            }
        }
        
        for (auto& bb : bossBullets) {
            if (!bb.active) continue;
            // NO CLIP: Skip boss bullet collision when noClip is enabled
            if (noClip) continue;
            float dx = player2.x - bb.x;
            float dy = player2.y - bb.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < 10.0f) {
                bb.active = false;
                player2.alive = false;
                player2.lives--;
                audio.playSound(SOUND_HIT);
                if (player2.lives > 0) {
                    showLog("P2 DOWN! Press ENTER to respawn", 2.0f);
                } else {
                    showLog("P2 ELIMINATED!", 2.0f);
                }
                for (int i = 0; i < 20; i++) {
                    float angle = static_cast<float>(i) * 3.14159f / 10.0f;
                    particles.push_back(Particle(player2.x, player2.y, angle, 150.0f));
                }
                break;
            }
        }
        
        for (auto& boss : bosses) {
            if (!boss.active || boss.health <= 0) continue;
            // NO CLIP: Skip boss collision when noClip is enabled
            if (noClip) continue;
            float dx = player2.x - boss.x;
            float dy = player2.y - boss.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < boss.radius + 15.0f) {
                player2.alive = false;
                player2.lives--;
                audio.playSound(SOUND_HIT);
                if (player2.lives > 0) {
                    showLog("P2 DOWN! Press ENTER to respawn", 2.0f);
                } else {
                    showLog("P2 ELIMINATED!", 2.0f);
                }
                for (int i = 0; i < 20; i++) {
                    float angle = static_cast<float>(i) * 3.14159f / 10.0f;
                    particles.push_back(Particle(player2.x, player2.y, angle, 150.0f));
                }
                break;
            }
        }
    }
}
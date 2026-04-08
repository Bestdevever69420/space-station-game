#ifndef AUDIO_HPP
#define AUDIO_HPP

// SoundEffect enum is always needed
enum SoundEffect {
    SOUND_SHOOT,
    SOUND_EXPLODE,
    SOUND_COLLECT,
    SOUND_THRUST,
    SOUND_HIT,
    SOUND_POWERUP,
    // Power-up specific sounds
    SOUND_POWERUP_RAPID_FIRE,     // Fast machine gun style
    SOUND_POWERUP_SHIELD,         // Shield bubble sound
    SOUND_POWERUP_MULTI,          // Multi-shot stacking confirm
    SOUND_POWERUP_SPEED,          // Speed boost whoosh
    SOUND_POWERUP_SPREAD,         // Spread shot activate
    SOUND_POWERUP_INVINCIBLE,     // Invincibility activate
    SOUND_POWERUP_SLOWMO,         // Slow motion activate
    SOUND_POWERUP_AUTO_TARGET,    // Auto-target activate
    SOUND_P2_JOIN,                 // P2 joining mid-game (different from powerup)
    SOUND_P2_RESPAWN,             // P2 respawning after death
    // Cutscene specific sounds
    SOUND_CUTSCENE_TRANSMISSION,  // Static/glitchy transmission
    SOUND_CUTSCENE_LOG,           // Old log playback sound
    SOUND_CUTSCENE_AI,            // Computer/AI beep
    SOUND_CUTSCENE_WARNING,       // Alert warning
    SOUND_CUTSCENE_DATA,          // Data transfer sound
    // Additional cutscene sounds for extra characters
    SOUND_CUTSCENE_DRONE,         // Survey drone scanning
    SOUND_CUTSCENE_EMERGENCY,     // Emergency broadcast siren
    SOUND_CUTSCENE_CORPORATE,     // Corporate professional tone
    SOUND_CUTSCENE_ALIEN,         // Mysterious alien signal
    SOUND_CUTSCENE_SYSTEM,        // System log beep
    SOUND_TYPING,                 // Subtitle typing sound effect
    // Omega mode activation sounds
    SOUND_OMEGA_HARDCORE,          // Hardcore mode activate
    SOUND_OMEGA_INFINITE_BOSSES,   // Infinite bosses activate
    SOUND_OMEGA_CHAOS              // Chaos mode activate
};

#if ENABLE_AUDIO
#include <SDL2/SDL_mixer.h>
#include <string>

class Audio {
public:
    Audio();
    ~Audio();
    
    bool init();
    void cleanup();
    
    void playSound(SoundEffect effect);
    void playSoundVaried(SoundEffect effect);
    void playMusic();
    void stopMusic();
    bool isMusicPlaying();
    void setMusicVolume(int volume);
    void setSfxVolume(int volume);
    void setMasterVolume(float multiplier);
    void setMusicIntensity(int intensity);
    int getMusicVolume() const { return musicVolume; }
    int getSfxVolume() const { return sfxVolume; }

private:
    // Generate procedural music
    Mix_Music* generateMusic();
    Mix_Music* music;
    Mix_Chunk* sounds[29];  // Increased for omega mode sounds
    bool initialized;
    bool cleanupDone;
    int sfxVolume;
    int musicVolume;
    
    // Generate placeholder sounds (simple synthesized beeps)
    Mix_Chunk* generateBeep(int frequency, int duration, int volume);
    Mix_Chunk* generateThrustSound();
    Mix_Chunk* generateExplosion();
    Mix_Chunk* generateShoot();
    Mix_Chunk* generateCollect();
    
    // Sound variants for variety
    Mix_Chunk* shootVariants[3];
    Mix_Chunk* explodeVariants[3];
    Mix_Chunk* collectVariants[3];
    Mix_Chunk* generateShootVariant(int variant);
    Mix_Chunk* generateExplosionVariant(int variant);
    Mix_Chunk* generateCollectVariant(int variant);
    
    // Progressive music tracks (7 levels for longer game)
    Mix_Music* musicLevels[7];
    int currentIntensity;
    Mix_Music* generateMusicLevel(int level);
    
    // Cutscene sound generators
    Mix_Chunk* generateTransmissionSound();
    Mix_Chunk* generateLogPlaybackSound();
    Mix_Chunk* generateAIBeepSound();
    Mix_Chunk* generateWarningSound();
    Mix_Chunk* generateDataTransferSound();
    Mix_Chunk* generateDroneSound();
    Mix_Chunk* generateEmergencySound();
    Mix_Chunk* generateCorporateSound();
    Mix_Chunk* generateAlienSound();
    Mix_Chunk* generateSystemLogSound();
    Mix_Chunk* generateTypingSound();
    
    // Power-up sound generators
    Mix_Chunk* generateRapidFireSound();
    Mix_Chunk* generateShieldSound();
    Mix_Chunk* generateTripleSound();
    Mix_Chunk* generateSpeedSound();
    Mix_Chunk* generateSpreadSound();
    Mix_Chunk* generateInvincibleSound();
    Mix_Chunk* generateSlowMoSound();
    Mix_Chunk* generateP2JoinSound();
    Mix_Chunk* generateP2RespawnSound();
    Mix_Chunk* generateOmegaHardcoreSound();
    Mix_Chunk* generateOmegaInfiniteBossesSound();
    Mix_Chunk* generateOmegaChaosSound();
};

#else // ENABLE_AUDIO

// Stub audio class when SDL2_mixer is not available
class Audio {
public:
    Audio() {}
    ~Audio() {}
    bool init() { return false; }
    void cleanup() {}
    void playSound(SoundEffect) {}
    void playMusic() {}
    void stopMusic() {}
    void setMusicVolume(int) {}
    void setSfxVolume(int) {}
    int getMusicVolume() const { return 100; }
    int getSfxVolume() const { return 100; }
};

#endif
#endif
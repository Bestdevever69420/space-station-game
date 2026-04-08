#include "audio.hpp"
#include <SDL2/SDL.h>
#include <iostream>
#include <cmath>
#include <cstring>

Audio::Audio() 
    : music(nullptr)
    , initialized(false)
    , cleanupDone(false)
    , sfxVolume(64)
    , musicVolume(48)
    , currentIntensity(0) {
    for (int i = 0; i < 26; i++) {
        sounds[i] = nullptr;
    }
    for (int i = 0; i < 3; i++) {
        shootVariants[i] = nullptr;
        explodeVariants[i] = nullptr;
        collectVariants[i] = nullptr;
    }
    for (int i = 0; i < 7; i++) {
        musicLevels[i] = nullptr;
    }
}

Audio::~Audio() {
    cleanup();
}

bool Audio::init() {
    // Initialize SDL Audio first
    if (SDL_Init(SDL_INIT_AUDIO) < 0) {
        std::cerr << "SDL Audio init failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    if (Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 2048) < 0) {
        std::cerr << "SDL_mixer init failed: " << Mix_GetError() << std::endl;
        return false;
    }
    
    // Generate variety of sounds with different pitches
    sounds[SOUND_SHOOT] = generateShoot();
    sounds[SOUND_EXPLODE] = generateExplosion();
    sounds[SOUND_COLLECT] = generateCollect();
    sounds[SOUND_THRUST] = generateThrustSound();
    sounds[SOUND_HIT] = generateBeep(80, 80, 20);
    sounds[SOUND_POWERUP] = generateBeep(300, 60, 25);
    
    // Generate cutscene-specific sounds for different speaker types
    sounds[SOUND_CUTSCENE_TRANSMISSION] = generateTransmissionSound();
    sounds[SOUND_CUTSCENE_LOG] = generateLogPlaybackSound();
    sounds[SOUND_CUTSCENE_AI] = generateAIBeepSound();
    sounds[SOUND_CUTSCENE_WARNING] = generateWarningSound();
    sounds[SOUND_CUTSCENE_DATA] = generateDataTransferSound();
    
    // Generate additional cutscene sounds for extra characters
    sounds[SOUND_CUTSCENE_DRONE] = generateDroneSound();
    sounds[SOUND_CUTSCENE_EMERGENCY] = generateEmergencySound();
    sounds[SOUND_CUTSCENE_CORPORATE] = generateCorporateSound();
    sounds[SOUND_CUTSCENE_ALIEN] = generateAlienSound();
    sounds[SOUND_CUTSCENE_SYSTEM] = generateSystemLogSound();
    
    // Generate typing sound for subtitle effect
    sounds[SOUND_TYPING] = generateTypingSound();
    
    // Generate power-up sounds
    sounds[SOUND_POWERUP_RAPID_FIRE] = generateRapidFireSound();
    sounds[SOUND_POWERUP_SHIELD] = generateShieldSound();
    sounds[SOUND_POWERUP_MULTI] = generateTripleSound(); // Reuse triple sound for multi-shot
    sounds[SOUND_POWERUP_SPEED] = generateSpeedSound();
    sounds[SOUND_POWERUP_SPREAD] = generateSpreadSound();
    sounds[SOUND_POWERUP_INVINCIBLE] = generateInvincibleSound();
    sounds[SOUND_POWERUP_SLOWMO] = generateSlowMoSound();
    sounds[SOUND_POWERUP_AUTO_TARGET] = generateInvincibleSound(); // Reuse invincibility sound
    
    // Generate P2 join and respawn sounds
    sounds[SOUND_P2_JOIN] = generateP2JoinSound();
    sounds[SOUND_P2_RESPAWN] = generateP2RespawnSound();
    
    // Generate Omega mode activation sounds
    sounds[SOUND_OMEGA_HARDCORE] = generateOmegaHardcoreSound();
    sounds[SOUND_OMEGA_INFINITE_BOSSES] = generateOmegaInfiniteBossesSound();
    sounds[SOUND_OMEGA_CHAOS] = generateOmegaChaosSound();
    
    // Generate additional sound variants for variety
    for (int i = 0; i < 3; i++) {
        shootVariants[i] = generateShootVariant(i);
        explodeVariants[i] = generateExplosionVariant(i);
        collectVariants[i] = generateCollectVariant(i);
    }
    
    // Set higher default volumes for more intense music
    setMasterVolume(0.7f);
    
    // Generate 7 progressive music tracks
    for (int i = 0; i < 7; i++) {
        musicLevels[i] = generateMusicLevel(i + 1);
    }
    
    // Start with level 1 music
    music = musicLevels[0];
    currentIntensity = 1;
    
    initialized = true;
    cleanupDone = false;
    return true;
}

void Audio::cleanup() {
    if (!initialized) return;
    
    // Stop any playing music first to prevent crashes
    Mix_HaltMusic();
    
    for (int i = 0; i < 26; i++) {
        if (sounds[i]) {
            Mix_FreeChunk(sounds[i]);
            sounds[i] = nullptr;
        }
    }
    
    for (int i = 0; i < 3; i++) {
        if (shootVariants[i]) { Mix_FreeChunk(shootVariants[i]); shootVariants[i] = nullptr; }
        if (explodeVariants[i]) { Mix_FreeChunk(explodeVariants[i]); explodeVariants[i] = nullptr; }
        if (collectVariants[i]) { Mix_FreeChunk(collectVariants[i]); collectVariants[i] = nullptr; }
    }
    
    // Free all music levels (including the one 'music' points to)
    for (int i = 0; i < 7; i++) {
        if (musicLevels[i]) { Mix_FreeMusic(musicLevels[i]); musicLevels[i] = nullptr; }
    }
    // Clear the music pointer since it's now invalid (pointed to one of the freed levels)
    music = nullptr;
    
    // Properly close audio to prevent any double-free issues
    Mix_CloseAudio();
    initialized = false;
}

void Audio::playSound(SoundEffect effect) {
    if (!initialized || effect < 0 || effect >= 26) return;
    if (!sounds[effect]) return;
    
    Mix_PlayChannel(-1, sounds[effect], 0);
}

void Audio::playSoundVaried(SoundEffect effect) {
    if (!initialized || effect < 0 || effect >= 6) return;
    
    // Pick a random variant for variety
    int variant = rand() % 3;
    
    Mix_Chunk* soundToPlay = nullptr;
    
    // Use variant sounds for shoot, explode, and collect
    if (effect == SOUND_SHOOT && shootVariants[variant]) {
        soundToPlay = shootVariants[variant];
    } else if (effect == SOUND_EXPLODE && explodeVariants[variant]) {
        soundToPlay = explodeVariants[variant];
    } else if (effect == SOUND_COLLECT && collectVariants[variant]) {
        soundToPlay = collectVariants[variant];
    } else {
        soundToPlay = sounds[effect];
    }
    
    if (soundToPlay) {
        Mix_PlayChannel(-1, soundToPlay, 0);
    }
}

void Audio::playMusic() {
    if (!music) return;
    Mix_PlayMusic(music, -1); // Loop forever
}

void Audio::stopMusic() {
    Mix_HaltMusic();
}

bool Audio::isMusicPlaying() {
    return Mix_PlayingMusic();
}

// 1-bit jam compliant: Square wave generator
static double squareWave(double phase) {
    return (fmod(phase, 2.0 * 3.14159) < 3.14159) ? 1.0 : -1.0;
}

Mix_Music* Audio::generateMusicLevel(int intensity) {
    const int SAMPLE_RATE = 44100;
    int duration = 24000;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    const int HEADER_SIZE = 44;
    int dataSize = samples * 2 * 2;
    int fileSize = HEADER_SIZE + dataSize;
    Uint8* fileBuffer = new Uint8[fileSize];
    
    memcpy(fileBuffer, "RIFF", 4);
    *reinterpret_cast<int*>(fileBuffer + 4) = fileSize - 8;
    memcpy(fileBuffer + 8, "WAVE", 4);
    memcpy(fileBuffer + 12, "fmt ", 4);
    *reinterpret_cast<int*>(fileBuffer + 16) = 16;
    *reinterpret_cast<short*>(fileBuffer + 20) = 1;
    *reinterpret_cast<short*>(fileBuffer + 22) = 2;
    *reinterpret_cast<int*>(fileBuffer + 24) = SAMPLE_RATE;
    *reinterpret_cast<int*>(fileBuffer + 28) = SAMPLE_RATE * 4;
    *reinterpret_cast<short*>(fileBuffer + 32) = 4;
    *reinterpret_cast<short*>(fileBuffer + 34) = 16;
    memcpy(fileBuffer + 36, "data", 4);
    *reinterpret_cast<int*>(fileBuffer + 40) = dataSize;
    
    Uint8* buffer = fileBuffer + HEADER_SIZE;
    double basePitch = 1.0 + (intensity - 1) * 0.1;
    
    int melodyNotes[] = {220, 262, 330, 392, 440, 392, 330, 262};
    int bassNotes[] = {55, 55, 73, 73, 82, 82, 55, 55};
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / SAMPLE_RATE;
        double beat = t * 2.0;
        double measure = t * 0.5;
        
        double sample = 0.0;
        
        int noteIdx = static_cast<int>(fmod(beat, 8.0));
        double noteFreq = melodyNotes[noteIdx] * basePitch;
        double melodyPhase = 2.0 * 3.14159 * noteFreq * t;
        double melodyWave = squareWave(melodyPhase) * 0.25;
        melodyWave += squareWave(melodyPhase * 3.0) * 0.08;
        
        double notePos = fmod(beat, 1.0);
        double melodyEnv = (notePos < 0.15) ? 1.0 : (notePos < 0.3 ? 1.0 - (notePos - 0.15) * 4.0 : 0.0);
        sample += melodyWave * melodyEnv * (0.4 + intensity * 0.02);
        
        int bassIdx = static_cast<int>(fmod(beat * 0.5, 8.0));
        double bassFreq = bassNotes[bassIdx] * basePitch;
        double bassPhase = 2.0 * 3.14159 * bassFreq * t;
        double bassWave = squareWave(bassPhase) * 0.4 + squareWave(bassPhase * 2.0) * 0.15;
        double bassEnv = (notePos < 0.4) ? 1.0 : (notePos < 0.5 ? 1.0 - (notePos - 0.4) * 10.0 : 0.0);
        sample += bassWave * bassEnv * 0.3;
        
        if (intensity >= 2) {
            int harmNotes[] = {330, 392, 440, 494, 523, 494, 440, 392};
            int harmIdx = static_cast<int>(fmod(beat, 8.0));
            double harmFreq = harmNotes[harmIdx] * basePitch;
            double harmPhase = 2.0 * 3.14159 * harmFreq * t;
            sample += squareWave(harmPhase) * 0.12 * melodyEnv;
        }
        
        if (intensity >= 3) {
            double hihatPhase = 4.0 * 3.14159 * 8000 * t;
            if (fmod(beat, 0.5) < 0.02) {
                sample += squareWave(hihatPhase) * 0.15;
            }
            if (fmod(beat, 0.25) < 0.015) {
                sample += squareWave(hihatPhase * 1.5) * 0.08;
            }
        }
        
        if (intensity >= 4) {
            double padPhase = 2.0 * 3.14159 * 110 * t * basePitch;
            double padEnv = 0.3 + 0.25 * sin(measure * 0.2);
            sample += squareWave(padPhase) * 0.08 * padEnv;
            sample += squareWave(padPhase * 1.5) * 0.04 * padEnv;
        }
        
        if (intensity >= 5) {
            if (fmod(beat, 2.0) < 0.05) {
                double kickPhase = 2.0 * 3.14159 * 60 * t;
                sample += squareWave(kickPhase) * 0.3 * (1.0 - fmod(beat, 2.0) / 0.05);
            }
        }
        
        if (intensity >= 6) {
            int counterNotes[] = {440, 523, 659, 784, 880, 784, 659, 523};
            int cntIdx = static_cast<int>(fmod(beat * 0.5, 8.0));
            double cntFreq = counterNotes[cntIdx] * basePitch;
            double cntPhase = 2.0 * 3.14159 * cntFreq * t;
            double cntEnv = (notePos < 0.25) ? 1.0 : (notePos < 0.5 ? 1.0 - (notePos - 0.25) * 4.0 : 0.0);
            sample += squareWave(cntPhase) * 0.1 * cntEnv;
        }
        
        if (intensity >= 7) {
            double subPhase = 2.0 * 3.14159 * 36 * t;
            sample += squareWave(subPhase) * 0.2 * bassEnv;
            sample += squareWave(melodyPhase * 5) * 0.03 * melodyEnv;
        }
        
        short s = static_cast<short>(sample * 28000.0);
        if (s > 32767) s = 32767;
        if (s < -32768) s = -32768;
        buffer[i * 4] = s & 0xFF;
        buffer[i * 4 + 1] = (s >> 8) & 0xFF;
        buffer[i * 4 + 2] = s & 0xFF;
        buffer[i * 4 + 3] = (s >> 8) & 0xFF;
    }
    
    SDL_RWops* rw = SDL_RWFromConstMem(fileBuffer, fileSize);
    if (!rw) {
        delete[] fileBuffer;
        return nullptr;
    }
    
    Mix_Music* mus = Mix_LoadMUS_RW(rw, 1);
    if (!mus) {
        std::cerr << "Failed to load generated music: " << Mix_GetError() << std::endl;
    }
    return mus;
}

void Audio::setMusicVolume(int volume) {
    musicVolume = (volume > 0) ? (volume > 100 ? 100 : volume) : 0;
    Mix_VolumeMusic(musicVolume * 64 / 100);
}

void Audio::setMasterVolume(float multiplier) {
    int vol = static_cast<int>(64 * multiplier);
    for (int i = 0; i < 26; i++) {
        if (sounds[i]) {
            Mix_VolumeChunk(sounds[i], vol);
        }
    }
    Mix_VolumeMusic(vol);
}

void Audio::setSfxVolume(int volume) {
    sfxVolume = (volume > 0) ? (volume > 100 ? 100 : volume) : 0;
    for (int i = 0; i < 26; i++) {
        if (sounds[i]) {
            Mix_VolumeChunk(sounds[i], sfxVolume * 64 / 100);
        }
    }
}

void Audio::setMusicIntensity(int intensity) {
    if (!initialized) return;
    if (intensity == currentIntensity) return;
    if (intensity < 1 || intensity > 7) return;
    
    Mix_HaltMusic();
    music = musicLevels[intensity - 1];
    currentIntensity = intensity;
    
    if (music) {
        Mix_PlayMusic(music, -1);
    }
}

// 1-bit jam compliant: Square wave beep
Mix_Chunk* Audio::generateBeep(int frequency, int duration, int volume) {
    const int SAMPLE_RATE = 44100;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    double phase = 0.0;
    double phaseIncrement = 2.0 * 3.14159 * frequency / SAMPLE_RATE;
    
    for (int i = 0; i < samples; i++) {
        double envelope = 1.0 - (static_cast<double>(i) / samples);
        short sample = static_cast<short>(squareWave(phase) * 25000.0 * envelope * volume / 100);
        
        buffer[i * 2] = sample & 0xFF;
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF;
        
        phase += phaseIncrement;
        if (phase > 2.0 * 3.14159) phase -= 2.0 * 3.14159;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = volume;
    
    return chunk;
}

// P2 join sound - celebratory ascending fanfare
Mix_Chunk* Audio::generateP2JoinSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 200;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        
        // Celebratory ascending notes (C5 -> E5 -> G5 -> C6)
        for (int n = 0; n < 4; n++) {
            double noteTime = n * 0.2;
            if (t > noteTime && t < noteTime + 0.15) {
                double freq = 523.0 + n * 131.0;
                double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
                double env = 1.0 - (t - noteTime) / 0.15;
                sample += squareWave(phase) * 0.35 * env;
            }
        }
        
        double envelope = 1.0 - t * t;
        double finalSample = sample * 22000.0 * envelope;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 60;
    
    return chunk;
}

// P2 respawn sound - quick revive blip
Mix_Chunk* Audio::generateP2RespawnSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 120;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        
        if (t > 0.05 && t < 0.15) {
            double freq = 400.0 + (t - 0.05) * 600.0;
            double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
            double env = 1.0 - (t - 0.05) * 10.0;
            sample += squareWave(phase) * 0.5 * env;
        }
        if (t > 0.25 && t < 0.35) {
            double freq = 600.0 + (t - 0.25) * 600.0;
            double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
            double env = 1.0 - (t - 0.25) * 10.0;
            sample += squareWave(phase) * 0.5 * env;
        }
        
        double envelope = 1.0 - t * t;
        double finalSample = sample * 20000.0 * envelope;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 55;
    
    return chunk;
}

// Square wave shoot
Mix_Chunk* Audio::generateShoot() {
    const int SAMPLE_RATE = 44100;
    int duration = 80;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double frequency = 880.0 - t * 660.0;
        double phase = 2.0 * 3.14159 * frequency * i / SAMPLE_RATE;
        double envelope = 1.0 - t * t;
        short sample = static_cast<short>(squareWave(phase) * 18000.0 * envelope);
        
        buffer[i * 2] = sample & 0xFF;
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 60;
    
    return chunk;
}

// Square wave explosion
Mix_Chunk* Audio::generateExplosion() {
    const int SAMPLE_RATE = 44100;
    int duration = 300;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double noisePhase = (static_cast<double>(rand()) / RAND_MAX) * 100.0;
        double noise = squareWave(noisePhase);
        double rumblePhase = 2.0 * 3.14159 * 60.0 * i / SAMPLE_RATE;
        double rumble = squareWave(rumblePhase);
        
        double envelope = exp(-t * 4.0);
        double sample = (noise * 0.7 + rumble * 0.3) * 25000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 80;
    
    return chunk;
}

// Square wave collect (ascending chime)
Mix_Chunk* Audio::generateCollect() {
    const int SAMPLE_RATE = 44100;
    int duration = 150;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double freq;
        if (t < 0.33) freq = 440.0;
        else if (t < 0.66) freq = 554.0;
        else freq = 659.0;
        
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double envelope = 1.0 - t;
        short sample = static_cast<short>(squareWave(phase) * 22000.0 * envelope);
        
        buffer[i * 2] = sample & 0xFF;
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

// Square wave thrust (low rumble)
Mix_Chunk* Audio::generateThrustSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 100;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double noisePhase = (static_cast<double>(rand()) / RAND_MAX) * 50.0;
        double noise = squareWave(noisePhase) * 0.3;
        double tonePhase = 2.0 * 3.14159 * 60.0 * i / SAMPLE_RATE;
        double tone = squareWave(tonePhase) * 0.4;
        
        double sample = (noise + tone) * 7000.0;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 15;
    
    return chunk;
}

// Cutscene sound: Static/glitchy transmission
Mix_Chunk* Audio::generateTransmissionSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 400;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double noisePhase = (static_cast<double>(rand()) / RAND_MAX) * 200.0 + t * 50.0;
        double noise = squareWave(noisePhase) * 0.3;
        double humPhase = 2.0 * 3.14159 * 60.0 * i / SAMPLE_RATE;
        double hum = squareWave(humPhase) * 0.2;
        
        double glitch = 0.0;
        if (fmod(t * 10.0, 1.0) < 0.1) {
            glitch = squareWave(noisePhase * 3.0) * 0.5;
        }
        
        double envelope = 0.5 + 0.5 * sin(t * 3.14159);
        double sample = (noise + hum + glitch) * 15000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 40;
    
    return chunk;
}

// Cutscene sound: Old log playback
Mix_Chunk* Audio::generateLogPlaybackSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 350;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double wobble = sin(t * 8.0) * 0.1 + 1.0;
        double freq = 440.0 * wobble;
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double phase2 = 2.0 * 3.14159 * (freq * 2.0) * i / SAMPLE_RATE;
        
        double hissPhase = (static_cast<double>(rand()) / RAND_MAX) * 100.0;
        double hiss = squareWave(hissPhase) * 0.15;
        
        double envelope = 0.3 + 0.7 * (1.0 - t);
        double sample = (squareWave(phase) * 0.4 + squareWave(phase2) * 0.15 + hiss) * 18000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 45;
    
    return chunk;
}

// Cutscene sound: AI beep
Mix_Chunk* Audio::generateAIBeepSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 250;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double beepFreq = 800.0;
        if (t > 0.1 && t < 0.2) beepFreq = 600.0;
        else if (t > 0.25 && t < 0.35) beepFreq = 800.0;
        else if (t > 0.4 && t < 0.5) beepFreq = 1000.0;
        
        double phase = 2.0 * 3.14159 * beepFreq * i / SAMPLE_RATE;
        double filter = sin(t * 6.0) * 0.5 + 0.5;
        
        double envelope = 1.0;
        if (t < 0.1) envelope = t / 0.1;
        else if (t > 0.5 && t < 0.6) envelope = (0.6 - t) / 0.1;
        else if (t >= 0.6) envelope = 0;
        
        double sample = squareWave(phase) * 20000.0 * envelope * filter;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

// Cutscene sound: Warning alert
Mix_Chunk* Audio::generateWarningSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 500;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double warnFreq = (fmod(t * 4.0, 1.0) < 0.5) ? 880.0 : 440.0;
        double phase = 2.0 * 3.14159 * warnFreq * i / SAMPLE_RATE;
        double pulse = sin(t * 20.0) * 0.3 + 0.7;
        
        double envelope = 1.0 - t * 0.8;
        double sample = squareWave(phase) * 22000.0 * envelope * pulse;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 55;
    
    return chunk;
}

// Cutscene sound: Data transfer
Mix_Chunk* Audio::generateDataTransferSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 300;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double blip = 0.0;
        for (int b = 0; b < 8; b++) {
            double blipTime = b * 0.08;
            if (fabs(t - blipTime) < 0.02) {
                double blipFreq = 600.0 + b * 100.0;
                double phase = 2.0 * 3.14159 * blipFreq * i / SAMPLE_RATE;
                blip = squareWave(phase) * 0.4;
                break;
            }
        }
        
        double riseFreq = 200.0 + t * 400.0;
        double risePhase = 2.0 * 3.14159 * riseFreq * i / SAMPLE_RATE;
        double rise = squareWave(risePhase) * 0.2 * (1.0 - t);
        
        double sample = (blip + rise) * 18000.0;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 45;
    
    return chunk;
}

// Cutscene sound: Drone
Mix_Chunk* Audio::generateDroneSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 280;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double ping = 0.0;
        for (int p = 0; p < 3; p++) {
            double pingTime = 0.1 + p * 0.2;
            if (fabs(t - pingTime) < 0.03) {
                double pingFreq = 1200.0 + p * 200.0;
                double phase = 2.0 * 3.14159 * pingFreq * i / SAMPLE_RATE;
                ping = squareWave(phase) * 0.5;
                break;
            }
        }
        double humPhase = 2.0 * 3.14159 * 200.0 * i / SAMPLE_RATE;
        double hum = squareWave(humPhase) * 0.2;
        double envelope = 0.4 + 0.6 * (1.0 - t);
        double sample = (ping + hum) * 16000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 40;
    
    return chunk;
}

// Cutscene sound: Emergency
Mix_Chunk* Audio::generateEmergencySound() {
    const int SAMPLE_RATE = 44100;
    int duration = 600;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sirenFreq = 400.0 + 400.0 * sin(t * 6.0);
        double phase = 2.0 * 3.14159 * sirenFreq * i / SAMPLE_RATE;
        double pulse = sin(t * 15.0) * 0.3 + 0.7;
        double envelope = 1.0 - t * 0.5;
        double sample = squareWave(phase) * 20000.0 * envelope * pulse;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 55;
    
    return chunk;
}

// Cutscene sound: Corporate
Mix_Chunk* Audio::generateCorporateSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 320;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double freq = 500.0;
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double risePhase = 2.0 * 3.14159 * (300.0 + t * 200.0) * i / SAMPLE_RATE;
        double envelope = 0.5 + 0.5 * sin(t * 3.14159);
        double sample = (squareWave(phase) * 0.3 + squareWave(risePhase) * 0.2) * 15000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 45;
    
    return chunk;
}

// Cutscene sound: Alien
Mix_Chunk* Audio::generateAlienSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 500;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double freq = 150.0 + 100.0 * sin(t * 4.0) + 50.0 * sin(t * 12.0);
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double harmPhase = 2.0 * 3.14159 * (freq * 1.5) * i / SAMPLE_RATE;
        double pulse = 0.5 + 0.5 * sin(t * 2.0);
        double envelope = 0.3 + 0.7 * sin(t * 3.14159);
        double sample = (squareWave(phase) * 0.4 + squareWave(harmPhase) * 0.2) * 18000.0 * envelope * pulse;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

// Cutscene sound: System log
Mix_Chunk* Audio::generateSystemLogSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 260;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double beep = 0.0;
        for (int b = 0; b < 4; b++) {
            double beepTime = 0.1 + b * 0.2;
            if (fabs(t - beepTime) < 0.02) {
                double beepFreq = 1000.0 + b * 50.0;
                double phase = 2.0 * 3.14159 * beepFreq * i / SAMPLE_RATE;
                beep = squareWave(phase) * 0.6;
                break;
            }
        }
        double humPhase = 2.0 * 3.14159 * 150.0 * i / SAMPLE_RATE;
        double hum = squareWave(humPhase) * 0.15;
        double envelope = 0.4 + 0.6 * (1.0 - t);
        double sample = (beep + hum) * 16000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 45;
    
    return chunk;
}

// Typing sound
Mix_Chunk* Audio::generateTypingSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 40;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double freq = 1200.0 + 200.0 * (1.0 - t);
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double envelope = 1.0 - t * t * t;
        double sample = squareWave(phase) * 18000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 30;
    
    return chunk;
}

// Sound variants
Mix_Chunk* Audio::generateShootVariant(int variant) {
    const int SAMPLE_RATE = 44100;
    int duration = 70 + variant * 10;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    double freqStart = 800.0 + variant * 100.0;
    double freqEnd = 180.0 + variant * 40.0;
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double frequency = freqStart - t * (freqStart - freqEnd);
        double phase = 2.0 * 3.14159 * frequency * i / SAMPLE_RATE;
        double envelope = 1.0 - t * t;
        short sample = static_cast<short>(squareWave(phase) * 16000.0 * envelope);
        
        buffer[i * 2] = sample & 0xFF;
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50 + variant * 5;
    
    return chunk;
}

Mix_Chunk* Audio::generateExplosionVariant(int variant) {
    const int SAMPLE_RATE = 44100;
    int duration = 250 + variant * 50;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    double rumbleFreq = 50.0 + variant * 15.0;
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double noisePhase = (static_cast<double>(rand()) / RAND_MAX) * 100.0;
        double noise = squareWave(noisePhase);
        double rumblePhase = 2.0 * 3.14159 * rumbleFreq * i / SAMPLE_RATE;
        double rumble = squareWave(rumblePhase);
        
        double envelope = exp(-t * (3.5 + variant * 0.5));
        double sample = (noise * 0.6 + rumble * 0.4) * 24000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 70 + variant * 10;
    
    return chunk;
}

Mix_Chunk* Audio::generateCollectVariant(int variant) {
    const int SAMPLE_RATE = 44100;
    int duration = 120 + variant * 30;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double freq;
        if (t < 0.33) freq = 400.0 + variant * 50.0;
        else if (t < 0.66) freq = 500.0 + variant * 60.0;
        else freq = 600.0 + variant * 70.0;
        
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double envelope = 1.0 - t;
        short sample = static_cast<short>(squareWave(phase) * 20000.0 * envelope);
        
        buffer[i * 2] = sample & 0xFF;
        buffer[i * 2 + 1] = (sample >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 40 + variant * 10;
    
    return chunk;
}

// Power-up sounds
Mix_Chunk* Audio::generateRapidFireSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 100;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double burst = 0.0;
        for (int b = 0; b < 5; b++) {
            double burstTime = b * 0.15;
            if (fabs(t - burstTime) < 0.05) {
                double freq = 1200.0 + b * 200.0;
                double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
                double env = 1.0 - (t - burstTime) * 20.0;
                if (env < 0) env = 0;
                burst += squareWave(phase) * 0.4 * env;
            }
        }
        double envelope = 1.0 - t * t;
        double sample = burst * 22000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 55;
    
    return chunk;
}

Mix_Chunk* Audio::generateShieldSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 200;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double freq = 200.0 + t * 600.0;
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double wobble = sin(t * 20.0) * 0.2 + 1.0;
        
        double wave1 = squareWave(phase * wobble) * 0.5;
        double wave2 = squareWave(phase * 2.0 * wobble) * 0.25;
        double wave3 = squareWave(phase * 0.5) * 0.25;
        
        double envelope = 1.0 - t * 0.7;
        double attack = (t < 0.05) ? t * 20.0 : 1.0;
        
        double sample = (wave1 + wave2 + wave3) * 18000.0 * envelope * attack;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

Mix_Chunk* Audio::generateTripleSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 150;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        
        if (t > 0.05 && t < 0.15) {
            double phase = 2.0 * 3.14159 * 523.0 * i / SAMPLE_RATE;
            double env = 1.0 - (t - 0.05) * 10.0;
            sample += squareWave(phase) * 0.5 * env;
        }
        if (t > 0.15 && t < 0.25) {
            double phase = 2.0 * 3.14159 * 659.0 * i / SAMPLE_RATE;
            double env = 1.0 - (t - 0.15) * 10.0;
            sample += squareWave(phase) * 0.5 * env;
        }
        if (t > 0.25 && t < 0.35) {
            double phase = 2.0 * 3.14159 * 784.0 * i / SAMPLE_RATE;
            double env = 1.0 - (t - 0.25) * 10.0;
            sample += squareWave(phase) * 0.5 * env;
        }
        
        double envelope = 1.0 - t * 0.8;
        double finalSample = sample * 20000.0 * envelope;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

Mix_Chunk* Audio::generateSpeedSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 250;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        
        double freq = 100.0 + t * 800.0;
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        
        double noisePhase = (static_cast<double>(rand()) / RAND_MAX) * 50.0 + t * 100.0;
        double noise = squareWave(noisePhase) * 0.3;
        
        double wave1 = squareWave(phase) * 0.4;
        double wave2 = squareWave(phase * 2.0) * 0.2;
        
        double envelope;
        if (t < 0.1) {
            envelope = t * 10.0;
        } else {
            envelope = 1.0 - (t - 0.1) * 1.1;
        }
        if (envelope < 0) envelope = 0;
        
        double sample = (wave1 + wave2 + noise) * 16000.0 * envelope;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

Mix_Chunk* Audio::generateSpreadSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 150;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        for (int b = 0; b < 5; b++) {
            double beepTime = b * 0.15;
            if (t > beepTime && t < beepTime + 0.08) {
                double freq = 880.0 + b * 110.0;
                double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
                double env = 1.0 - (t - beepTime) / 0.08;
                sample += squareWave(phase) * 0.3 * env;
            }
        }
        double envelope = 1.0 - t * t;
        double finalSample = sample * 20000.0 * envelope;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

Mix_Chunk* Audio::generateInvincibleSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 400;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        for (int s = 0; s < 8; s++) {
            double freq = 1200.0 + s * 200.0 + sin(t * 20.0) * 100.0;
            double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
            double env = 0.5 + 0.5 * sin(t * 10.0 + s);
            sample += squareWave(phase) * 0.15 * env;
        }
        double envelope = sin(t * 3.14159);
        double finalSample = sample * 18000.0 * envelope;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 45;
    
    return chunk;
}

Mix_Chunk* Audio::generateSlowMoSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 350;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double freq = 200.0 + t * 600.0 + sin(t * 15.0) * 150.0;
        double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
        double env = sin(t * 3.14159);
        double sample = squareWave(phase) * 22000.0 * env;
        
        short s = static_cast<short>(sample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 50;
    
    return chunk;
}

// Omega mode sound: HARDCORE - intense alarm-like rising tone
Mix_Chunk* Audio::generateOmegaHardcoreSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 400;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        
        // Rising alarm tone - three escalating beeps
        for (int b = 0; b < 3; b++) {
            double beepTime = b * 0.25;
            if (t > beepTime && t < beepTime + 0.15) {
                double freq = 600.0 + b * 300.0; // 600, 900, 1200 Hz
                double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
                double env = 1.0 - (t - beepTime) / 0.15;
                sample += squareWave(phase) * 0.4 * env;
            }
        }
        
        // Underlying pulse
        double pulseFreq = 80.0 + t * 40.0;
        double pulsePhase = 2.0 * 3.14159 * pulseFreq * i / SAMPLE_RATE;
        double pulse = sin(t * 25.0) * 0.3 + 0.7;
        sample += squareWave(pulsePhase) * 0.2 * pulse * (1.0 - t);
        
        double envelope = 1.0 - t * 0.6;
        double finalSample = sample * 22000.0 * envelope;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 65;
    
    return chunk;
}

// Omega mode sound: INFINITE BOSSES - deep ominous rumble with zaps
Mix_Chunk* Audio::generateOmegaInfiniteBossesSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 450;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        
        // Deep bass rumble
        double rumblePhase = 2.0 * 3.14159 * 50.0 * i / SAMPLE_RATE;
        double rumbleEnv = 0.5 + 0.5 * sin(t * 3.14159);
        sample += squareWave(rumblePhase) * 0.4 * rumbleEnv;
        sample += squareWave(rumblePhase * 2.0) * 0.2 * rumbleEnv;
        
        // Electric zaps
        for (int z = 0; z < 4; z++) {
            double zapTime = 0.1 + z * 0.2;
            if (t > zapTime && t < zapTime + 0.08) {
                double freq = 2000.0 + z * 500.0;
                double phase = 2.0 * 3.14159 * freq * i / SAMPLE_RATE;
                double env = 1.0 - (t - zapTime) / 0.08;
                // Add some frequency modulation
                double mod = sin(t * 50.0) * 0.5 + 1.0;
                sample += squareWave(phase * mod) * 0.3 * env;
            }
        }
        
        // Rising power-up sweep
        double sweepPhase = 2.0 * 3.14159 * (100.0 + t * 400.0) * i / SAMPLE_RATE;
        double sweepEnv = t * t;
        sample += squareWave(sweepPhase) * 0.15 * sweepEnv;
        
        double finalSample = sample * 20000.0;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 60;
    
    return chunk;
}

// Omega mode sound: CHAOS - glitchy distorted explosion-like sound
Mix_Chunk* Audio::generateOmegaChaosSound() {
    const int SAMPLE_RATE = 44100;
    int duration = 500;
    int samples = (SAMPLE_RATE * duration) / 1000;
    
    Uint8* buffer = new Uint8[samples * 2];
    memset(buffer, 0, samples * 2);
    
    for (int i = 0; i < samples; i++) {
        double t = static_cast<double>(i) / samples;
        double sample = 0.0;
        
        // Glitchy noise bursts
        double noiseFreq = 100.0 + rand() % 2000;
        double noisePhase = 2.0 * 3.14159 * noiseFreq * i / SAMPLE_RATE;
        double noiseEnv = (fmod(t * 15.0, 1.0) < 0.3) ? 1.0 : 0.0;
        sample += squareWave(noisePhase) * 0.35 * noiseEnv;
        
        // Distorted bass hits
        if (fmod(t * 4.0, 1.0) < 0.15) {
            double hitPhase = 2.0 * 3.14159 * 60.0 * i / SAMPLE_RATE;
            double hitEnv = 1.0 - fmod(t * 4.0, 1.0) / 0.15;
            sample += squareWave(hitPhase) * 0.5 * hitEnv;
            sample += squareWave(hitPhase * 3.0) * 0.25 * hitEnv;
        }
        
        // High frequency screeches
        double screechFreq = 1500.0 + sin(t * 20.0) * 800.0;
        double screechPhase = 2.0 * 3.14159 * screechFreq * i / SAMPLE_RATE;
        double screechEnv = sin(t * 8.0) * 0.5 + 0.5;
        sample += squareWave(screechPhase) * 0.15 * screechEnv * (1.0 - t);
        
        // Impact thump
        if (t < 0.1) {
            double thumpPhase = 2.0 * 3.14159 * 40.0 * i / SAMPLE_RATE;
            double thumpEnv = 1.0 - t / 0.1;
            sample += squareWave(thumpPhase) * 0.6 * thumpEnv;
        }
        
        double envelope = exp(-t * 2.0);
        double finalSample = sample * 18000.0 * envelope;
        
        short s = static_cast<short>(finalSample);
        buffer[i * 2] = s & 0xFF;
        buffer[i * 2 + 1] = (s >> 8) & 0xFF;
    }
    
    Mix_Chunk* chunk = new Mix_Chunk;
    chunk->allocated = 1;
    chunk->alen = samples * 2;
    chunk->abuf = reinterpret_cast<Uint8*>(buffer);
    chunk->volume = 75;
    
    return chunk;
}
# Asteroids Game - Development Notes

## CURRENT GAME STATE (As of Last Session)

### Game States (from renderer.hpp):
- STATE_BOOT - Boot sequence (working)
- STATE_LANGUAGE - Language select screen (12 languages, SCROLLING WORKS)
- STATE_MENU - Main menu (5 items, working)
- STATE_PLAYING - Gameplay (working)
- STATE_PAUSED - Pause menu (5 items, working)
- STATE_CONTROLS - Controls display (static, working)
- STATE_GAMEOVER - Game over screen (working)
- STATE_VICTORY - Victory screen (working)
- STATE_CUTSCENE - Cutscenes (working)
- STATE_LEVEL_PREVIEW - Level preview (working)
- STATE_DEV_MENU - Dev/debug menu (68 items, SCROLLING WORKS)
- STATE_OMEGA_MENU - Omega menu (5 items, SCROLLING WORKS)

### Menu System Overview:
| Menu | Items | Scroll | Selection Logic | Status |
|------|-------|--------|-----------------|--------|
| Main Menu | 5 | No | menuSelection (0-4) | DONE |
| Options Menu | 14 | Yes | optionsSelection (0-13) | FIXED - all selectable with [SELECT] labels |
| Language Menu | 12 | Yes | selectedLanguage (0-11) | DONE |
| Dev Menu | 68 | Yes | devMenuSelection (0-67) | DONE |
| Omega Menu | 5 | Yes | omegaMenuSelection (0-4) | DONE |
| Pause Menu | 5 | No | pauseSelection (0-4) | DONE |
| Controls Screen | ~15 | No | Static display | N/A |
| High Scores | 5 | No | Static display | N/A |

### SCROLLING SYSTEM - COMPLETED

**What was fixed:**
1. Fixed maxScroll formula producing wrong sign (was positive, needed negative)
2. Reduced maxScroll boundary from 600/650 to 450 for more scroll range
3. Reduced scroll speed from 15 to 6 for smoother feel
4. Made scroll speed consistent in both directions (+6/-6)
5. Added scrollbars to all 4 scrolling menus

**Technical Implementation (renderer.cpp):**
```cpp
// Formula: desiredScroll = targetY - itemY (negative = scroll up)
int desiredScroll = targetY - itemY;

// Clamping: prevent scroll past first/last items
if (desiredScroll > 0) desiredScroll = 0;
int maxScroll = 450 - (startY + (numItems - 1) * itemHeight);
if (desiredScroll < maxScroll) desiredScroll = maxScroll;

// Smooth easing: step size of 6 per frame
if (scrollOffset < desiredScroll) scrollOffset += 6;
else if (scrollOffset > desiredScroll) scrollOffset -= 6;
```

## TASKS - PRIORITY ORDER

### PHASE 1: CRITICAL (Do Now - Before Next Play Session)
- [ ] Test scrolling in all 4 menus (language, options, dev, omega)
- [ ] Verify scroll doesn't "go back too soon" - may need to adjust maxScroll from 450 to 400 or 350
- [ ] Verify smooth scrolling speed of 6 feels right (may need 5 or 4)
- [ ] Check omega menu actually functions properly with 5 items

### PHASE 2: IMPORTANT (Do This Week)
- [ ] Ensure all menu options are selectable in all menus
- [ ] Fix any scrollbar visibility issues
- [ ] Add scroll indicators (^ v arrows) when at scroll limits
- [ ] Test with controller/keyboard to ensure navigation feels good

### PHASE 3: NICE TO HAVE (Sometime Soon)
- [ ] Add sound effects for menu scrolling
- [ ] Add keyboard/controller hints in UI
- [ ] Enhance scrollbar visibility
- [ ] Add scroll momentum/inertia

### PHASE 4: FUTURE (Later)
- [ ] Add more menu polish effects
- [ ] Consider menu animations
- [ ] Add haptic feedback for controllers
- [ ] Add multilingual menu hints

## KNOWN ISSUES & BUGS

### Confirmed Bugs:
1. **Scrolling may still go back too soon** - maxScroll=450 may still be too restrictive
   - Fix: Lower maxScroll to 400 or 350
   
2. **Scrollbar thumb position calculation** - needs verification
   - Fix: Test visually and adjust formula if needed

3. **Language menu scrollbar** - uses maxScroll from earlier in function
   - Status: Should be correct, needs testing

### Potential Issues:
- Smooth scrolling speed of 6 might feel too fast or too slow
- Scrollbar may not be visible enough on all display modes
- Some items near scroll boundaries may not center properly

## GAME FEATURES SUMMARY

### Core Gameplay:
- [x] Ship movement (thrust, rotate left/right)
- [x] Shooting mechanics
- [x] Debris destruction
- [x] Power-ups system
- [x] Boss fights
- [x] Multiple levels
- [x] Secrets collection
- [x] Scoring system
- [x] Lives system
- [x] Co-op mode (via Omega menu)
- [x] Hardcore mode (via Omega menu)
- [x] Infinite bosses mode (via Omega menu)
- [x] Chaos mode (via Omega menu)

### Menus:
- [x] Boot sequence
- [x] Language selection (12 languages)
- [x] Main menu with high scores
- [x] Options menu (14 settings)
- [x] Pause menu
- [x] Controls display
- [x] Dev/debug menu (68 options)
- [x] Omega menu (5 dangerous features)
- [x] Game over screen
- [x] Victory screen
- [x] Level preview
- [x] Cutscenes

### Visual Effects:
- [x] CRT curvature
- [x] Scanlines
- [x] Vignette
- [x] Screen shake
- [x] Screen flash
- [x] Particle effects
- [x] Motion blur
- [x] Post-processing
- [x] Color palette cycling
- [x] Multiple background styles

### Audio:
- [x] Music system
- [x] Sound effects
- [x] Volume controls
- [x] Music/SFX mute toggles

### Debug Features:
- [x] God mode
- [x] Infinite lives
- [x] Max power-ups
- [x] Level skip
- [x] Score boost
- [x] Instant win
- [x] Spawn boss/powerups
- [x] Debug info overlay
- [x] Hitbox display
- [x] Velocity display
- [x] Performance metrics
- [x] Memory debugging
- [x] Entity physics display

## VERSION HISTORY

- v1.0 - Initial scrolling implementation (broken - maxScroll wrong sign)
- v1.1 - Fixed maxScroll formula to produce negative values, added scrollbars
- v1.2 - Reduced scroll speed from 15 to 6, adjusted maxScroll from 500 to 450
- v1.3 - Made scroll speed consistent (+6/-6), verified menu selection works

## QUICK REFERENCE

### Files:
- src/game.cpp - Game logic, state management, input handling
- src/game.hpp - Game class, state enums, member variables
- src/renderer.cpp - All menu rendering, scrolling logic
- src/renderer.hpp - Renderer class, scroll offset variables
- src/audio.cpp - Audio system
- src/entities.cpp - Game entities (player, bullets, debris, etc.)
- localization.h - Translation system, text IDs

### Key Variables:
- menuSelection (0-4) - Main menu selection
- optionsSelection (0-7) - Options menu selection (8 items)  
- selectedLanguage (0-11) - Language selection
- devMenuSelection (0-67) - Dev menu selection
- omegaMenuSelection (0-4) - Omega menu selection

### Scroll Variables:
- languageScrollOffset - Language menu scroll
- optionsScrollOffset - Options menu scroll
- devMenuScrollOffset - Dev menu scroll
- omegaMenuScrollOffset - Omega menu scroll
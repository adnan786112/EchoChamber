# ECHO CHAMBER

**A top-down arena shooter where your past inputs hunt you.**

Every 10 seconds, a hostile clone spawns that replays YOUR exact movement and shooting from the previous cycle. Survive as long as possible against an ever-growing army of yourself.

---

## Game Design

| Element | Description |
|---------|-------------|
| **Genre** | Top-down arena shooter / survival |
| **Camera** | Follow camera with lag (top-down perspective) |
| **Controls** | WASD + Arrow Keys (movement), Mouse aim, Left Click (full-auto fire) |
| **Core Mechanic** | Every 10s a clone appears replaying your recorded inputs |
| **Enemies** | Only YOUR clones — no hand-designed AI |
| **Win/Loss** | Survive as long as possible. Score = time + kill bonuses |
| **Visual Tone** | Dark, glitchy, monochrome with cyan/red accents |

---

## Project Structure

```
Source/EchoChamber/
├── EchoChamber.h/.cpp                          # Module definition
├── EchoChamber.Build.cs                        # Build configuration
├── Public/
│   ├── EchoChamberPlayerCharacter.h            # Player: movement, shooting, follow cam
│   ├── InputRecorder.h                         # Records player input into cycles
│   ├── EchoChamberClone.h                      # Enemy clone that replays recorded input
│   ├── CloneSpawner.h                          # Manages clone lifecycle & spawning
│   ├── EchoChamberGameMode.h                   # Game flow, scoring, restart
│   ├── EchoChamberHUD.h                        # Minimal dark-themed HUD
│   ├── JuiceManager.h                          # Screen shake, hit freeze, audio scaling
│   └── EchoChamberProjectile.h                 # Projectile for player & clones
└── Private/
    ├── EchoChamberPlayerCharacter.cpp
    ├── InputRecorder.cpp
    ├── EchoChamberClone.cpp
    ├── CloneSpawner.cpp
    ├── EchoChamberGameMode.cpp
    ├── EchoChamberHUD.cpp
    ├── JuiceManager.cpp
    └── EchoChamberProjectile.cpp
```

---

## Setup Instructions (UE5)

### 1. Create a New UE5 C++ Project

1. Open Unreal Engine 5 (5.3+ recommended)
2. Create a new **Blank C++ project** named `EchoChamber`
3. Replace the generated `Source/EchoChamber/` folder with this repository's `Source/EchoChamber/` folder
4. Right-click your `.uproject` file → **Generate Visual Studio project files**
5. Build the project (Ctrl+B in Visual Studio / Rider)

### 2. Create Input Mapping Context (Enhanced Input)

In the Content Browser, create the following:

1. **Input Mapping Context** → `IMC_EchoChamber`
2. **Input Actions:**
   - `IA_Move` (Value Type: **Axis2D**)
     - Bind: W/S/A/D (with Swizzle/Negate modifiers for each axis)
     - Bind: Arrow Keys (same setup)
   - `IA_Look` (Value Type: **Axis2D**)
     - Bind: Mouse XY Delta
   - `IA_Fire` (Value Type: **Bool**)
     - Bind: Left Mouse Button

3. Assign these to the Player Character Blueprint's input properties.

### 3. Setup the Player Character

1. Create a Blueprint child of `EchoChamberPlayerCharacter` → `BP_Player`
2. Add a **Static Mesh** or **Skeletal Mesh** for the player visual
3. In Details panel, assign:
   - `Default Mapping Context` → `IMC_EchoChamber`
   - `Move Action` → `IA_Move`
   - `Look Action` → `IA_Look`
   - `Fire Action` → `IA_Fire`
   - `Projectile Class` → `BP_Projectile` (see step 5)

### 4. Setup the Clone

1. Create a Blueprint child of `EchoChamberClone` → `BP_Clone`
2. Add the same mesh as the player but with a **different material** (red/glitchy)
3. Assign `Clone Projectile Class` → `BP_CloneProjectile` or same `BP_Projectile`

### 5. Setup the Projectile

1. Create a Blueprint child of `EchoChamberProjectile` → `BP_Projectile`
2. Assign a small sphere mesh (or use the default)
3. Create a simple **emissive material** with a parameter named `EmissiveColor`
4. The code will auto-set cyan for player bullets and red for clone bullets

### 6. Setup the Level

1. Create a **flat arena** (a large plane or BSP box)
2. Add some **pillar meshes** for cover
3. Add a **floor collision plane** (for mouse cursor trace — the aim system)
4. Place a `PlayerStart` actor

### 7. Configure World Settings

In your level's **World Settings**:
- `Game Mode Override` → `EchoChamberGameMode` (or your BP child)
- In the GameMode settings:
  - `Default Pawn Class` → `BP_Player`
  - `HUD Class` → `EchoChamberHUD`

### 8. Setup the Clone Spawner

**Option A:** Place a `CloneSpawner` actor in the level manually.
**Option B:** Set `CloneSpawnerClass` in the GameMode — it auto-spawns one.

In the CloneSpawner Details:
- `Clone Class` → `BP_Clone`

### 9. (Optional) Add JuiceManager

1. Open `BP_Player` Blueprint
2. Add Component → `JuiceManager`
3. (Optional) In the JuiceManager details, assign a `Music Component` reference for dynamic pitch

### 10. (Optional) Add a Ground Plane for Aim

The mouse-aim system uses `GetHitResultUnderCursor`. Make sure your arena floor has:
- Collision enabled
- Responds to **Visibility** trace channel

---

## Key Tunable Values (all in Editor Details Panel)

| Property | Location | Default | Description |
|----------|----------|---------|-------------|
| Cycle Duration | InputRecorder | 10s | Time between clone spawns |
| Fire Rate | PlayerCharacter | 10/s | Full-auto fire speed |
| Max Active Clones | CloneSpawner | 20 | Performance cap |
| Speed Escalation | CloneSpawner | +3%/gen | Clones get faster over time |
| Points Per Second | GameMode | 10 | Score from surviving |
| Points Per Kill | GameMode | 50 | Score from killing clones |
| Kill Time Dilation | JuiceManager | 0.05 | Hit-freeze intensity |
| Camera Lag Speed | PlayerCharacter | 8.0 | Follow cam smoothness |

---

## Architecture Highlights (for portfolio discussion)

1. **Input Recording & Replay System** — Frame-accurate serialization with interpolated playback
2. **Emergent Difficulty** — No hand-authored AI; complexity grows from player's own behavior
3. **Component Architecture** — Each system (recording, spawning, juice) is a self-contained `UActorComponent`
4. **Event-Driven Design** — Systems communicate via `DECLARE_DYNAMIC_MULTICAST_DELEGATE`
5. **Performance-Conscious** — Clone cap, recording rate control, cleanup of dead actors
6. **Enhanced Input System** — Modern UE5 input with WASD + Arrow key dual binding
7. **Data-Driven Tuning** — All values exposed via `UPROPERTY(EditAnywhere)` for designer iteration

---

## Controls

| Input | Action |
|-------|--------|
| W / Up Arrow | Move Forward |
| S / Down Arrow | Move Backward |
| A / Left Arrow | Move Left |
| D / Right Arrow | Move Right |
| Mouse | Aim Direction |
| Left Mouse Button (Hold) | Fire (Full Auto) |
| R | Restart (after death) |

---

## Visual Theme: "Echo Chamber"

- **Background:** Dark, near-black arena with subtle grid lines
- **Player:** Clean, bright cyan glow
- **Clones:** Red/purple glitchy version of player, slightly transparent
- **Projectiles:** Cyan (player) vs Red (clone) tracers
- **UI:** Monochrome with cyan highlights, glitch text effects
- **Audio:** Ambient drone that increases in pitch/tempo as clone count grows
- **Effects:** Screen shake on fire/hit, hit-freeze on kills, FOV punch on clone spawn

---

## License

This project is for portfolio/educational purposes.

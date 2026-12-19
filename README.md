# Neon Tank Arena — OpenGL 2D Game Project

An original 2D arcade tank shooter built in **C++** using **OpenGL (fixed-function pipeline)** and **freeglut / GLUT** (`800 x 600`, double buffered, `gluOrtho2D`).

---

## Game Idea

Pilot a neon-armored tank inside a geometric cyber-arena defended by waves of animated enemy drones:
- **Ricochet Lasers**: Laser bolts bounce up to **2 times** off arena walls and cover obstacles, turning gold on bounce and awarding a **+50 RICOCHET BONUS** when hitting a drone.
- **Enemy Variety**: Fast **Scout Drones** (1 HP) and armored **Heavy Drones** (2 HP with breakable gold shield rings from Wave 2+).
- **Energy Orbs**: Rotating neon crystals periodically spawn in the arena for **+75 points** and a chance to restore **+1 Life** (up to 5).
- **Bonus Sound Effects**: Non-blocking retro arcade sound effects (Windows Beep API, no external libraries required; toggle anytime with `M`).

---

## Keyboard Controls

| Key | Action |
|---|---|
| `W` / `S` or `Up` / `Down` | Move tank forward / backward |
| `A` / `D` or `Left` / `Right` | Rotate tank left / right |
| `SPACE` | Fire bouncing laser bolt (also starts game from Menu) |
| `ENTER` | Start game (from Menu) / Restart (from Game Over) / Resume (from Pause) |
| `P` | Pause / Resume gameplay |
| `R` | Restart game (from Game Over or Pause) |
| `M` | Toggle sound effects ON / OFF |
| `ESC` | Pause (during gameplay) / Return to Menu / Exit (from Menu) |

---

## How to Build & Run

### VS Code on Windows (MSYS2 UCRT64)

Open the folder containing `main.cpp` in VS Code and press **Ctrl+Shift+B** to build and run. Press **Enter** in the game window to start. Close the game before rebuilding. To play again without compiling, double-click `neon_tank_arena.exe`.

The VS Code tasks use `C:\msys64\ucrt64\bin\g++.exe` and link freeglut statically. If the compiler or freeglut is missing, run the following command once in **MSYS2 UCRT64**.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut
```

### 1. Visual Studio (Windows + freeglut)
1. Create a new **Empty C++ Project** and add `main.cpp`.
2. Install/configure **freeglut** (e.g., via NuGet `freeglut` or by setting Include/Library directories to your freeglut folder).
3. Link `freeglut.lib`, `opengl32.lib`, and `glu32.lib` (and place `freeglut.dll` next to the `.exe` if not using NuGet).
4. Build and run (`Ctrl + F5`).

### 2. Code::Blocks (Windows + MinGW + freeglut)
1. Create a new **GLUT Project** (or Empty Project) and replace the source with `main.cpp`.
2. In **Project -> Build Options -> Linker Settings**, ensure these libraries are linked:
   `freeglut` (or `glut32`), `opengl32`, `glu32`, `winmm`, `gdi32`.
3. Build and run (`F9`).

### 3. Linux (`g++` + freeglut)
```bash
sudo apt-get install freeglut3-dev
g++ main.cpp -o neon_tank_arena -lGL -lGLU -lglut -lm
./neon_tank_arena
```

---

## Team Division (Section 8 Requirements)

| Student | Mandatory Requirements | Functions in `main.cpp` |
|---|---|---|
| **Student 1** | 1. Drawing Shapes & Colors<br>2. Object Movement & Animation | `drawFilledCircle`, `drawCircleOutline`, `drawHeartIcon`, `drawArenaBackground`, `drawObstacles`, `drawPlayerTank`, `drawDrones`, `drawLasers`, `drawEnergyOrbs`, `drawParticles`, `spawnExplosion`, `updateAnimations` |
| **Student 2** | 3. Keyboard Control & Interactive Game<br>4. Obstacles & Collision Detection | `initObstacles`, `checkCircleCircleCollision`, `checkCircleRectCollision`, `hitsAnyObstacle`, `firePlayerLaser`, `updatePlayerMovement`, `updateLasersAndCollisions`, `updateDronesAndCollisions`, `updateEnergyOrbs`, `handleKeyboardDown/Up`, `handleSpecialDown/Up` |
| **Student 3** | 5. Display Text<br>6. Score System<br>7. Game States<br>8. Complete Game | `drawText`, `drawCenteredText`, `addFloatingText`, `addScore`, `drawHUD`, `drawFloatingPopups`, `drawMenuScreen`, `drawPausedOverlay`, `drawGameOverScreen`, `spawnWave`, `resetGame`, `display`, `timerCallback`, `reshape`, `initOpenGL`, `main` |

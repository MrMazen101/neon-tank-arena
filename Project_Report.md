# OpenGL Game Development Project Report
## Neon Tank Arena

**Course:** Computer Graphics (C++ with OpenGL & freeglut/GLUT)  
**Group Number:** `[Insert Group Number]`  
**Team Members:**  
- **Student 1:** `[Insert Name & ID]` — Requirements 1–2 (Drawing, Colors, Movement & Animation)  
- **Student 2:** `[Insert Name & ID]` — Requirements 3–4 (Keyboard Control, Obstacles & Collision Detection)  
- **Student 3:** `[Insert Name & ID]` — Requirements 5–8 (Display Text, Score System, Game States & Complete Game)  

---

## 1. Game Idea

**Neon Tank Arena** is an original 2D top-down arcade shooter developed in C++ using the OpenGL fixed-function pipeline (`glBegin`/`glEnd`, `gluOrtho2D`) and `freeglut` at a fixed `800 x 600` resolution with double buffering.

The player pilots a rotating neon tank inside a cyber-grid arena containing four geometric cover walls. Waves of animated enemy drones (fast **Scout Drones** and 2-HP armored **Heavy Drones**) hunt the player while bouncing off obstacles. The player fires laser bolts that can **ricochet up to two times** off arena walls and obstacles—turning gold after bouncing and awarding a **+50 Ricochet Bonus** on impact. Collectible **Energy Orbs** spawn periodically for bonus points and extra lives.

---

## 2. Keyboard Controls

| Key | Function |
|---|---|
| `W` / `S` or `Up` / `Down` | Drive tank forward / backward |
| `A` / `D` or `Left` / `Right` | Rotate tank counter-clockwise / clockwise |
| `SPACE` | Fire ricochet laser bolt (or start game from Menu) |
| `ENTER` | Start game from Menu / Restart from Game Over / Resume from Pause |
| `P` | Pause or resume gameplay |
| `R` | Restart the game (from Game Over or Pause) |
| `M` | Toggle bonus sound effects ON / OFF |
| `ESC` | Pause during play / Return to Menu / Exit from Menu |

---

## 3. Implementation of Mandatory Requirements

### Student 1 — Requirements 1 & 2
1. **Drawing Shapes & Colors:**  
   All visuals are built from OpenGL primitives (`GL_QUADS`, `GL_TRIANGLES`, `GL_POLYGON`, `GL_LINES`, `GL_LINE_LOOP`, `GL_TRIANGLE_FAN`) with a cohesive neon color palette. Helpers such as `drawFilledCircle`, `drawCircleOutline`, and `drawHeartIcon` render the pulsing cyber-grid, beveled cover walls, multi-part tank (chassis, treads, octagonal turret, cannon barrel), diamond Scout Drones, hexagonal Heavy Drones with shield rings, glowing lasers, energy crystals, and HUD life hearts.
2. **Object Movement & Animation:**  
   Smooth 60 FPS motion is driven by `glutTimerFunc(16, timerCallback, 0)` and `GLUT_DOUBLE` (`glutSwapBuffers()`). Animations include shifting tank treads as the tank moves, cannon recoil kickback on shooting, invulnerability blinking, rotating drones with pulsing cores, rotating energy orbs, fading explosion particles (`spawnExplosion`), brief screen shake on damage, and a live rotating tank preview on the menu screen.

### Student 2 — Requirements 3 & 4
3. **Keyboard Control & Interactive Game:**  
   Continuous, responsive controls are implemented using `glutKeyboardFunc`, `glutKeyboardUpFunc`, `glutSpecialFunc`, and `glutSpecialUpFunc` backed by boolean key-state arrays (`keyDown`, `specialKeyDown`). This allows simultaneous driving, rotating, and firing without OS key-repeat stutter.
4. **Obstacles & Collision Detection:**  
   Four symmetric rectangular cover walls (`initObstacles`) and the arena boundaries are checked using two collision algorithms:
   - **Circle-vs-AABB (`checkCircleRectCollision`):** Resolves tank X/Y movement separately for smooth wall sliding, deflects patrolling drones, and bounces laser bolts with reflection (`vx = -vx` or `vy = -vy`).
   - **Circle-vs-Circle (`checkCircleCircleCollision`):** Detects laser-vs-drone hits (damage, explosion, score), drone-vs-tank hits (life loss, invulnerability shield, Game Over at 0 lives), and tank-vs-orb pickups.

### Student 3 — Requirements 5, 6, 7 & 8
5. **Display Text:**  
   `drawText` and `drawCenteredText` use `glutBitmapCharacter` and `glutBitmapWidth` to render crisp HUD labels, menu instructions, wave banners, and rising floating popups (`+100`, `+150 RICOCHET!`, `SHIELD HIT!`).
6. **Score System:**  
   `addScore` tracks current `score` and session `highScore`. Players earn +100 per Scout Drone, +150 per Heavy Drone, +50 extra for ricochet bank-shots, +75 for Energy Orbs, and +200 for clearing a wave.
7. **Game States:**  
   Managed via `enum GameState { STATE_MENU, STATE_PLAYING, STATE_PAUSED, STATE_GAME_OVER }`, supporting the full transition flow (`MENU -> PLAYING` via `ENTER`/`SPACE`, `PLAYING -> PAUSED` via `P`, `PLAYING -> GAME OVER` at `lives == 0`, and `GAME OVER -> PLAYING`/`MENU` via `R`/`ENTER`/`ESC`).
8. **Complete Game Integration:**  
   `resetGame()`, `spawnWave()`, `display()`, `timerCallback()`, `reshape()`, and `main()` integrate all modules cleanly into a complete, replayable arcade game.

### Bonus Feature — Sound Effects
Non-blocking retro arcade sound effects (laser shot, wall ricochet, drone explosion, orb pickup, player hit, wave clear, game over) are implemented using the Windows `Beep` API on a lightweight background thread (`CreateThread`), requiring zero external audio libraries and compiling safely on non-Windows platforms.

---

## 4. Screenshots

> *Run the game and replace the three placeholders below with your actual screenshots before exporting this report to PDF.*

| Main Menu (`STATE_MENU`) | Active Gameplay (`STATE_PLAYING`) | Game Over (`STATE_GAME_OVER`) |
|---|---|---|
| `[Insert Menu Screenshot]` | `[Insert Gameplay Screenshot]` | `[Insert Game Over Screenshot]` |

# KLASK ESP32 Arcade 🎮

A two-player, **KLASK-inspired arcade game** made with an **ESP32-WROOM-32**, a **3.5-inch 320 × 480 TFT display**, and **two analog joysticks**. Players control their strikers, hit a moving ball, avoid magnetic pieces, and race to six points.

> **Independent fan project:** This is not an official KLASK game or product, and it is not affiliated with the original game's creators.

## ✨ Features

- **Local two-player gameplay** using two analog joysticks.
- **Color selection** for each player in the main menu.
- **Two-player ready system:** both players must independently select START.
- **Six-point scoreboard** displayed as circles that fill as points are scored.
- **Ball physics:** momentum, rolling friction, wall rebounds, and striker collisions.
- **Three magnetic pieces:** the ball can push them, and they are attracted to nearby players.
- **Distance-based magnetic attraction:** begins within 50 pixels and increases as a player gets closer.
- **Multiple ways to score:** goal, opponent's striker entering its own goal, two magnets attached to an opponent, or simulated striker control loss at the center boundary.
- **Countdown and racing-style start lights:** red field borders during the final countdown, followed by green.
- **Point pause:** the scoring moment remains visible for two seconds, with a joystick-movement skip option.
- **Full-screen winner display** and session match-win counters.
- **Optimized display rendering:** only changed 32 × 32 pixel tiles are sent to the TFT.
- **Customizable constants** grouped near the top of the source code.

## 🧰 Hardware

| Component | Details |
| --- | --- |
| Microcontroller | ESP32-WROOM-32 development board |
| Display | MCUFRIEND-compatible 3.5-inch TFT, 320 × 480, display ID `0x9487` |
| Controllers | Two analog joysticks, each with X and Y outputs |
| Software | Arduino IDE and ESP32 board package (original setup used ESP32 core `2.0.17`) |
| Libraries | `MCUFRIEND_kbv`, `Adafruit GFX Library` |

### Joystick wiring

| Connection | ESP32 pin |
| --- | --- |
| Player 1 (top) X axis | GPIO34 |
| Player 1 (top) Y axis | GPIO35 |
| Player 2 (bottom) X axis | GPIO36 / VP |
| Player 2 (bottom) Y axis | GPIO39 / VN |
| Joystick power | 3.3 V |
| Joystick ground | GND |

**Important:** Use 3.3 V for the joysticks. Do not connect a 5 V analog signal to an ESP32 GPIO input.

### TFT wiring used in this build

| TFT signal | ESP32 GPIO |
| --- | --- |
| LCD_RST | GPIO32 |
| LCD_CS | GPIO33 |
| LCD_RS | GPIO15 |
| LCD_WR | GPIO4 |
| LCD_RD | GPIO2 |
| LCD_D0 | GPIO12 |
| LCD_D1 | GPIO13 |
| LCD_D2 | GPIO26 |
| LCD_D3 | GPIO25 |
| LCD_D4 | GPIO17 |
| LCD_D5 | GPIO16 |
| LCD_D6 | GPIO27 |
| LCD_D7 | GPIO14 |
| TFT VCC | 3.3 V |
| TFT GND | GND |

**Display note:** The exact display driver and pin configuration depend on your MCUFRIEND library setup. This pinout documents the original project wiring; other displays may need different settings. Some listed GPIOs are ESP32 boot-strapping pins. Disconnect power before changing wiring.

## 🕹️ Controls

Players sit on opposite sides of the display, so their menu directions are reversed.

| Player | Change color | Select START |
| --- | --- | --- |
| **Player 1 (top)** | Move joystick **left** | Move joystick **right** |
| **Player 2 (bottom)** | Move joystick **left** | Move joystick **right** |

- Return the joystick to the center between menu actions.
- A player's card displays **READY** after they select START.
- **The match starts only when both players have selected START.**
- Changing a color cancels that player's READY selection.
- During gameplay, each joystick moves its player's striker within that player's half of the field.

## 🏁 Starting a round

1. Both players select their colors and choose START in the main menu.
2. The round begins with a countdown from **10 to 0**, changing every **500 ms**.
3. When both players have moved their joysticks, the countdown jumps to **3** if it is still above 3.
4. The player **with the ball stays stationary** during the countdown. The player **without the ball can move** into position.
5. The border turns **red** during the final three counts, then **green** at zero.
6. The game displays PLAY and the round begins.

## 🏆 Scoring and match rules

A point is awarded when:

- The ball enters the opponent's goal.
- An opponent's striker enters their own goal (**KLASK**).
- An opponent collects **two magnetic pieces**.
- An opponent loses striker control by moving too aggressively against the center boundary (a digital game mechanic).

The first player to score **six points** wins the match. A full-screen victory display shows the winner and the number of matches won by each player during the current session. Session totals reset when the ESP32 restarts.

## 🧲 Customizing the magnetic pieces

The source code contains clearly named settings:

```cpp
const float MAGNET_ATTRACTION_RANGE = 50.0f;
const float MAGNET_ATTRACTION_FORCE = 900.0f;
const float MAGNET_MINIMUM_PULL = 35.0f;
const float MAX_MAGNET_SPEED = 145.0f;
const float MAGNET_FRICTION = 0.975f;
const float MAGNET_ATTACHMENT_EXTRA_DISTANCE = 2.0f;
```

- **`MAGNET_ATTRACTION_RANGE`**: maximum distance at which a magnet begins pulling toward a player, in pixels.
- **`MAGNET_ATTRACTION_FORCE`**: strength of the attraction; increases nonlinearly as distance decreases.
- **`MAGNET_MINIMUM_PULL`**: additional gradual pull inside the attraction range.
- **`MAX_MAGNET_SPEED`**: limits how fast a magnet can move.
- **`MAGNET_FRICTION`**: controls how quickly moving magnets slow down.
- **`MAGNET_ATTACHMENT_EXTRA_DISTANCE`**: adjusts how close a magnet must be before attaching.

### Other settings you can edit

| Setting | Default | Purpose |
| --- | --- | --- |
| `PLAYER_MOVEMENT_SPEED` | `390.0f` | Player movement speed |
| `MAX_BALL_SPEED` | `520.0f` | Maximum ball speed |
| `BALL_FRICTION` | `0.991f` | How long the ball keeps rolling |
| `BALL_WALL_BOUNCE` | `0.88f` | Ball rebound from walls |
| `PLAYER_RADIUS` | `11.0f` | Striker size |
| `BALL_RADIUS` | `7.0f` | Ball size |
| `GOAL_RADIUS` | `15.0f` | Goal size |
| `POINTS_TO_WIN` | `6` | Points needed to win |
| `COUNTDOWN_STEP_MS` | `500` | Time between countdown numbers |
| `POINT_DISPLAY_MS` | `2000` | Point celebration duration |
| `FRAME_INTERVAL_MS` | `33` | Minimum interval between gameplay frames |

Player and ball start positions, magnet positions, joystick sensitivity, and the color palette are also configurable near the beginning of the sketch.

## 🚀 Installation

1. Install the **ESP32 board package** in the Arduino IDE.
2. Install the **MCUFRIEND_kbv** and **Adafruit GFX Library** libraries.
3. Download and open **`KLASK_3_8_GitHub_Edition.ino`** in the Arduino IDE.
4. Select your ESP32 board and its serial port.
5. Connect the TFT and joysticks according to your display-driver configuration and the wiring tables above.
6. Keep both joysticks **centered during startup** so the game can calibrate them.
7. Compile and upload the sketch.
8. Select colors, have both players choose START, and play!

## 🧑‍💻 Code organization

The sketch is divided into sections with descriptive names:

1. **Display colors and geometry**: field dimensions, goal positions, and screen colors.
2. **Joystick settings**: pins, inversion, deadzone, and calibration.
3. **Game and magnet physics**: speeds, friction, collisions, and attraction.
4. **Game state**: menu, countdown, gameplay, scoring pause, and winner screen.
5. **Display rendering**: rotated sidebar text and 32 × 32 tile updates.
6. **Scoring logic**: goals, KLASK, magnets, and control loss.
7. **`setup()` / `loop()`**: initialization and the main game loop.

The game redraws only changed tiles during play and uses MCUFRIEND's `setAddrWindow()` and `pushColors()` functions for block transfers. The main menu and winner screen use a different display rotation from the gameplay field.

## ⚠️ Project status

This is a hobby build designed for one specific ESP32 and TFT wiring configuration. The latest refactored **KLASK 3.8** sketch has passed a basic C++ syntax check using substitute library interfaces, but **has not yet been compiled with the original ESP32/MCUFRIEND installation or verified on the physical hardware**. Keep a backup of your last known working version until you have tested this release.

## 📜 Disclaimer

This project is inspired by the physical KLASK game. It is an independent, unofficial fan-made implementation and is not affiliated with or endorsed by the original game's creators.

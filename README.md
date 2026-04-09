# 3D Chess ♟️

A lightweight, elegant 3D chess game written in **C** with **OpenGL** and **GLFW**. Designed to run smoothly at 60 FPS on low-end hardware — no dedicated GPU required.

![Language](https://img.shields.io/badge/Language-C17-blue)
![Graphics](https://img.shields.io/badge/Graphics-OpenGL%202.1-green)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey)
![License](https://img.shields.io/badge/License-MIT-yellow)

---

## ✨ Features

### 🎮 Gameplay & UI
- **Setup Lobby**: Interactive starting menu to choose your color (White/Black) and set AI difficulty before playing.
- **Dynamic Camera**: Hold **Right Mouse Button** and drag to rotate the camera exactly how you want around the 3D board.
- **Action HUD**: Features an active game timer (MM:SS) and a live material Scoreboard that dynamically evaluates your advantage/disadvantage against the AI.
- **Full chess rules**: legal move validation, check, checkmate, stalemate.
- **Special moves**: castling (kingside & queenside), en passant, pawn promotion.
- **Move highlighting**: select a piece to see all legal moves.
- **End Game Screen**: Captures match results (Win/Lose/Draw), final time played, total material score, and offers an instant "Back to Lobby" replay button.

### 🤖 AI Opponent
- **Minimax** algorithm with **alpha-beta pruning**
- **3 difficulty levels**:
  - Easy (depth 2) — casual play
  - Medium (depth 3) — reasonable challenge
  - Hard (depth 4) — strong play for experienced players
- **Move ordering** (MVV-LVA) for efficient search
- **Piece-square tables** for positional evaluation

### 🎨 Graphics
- **Procedurally generated** 3D chess pieces (surfaces of revolution)
- **Elegant wood-tone** color palette (warm cream & walnut)
- **Two-light setup**: warm key light + cool fill light
- **Smooth animations**: piece movement with easing and parabolic arcs
- **MSAA anti-aliasing** for clean edges
- **Display list optimization**: geometry compiled once, replayed each frame

### ⚡ Performance
- Runs at **60 FPS** on Intel integrated graphics
- **~20K triangles** total scene complexity
- **Zero textures** — all materials are procedural
- **Minimal memory footprint** (~5 MB total)
- **Fast startup** — no asset loading

---

## 🏗️ Building

### Prerequisites

| Tool | Version | Notes |
|------|---------|-------|
| **CMake** | 3.20+ | [Download](https://cmake.org/download/) |
| **C Compiler** | C17 support | MSVC (Visual Studio 2019+) or MinGW-w64 |
| **Git** | Any | For FetchContent to download GLFW |

### Build Steps

If you ever modify the source code and need to manually recompile the game, you can do so using CMake. Since the project uses FetchContent to automatically download and link its only dependency (GLFW), building is seamless.

Open a terminal or command prompt inside the `3D_Chess_game` folder:

```bash
# 1. Create a fresh build directory
mkdir build
cd build

# 2. Configure the project environment (Using MinGW as an example)
cmake .. -G "MinGW Makefiles"

# 3. Compile the executable
cmake --build . --config Release
```

> **Note**: CMake needs an internet connection during the first configuration to download GLFW.

### Run

Once the build hits 100%, run your game straight from the build folder:

```bash
./Chess3D.exe
```

---

## 🎮 Controls

| Input | Action |
|-------|--------|
| **Left Click** | Navigate lobby / Select piece / Move to square |
| **Right Mouse Drag** | Orbit / Rotate camera |
| **Right Click** | Deselect piece |
| **Scroll Wheel** | Zoom in / out |
| **ESC** | Open Pause Menu / Close Lobby |

---

## 📁 Project Structure

```
3D_Chess_game/
├── CMakeLists.txt           # Build system (CMake + FetchContent)
├── README.md                # This file
└── src/
    ├── main.c               # Game loop, state machine, input routing
    ├── chess_logic.h/c      # Full chess rules engine
    ├── renderer.h/c         # OpenGL rendering, procedural geometry
    ├── ai.h/c               # Minimax AI with alpha-beta pruning
    └── input.h/c            # GLFW input callbacks
```

### Architecture

```
┌──────────┐     ┌──────────────┐     ┌──────────┐
│  Input   │────▶│    Main      │────▶│ Renderer │
│ (GLFW)   │     │ (Game Loop)  │     │ (OpenGL) │
└──────────┘     └──────┬───────┘     └──────────┘
                        │
              ┌─────────┴─────────┐
              ▼                   ▼
        ┌──────────┐       ┌──────────┐
        │  Chess   │◀──────│    AI    │
        │  Logic   │       │(Minimax) │
        └──────────┘       └──────────┘
```

---

## 🎨 Visual Design

### Color Palette

| Element | Color | Hex |
|---------|-------|-----|
| Light squares | Warm cream | `#EDE0C2` |
| Dark squares | Rich walnut | `#8C5938` |
| White pieces | Ivory | `#F2EBD9` |
| Black pieces | Dark ebony | `#2E261E` |
| Board frame | Dark wood | `#52331E` |
| Background | Charcoal | `#1C1E24` |

### Piece Design

All pieces are **procedurally generated** using surfaces of revolution:
- **Pawn**: Smooth base → narrow stem → round head
- **Rook**: Column with battlement boxes on top
- **Knight**: Base column + angular horse head (manual geometry)
- **Bishop**: Tall tapered column → pointed mitre
- **Queen**: Elegant tall profile with crown bulge
- **King**: Tallest piece with a cross on top

---

## 🔧 Optimization Notes

### Current Optimizations
- **Display Lists**: All piece geometry is compiled once into OpenGL display lists
- **Fixed-function pipeline**: No shader compilation overhead
- **Zero textures**: All colors via materials — zero VRAM for textures
- **Alpha-beta pruning**: Reduces AI search tree by 50–90%
- **MVV-LVA move ordering**: Improves pruning efficiency dramatically
- **VSync**: Prevents unnecessary overdraw

### Further Optimization Ideas
1. **Dirty-flag rendering**: Only redraw when the board state changes or during animation
2. **Iterative deepening**: Allow AI to search deeper within a time budget
3. **Transposition table**: Cache evaluated positions to avoid re-evaluation
4. **Quiescence search**: Extend search through capture chains for better horizon

---

## 📋 System Requirements

| Component | Minimum | Recommended |
|-----------|---------|-------------|
| **CPU** | Intel i3 / AMD equivalent | Intel i5+ |
| **RAM** | 2 GB | 4 GB |
| **GPU** | Intel HD Graphics 3000 | Any with OpenGL 2.1 |
| **OS** | Windows 7+ | Windows 10/11 |
| **Disk** | 5 MB | 10 MB |

---

## 📜 License

This project is released under the **MIT License**. Feel free to use, modify, and distribute.

---

## 🙏 Acknowledgments

- [GLFW](https://www.glfw.org/) — Lightweight windowing and input library
- [LearnOpenGL](https://learnopengl.com/) — OpenGL learning resource
- [Chess Programming Wiki](https://www.chessprogramming.org/) — AI and rules reference

# The General (1999) — Qt 6 (C++20) & Python (GTK 4) Editions

Modern open-source remakes inspired by the classic turn-based grand strategy game ***The General*** (*«Генерал»*, 1999) by NewGame Software / Dmitry Gusarov.

This repository includes **two complete implementations** of the game:

1. **Qt 6 Widgets Edition (`src/`, C++20)** — Native desktop client supporting **MinGW 64-bit** and **MSVC 2022 64-bit** builds on Windows (as well as standard cross-platform CMake builds on Linux/macOS).
2. **Python / GTK 4 + libadwaita Edition (`general_game/`, `main.py`)** — Native Linux/GNOME desktop client using Cairo vector maps and charts, backed by a dependency-free pure-Python simulation engine.

<img width="1677" height="1062" alt="image" src="https://github.com/user-attachments/assets/76bf757e-738e-47ac-baf1-2679a22801ad" />

---

## Gameplay & Features

- **Classic Equal Start (2–20 Nations):** Every campaign generates a contiguous organic continent where all rival nations begin with identical territory, population, grain reserves, treasury, and leadership.
- **Grain-Centered Economy:** Balance peasant farming, grain sowing (**×2+** harvest yield in the Qt edition), dynamic world grain market prices, tax rates, public stability/morale, and recruitment of soldiers and scientists—with live pre-turn famine and budget deficit forecasts.
- **Six Classic Science Branches:** Allocate research across *Population Density*, *Natural Growth*, *Agriculture*, *Finance*, *Army Health / Military Strength*, and *Scientific Level / Scientific Method*.
- **Generals & Tactical Warfare:** Recruit officers from the rotating Military Academy pool (or **custom-commission** generals in the Qt edition). Manage *Age*, *Skill*, *Speed*, *Intelligence*, and *Morale*, and issue annual *Attack*, *Defend*, *Study*, or *Rest* orders. True to the 1999 original, higher **Speed** seizes more border territory on victory and grants combat initiative.
- **Simultaneous Turns & Fair AI:** All nations plan and resolve economy, research, and battles simultaneously without AI resource cheating. Multiple AI difficulty levels and distinct personalities (*Balanced*, *Agrarian/Economist*, *Scientific*, *Militarist/Raider*, *Opportunist*).
- **World Standings & Historical Graphs:** Multi-line historical charts (*Territory*, *Population*, *Army*, *Treasury*, *Science*, *Grain Price*) alongside full world rankings and battle chronicles.
- **JSON Save / Load & Themes:** Portable `.json` campaign save files and dark/light UI themes.

---

## Repository Structure

```text
.
├── CMakeLists.txt              # CMake build definition for Qt 6 C++20 edition & C++ unit tests
├── CMakePresets.json           # Preconfigured MinGW 64-bit and MSVC 2022 64-bit presets
├── src/
│   ├── core/                   # Qt/C++20 simulation engine (map, economy, combat, AI, JSON save/load)
│   └── ui/                     # Qt 6 Widgets UI (map, historical charts, command panels, themes)
├── main.py                     # Entry point for the Python / GTK 4 + libadwaita edition
├── run.sh                      # Convenience launcher script for Linux
├── general_game/
│   ├── engine.py               # Pure-Python turn-based simulation engine & AI
│   ├── mapgen.py               # Procedural continent generator & border transfer engine
│   ├── models.py               # Data models and JSON serialization
│   └── ui/                     # GTK 4 + libadwaita + Cairo UI panels, map, and charts
└── tests/
    ├── core_tests.cpp          # C++20 simulation unit tests (CTest)
    └── test_engine.py          # Python simulation unit tests (unittest)
```

---

## Building the Qt 6 Edition (C++20 — MinGW & MSVC)

### Prerequisites
- **CMake** 3.21 or newer
- **Ninja** build tool (bundled with Qt Maintenance Tool under `C:\Qt\Tools\Ninja`)
- **Qt 6** (`Core`, `Gui`, `Widgets` modules — configured by default for Qt `6.12.1` in [`CMakePresets.json`](CMakePresets.json))
- One of the following C++20 toolchains:
  - **MinGW-w64** (e.g., `C:\Qt\Tools\mingw1510_64`)
  - **MSVC 2022** (*Visual Studio 2022* with the *Desktop development with C++* workload and Windows 10/11 SDK)

> **Note:** If your Qt installation lives in a different folder or version than `C:/Qt/6.12.1`, either update `CMAKE_PREFIX_PATH` in `CMakePresets.json` or pass `-DCMAKE_PREFIX_PATH="C:/Qt/<version>/<toolchain>"` on the command line.

### Option A: Qt 6 + MinGW 64-bit (PowerShell)

```powershell
# 1. Put MinGW and Qt MinGW binaries on PATH
$env:PATH = "C:\Qt\Tools\mingw1510_64\bin;C:\Qt\6.12.1\mingw_64\bin;$env:PATH"

# 2. Configure & build Release binary into ./build
C:\Qt\Tools\CMake_64\bin\cmake.exe --preset mingw64
C:\Qt\Tools\CMake_64\bin\cmake.exe --build --preset mingw64

# 3. Run C++ simulation tests
C:\Qt\Tools\CMake_64\bin\ctest.exe --preset mingw64

# 4. (Optional) Bundle Qt & MinGW runtime DLLs next to build\TheGeneral.exe
C:\Qt\6.12.1\mingw_64\bin\windeployqt.exe --no-translations --compiler-runtime build\TheGeneral.exe

# 5. Launch the game
.\build\TheGeneral.exe
```

### Option B: Qt 6 + MSVC 64-bit (Visual Studio 2022 / 2026)

From an **x64 Native Tools Command Prompt** / **Developer PowerShell for VS** (so `cl.exe` and the Windows SDK are in your environment):

```powershell
# 1. Configure & build Release binary into ./build-msvc
C:\Qt\Tools\CMake_64\bin\cmake.exe --preset msvc2022
C:\Qt\Tools\CMake_64\bin\cmake.exe --build --preset msvc2022

# 2. Run C++ simulation tests
C:\Qt\Tools\CMake_64\bin\ctest.exe --preset msvc2022

# 3. (Optional) Bundle Qt runtime DLLs next to build-msvc\TheGeneral.exe
C:\Qt\6.12.1\msvc2022_64\bin\windeployqt.exe --no-translations --compiler-runtime build-msvc\TheGeneral.exe

# 4. Launch the game
.\build-msvc\TheGeneral.exe
```

*(Tip: From a regular PowerShell window, you can initialize MSVC inline via `vcvars64.bat`, e.g.:)*
```powershell
cmd /c "`"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat`" && C:\Qt\Tools\CMake_64\bin\cmake.exe --preset msvc2022 && C:\Qt\Tools\CMake_64\bin\cmake.exe --build --preset msvc2022"
```

### Option C: Generic CMake Build (Custom Qt Path / Linux / macOS)

```bash
cmake -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x/gcc_64"
cmake --build build
ctest --test-dir build --output-on-failure
./build/TheGeneral
```

---

## Running the Python / GTK 4 Edition

### Prerequisites (Linux / WSLg)

Requires **Python 3.9+** with PyGObject (`gi`), Cairo bindings, GTK 4, and libadwaita 1:

- **Ubuntu / Debian:**
  ```bash
  sudo apt update
  sudo apt install python3 python3-gi python3-gi-cairo gir1.2-gtk-4.0 gir1.2-adw-1
  ```
- **Fedora:**
  ```bash
  sudo dnf install python3 python3-gobject python3-cairo gtk4 libadwaita
  ```
- **Arch Linux:**
  ```bash
  sudo pacman -S python python-gobject python-cairo gtk4 libadwaita
  ```

### Launch the Game

```bash
./run.sh
# or directly:
python3 main.py
```

### Run Python Unit Tests

The core simulation engine (`general_game/engine.py`, `mapgen.py`, `models.py`) has zero external dependencies and can be tested on any OS with standard Python 3:

```bash
python3 -m unittest discover -s tests -v
```

---

## Keyboard Shortcuts

| Action | Qt 6 Edition | Python / GTK 4 Edition |
| :--- | :--- | :--- |
| **End Turn** | `F9` | `Ctrl+Enter` |
| **New Campaign** | `Ctrl+N` | `Ctrl+N` |
| **Save Campaign** | `Ctrl+S` | `Ctrl+S` |
| **Load Campaign** | `Ctrl+O` | `Ctrl+O` |
| **Switch Tabs** | `1` – `5` | Header View Switcher |
| **Quick Attack** | Double-click bordering rival on map | Select neighbor on map → *Order Attack* |
| **Sandbox / God Console** | `Ctrl+Shift+G` | `Ctrl+Shift+G` |

---

## Strategy Guide

1. **Turns 1–3 — Compound Your Grain First:**
   - Every unit of grain sown in the Qt edition yields **×2.0+** (+0.15 per *Agriculture* level) on the next harvest. Avoid selling seed grain early so your harvest compounds exponentially.
   - Keep taxes moderate (**12%–16%**) to avoid growth and stability penalties, and retain a **10%–15% food buffer** above annual consumption so a harsh weather roll never triggers famine.
2. **Research Priority (*Agriculture → Finance → Science → Military*):**
   - Early game: emphasize **Agriculture** (raises sowing cap and yield) and **Scientific Level / Method** (multiplies all future research), supported by **Finance** and **Population Density**.
   - Mid game: shift heavily into **Army Health / Military Strength** and **Finance** (boosts tax efficiency and reduces troop/scientist upkeep) before major wars.
3. **Maintain a Lean, Deterrent Army:**
   - Upkeep drains your treasury if you over-recruit on Turn 1. Track neighboring troop counts on the map and stay close to your strongest neighbor's army size until your economy is ready to fund an offensive.
   - Sell grain surpluses when market prices spike; buy grain when prices dip if you need extra seed.
4. **General Selection & Morale Cycling:**
   - Commission young generals (age 19–25) with high **Speed** and **Intelligence**—Speed determines both initiative and how much territory you annex per victory, while youth accelerates morale recovery and delays old-age mortality.
   - Never attack with exhausted generals (low morale severely penalizes combat strength). Rotate tired commanders to **Rest** while a fresh commander defends or attacks.
   - Watch for neighbors weakened by war with another AI and strike decisively with numerical superiority to capture their territory, citizens, treasury, and granaries.
5. **Endgame Closure:**
   - Once you control ~35%–40% of the continent, focus research on **Military** and **Finance** and run multiple high-speed generals across separate fronts simultaneously so remaining rivals cannot recover.

# ARDY Escaper — AFNAN ALI NURADIN

## Project
- **Role:** Escaper. It detects the Shooter in its own camera image, moves away and hides behind obstacles.
- **Teammate (Shooter):** RIMA ALI NURADIN
- **Demo video:** TODO: YouTube link

## Requirements
- Windows 10 or 11 with an NVIDIA graphics card
- N8RO, N8RO Lens, the Lens SDK and the ARDY package
- N8RO path: `C:\N8RO` (defined in `vision/config.py` and `plugin/Config.h`)
- Visual Studio 2022 or later (Desktop development with C++), Python 3, Git
- `pip install -r vision/requirements.txt` (OpenCV must be version 4: version 5 has no HOG people detector)

## How it works
| File | What it does |
|---|---|
| `vision/detect.py` | Finds a person with OpenCV's HOG detector, computes bearing and range, sends JSON over UDP |
| `vision/config.py` | Settings for the vision script |
| `plugin/EscaperBrain.*` | The state machine. Plain C++, no N8RO code |
| `plugin/Config.h` | Site origin, boundary, obstacles, timings |
| `plugin/test_brain.cpp` | Tests the state machine without N8RO |

States: **Wait** → (Shooter seen) → **Move away** → (behind an obstacle, Shooter not seen) → **Hide** → (5 minutes over) → **Time is up**. If the Shooter is seen again while hiding, it goes back to **Move away**. A hit ends the run.

The hiding place is the nearest obstacle that can be put between the Escaper and the last place it saw the Shooter, without walking past the Shooter. Decisions use only the Escaper's own camera; the position received over the network only draws the Shooter in the scene.

## Building the plugin
1. In the N8RO folder: `call setup.cmd`
2. `dev\samples\sim\new-sim-plugin.cmd ardy-escaper`
3. Copy `Config.h`, `EscaperBrain.h` and `EscaperBrain.cpp` from `plugin/` into the new project and add them to the `.vcxproj` (not `test_brain.cpp`)
4. Changes to make in the scaffold: TODO: file, line, code to add
5. `open-solution.cmd` → Release | x64 → Build, then enable the plugin in the Plugin Manager

## Preparing the scene
- Site: TODO: name of the outdoor place
- GLB download: TODO: link. Copy it to `C:\N8RO\data\resources\3dModels\` while N8RO is closed
- Site coordinate (latitude, longitude, heading): TODO
- Boundary: TODO: size in metres (set in `plugin/Config.h`)
- Scenario setup: TODO
- Starting positions: TODO: Shooter and Escaper

## Running
On both computers, in this order:
1. Open N8RO, then ARDY controls → Check Status (must be Online)
2. Load the scenario, place ARDY and tick Share as Simulation Entity
3. Open the Lens view from ARDY's eye height
4. `python vision/detect.py --source screen` (set `REGION` in `vision/config.py` to the Lens window)
5. Enable the plugin

- This computer's IP: TODO. Shooter's IP: TODO. TCP port: 47000
- Starting and stopping a run: TODO

Without N8RO, the parts can be tested on any computer:
```
python vision/detect.py --source video.avi
clang++ -std=c++17 plugin/test_brain.cpp plugin/EscaperBrain.cpp -o test_brain && ./test_brain
```

## Message contract
Between the two computers (TCP 47000):

| Topic | Sender | Fields | Rate |
|---|---|---|---|
| `ardy/shooter/state` | Shooter | `lat`, `lon`, `altM`, `headingDeg`, `speedMps`, `timestamp` | 10 Hz |
| `ardy/escaper/state` | Escaper | `lat`, `lon`, `altM`, `headingDeg`, `speedMps`, `timestamp` | 10 Hz |
| `ardy/shooter/shot` | Shooter | `timestamp`, `hit`, `bearingDeg`, `rangeM`, `confidence` | every shot |
| `game/control` | side that starts | `command` (start, stop, reset), `roundSeconds` | on the event |

Inside this computer (UDP `127.0.0.1:47010`, JSON, one message per picture): `seen`, `timestamp`, and when a person is seen `bearingDeg` (minus is left), `rangeM`, `confidence`.

Units: degrees, metres, metres per second, seconds. Heading 0 is north, 90 is east.

## Evaluation
- Each run lasts 5 minutes from the starting positions above.
- The Escaper succeeds if no `ardy/shooter/shot` message with `hit=true` arrives during the run.
- Results are logged in: TODO

| Run | Date | Duration | Hit | Successful side | Time in video |
|---|---|---|---|---|---|
| 1 | | | | | |
| 2 | | | | | |
| 3 | | | | | |
| 4 | | | | | |
| 5 | | | | | |
| 6 | | | | | |
| 7 | | | | | |
| 8 | | | | | |
| 9 | | | | | |
| 10 | | | | | |

## AI agent use
- **Tool and model:** Claude (Opus 5.6)
- **What it wrote:** the first version of `vision/`, `plugin/` and this README, from the project note and my questions
- **Main prompts:** TODO
- **What went wrong and how it was fixed:** `pip install opencv-python` installed OpenCV 5, which no longer has the HOG people detector. Fixed by requiring `opencv-python<5`. TODO: add what you find on Windows

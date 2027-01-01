# ECHO//SHIFT

ECHO//SHIFT is a four-region, top-down puzzle adventure built with C++17 and
SFML 3.0.2. Record your movement, then work alongside its Echo to move weights,
hold pressure plates, and open routes through the underground ruins.

## Build and run

Open the folder in Visual Studio with Desktop development with C++ and CMake
tools, or run these commands from the repository root:

```powershell
cmake -B build
cmake --build build --config Release
build\Release\EchoShift.exe
```

The first CMake configure downloads SFML 3.0.2 and requires Git and internet
access. The executable loads its levels, font, and PNG sprite atlases from the
copied `levels` and `assets` folders.

## Controls

| Key | Action |
| --- | --- |
| WASD or arrow keys | Walk |
| Shift + movement | Run |
| R | Start or stop recording; stopping creates an Echo replay |
| E | Interact with nearby switches and treasure cabinets |
| P or Escape | Pause or resume |
| Backspace | Restart the current region |
| Enter | Begin/continue, or advance after completing a region |
| N | Start a new expedition from the title screen |
| 1-4 | Open an unlocked region from the title screen |
| Q | Quit from the pause screen |

## Gameplay

The four regions introduce Echo cooperation, pushable crates and heavy stones,
linked pressure plates and gates, keys and locked doors, timed hazards,
checkpoints, secret passages, treasure cabinets, and a relic gallery. The Echo
replays recorded actions and can push weights, activate switches, and hold
plates, but cannot collect items or unlock doors. A full region restart
restores that region's collected items and locked doors; death returns you to
the latest checkpoint while keeping rewards. Region unlock progress is stored
in `save.txt`.

## Tests

```powershell
ctest --test-dir build -C Release --output-on-failure
```

The regression suite covers Echo recording and pushing, switches, plates and
gates, inventory and locked doors, cabinets and the relic gallery, checkpoint
respawn, hazards, static obstacles, and completion routes through all four
regions.

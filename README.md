# Grow-A-Pup Tamagotchi

Grow-A-Pup is a virtual puppy game developed in C++ for ESP32 and Windows. The game uses a 1.8-inch ST7735S color display (128 × 160 pixels), physical buttons and optional sensors to create an interactive handheld pet.

The Windows simulator is used to develop and test screens, gameplay and animations before running them on the ESP32.

## Features

- Puppy customization and saved progress
- Eight activities: Food, Bath, Games, Walk, Vet, Training, Sleep and Status
- Puppy animations, moods and changing needs
- Three-button navigation on ESP32
- Planned touch, motion and voice interactions
- Windows simulator for testing

## Technologies

- C++17 and CMake
- Win32 GDI for the Windows simulator
- Arduino IDE and ESP32 by Espressif Systems
- Adafruit GFX and Adafruit ST7735/ST7789 libraries
- Python and Pillow for sprite conversion tools

## Project Structure

- `assets/` — branding, reference images and sprites
- `src/` — shared game logic and rendering
- `platform/windows/` — Windows simulator
- `platform/esp32/` — ESP32 firmware
- `platform/headless/` — automated checks and previews
- `tools/` — asset conversion and source synchronization
- `docs/` — game flows, activities, animations and hardware notes

## Build and Run

### Windows

CMake and a C++ compiler (such as MinGW-w64) are required.

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\GrowAPup.exe
```

Controls: Left/Right or A/D to navigate, Enter to select, and Esc to go back.

### ESP32

Open `platform/esp32/GrowAPup/GrowAPup.ino` in Arduino IDE, select **ESP32 Dev Module** and the correct COM port, then upload. See [Hardware Notes](docs/HARDWARE.md) for connections and dependencies.

## Development

The project is currently in its initial development stage. The first version provides the shared game foundation, basic screens, activity prototypes and placeholder sprites. Visual assets, animation quality, gameplay details and hardware interactions will be improved step by step.

## Documentation

- [Screen Flow](docs/SCREEN_FLOW.md)
- [Activities](docs/ACTIVITIES.md)
- [Animations](docs/ANIMATIONS.md)
- [Asset Manifest](docs/ASSET_MANIFEST.md)
- [Hardware](docs/HARDWARE.md)
- [Roadmap](docs/ROADMAP.md)

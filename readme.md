# Maker Store - CYD Actuator Controller

## Overview

This is a simple actuator controller using the CYD ESP32 board and a 2.8-inch TFT display. The controller is designed to interface with a stepper driver to control an actuator. The user interface is built using Squareline Studio and LVGL. The code is uploaded using PlatformIO.

## Hardware Requirements

- JC2432W328 ESP32 Board
  - 2.8-inch TFT display (320x240 resolution)
  - ST7789 V2 display driver
  - ESP32-WROOM microcontroller
  - Built-in USB-C connector
- Actuator (Specifications TBD)
- Power supply suitable for the actuator

## Development Environment Setup

1. **Required Software**
   - Visual Studio Code
   - PlatformIO IDE Extension
   - Squareline Studio (for UI modifications)

2. **Libraries**

   ```ini
   lib_deps = 
       bodmer/TFT_eSPI@^2.5.42
       lvgl/lvgl@^8.3.6
       # Add any additional libraries needed for actuator control

```txt
project/
├── src/
│   ├── main.cpp           # Main program logic
│   ├── ui/               # Generated UI files from Squareline
│   │   ├── ui.h
│   │   ├── ui.c
│   │   ├── ui_events.cpp  # Custom event handlers
│   │   └── ui_events.h
│   └── config/           # Configuration files
├── platformio.ini        # PlatformIO configuration
└── README.md
```

Display Pin Configuration

```cpp
# define TFT_MISO 12
# define TFT_MOSI 13
# define TFT_SCLK 14
# define TFT_CS   15
# define TFT_DC   2
# define TFT_RST  -1
# define TFT_BL   27
```

Display Pin Configuration

```cpp
# define TFT_MISO 12
# define TFT_MOSI 13
# define TFT_SCLK 14
# define TFT_CS   15
# define TFT_DC   2
# define TFT_RST  -1
# define TFT_BL   27
Available GPIO for Actuator Control
GPIO21 (I2C SDA)
GPIO22 (I2C SCL)
GPIO35 (Input only, analog)
GPIO17, 16, 4 (RGB LED pins, can be repurposed)
```

## Building and Flashing

### 1. Clone the repository

```bash
git clone <git@github.com>:MakerStore/actuator-controller.git
```

### 2. Open in VS Code with PlatformIO

### 3. Build the project:

```bash
pio run
```

### 4. Upload to the device:

```bash
pio run --target upload
```

## UI Modifications

The user interface is built using Squareline Studio. To modify:

Open the project in Squareline Studio
Make desired changes
Export to the src/ui directory
Implement any new event handlers in ui_events.cpp
Important Notes
Don't modify the generated UI files directly
All custom logic should go in main.cpp or separate files
Always implement events in ui_events.cpp
Keep the main loop running smoothly for responsive UI

## Troubleshooting

Common issues and solutions:

### Display Issues

Ensure correct display driver (ST7789_2) is selected
Verify pin configurations match the hardware

### Build Issues

Check PlatformIO.ini configuration
Verify library versions are compatible

## Resources

- Almost correct pinout (pins 21 and 27 are switched): [ESP32 Cheap Yellow Display (CYD) Pinout (ESP32-2432S028R) | Random Nerd Tutorials](https://randomnerdtutorials.com/esp32-cheap-yellow-display-cyd-pinout-esp32-2432s028r/#speaker)
- This specific model of device (not quite accurate): <https://github.com/maxpill/JC2432W328>
- Squareline: <https://squareline.io/downloads>
- Cheap yellow display github: <https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/tree/main>
- Link to Squarline CYD template: <https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/discussions/102>
- Reddit discussion also for this specific model of device: <https://www.reddit.com/r/esp32/comments/1dy5k11/working_cyd_jc2432w328_display_240x320_28_usbc/?rdt=34968>
- ESP32 Marauder CYD port: maxpill/ESP32-Marauder-JC2432W328-Cheap-Yellow-Display: JC2432W328 ESP32Marauder Cheap Yellow Display
- Case 1: [GUITION JC2432W328C cover by Matej's Workshop | Download free STL model | Printables.com](https://www.printables.com/model/913023-guition-jc2432w328c-cover/files)
- Case 2: [ESP32 2.8inch JC2432W328 Case by GrafMax17 - Thingiverse](https://www.thingiverse.com/thing:6892431)

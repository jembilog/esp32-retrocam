# Hardware

Hardware for esp32-retrocam. The same hardware is used from version 1 through version 3.

<img src="images/camera.jpg" alt="Assembled camera" width="500">

## Files

| File | Description |
| --- | --- |
| `esp32retrocam.kicad_sch` | Schematic (KiCad) |
| `esp32retrocam.kicad_pro` | KiCad project file |

## Parts

### AI-Thinker ESP32-CAM (OV3660) ×1

<img src="images/part-esp32cam.jpg" alt="ESP32-CAM" width="300">

The main board and "brain" of the camera. It runs the code, captures 3MP photos through the OV3660 camera and holds the microSD slot.

### ESP32-CAM-MB Programmer (CH340) ×1

<img src="images/part-programmer.jpg" alt="ESP32-CAM-MB programmer" width="300">

A Micro-USB daughterboard used to upload code from a computer to the ESP32-CAM.

### 1.8" ST7735 TFT Display (128×160) ×1

<img src="images/part-tft.jpg" alt="TFT display" width="300">

The camera's screen. It shows the live viewfinder, menu and settings.

### 3.7V 2000 mAh LiPo Battery ×1

<img src="images/part-battery.jpg" alt="LiPo battery" width="300">

The rechargeable power source that makes the camera portable.

### TP4056 USB-C Charger Module ×1

<img src="images/part-tp4056.jpg" alt="TP4056 module" width="300">

Charges the battery at 1A. Its DW01A and FS8205A chips protect the battery from over-discharge.

### 5V Boost Converter ×1

<img src="images/part-boost.jpg" alt="Boost converter" width="300">

Raises the battery's voltage to a steady 5V for the ESP32-CAM and screen.

### Electrolytic Capacitor (100–470 µF, 10V or 16V) ×1

<img src="images/part-capacitor.jpg" alt="Capacitor" width="300">

Stores a small amount of charge to smooth out voltage dips on the 5V line.

### Tactile Push Buttons ×4

<img src="images/part-buttons.jpg" alt="Push buttons" width="300">

Used as the Shutter, Left, OK and Right controls.

### Resistors (20 kΩ, 6.8 kΩ, 2.2 kΩ) ×1 each

<img src="images/part-resistors.jpg" alt="Resistors" width="300">

The 20 kΩ resistor holds GPIO 13 high when nothing is pressed. The 6.8 kΩ and 2.2 kΩ resistors give the Right and Left buttons different voltages, so one pin can tell the buttons apart.

### SPST Power Switch ×1

<img src="images/part-switch.jpg" alt="Power switch" width="300">

Turns the camera on and off.

### MicroSD Card (2–32 GB, FAT32) ×1

<img src="images/part-microsd.jpg" alt="MicroSD card" width="300">

Stores the photos you take.

## Schematic

<img src="images/schematic.png" alt="Schematic diagram" width="700">

## Wiring, step by step

Keep the battery disconnected while wiring. If you use an MT3608, set its output to 5.0V before connecting it.

### Step 1: Power path

<img src="images/step1-power.jpg" alt="Power path wiring" width="600">

1. Battery + to TP4056 B+, and battery − to TP4056 B−.
2. TP4056 OUT+ to one switch pin, and the other switch pin to boost VIN+.
3. TP4056 OUT− to boost VIN−.
4. Boost VOUT+ to ESP32-CAM 5V, and VOUT− to ESP32-CAM GND.
5. Capacitor across the 5V line: + to 5V, − (striped side) to GND.

Do not connect B− to the common ground. It would bypass the battery protection.

### Step 2: TFT screen

<img src="images/step2-tft.jpg" alt="TFT screen wiring" width="600">

| TFT pin | Connects to |
| --- | --- |
| VCC | 5V |
| GND | GND |
| CS | GND |
| RESET | 3V3 |
| A0 (DC) | GPIO 4 |
| SDA | GPIO 1 (U0T) |
| SCK | GPIO 3 (U0R) |
| LED | 3V3 (never 5V) |

Leave GPIO 2 unconnected. Cover the onboard flash LED with black tape.

### Step 3: Navigation buttons

<img src="images/step3-nav-buttons.jpg" alt="Navigation button wiring" width="600">

1. Connect the 20 kΩ resistor between 3V3 and GPIO 13.
2. OK: GPIO 13 → button → GND.
3. Left (<): GPIO 13 → 2.2 kΩ → button → GND.
4. Right (>): GPIO 13 → 6.8 kΩ → button → GND.

### Step 4: Shutter button

<img src="images/step4-shutter.jpg" alt="Shutter button wiring" width="600">

Connect the button between GPIO 12 and GND. No resistor is needed.

## Flashing

Disconnect the wires on GPIO 1 and GPIO 3 before uploading, then reconnect them afterward.

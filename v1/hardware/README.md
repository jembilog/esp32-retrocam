# Hardware

Hardware for esp32-retrocam. The same hardware is used from version 1 through version 3.

![Assembled camera](images/camera.jpg)

## Files

| File | Description |
| --- | --- |
| `esp32retrocam.kicad_sch` | Schematic (KiCad) |
| `esp32retrocam.kicad_pro` | KiCad project file |

## Parts

### AI-Thinker ESP32-CAM (OV3660) ×1

![ESP32-CAM](images/part-esp32cam.jpg)

The main board and "brain" of the camera. It runs the code, captures 3MP photos through the OV3660 camera and holds the microSD slot.

### ESP32-CAM-MB Programmer (CH340) ×1

![ESP32-CAM-MB programmer](images/part-programmer.jpg)

A Micro-USB daughterboard used to upload code from a computer to the ESP32-CAM.

### 1.8" ST7735 TFT Display (128×160) ×1

![TFT display](images/part-tft.jpg)

The camera's screen. It shows the live viewfinder, menu and settings.

### 3.7V 2000 mAh LiPo Battery ×1

![LiPo battery](images/part-battery.jpg)

The rechargeable power source that makes the camera portable.

### TP4056 USB-C Charger Module ×1

![TP4056 module](images/part-tp4056.jpg)

Charges the battery at 1A. Its DW01A and FS8205A chips protect the battery from over-discharge.

### 5V Boost Converter ×1

![Boost converter](images/part-boost.jpg)

Raises the battery's voltage to a steady 5V for the ESP32-CAM and screen.

### Electrolytic Capacitor (100–470 µF, 10V or 16V) ×1

![Capacitor](images/part-capacitor.jpg)

Stores a small amount of charge to smooth out voltage dips on the 5V line.

### Tactile Push Buttons ×4

![Push buttons](images/part-buttons.jpg)

Used as the Shutter, Left, OK and Right controls.

### Resistors (20 kΩ, 6.8 kΩ, 2.2 kΩ) ×1 each

![Resistors](images/part-resistors.jpg)

The 20 kΩ resistor holds GPIO 13 high when nothing is pressed. The 6.8 kΩ and 2.2 kΩ resistors give the Right and Left buttons different voltages, so one pin can tell the buttons apart.

### SPST Power Switch ×1

![Power switch](images/part-switch.jpg)

Turns the camera on and off.

### MicroSD Card (2–32 GB, FAT32) ×1

![MicroSD card](images/part-microsd.jpg)

Stores the photos you take.

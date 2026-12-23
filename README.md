# esp32-retrocam

A custom-built 3MP portable retro digital camera powered by **ESP32-CAM (OV3660)** and a **1.8" ST7735 TFT** viewfinder, featuring real-time film filters, SD card storage, and a custom UI.

## Features

* **Live Viewfinder & Custom HUD:** Real-time `320×240` JPEG stream scaled cleanly onto a `160×128` ST7735 display with corner framing brackets, focus crosshair, SD status dot, and shot counter.
* **3MP Still Capture:** Saves full `2048×1536` (`QXGA`) baseline JPEG photos directly to a FAT32 microSD card using 1-bit `SD_MMC` mode with automatic sequential naming (`/IMG_000.jpg`, `/IMG_001.jpg`, etc.) to prevent overwriting existing photos.
  
* **Real-Time Film Presets & Manual Controls:**
  * **Filters:** `NORM` (True Color), `CINEMA` (moody contrast + warm tint), `RETRO`, `SEPIA`, and `B&W`
  * **Live Adjustments:** Brightness (`-3` to `+3`), Contrast (`-3` to `+3`), and Saturation (`-3` to `+3`)
    
* **4-Button Physical Interface:** Dedicated `SHUTTER` button paired with a single-pin 3-resistor ladder (`<`, `OK`, `>`) for navigating settings and viewing a built-in Easter-egg note screen.
  
* **Portable LiPo Power System:** Rechargeable via USB-C with full over-discharge protection and a regulated 5V boost rail.

## Wiring & Pinout

### 1. Power Circuit (`3.7V LiPo` → `5V Regulated`)
```text
[2000mAh LiPo +/-] ──► [TP4056 B+/B-]
[TP4056 OUT+] ──► [Power Switch] ──► [5V Boost VIN+]
[TP4056 OUT-] ─────────────────────► [5V Boost VIN-]
[5V Boost VOUT+ (5.0V)] ──┬──► [ESP32-CAM 5V] & [TFT VCC]
                          └──► [Capacitor (+)]
[5V Boost VOUT- (GND)]  ──┬──► [ESP32-CAM GND] & [TFT GND / CS]
                          └──► [Capacitor (-)]

# esp32-retrocam

A custom-built 3MP portable retro digital camera powered by **ESP32-CAM (OV3660)** and a **1.8" ST7735 TFT** viewfinder, featuring real-time film filters, SD card storage, and a custom UI.

---

## Versions & Roadmap

* **`v1.0.0` (Current Release):** Live `160×128` ST7735 viewfinder, real-time color presets (`NORM`, `CINEMA`, `RETRO`, `SEPIA`, `B&W`), manual Brightness/Contrast/Saturation adjustments, 4-button resistor-ladder navigation, custom boot & secret note screens, and high-res JPEG saving to microSD.
* **`v2.0.0` (In Progress — Releasing in ~2 Days):**
  * [ ] On-device SD card Gallery Viewer (`< PREV` / `NEXT >` playback)
  * [ ] Switchable flash control & self-timer mode
  * [ ] Custom handheld camera enclosure & final assembly
* **`v3.0.0` (Planned):**
  * [ ] Wireless capabilities (on-demand Wi-Fi Access Point + local web gallery so photos can be downloaded straight to a smartphone without removing the microSD card)
---

## Features (`v1.0.0`)

* **Live Viewfinder & Custom HUD:** Real-time `320×240` JPEG stream scaled cleanly onto a `160×128` ST7735 display with corner framing brackets, focus crosshair, SD status dot, and shot counter.
* **3MP Still Capture:** Saves full `2048×1536` (`QXGA`) baseline JPEG photos directly to a FAT32 microSD card using 1-bit `SD_MMC` mode (`/IMG_000.jpg`, `/IMG_001.jpg`, etc.).
* **Real-Time Film Presets & Manual Controls:**
  * **Filters:** `NORM` (True Color), `CINEMA` (moody contrast + warm tint), `RETRO`, `SEPIA`, and `B&W`
  * **Live Adjustments:** Brightness (`-3` to `+3`), Contrast (`-3` to `+3`), and Saturation (`-3` to `+3`)
* **4-Button Physical Interface:** Dedicated `SHUTTER` button paired with a single-pin 3-resistor ladder (`<`, `OK`, `>`) for navigating settings and opening a hidden message screen.
* **Portable LiPo Power System:** Rechargeable via USB-C with full over-discharge protection and a regulated 5V boost rail.

---

## Hardware Bill of Materials

| Component | Specification / Notes |
| :--- | :--- |
| **Microcontroller & Sensor** | AI-Thinker ESP32-CAM with OV3660 (3MP) camera module |
| **Programmer** | ESP32-CAM-MB (CH340 Micro-USB daughterboard) |
| **Display** | 1.8" ST7735 SPI TFT LCD (`128×160`, V1.1 with onboard 3.3V regulator) |
| **Battery** | 3.7V 2,000 mAh LiPo pouch cell |
| **Charging & Protection** | USB-C TP4056 1A charger module with DW01A + FS8205A protection |
| **Voltage Regulation** | 5V Step-Up (Boost) Converter (fixed 5V 1A or MT3608 tuned to `5.0V`) |
| **Decoupling Capacitor** | 100 µF – 470 µF electrolytic capacitor (10V or 16V rated) |
| **Controls & Passives** | 4× tactile push buttons, 1× `20kΩ` resistor, 1× `6.8kΩ` resistor, 1× `2.2kΩ` resistor, 1× SPST power switch |
| **Storage** | MicroSD card (2 GB – 32 GB, formatted as `FAT32`) |

---

## Wiring & Pinout

### 1. Power Circuit (`3.7V LiPo` → `5V Regulated`)

| From | To | Notes |
| :--- | :--- | :--- |
| **LiPo Battery `+` (Red)** | **TP4056 `+` (next to `B-`)** | Battery positive terminal |
| **LiPo Battery `-` (Black)** | **TP4056 `B-`** | Battery negative terminal |
| **TP4056 `+` (next to `OUT-`)** | **Power Switch (Input Pin)** | Protected battery output |
| **Power Switch (Output Pin)** | **5V Boost Converter `VIN+`** | Physical on/off cutoff |
| **TP4056 `OUT-`** | **5V Boost Converter `VIN-`** | Protected ground return |
| **5V Boost Converter `VOUT+` (`5.0V`)** | **ESP32-CAM `5V` + TFT `VCC` + Capacitor `+`** | Regulated 5V main rail |
| **5V Boost Converter `VOUT-` (`GND`)** | **ESP32-CAM `GND` + TFT `GND` + Capacitor `-`** | Common system ground |

### 2. 1.8" ST7735 TFT Display → ESP32-CAM

> **Note:** Unplug `GPIO 1` (`U0T`) and `GPIO 3` (`U0R`) while flashing code via the ESP32-CAM-MB board. Leave `GPIO 2` (`IO2`) unconnected so 1-bit `SD_MMC` writes reliably.

| ST7735 Pin | ESP32-CAM Pin | Function |
| :--- | :--- | :--- |
| **VCC** | `5V` | Display logic & onboard 3.3V regulator power |
| **GND** | `GND` | Common ground |
| **CS** | `GND` | Tied LOW (`TFT_CS = -1`) |
| **RESET** | `3V3` | Held HIGH (`TFT_RST = -1`) |
| **A0 (DC)** | `GPIO 4` (`IO4`) | Data/Command *(cover onboard white LED with black tape)* |
| **SDA (MOSI)** | `GPIO 1` (`U0T`) | Hardware SPI Data |
| **SCK** | `GPIO 3` (`U0R`) | Hardware SPI Clock |
| **LED** | `3V3` | Backlight power *(never connect to 5V)* |

### 3. 4-Button Controls & Resistor Ladder

| Control / Component | Pin 1 Connection | Resistor | Pin 2 Connection | Expected ADC Value |
| :--- | :--- | :--- | :--- | :--- |
| **Pull-Up Resistor** | `3V3` | `20kΩ` | `GPIO 13` (`IO13`) | `~4095` (Idle) |
| **`SHUTTER` Button** | `GPIO 12` (`IO12`) | None (Direct) | `GND` | Digital `LOW` |
| **`OK` Button (Center)** | `GPIO 13` (`IO13`) | None (Direct) | `GND` | `~0` |
| **`< / -` Button (Left)** | `GPIO 13` (`IO13`) | `2.2kΩ` | `GND` | `~406` |
| **`> / +` Button (Right)** | `GPIO 13` (`IO13`) | `6.8kΩ` | `GND` | `~1039` |

---

## Arduino IDE Setup & Flashing

1. **Board Package:** Install `esp32` by Espressif Systems via **Boards Manager** and select **AI Thinker ESP32-CAM**.
2. **Required Libraries** (install via **Library Manager**):
   * `Adafruit GFX Library`
   * `Adafruit ST7735 and ST7789 Library`
   * `TJpg_Decoder` by Bodmer
3. **Upload Steps:**
   * Unplug `U0T` and `U0R` jumper wires from the ESP32-CAM.
   * Stack the ESP32-CAM onto the **ESP32-CAM-MB** programmer board and connect via USB.
   * Set **Upload Speed** to `115200` and click **Upload**.
   * Reconnect `U0T` and `U0R` after upload completes and power on.

---

## Controls Guide

* **Shoot Photo:** Press `SHUTTER` anytime in viewfinder mode to capture and save a high-resolution `.jpg` to the SD card.
* **Open Menu:** Press `<` or `>` to open the bottom settings bar.
* **Browse Settings:** Use `<` and `>` to cycle through `FILTER`, `BRIGHT`, `CONTR`, `SATUR`, `SECRET NOTE`, and `CLOSE MENU`.
* **Edit Values:** Press `OK` to highlight a setting in yellow, adjust with `<` (`-`) or `>` (`+`), and press `OK` again to confirm.

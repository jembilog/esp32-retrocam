#include "esp_camera.h"
#include "FS.h"
#include "SD_MMC.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <TJpg_Decoder.h>

// --- Exact Working TFT ST7735 Pin Mapping ---
#define TFT_CS    -1
#define TFT_RST   -1
#define TFT_DC     4
#define TFT_MOSI   1
#define TFT_SCLK   3

// --- 4-Button Controls ---
#define SHUTTER_PIN 12
#define NAV_ADC_PIN 13

// --- AI-Thinker ESP32-CAM Pins ---
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

Adafruit_ST7735 tft = Adafruit_ST7735(&SPI, TFT_CS, TFT_DC, TFT_RST);

int photoCount = 0;
bool sdReady = false;

// --- Camera Settings State ---
int filterIdx   = 0;
int brightVal   = 0;
int contrastVal = 1;
int satVal      = 1;

const char* filterNames[] = {
    "NORM", "CINEMA", "RETRO", "SEPIA", "B&W"
};

const int filterCodes[] = {0, 0, 6, 4, 2};

// --- Menu & Secret Note UI State ---
bool menuOpen = false;
bool editingValue = false;
bool showingSecret = false;

int menuIndex = 0;
unsigned long lastNavTime = 0;

enum NavBtn {
    BTN_NONE,
    BTN_LEFT,
    BTN_OK,
    BTN_RIGHT
};

// =====================================================
// JPEG DECODER CALLBACK
// =====================================================

bool tftOutput(
    int16_t x,
    int16_t y,
    uint16_t w,
    uint16_t h,
    uint16_t* bitmap
) {
    // The TFT clips pixels outside its display boundaries.
    tft.drawRGBBitmap(x, y, bitmap, w, h);
    return 1;
}

// =====================================================
// NAVIGATION BUTTON
// =====================================================

NavBtn readNavButton() {
    int val = analogRead(NAV_ADC_PIN);

    if (val > 2500) return BTN_NONE;

    delay(8);
    val = analogRead(NAV_ADC_PIN);

    if (val > 2500) return BTN_NONE;

    if (val < 200) return BTN_OK;
    if (val < 720) return BTN_LEFT;

    return BTN_RIGHT;
}

// =====================================================
// CAMERA SETTINGS
// =====================================================

void applyFilterPreset() {
    sensor_t *s = esp_camera_sensor_get();

    if (!s) return;

    if (filterIdx == 1) {
        s->set_special_effect(s, 0);
        s->set_wb_mode(s, 2);
        s->set_contrast(s, 2);
        s->set_saturation(s, -1);
        s->set_brightness(s, brightVal);
    } else {
        s->set_special_effect(s, filterCodes[filterIdx]);
        s->set_wb_mode(s, (filterIdx == 2) ? 2 : 0);
        s->set_contrast(s, contrastVal);
        s->set_saturation(s, satVal);
        s->set_brightness(s, brightVal);
    }
}

void applyAllCameraSettings() {
    sensor_t *s = esp_camera_sensor_get();

    if (!s) return;

    s->set_vflip(s, 1);
    s->set_hmirror(s, 0);
    s->set_awb_gain(s, 1);
    s->set_exposure_ctrl(s, 1);
    s->set_aec2(s, 1);
    s->set_ae_level(s, 2);
    s->set_gain_ctrl(s, 1);
    s->set_gainceiling(s, (gainceiling_t)5);
    s->set_bpc(s, 1);
    s->set_wpc(s, 1);
    s->set_raw_gma(s, 1);
    s->set_lenc(s, 1);
    s->set_dcw(s, 1);

    applyFilterPreset();
}

void applySingleSetting(int item) {
    sensor_t *s = esp_camera_sensor_get();

    if (!s) return;

    if (item == 0) {
        applyFilterPreset();
    } else if (item == 1) {
        s->set_brightness(s, brightVal);
    } else if (item == 2) {
        s->set_contrast(s, contrastVal);
    } else if (item == 3) {
        s->set_saturation(s, satVal);
    }
}

// =====================================================
// PIXEL HEART
// =====================================================

void drawPixelHeart(int cx, int cy, uint16_t color) {
    tft.fillCircle(cx - 4, cy - 2, 4, color);
    tft.fillCircle(cx + 4, cy - 2, 4, color);
    tft.fillTriangle(cx - 8, cy, cx + 8, cy, cx, cy + 9, color);
}

// =====================================================
// BOOT SPLASH SCREEN
// =====================================================

void drawSweetBootSplash() {
    tft.fillScreen(ST77XX_BLACK);

    tft.drawRoundRect(6, 6, 148, 116, 8, 0xF81F);
    tft.drawRoundRect(10, 10, 140, 108, 6, ST77XX_CYAN);

    drawPixelHeart(80, 24, ST77XX_RED);

    tft.setTextSize(1);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(20, 44);
    tft.print("CAPTURE EVERY SMILE");

    tft.setTextColor(ST77XX_YELLOW);
    tft.setCursor(23, 58);
    tft.print("& OUR BEST MEMORIES");

    tft.drawFastHLine(28, 74, 104, 0x7BEF);

    tft.setTextColor(0xFD20);
    tft.setCursor(29, 84);
    tft.print("MADE WITH LOVE,");

    tft.setTextColor(ST77XX_CYAN);
    tft.setCursor(59, 98);
    tft.print("BY JEM");

    delay(2500);
}

// =====================================================
// SECRET MESSAGE SCREEN
// =====================================================

void drawSecretMessageScreen() {
    tft.fillScreen(ST77XX_BLACK);

    tft.drawRoundRect(4, 4, 152, 120, 8, 0xF81F);
    tft.drawRoundRect(8, 8, 144, 112, 6, ST77XX_YELLOW);

    drawPixelHeart(80, 19, ST77XX_RED);

    tft.setTextSize(1);
    tft.setTextColor(ST77XX_CYAN);
    tft.setCursor(29, 34);
    tft.print("SECRET NOTE FOR U");

    tft.drawFastHLine(20, 45, 120, 0x7BEF);

    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(16, 52);
    tft.print("NO MATTER THE FILTER,");

    tft.setCursor(16, 64);
    tft.print("U ARE ALWAYS MY MOST");

    tft.setCursor(19, 76);
    tft.print("FAVORITE VIEW. ILY!");

    tft.setTextColor(0xFD20);
    tft.setCursor(52, 91);
    tft.print("- JEM <3");

    tft.fillRoundRect(48, 104, 64, 13, 3, ST77XX_YELLOW);

    tft.setTextColor(ST77XX_BLACK);
    tft.setCursor(57, 107);
    tft.print("[ OK ]");
}

// =====================================================
// SAFE PHOTO NUMBERING
// =====================================================

void findNextPhotoNumber() {
    if (!sdReady) return;

    while (true) {
        char filename[24];

        sprintf(filename, "/IMG_%03d.jpg", photoCount);

        if (!SD_MMC.exists(filename)) {
            break;
        }

        photoCount++;
    }
}

// =====================================================
// HIGH RESOLUTION PHOTO CAPTURE
// =====================================================

void takeHighResPhoto() {

    tft.fillRoundRect(20, 44, 120, 40, 5, ST77XX_BLACK);
    tft.drawRoundRect(20, 44, 120, 40, 5, ST77XX_GREEN);

    tft.setTextColor(ST77XX_GREEN);
    tft.setCursor(36, 54);
    tft.print("CAPTURING 3MP");

    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(44, 68);
    tft.print("HOLD STEADY..");

    sensor_t *s = esp_camera_sensor_get();

    if (!s) return;

    s->set_framesize(s, FRAMESIZE_QXGA);
    s->set_quality(s, 8);

    delay(350);

    // Flush buffered frames
    for (int i = 0; i < 3; i++) {

        camera_fb_t *tmp = esp_camera_fb_get();

        if (tmp) {
            esp_camera_fb_return(tmp);
        }
    }

    camera_fb_t *fb = esp_camera_fb_get();

    tft.fillRoundRect(20, 44, 120, 40, 5, ST77XX_BLACK);

    // Validate JPEG frame
    bool validJpeg = (
        fb &&
        fb->buf &&
        fb->len > 1000 &&
        fb->buf[0] == 0xFF &&
        fb->buf[1] == 0xD8
    );

    if (validJpeg && sdReady) {

        findNextPhotoNumber();

        char filename[24];

        sprintf(filename, "/IMG_%03d.jpg", photoCount);

        // Final safety check
        if (SD_MMC.exists(filename)) {

            tft.drawRoundRect(20, 44, 120, 40, 5, ST77XX_RED);

            tft.setTextColor(ST77XX_RED);
            tft.setCursor(35, 60);
            tft.print("FILE EXISTS!");

        } else {

            File file = SD_MMC.open(filename, FILE_WRITE);

            if (file) {

                size_t written = file.write(fb->buf, fb->len);

                file.flush();
                file.close();

                if (written == fb->len) {

                    tft.drawRoundRect(20, 44, 120, 40, 5, ST77XX_CYAN);

                    tft.setTextColor(ST77XX_CYAN);
                    tft.setCursor(54, 53);
                    tft.print("SAVED!");

                    tft.setTextColor(ST77XX_WHITE);
                    tft.setCursor(42, 67);
                    tft.print(filename);

                    photoCount++;

                } else {

                    SD_MMC.remove(filename);

                    tft.drawRoundRect(20, 44, 120, 40, 5, ST77XX_RED);

                    tft.setTextColor(ST77XX_RED);
                    tft.setCursor(32, 60);
                    tft.print("INCOMPLETE SAVE");
                }

            } else {

                tft.drawRoundRect(20, 44, 120, 40, 5, ST77XX_RED);

                tft.setTextColor(ST77XX_RED);
                tft.setCursor(36, 60);
                tft.print("SD WRITE FAIL!");
            }
        }

    } else if (!sdReady) {

        tft.drawRoundRect(20, 44, 120, 40, 5, ST77XX_YELLOW);

        tft.setTextColor(ST77XX_YELLOW);
        tft.setCursor(42, 53);
        tft.print("NO SD CARD!");

        tft.setTextColor(ST77XX_WHITE);
        tft.setCursor(32, 67);
        tft.print("INSERT FAT32 SD");

    } else {

        tft.drawRoundRect(20, 44, 120, 40, 5, ST77XX_RED);

        tft.setTextColor(ST77XX_RED);
        tft.setCursor(32, 60);
        tft.print("BAD FRAME RETRY");
    }

    if (fb) {
        esp_camera_fb_return(fb);
    }

    delay(650);

    // Restore preview settings
    s->set_framesize(s, FRAMESIZE_QVGA);
    s->set_quality(s, 12);

    tft.fillScreen(ST77XX_BLACK);
}

// =====================================================
// NAVIGATION HANDLER
// =====================================================

void handleNavigation() {

    if (millis() - lastNavTime < 140) return;

    NavBtn btn = readNavButton();

    if (btn == BTN_NONE) return;

    lastNavTime = millis();

    // --- Secret Message Navigation ---
    if (showingSecret) {

        if (btn == BTN_OK) {

            showingSecret = false;
            menuOpen = false;

            tft.fillScreen(ST77XX_BLACK);
        }

        return;
    }

    // --- Normal Camera Navigation ---
    if (!menuOpen) {

        if (btn == BTN_LEFT || btn == BTN_RIGHT) {

            menuOpen = true;
            editingValue = false;
            menuIndex = 0;
        }

        return;
    }

    // --- Menu Selection ---
    if (!editingValue) {

        if (btn == BTN_LEFT) {

            menuIndex = (menuIndex + 5) % 6;

        } else if (btn == BTN_RIGHT) {

            menuIndex = (menuIndex + 1) % 6;

        } else if (btn == BTN_OK) {

            if (menuIndex == 4) {

                showingSecret = true;
                drawSecretMessageScreen();

            } else if (menuIndex == 5) {

                menuOpen = false;

            } else {

                editingValue = true;
            }
        }

    } else {

        int delta = (btn == BTN_RIGHT) ? 1 :
                    (btn == BTN_LEFT ? -1 : 0);

        if (btn == BTN_OK) {

            editingValue = false;

        } else if (delta != 0) {

            if (menuIndex == 0) {

                filterIdx = (filterIdx + delta + 5) % 5;

            } else if (menuIndex == 1) {

                brightVal = constrain(brightVal + delta, -3, 3);

            } else if (menuIndex == 2) {

                contrastVal = constrain(contrastVal + delta, -3, 3);

            } else if (menuIndex == 3) {

                satVal = constrain(satVal + delta, -3, 3);
            }

            applySingleSetting(menuIndex);
        }
    }
}

// =====================================================
// CAMERA UI
// =====================================================

void drawCameraUI() {

    tft.fillRect(0, 0, 160, 13, ST77XX_BLACK);

    tft.fillCircle(
        6, 6, 3,
        sdReady ? ST77XX_GREEN : ST77XX_RED
    );

    tft.setTextSize(1);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(13, 3);
    tft.print(sdReady ? "RDY" : "NO-SD");

    tft.setTextColor(ST77XX_CYAN);
    tft.setCursor(52, 3);
    tft.print("3MP");

    tft.setTextColor(ST77XX_YELLOW);
    tft.setCursor(78, 3);
    tft.print(filterNames[filterIdx]);

    char countBuf[10];

    sprintf(countBuf, "#%03d", photoCount);

    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(130, 3);
    tft.print(countBuf);

    int topY = 16;
    int botY = 109;

    uint16_t guideColor = ST77XX_WHITE;

    tft.drawFastHLine(4, topY, 8, guideColor);
    tft.drawFastVLine(4, topY, 8, guideColor);

    tft.drawFastHLine(148, topY, 8, guideColor);
    tft.drawFastVLine(155, topY, 8, guideColor);

    tft.drawFastHLine(4, botY, 8, guideColor);
    tft.drawFastVLine(4, botY - 7, 8, guideColor);

    tft.drawFastHLine(148, botY, 8, guideColor);
    tft.drawFastVLine(155, botY - 7, 8, guideColor);

    tft.drawFastHLine(76, 63, 9, guideColor);
    tft.drawFastVLine(80, 59, 9, guideColor);

    tft.fillRect(0, 113, 160, 15, ST77XX_BLACK);

    if (!menuOpen) {

        tft.drawFastHLine(0, 113, 160, 0x39E7);

        tft.setTextColor(0xBDF7);
        tft.setCursor(6, 117);
        tft.print("[< / >] MENU   [SHUTTER]");

    } else {

        uint16_t boxColor = (menuIndex == 4)
            ? 0xF81F
            : (editingValue ? ST77XX_YELLOW : ST77XX_CYAN);

        tft.drawRoundRect(2, 113, 156, 15, 3, boxColor);
        tft.setTextColor(boxColor);

        String itemStr = "";

        if (menuIndex == 0) {

            itemStr = String("FILTER : ") + filterNames[filterIdx];

        } else if (menuIndex == 1) {

            itemStr = "BRIGHT : " +
                String(brightVal > 0 ? "+" : "") +
                String(brightVal);

        } else if (menuIndex == 2) {

            itemStr = "CONTR  : " +
                String(contrastVal > 0 ? "+" : "") +
                String(contrastVal);

        } else if (menuIndex == 3) {

            itemStr = "SATUR  : " +
                String(satVal > 0 ? "+" : "") +
                String(satVal);

        } else if (menuIndex == 4) {

            itemStr = "SECRET NOTE <3";

        } else {

            itemStr = "CLOSE MENU";
        }

        String fullBar = editingValue
            ? ("- " + itemStr + " +")
            : ("< " + itemStr + " >");

        int textX = max(6, (160 - (int)fullBar.length() * 6) / 2);

        tft.setCursor(textX, 117);
        tft.print(fullBar);
    }
}

// =====================================================
// SETUP
// =====================================================

void setup() {

    pinMode(SHUTTER_PIN, INPUT_PULLUP);
    analogReadResolution(12);

    // Camera Configuration
    camera_config_t config = {};

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;

    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;

    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;

    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;

    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;

    config.xclk_freq_hz = 10000000;
    config.pixel_format = PIXFORMAT_JPEG;
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;

    esp_err_t camErr = esp_camera_init(&config);

    if (camErr == ESP_OK) {
        applyAllCameraSettings();
    }

    // Initialize SD Card
    if (SD_MMC.begin("/sdcard", true)) {

        sdReady = true;
        findNextPhotoNumber();

    } else {

        sdReady = false;
    }

    // Initialize TFT
    SPI.begin(TFT_SCLK, -1, TFT_MOSI, -1);

    tft.initR(INITR_GREENTAB);
    tft.setSPISpeed(40000000);
    tft.setRotation(1);

    uint8_t madctl = 0xA0;                        // rotation 1, RGB order
    tft.sendCommand(ST77XX_MADCTL, &madctl, 1);

    TJpgDec.setSwapBytes(false);
    TJpgDec.setCallback(tftOutput);

    if (camErr != ESP_OK) {

        tft.fillScreen(ST77XX_BLACK);

        tft.setCursor(24, 58);
        tft.setTextColor(ST77XX_RED);
        tft.println("CAMERA INIT ERROR!");

        while (true) {
            delay(1000);
        }
    }

    drawSweetBootSplash();

    tft.fillScreen(ST77XX_BLACK);
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

    handleNavigation();

    // Secret screen
    if (showingSecret) {

        delay(20);
        return;
    }

    // Shutter handling
    if (digitalRead(SHUTTER_PIN) == LOW) {

        delay(25);

        if (digitalRead(SHUTTER_PIN) == LOW) {

            takeHighResPhoto();

            while (digitalRead(SHUTTER_PIN) == LOW) {
                delay(10);
            }

            return;
        }
    }

    // Camera preview
    camera_fb_t *fb = esp_camera_fb_get();

    if (!fb) return;

    TJpgDec.setJpgScale(2);

    TJpgDec.drawJpg(0, 14, fb->buf, fb->len);

    drawCameraUI();

    esp_camera_fb_return(fb);
}

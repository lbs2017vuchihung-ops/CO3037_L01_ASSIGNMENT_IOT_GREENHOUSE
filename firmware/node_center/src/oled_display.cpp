#include "oled_display.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <pgmspace.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
static bool g_oled_ready = false;

// =========================================================================
// BỘ ICON BITMAP 16x16 (32 bytes / icon)
// =========================================================================
const unsigned char icon_temp[] PROGMEM = {
    0x01, 0x80, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40,
    0x02, 0x40, 0x02, 0x40, 0x05, 0xa0, 0x09, 0x90, 0x11, 0x88, 0x11, 0x88, 0x09, 0x90, 0x06, 0x60};

const unsigned char icon_drop[] PROGMEM = {
    0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x03, 0xc0, 0x07, 0xe0, 0x07, 0xe0, 0x0f, 0xf0, 0x0f, 0xf0,
    0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x3f, 0xfc, 0x1f, 0xf8, 0x0f, 0xf0, 0x03, 0xc0};

const unsigned char icon_plant[] PROGMEM = {
    0x00, 0x00, 0x04, 0x00, 0x0c, 0x00, 0x1c, 0x00, 0x3e, 0x00, 0x3e, 0x10, 0x3e, 0x38, 0x1c, 0x7c,
    0x08, 0xfe, 0x08, 0xfe, 0x08, 0x7c, 0x08, 0x38, 0x08, 0x10, 0x08, 0x00, 0xff, 0xff, 0x7f, 0xfe};

const unsigned char icon_sun[] PROGMEM = {
    0x03, 0xc0, 0x01, 0x80, 0x01, 0x80, 0x43, 0xc2, 0x47, 0xe2, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8,
    0x1f, 0xf8, 0x1f, 0xf8, 0x0f, 0xf0, 0x47, 0xe2, 0x43, 0xc2, 0x01, 0x80, 0x01, 0x80, 0x03, 0xc0};

const unsigned char icon_fan[] PROGMEM = {
    0x03, 0x80, 0x07, 0xc0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x79, 0x3c, 0xfd, 0x7e, 0xff, 0xff,
    0xff, 0xff, 0x7e, 0xbf, 0x3c, 0x9e, 0x00, 0x80, 0x01, 0xc0, 0x03, 0xe0, 0x03, 0xe0, 0x01, 0xc0};

const unsigned char icon_pump[] PROGMEM = {
    0x00, 0x00, 0x0f, 0xf0, 0x08, 0x10, 0x3f, 0xfc, 0x20, 0x04, 0x27, 0xe4, 0x24, 0x24, 0x27, 0xe4,
    0x20, 0x04, 0x3f, 0xfc, 0x04, 0x20, 0x04, 0x20, 0x1f, 0xf8, 0x00, 0x00, 0x55, 0x54, 0xaa, 0xa8};

const unsigned char icon_npk[] PROGMEM = {
    0x07, 0xe0, 0x18, 0x18, 0x20, 0x04, 0x44, 0x22, 0x46, 0x22, 0x45, 0x22, 0x44, 0xa2, 0x44, 0x62,
    0x44, 0x22, 0x40, 0x02, 0x23, 0xc4, 0x18, 0x18, 0x07, 0xe0, 0x01, 0x80, 0x03, 0xc0, 0x07, 0xe0};

bool oled_init(int sda_pin, int scl_pin)
{
    Wire.begin(sda_pin, scl_pin);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS))
    {
        Serial.println(F("[LOI] Khong tim thay man hinh OLED SSD1306!"));
        g_oled_ready = false;
        return false;
    }

    g_oled_ready = true;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.display();
    return true;
}

void oled_show_boot(const String &mac_addr)
{
    if (!g_oled_ready)
        return;

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(10, 6);
    display.println(F("SMART GREENHOUSE"));
    display.drawLine(0, 18, 127, 18, SSD1306_WHITE);

    display.setCursor(0, 25);
    display.println(F("MAC Center:"));
    display.setCursor(0, 37);
    display.println(mac_addr);

    display.setCursor(0, 53);
    display.println(F("Dang cho Node Sensor"));
    display.display();
}

void oled_update_telemetry(const struct_telemetry &data, uint32_t rx_count, bool wifi_ok, bool iot_ok)
{
    if (!g_oled_ready)
        return;

    static uint8_t current_page = 0;
    static uint32_t last_switch_ms = 0;

    // Tự động đổi trang mỗi 3 giây, nhưng vẫn làm mới số liệu mỗi 0.5 giây
    if (millis() - last_switch_ms >= 3000)
    {
        last_switch_ms = millis();
        current_page = (current_page + 1) % 3;
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Thanh trạng thái trên cùng (y = 0..8)
    display.setCursor(0, 0);
    display.printf("W:%s RX:%lu", wifi_ok ? "OK" : "--", (unsigned long)rx_count);
    display.setCursor(98, 0);
    display.printf("[%d/3]", current_page + 1);
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    if (current_page == 0)
    {
        // ================= TRANG 1: KHÍ HẬU & QUẠT (DHT20 + FAN) =================
        display.drawBitmap(0, 13, icon_temp, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 17);
        display.printf("Nhiet do: %.1f C", data.temp);

        display.drawBitmap(0, 31, icon_drop, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 35);
        display.printf("Do am KK: %.1f %%", data.hum_air);

        display.drawBitmap(0, 48, icon_fan, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 52);
        display.printf("Quat: %s", data.fan_state ? "DANG BAT" : "DANG TAT");
    }
    else if (current_page == 1)
    {
        // ================= TRANG 2: ĐẤT, ÁNH SÁNG & BƠM 3 MỨC =================
        display.drawBitmap(0, 13, icon_plant, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 17);
        display.printf("Am dat:   %d %%", data.hum_soil);

        display.drawBitmap(0, 31, icon_sun, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 35);
        display.printf("Anh sang: %d %%", data.light);

        const char *pump_text = (data.pump_level == PUMP_OFF_GREEN) ? "Bom: TAT [XANH]" : (data.pump_level == PUMP_LOW_YELLOW) ? "Bom: IT  [VANG]"
                                                                                                                               : "Bom: MAX [DO]";
        display.drawBitmap(0, 48, icon_pump, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 52);
        display.print(pump_text);
    }
    else
    {
        // ================= TRANG 3: DINH DƯỠNG ĐẤT NPK (RS485) =================
        display.drawBitmap(0, 13, icon_npk, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 17);
        display.printf("N (Nito): %d mg/kg", data.nitrogen);

        display.drawBitmap(0, 31, icon_plant, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 35);
        display.printf("P (Phot): %d mg/kg", data.phosphorus);

        display.drawBitmap(0, 48, icon_npk, 16, 16, SSD1306_WHITE);
        display.setCursor(20, 52);
        display.printf("K (Kali): %d mg/kg", data.potassium);
    }

    display.display();
}
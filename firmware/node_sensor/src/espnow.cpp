#include "espnow.h"
#include "control_manager.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <string.h>
#include <math.h>

static uint8_t center_address[6] = {};
static volatile uint32_t sent_count = 0;
static volatile uint32_t success_count = 0;
static volatile uint32_t fail_count = 0;
static volatile uint32_t dropped_count = 0;
static bool ready = false;

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
static void on_sent(const wifi_tx_info_t *info, esp_now_send_status_t status)
{
  (void)info;
#else
static void on_sent(const uint8_t *mac, esp_now_send_status_t status)
{
  (void)mac;
#endif
  if (status == ESP_NOW_SEND_SUCCESS)
    ++success_count;
  else
    ++fail_count;
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void on_received(const esp_now_recv_info_t *info, const uint8_t *data, int length)
{
  const uint8_t *sender = info ? info->src_addr : nullptr;
#else
static void on_received(const uint8_t *sender, const uint8_t *data, int length)
{
#endif
  // V2 slider command: cả hai firmware phải dùng struct_command 9 byte.
  if (!sender || memcmp(sender, center_address, 6) != 0 ||
      !data || length != (int)sizeof(struct_command))
    return;
  struct_command cmd = {};
  memcpy(&cmd, data, sizeof(cmd));
  const uint8_t allowed = CMD_APPLY_MODE | CMD_APPLY_MANUAL |
                          CMD_APPLY_TEMP_THRESHOLD | CMD_APPLY_SOIL_THRESHOLD;
  if (!cmd.apply_flags || (cmd.apply_flags & ~allowed))
    return;
  if ((cmd.apply_flags & CMD_APPLY_MANUAL) &&
      ((uint8_t)cmd.target_level > PUMP_HIGH_RED || data[1] > 1))
    return;
  if ((cmd.apply_flags & CMD_APPLY_MODE) && data[2] > 1)
    return;
  if ((cmd.apply_flags & CMD_APPLY_TEMP_THRESHOLD) &&
      (!isfinite(cmd.temp_threshold) || cmd.temp_threshold < 0.0f ||
       cmd.temp_threshold > 50.0f))
    return;
  if ((cmd.apply_flags & CMD_APPLY_SOIL_THRESHOLD) &&
      (cmd.soil_threshold > 100))
    return;
  // Wi-Fi callback must not touch relay, run JSON, wait, or print Serial.
  if (!control_enqueue_command(cmd))
    ++dropped_count;
}

static int scan_channel(const char *ssid)
{
  if (!ssid || !ssid[0])
    return 0;
  const int count = WiFi.scanNetworks();
  int channel = 0;
  for (int i = 0; i < count; ++i)
  {
    if (WiFi.SSID(i) == ssid)
    {
      channel = WiFi.channel(i);
      break;
    }
  }
  WiFi.scanDelete();
  return channel;
}

bool espnow_sensor_init(const uint8_t *center_mac, const char *router_ssid)
{
  // Initialize station mode even without a configured peer so STA MAC is visible.
  WiFi.mode(WIFI_STA);
  memcpy(center_address, center_mac, 6);
  const uint8_t empty_mac[6] = {};
  if (memcmp(center_address, empty_mac, 6) == 0)
  {
    Serial.println("[ESP-NOW] Set GREENHOUSE_CENTER_MAC_INIT (MAC cua Node Center) in config.local.h");
    return false;
  }
  WiFi.disconnect();
  const int channel = scan_channel(router_ssid);
  if (channel > 0)
  {
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
  }
  else
  {
    Serial.println("[ESP-NOW] Router not seen. Check same 2.4GHz channel as Center.");
  }
  if (esp_now_init() != ESP_OK)
    return false;
  esp_now_register_send_cb(on_sent);
  esp_now_register_recv_cb(on_received);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, center_address, 6);
  peer.channel = 0;
  peer.encrypt = false;
  ready = (esp_now_add_peer(&peer) == ESP_OK);
  return ready;
}

static bool send_bytes(const void *frame, size_t size)
{
  if (!ready)
    return false;
  ++sent_count;
  return esp_now_send(center_address, reinterpret_cast<const uint8_t *>(frame), size) == ESP_OK;
}
bool espnow_send_telemetry(const struct_telemetry &pkt) { return send_bytes(&pkt, sizeof(pkt)); }
uint32_t espnow_get_sent_count() { return sent_count; }
uint32_t espnow_get_success_count() { return success_count; }
uint32_t espnow_get_fail_count() { return fail_count; }
uint32_t espnow_get_rx_dropped() { return dropped_count; }

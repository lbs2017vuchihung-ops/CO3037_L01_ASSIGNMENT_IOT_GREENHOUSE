#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <math.h>
#include "config.h"
#include "espnow.h"
#include "oled_display.h"
#include "web_ui.h"

WiFiClient espClient;
PubSubClient mqttClient(espClient);

static struct_telemetry g_display_data = {0};
static uint32_t g_display_rx_count = 0;

static PumpLevel g_cmd_pump_level = PUMP_OFF_GREEN;
static bool g_cmd_fan_state = false;
static bool g_cmd_auto_mode = false;
// Slider thresholds received from PC Gateway or CoreIOT RPC.
static float g_temp_threshold = 35.0f;
static uint8_t g_soil_threshold = 40;

static bool valid_thresholds(bool has_temp, float temp, bool has_soil, int soil)
{
  return (!has_temp || (isfinite(temp) && temp >= 0.0f && temp <= 50.0f)) &&
         (!has_soil || (soil >= 0 && soil <= 100));
}

static bool send_slider_thresholds(bool has_temp, float temp, bool has_soil, int soil)
{
  if (!valid_thresholds(has_temp, temp, has_soil, soil))
  {
    Serial.println("[SLIDER] Invalid threshold, ignored");
    return false;
  }
  if (!espnow_send_thresholds(has_temp, temp, has_soil, (uint8_t)soil))
    return false;
  if (has_temp)
    g_temp_threshold = temp;
  if (has_soil)
    g_soil_threshold = (uint8_t)soil;
  Serial.printf("[SLIDER] Queued for Sensor: temp=%.1f soil=%u (flags %d/%d)\n",
                g_temp_threshold, (unsigned)g_soil_threshold, has_temp, has_soil);
  return true;
}

void onCoreIOTRpcCallback(char *topic, byte *payload, unsigned int length)
{
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, payload, length))
  {
    return;
  }

  const char *method = doc["method"] | "";
  PumpLevel target_level = g_cmd_pump_level;
  bool target_fan = g_cmd_fan_state;
  bool auto_mode = g_cmd_auto_mode;
  bool valid_cmd = false;

  // Slider RPC (direct MQTT option). PC Gateway uses Serial JSON below.
  if (strcmp(method, "setTempThreshold") == 0 || strcmp(method, "setSoilThreshold") == 0)
  {
    const bool is_temp = strcmp(method, "setTempThreshold") == 0;
    const bool has_number = doc["params"].is<float>() || doc["params"].is<int>();
    const bool ok = has_number && send_slider_thresholds(is_temp,
                                                         is_temp ? doc["params"].as<float>() : g_temp_threshold,
                                                         !is_temp, is_temp ? (int)g_soil_threshold : doc["params"].as<int>());
    String topicStr(topic);
    int lastSlash = topicStr.lastIndexOf('/');
    if (lastSlash >= 0)
    {
      String respTopic = "v1/devices/me/rpc/response/" + topicStr.substring(lastSlash + 1);
      mqttClient.publish(respTopic.c_str(), ok ? "{\"status\":\"QUEUED\"}" : "{\"status\":\"ERROR\"}");
    }
    return;
  }

  if (strcmp(method, "setPumpLevel") == 0)
  {
    int lvl = constrain(doc["params"].as<int>(), 0, 2);
    target_level = (PumpLevel)lvl;
    auto_mode = false;
    valid_cmd = true;
  }
  else if (strcmp(method, "setPump") == 0)
  {
    bool state = doc["params"].as<bool>();
    target_level = state ? PUMP_HIGH_RED : PUMP_OFF_GREEN;
    auto_mode = false;
    valid_cmd = true;
  }
  else if (strcmp(method, "setFan") == 0)
  {
    target_fan = doc["params"].as<bool>();
    auto_mode = false;
    valid_cmd = true;
  }
  else if (strcmp(method, "setAutoMode") == 0)
  {
    auto_mode = doc["params"].as<bool>();
    target_level = g_display_data.pump_level;
    valid_cmd = true;
  }

  if (valid_cmd)
  {
    bool command_queued = espnow_send_command(target_level, target_fan, auto_mode);

    if (command_queued)
    {
      g_cmd_pump_level = target_level;
      g_cmd_fan_state = target_fan;
      g_cmd_auto_mode = auto_mode;
    }

    String topicStr(topic);
    int lastSlash = topicStr.lastIndexOf('/');
    if (lastSlash != -1)
    {
      String reqId = topicStr.substring(lastSlash + 1);
      String respTopic = "v1/devices/me/rpc/response/" + reqId;
      StaticJsonDocument<64> respDoc;
      respDoc["pump_level"] = (int)target_level;
      respDoc["fan_state"] = g_cmd_fan_state;
      respDoc["auto_mode"] = g_cmd_auto_mode;
      respDoc["status"] = command_queued ? "OK" : "ERROR";
      char respBuf[64];
      serializeJson(respDoc, respBuf);
      mqttClient.publish(respTopic.c_str(), respBuf);
    }
  }
}

void ensureCoreIOTConnected()
{
  if (!ENABLE_DIRECT_COREIOT_MQTT || WiFi.status() != WL_CONNECTED)
    return;

  if (!mqttClient.connected())
  {
    String clientId = "YoloUNO_Center_" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient.connect(clientId.c_str(), COREIOT_ACCESS_TOKEN, NULL))
    {
      mqttClient.subscribe("v1/devices/me/rpc/request/+");
    }
  }
}

void publishTelemetry(const struct_telemetry &d, uint32_t rx_count)
{
  StaticJsonDocument<320> doc;
  doc["packet_id"] = d.packet_id;
  doc["rx_count"] = rx_count;
  doc["temp"] = serialized(String(d.temp, 1));
  doc["hum_air"] = serialized(String(d.hum_air, 1));
  doc["hum_soil"] = d.hum_soil;
  doc["light"] = d.light;
  doc["nitrogen"] = d.nitrogen;
  doc["phosphorus"] = d.phosphorus;
  doc["potassium"] = d.potassium;
  doc["pump_level"] = (int)d.pump_level;
  doc["pump_state"] = (d.pump_level > PUMP_OFF_GREEN);
  doc["fan_state"] = d.fan_state;
  doc["auto_mode"] = d.auto_mode;
  // LED reports temperature deviation from slider setpoint, not pump level.
  if (!isfinite(d.temp) || d.packet_id == 0)
  {
    doc["led_color"] = "OFF";
  }
  else
  {
    const float delta = fabsf(d.temp - g_temp_threshold);
    doc["led_color"] = (delta <= 2.0f) ? "GREEN" : (delta <= 5.0f) ? "YELLOW"
                                                                   : "RED";
  }

  char jsonBuffer[320];
  serializeJson(doc, jsonBuffer);

  Serial.println(jsonBuffer);
  Serial.flush();

  if (ENABLE_DIRECT_COREIOT_MQTT && mqttClient.connected())
  {
    if (!mqttClient.publish("v1/devices/me/telemetry", jsonBuffer))
    {
      Serial.println("[MQTT] Failed to publish telemetry");
    }
  }
}

void taskCoreIOTAndGateway(void *pvParameters)
{
  uint32_t lastReconnectAttempt = 0;

  for (;;)
  {
    if (ENABLE_DIRECT_COREIOT_MQTT && WiFi.status() == WL_CONNECTED)
    {
      if (!mqttClient.connected())
      {
        if (millis() - lastReconnectAttempt > 5000)
        {
          lastReconnectAttempt = millis();
          ensureCoreIOTConnected();
        }
      }
      else
      {
        mqttClient.loop();
      }
    }

    struct_telemetry new_pkt;
    uint32_t rx_cnt = 0;
    if (espnow_consume_new_telemetry(&new_pkt, &rx_cnt))
    {
      g_display_data = new_pkt;
      g_display_rx_count = rx_cnt;

      g_cmd_pump_level = new_pkt.pump_level;
      g_cmd_fan_state = new_pkt.fan_state;
      g_cmd_auto_mode = new_pkt.auto_mode;

      web_ui_update_telemetry(new_pkt, rx_cnt);

      publishTelemetry(new_pkt, rx_cnt);
    }

    // Lắng nghe lệnh JSON từ PC Gateway qua cổng Serial và in log xác nhận
    if (Serial.available() > 0)
    {
      String cmdLine = Serial.readStringUntil('\n');
      cmdLine.trim();
      if (cmdLine.startsWith("{"))
      {
        StaticJsonDocument<192> cmdDoc;
        if (!deserializeJson(cmdDoc, cmdLine))
        {
          // Dedicated slider messages do not alter mode, pump or fan.
          // PC Gateway sends: {"temp_threshold":35.0,"soil_threshold":40}
          const bool has_temp = cmdDoc.containsKey("temp_threshold");
          const bool has_soil = cmdDoc.containsKey("soil_threshold");
          if (has_temp || has_soil)
          {
            const bool numeric = (!has_temp || cmdDoc["temp_threshold"].is<float>() ||
                                  cmdDoc["temp_threshold"].is<int>()) &&
                                 (!has_soil || cmdDoc["soil_threshold"].is<int>());
            const bool ok = numeric && send_slider_thresholds(
                                           has_temp, has_temp ? cmdDoc["temp_threshold"].as<float>() : g_temp_threshold,
                                           has_soil, has_soil ? cmdDoc["soil_threshold"].as<int>() : (int)g_soil_threshold);
            Serial.printf("[SLIDER SERIAL] %s -> %s\n", cmdLine.c_str(), ok ? "QUEUED" : "REJECTED");
            // Slider frame is independent of legacy actuator commands.
            continue;
          }
          bool auto_cmd = cmdDoc.containsKey("auto") ? cmdDoc["auto"].as<bool>() : g_cmd_auto_mode;
          bool has_update = false;
          if (cmdDoc.containsKey("pump_level"))
          {
            int lvl = constrain(cmdDoc["pump_level"].as<int>(), 0, 2);
            g_cmd_pump_level = (PumpLevel)lvl;
            has_update = true;
          }
          else if (cmdDoc.containsKey("pump"))
          {
            bool on = cmdDoc["pump"].as<bool>();
            g_cmd_pump_level = on ? PUMP_HIGH_RED : PUMP_OFF_GREEN;
            has_update = true;
          }
          if (cmdDoc.containsKey("fan"))
          {
            g_cmd_fan_state = cmdDoc["fan"].as<bool>();
            has_update = true;
          }

          if (has_update || cmdDoc.containsKey("auto"))
          {
            bool ok = espnow_send_command(g_cmd_pump_level, g_cmd_fan_state, auto_cmd);
            if (ok)
            {
              g_cmd_auto_mode = auto_cmd;
            }
            Serial.printf("[SERIAL RX] %s -> pump=%d, fan=%d, auto=%d, espnow_ok=%d\n",
                          cmdLine.c_str(), (int)g_cmd_pump_level, g_cmd_fan_state ? 1 : 0,
                          auto_cmd ? 1 : 0, ok ? 1 : 0);
          }
        }
      }
    }

    bool has_pump = false;
    bool pump_state = false;
    bool has_fan = false;
    bool fan_state = false;

    if (web_ui_get_command(has_pump, pump_state, has_fan, fan_state))
    {
      PumpLevel target_level = g_cmd_pump_level;
      bool target_fan = g_cmd_fan_state;

      if (has_pump)
      {
        target_level = pump_state ? PUMP_HIGH_RED : PUMP_OFF_GREEN;
      }

      if (has_fan)
      {
        target_fan = fan_state;
      }

      if (espnow_send_command(target_level, target_fan, false))
      {
        g_cmd_pump_level = target_level;
        g_cmd_fan_state = target_fan;
        g_cmd_auto_mode = false;

        Serial.println("[WEB] ESP-NOW command queued");
      }
      else
      {
        Serial.println("[WEB] Failed to send ESP-NOW command");
      }
    }

    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void taskOledDisplay(void *pvParameters)
{
  for (;;)
  {
    bool wifi_ok = (WiFi.status() == WL_CONNECTED);
    bool iot_ok = (ENABLE_DIRECT_COREIOT_MQTT && mqttClient.connected());

    oled_update_telemetry(g_display_data, g_display_rx_count, wifi_ok, iot_ok);

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void setup()
{
  Serial.setTxBufferSize(1024);
  Serial.begin(115200);
  vTaskDelay(pdMS_TO_TICKS(500));

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  String macAddr = WiFi.macAddress();
  Serial.println("=== KHOI DONG NODE CENTER (YOLOUNO ESP32-S3) ===");
  Serial.print("Dia chi MAC YoloUNO Center: ");
  Serial.println(macAddr);

  oled_init(OLED_SDA_PIN, OLED_SCL_PIN);
  oled_show_boot(macAddr);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t startWifi = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startWifi) < 10000)
  {
    vTaskDelay(pdMS_TO_TICKS(250));
  }

  WiFi.setSleep(false);
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.printf("[WIFI] Da ket noi ACLAB | IP: %s | Kenh Wi-Fi: %d\n",
                  WiFi.localIP().toString().c_str(), WiFi.channel());
  }
  else
  {
    Serial.println("[WIFI] Loi ket noi ACLAB! Kiem tra lai ten/mat khau Wi-Fi 2.4GHz.");
  }

  mqttClient.setServer(COREIOT_SERVER, COREIOT_PORT);
  mqttClient.setCallback(onCoreIOTRpcCallback);
  mqttClient.setBufferSize(512);

  if (!espnow_center_init(SLAVE_MAC))
  {
    Serial.println("[LOI] Khong the khoi tao ESP-NOW!");
  }

  bool web_ready = web_ui_init();

  if (!web_ready)
  {
    Serial.println("[WEB] Initialization failed");
  }

  xTaskCreate(taskCoreIOTAndGateway, "CoreIOT_Gateway_Task", 6144, NULL, 2, NULL);
  xTaskCreate(taskOledDisplay, "OLED_Display_Task", 4096, NULL, 1, NULL);

  if (web_ready)
  {
    if (xTaskCreate(main_server_task, "WebServer_Task", 8192, NULL, 1, NULL) != pdPASS)
    {
      Serial.println("[WEB] Failed to create server task");
    }
  }
}

void loop()
{

  vTaskDelay(pdMS_TO_TICKS(1000));
}
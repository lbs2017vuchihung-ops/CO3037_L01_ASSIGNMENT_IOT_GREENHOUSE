#include "web_ui.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>

static constexpr uint16_t WEB_SERVER_PORT = 80;
static constexpr uint8_t COMMAND_QUEUE_LENGTH = 8;

// Khởi tạo đối tượng webserver
static WebServer server(WEB_SERVER_PORT);

// Dữ liệu telemetry mới nhất
static struct_telemetry web_data = {};
static uint32_t web_rx_count = 0;

// Trạng thái dữ liệu
static bool web_has_data = false;    // đã nhận dl hay chưa
static uint32_t web_last_update = 0; // thời điểm nhận gần nhất

// Mutex
static SemaphoreHandle_t telemetry_mutex = NULL;

// Queue
static QueueHandle_t command_queue = NULL;

// Khoảng tgian ban đầu để xác định dữ liệu đã cũ
static constexpr uint32_t TELEMETRY_TIMEOUT_MS = 10000;

struct WebCommand
{
    bool has_pump;
    bool pump_state;
    bool has_fan;
    bool fan_state;
};

bool web_ui_init()
{
    if (telemetry_mutex != NULL && command_queue != NULL)
        return true;

    telemetry_mutex = xSemaphoreCreateMutex();

    if (telemetry_mutex == NULL)
    {
        Serial.print("[WEB] Fail to create mutex");
        return false;
    }

    command_queue = xQueueCreate(COMMAND_QUEUE_LENGTH, sizeof(WebCommand));

    if (command_queue == NULL)
    {
        Serial.print("[WEB] Fail to create queue");
        vSemaphoreDelete(telemetry_mutex);
        telemetry_mutex = NULL;
        return false;
    }
    return true;
}

void web_ui_update_telemetry(const struct_telemetry &data, uint32_t rx_count)
{
    if (telemetry_mutex == NULL)
        return;

    if (xSemaphoreTake(telemetry_mutex, portMAX_DELAY) == pdTRUE)
    {
        web_data = data;
        web_rx_count = rx_count;

        web_has_data = true;
        web_last_update = millis();

        xSemaphoreGive(telemetry_mutex);
    }
}

bool web_ui_get_command(bool &has_pump, bool &pump_state, bool &has_fan, bool &fan_state)
{
    if (command_queue == NULL)
        return false;

    WebCommand cmd = {};

    if (xQueueReceive(command_queue, &cmd, 0) != pdTRUE)
        return false;

    has_pump = cmd.has_pump;
    pump_state = cmd.pump_state;

    has_fan = cmd.has_fan;
    fan_state = cmd.fan_state;

    return true;
}

static const char *mainPage()
{
    return R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Smart Greenhouse</title>

    <style>
        * {
            box-sizing: border-box;
        }

        body {
            font-family: Arial, sans-serif;
            background: #F0F5F2;
            color: #1F2937;
            margin: 0;
            padding: 16px;
        }

        .container {
            max-width: 1100px;
            margin: auto;
        }

        header {
            background: #14532D;
            color: white;
            padding: 24px;
            border-radius: 12px;
        }

        header h1 {
            margin: 0;
            font-size: 28px;
        }

        header p {
            color: #DCFCE7;
            margin-bottom: 0;
        }

        h2 {
            color: #14532D;
            font-size: 20px;
            margin-top: 24px;
        }

        .grid {
            display: grid;
            gap: 12px;
        }

        .sensors {
            grid-template-columns: repeat(4, 1fr);
        }

        .nutrients {
            grid-template-columns: repeat(3, 1fr);
        }

        .controls {
            grid-template-columns: repeat(2, 1fr);
        }

        .card {
            background: white;
            border-radius: 10px;
            padding: 20px 12px;
            text-align: center;
            box-shadow: 0 2px 6px rgba(0,0,0,0.08);
        }

        .label {
            font-size: 16px;
            font-weight: bold;
        }

        .value {
            font-size: 32px;
            font-weight: bold;
            margin-top: 12px;
        }

        .unit {
            font-size: 14px;
            color: #6B7280;
        }

        .temperature { color: #EA580C; }
        .humidity    { color: #0284C7; }
        .soil        { color: #16A34A; }
        .light       { color: #CA8A04; }

        .nitrogen    { color: #16A34A; }
        .phosphorus  { color: #D97706; }
        .potassium   { color: #7C3AED; }

        .device-state {
            font-size: 26px;
            font-weight: bold;
            margin: 16px;
        }

        button {
            border: none;
            border-radius: 6px;
            padding: 12px 24px;
            color: white;
            font-size: 16px;
            font-weight: bold;
            cursor: pointer;
            margin: 4px;
        }

        button:disabled {
            opacity: 0.4;
            cursor: not-allowed;
        }

        .btn-on {
            background: #16A34A;
        }

        .btn-off {
            background: #64748B;
        }

        .status-card {
            text-align: left;
            line-height: 1.8;
            padding: 20px;
        }

        footer {
            text-align: center;
            color: #6B7280;
            font-size: 13px;
            margin-top: 24px;
        }

        @media (max-width: 700px) {
            .sensors {
                grid-template-columns: repeat(2, 1fr);
            }

            .value {
                font-size: 26px;
            }
        }

        @media (max-width: 400px) {
            .controls {
                grid-template-columns: 1fr;
            }

            .nutrients {
                grid-template-columns: 1fr;
            }
        }
    </style>
</head>

<body>
<div class="container">

    <header>
        <h1>SMART GREENHOUSE</h1>
        <p>Local Monitoring and Control System</p>
        <p>CO3037 - Internet of Things | Semester 261</p>
    </header>

    <h2>Environmental Sensors</h2>

    <div class="grid sensors">

        <div class="card">
            <div class="label">Air Temperature</div>
            <div class="value temperature" id="temp">--</div>
            <div class="unit">&deg;C</div>
        </div>

        <div class="card">
            <div class="label">Air Humidity</div>
            <div class="value humidity" id="hum_air">--</div>
            <div class="unit">%</div>
        </div>

        <div class="card">
            <div class="label">Soil Moisture</div>
            <div class="value soil" id="hum_soil">--</div>
            <div class="unit">%</div>
        </div>

        <div class="card">
            <div class="label">Light Intensity</div>
            <div class="value light" id="light">--</div>
            <div class="unit">%</div>
        </div>

    </div>

    <h2>Soil Nutrients</h2>

    <div class="grid nutrients">

        <div class="card">
            <div class="label">Nitrogen</div>
            <div class="value nitrogen" id="nitrogen">--</div>
            <div class="unit">mg/kg</div>
        </div>

        <div class="card">
            <div class="label">Phosphorus</div>
            <div class="value phosphorus" id="phosphorus">--</div>
            <div class="unit">mg/kg</div>
        </div>

        <div class="card">
            <div class="label">Potassium</div>
            <div class="value potassium" id="potassium">--</div>
            <div class="unit">mg/kg</div>
        </div>

    </div>

    <h2>Manual Control</h2>

    <div class="grid controls">

        <div class="card">
            <div class="label">Water Pump</div>
            <div class="device-state" id="pump_state">--</div>

            <button class="btn-on" disabled
                onclick="sendCommand('pump', true)">ON</button>

            <button class="btn-off" disabled
                onclick="sendCommand('pump', false)">OFF</button>
        </div>

        <div class="card">
            <div class="label">Ventilation Fan</div>
            <div class="device-state" id="fan_state">--</div>

            <button class="btn-on" disabled
                onclick="sendCommand('fan', true)">ON</button>

            <button class="btn-off" disabled
                onclick="sendCommand('fan', false)">OFF</button>
        </div>

    </div>

    <p id="command_status" role="status"></p>

    <h2>Communication Status</h2>

    <div class="card status-card">
        ESP-NOW: <b id="connection_status">Waiting for data</b><br>
        Packet ID: <b id="packet_id">--</b><br>
        Received packets: <b id="rx_count">--</b><br>
        Data age: <b id="data_age">--</b>
    </div>

    <footer>
        SMART GREENHOUSE | CO3037
    </footer>

</div>

<script>
    const POLLING_INTERVAL = 3000;

    let dataReady = false;
    let commandPending = false;

    const sensorKeys = [
        "temp", "hum_air", "hum_soil", "light",
        "nitrogen", "phosphorus", "potassium",
        "packet_id", "rx_count"
    ];

    function updateButtons() {
        document.querySelectorAll(".controls button")
            .forEach(button => {
                button.disabled = !dataReady || commandPending;
            });
    }

    function updateDeviceState(id, state) {
        const element = document.getElementById(id);

        element.textContent = state ? "ON" : "OFF";
        element.style.color = state ? "#16A34A" : "#64748B";
    }

    async function updateSensors() {
        try {
            const response = await fetch("/sensors", {
                cache: "no-store"
            });

            if (!response.ok) {
                throw new Error("Request failed");
            }

            const data = await response.json();

            dataReady = data.has_data && !data.stale;
            updateButtons();

            if (!data.has_data) {
                document.getElementById("connection_status")
                    .textContent = "Waiting for data";

                sensorKeys.forEach(key => {
                    document.getElementById(key).textContent = "--";
                });

                document.getElementById("pump_state")
                    .textContent = "Unknown";

                document.getElementById("fan_state")
                    .textContent = "Unknown";

                document.getElementById("data_age")
                    .textContent = "--";

                return;
            }
            sensorKeys.forEach(key => {
                const value = data[key];

                document.getElementById(key).textContent =
                    value == null ? "--" :
                    (key === "temp" || key === "hum_air")
                        ? Number(value).toFixed(1)
                        : value;
            });

            if (data.stale) {
                document.getElementById("pump_state")
                    .textContent = "Unknown";

                document.getElementById("fan_state")
                    .textContent = "Unknown";
            } else {
                updateDeviceState("pump_state", data.pump_state);
                updateDeviceState("fan_state", data.fan_state);
            }

            document.getElementById("connection_status")
                .textContent = data.stale
                    ? "Stale data"
                    : "Receiving telemetry";

            document.getElementById("data_age")
                .textContent =
                    (data.age_ms / 1000).toFixed(1) + " s";

        } catch (error) {
            dataReady = false;
            updateButtons();

            document.getElementById("connection_status")
                .textContent = "Connection lost";

            document.getElementById("pump_state")
                .textContent = "Unknown";

            document.getElementById("fan_state")
                .textContent = "Unknown";
        }
    }

    async function sendCommand(device, state) {
        if (!dataReady || commandPending) {
            return;
        }

        const status = document.getElementById("command_status");

        commandPending = true;
        updateButtons();

        try {
            const command = {};
            command[device] = state;

            const response = await fetch("/control", {
                method: "POST",
                headers: {
                    "Content-Type": "application/json"
                },
                body: JSON.stringify(command)
            });

            if (!response.ok) {
                throw new Error("Command rejected");
            }

            status.textContent =
                "Command accepted. Waiting for telemetry.";

            status.style.color = "#16A34A";

        } catch (error) {
            status.textContent = "Failed to send command.";
            status.style.color = "#DC2626";

        } finally {
            commandPending = false;
            updateButtons();
        }
    }

    async function pollSensors() {
        await updateSensors();

        setTimeout(pollSensors, POLLING_INTERVAL);
    }

    pollSensors();
</script>

</body>
</html>
)rawliteral";
}

// Hàm trả về nội dung HTML khi truy cập địa chỉ IP của Node Center
static void handleRoot()
{
    server.send(200, "text/html; charset=utf-8", mainPage());
}

static void handleSensors()
{
    struct_telemetry snapshot = {};
    uint32_t rx_count = 0;
    uint32_t last_update = 0;
    bool has_data = false;

    if (telemetry_mutex == NULL)
    {
        server.send(503, "application/json", "{\"error\":\"Mutex unavailable\"}");
        return;
    }

    if (xSemaphoreTake(telemetry_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
    {
        server.send(503, "application/json", "{\"error\":\"Telemetry unavailable\"}");
        return;
    }

    // Copy du lieu trong critical section
    snapshot = web_data;
    rx_count = web_rx_count;
    has_data = web_has_data;
    last_update = web_last_update;

    xSemaphoreGive(telemetry_mutex);

    // Tinh toan va dong goi JSON ben ngoai Mutex
    uint32_t age_ms = millis() - last_update;

    JsonDocument doc;

    doc["has_data"] = has_data;

    doc["stale"] = !has_data || age_ms > TELEMETRY_TIMEOUT_MS;

    if (has_data)
    {
        doc["age_ms"] = age_ms;

        doc["packet_id"] = snapshot.packet_id;
        doc["rx_count"] = rx_count;

        doc["temp"] = snapshot.temp;
        doc["hum_air"] = snapshot.hum_air;
        doc["hum_soil"] = snapshot.hum_soil;
        doc["light"] = snapshot.light;

        doc["nitrogen"] = snapshot.nitrogen;
        doc["phosphorus"] = snapshot.phosphorus;
        doc["potassium"] = snapshot.potassium;

        doc["pump_state"] = snapshot.pump_level > PUMP_OFF_GREEN;

        doc["fan_state"] = snapshot.fan_state;
    }

    String response;

    serializeJson(doc, response);

    server.sendHeader("Cache-Control", "no-store");

    server.send(200, "application/json", response);
}

static void handleControl()
{
    if (command_queue == NULL || telemetry_mutex == NULL)
    {
        server.send(503, "application/json", "{\"error\":\"Webserver not ready\"}");
        return;
    }

    if (!server.hasArg("plain"))
    {
        server.send(400, "application/json", "{\"error\":\"Missing request body\"}");
        return;
    }

    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error || !doc.is<JsonObject>())
    {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    WebCommand cmd = {};

    // Kiem tra lenh dieu khien bom
    if (doc.containsKey("pump"))
    {
        if (!doc["pump"].is<bool>())
        {
            server.send(400, "application/json", "{\"error\":\"Invalid pump state\"}");
            return;
        }
        cmd.has_pump = true;
        cmd.pump_state = doc["pump"].as<bool>();
    }

    // Kiem tra lenh dieu khien quat
    if (doc.containsKey("fan"))
    {
        if (!doc["fan"].is<bool>())
        {
            server.send(400, "application/json", "{\"error\":\"Invalid fan state\"}");
            return;
        }

        cmd.has_fan = true;
        cmd.fan_state = doc["fan"].as<bool>();
    }

    if (!cmd.has_pump && !cmd.has_fan)
    {
        server.send(400, "application/json", "{\"error\":\"No valid command\"}");
        return;
    }

    // Kiem tra Node Sensor con gui telemetry hay khong
    if (xSemaphoreTake(telemetry_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
    {
        server.send(503, "application/json", "{\"error\":\"Telemetry unavailable\"}");
        return;
    }

    bool sensor_ready = web_has_data &&
                        (millis() - web_last_update <= TELEMETRY_TIMEOUT_MS);

    xSemaphoreGive(telemetry_mutex);

    if (!sensor_ready)
    {
        server.send(503, "application/json", "{\"error\":\"Sensor data unavailable or stale\"}");
        return;
    }

    // Dua lenh vao Command Queue
    if (xQueueSend(command_queue, &cmd, 0) != pdTRUE)
    {
        server.send(503, "application/json", "{\"error\":\"Command queue full\"}");
        return;
    }

    server.send(202, "application/json", "{\"status\":\"accepted\"}");
}

static void setupServer()
{
    server.on("/", HTTP_GET, handleRoot);

    server.on("/sensors", HTTP_GET, handleSensors);

    server.on("/control", HTTP_POST, handleControl);

    server.onNotFound([]()
                      { server.send(
                            404,
                            "application/json",
                            "{\"error\":\"Route not found\"}"); });

    server.begin();

    Serial.println("[WEB] HTTP Server started");
}

void main_server_task(void *pvParameters)
{
    if (telemetry_mutex == NULL || command_queue == NULL)
    {
        Serial.println("[WEB] Initialization required");
        vTaskDelete(NULL);
        return;
    }

    setupServer();

    bool was_connected = false;

    for (;;)
    {
        bool wifi_connected =
            WiFi.status() == WL_CONNECTED;

        if (wifi_connected)
        {
            if (!was_connected)
            {
                Serial.print("[WEB] Dashboard URL: http://");
                Serial.println(WiFi.localIP());
            }

            server.handleClient();
        }
        else if (was_connected)
        {
            Serial.println("[WEB] Wi-Fi disconnected");
        }

        was_connected = wifi_connected;

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
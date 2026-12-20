import json
import sys
import time
import threading
from collections import deque
from datetime import datetime
from pathlib import Path

import yaml
import serial
import paho.mqtt.client as mqtt
from nicegui import app, ui

BASE_DIR = Path(__file__).resolve().parent
if str(BASE_DIR) not in sys.path:
    sys.path.insert(0, str(BASE_DIR))


def load_config() -> dict:
    config_path = BASE_DIR / "config.yaml"
    if not config_path.exists():
        raise FileNotFoundError(
            "Không tìm thấy gateway/config.yaml! Hãy tạo file này và điền cổng COM + Access Token."
        )
    with open(config_path, "r", encoding="utf-8") as f:
        return yaml.safe_load(f)


def parse_bool_param(val) -> bool:
    if isinstance(val, bool):
        return val
    if isinstance(val, (int, float)):
        return val != 0
    if isinstance(val, str):
        return val.strip().lower() in ("true", "1", "on", "auto", "yes")
    return False


class FarmLabGateway:
    def __init__(self, cfg: dict):
        self.cfg = cfg
        self.ser = None
        self.serial_lock = threading.Lock()
        self.running = False
        self.last_packet_time = 0.0
        self.last_mode_cmd_time = 0.0

        # Dữ liệu dùng chung đồng bộ 3 nơi: Node Center <-> Web UI <-> CoreIOT
        self.state = {
            "packet_id": 0,
            "temp": 0.0,
            "hum_air": 0.0,
            "hum_soil": 0,
            "light": 0,
            "nitrogen": 0,
            "phosphorus": 0,
            "potassium": 0,
            "pump_state": False,
            "fan_state": False,
            "temp_threshold": 35.0,
            "soil_threshold": 40,
            # False = MANUAL (điều khiển tay), True = AUTO (tự động)
            "auto_mode": False,
            "serial_ok": False,
            "mqtt_ok": False,
        }
        self.history = deque(maxlen=25)
        self.ui_logs = deque(maxlen=40)

        self.mqtt_client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        self.mqtt_client.username_pw_set(cfg["coreiot"]["access_token"])
        self.mqtt_client.on_connect = self._on_mqtt_connect
        self.mqtt_client.on_message = self._on_mqtt_message
        self.mqtt_client.on_disconnect = self._on_mqtt_disconnect

    def push_log(self, msg: str):
        line = f"[{datetime.now().strftime('%H:%M:%S')}] {msg}"
        self.ui_logs.append(line)
        print(line)

    def _on_mqtt_connect(self, client, userdata, flags, reason_code, properties):
        if reason_code == 0:
            self.state["mqtt_ok"] = True
            self.push_log(
                f"[CoreIOT] Đã kết nối thành công tới {self.cfg['coreiot']['host']}"
            )
            rpc_topic = self.cfg["coreiot"]["rpc_request_topic"]
            client.subscribe(rpc_topic)
            client.subscribe("v1/devices/me/attributes")
            client.subscribe("v1/devices/me/attributes/response/+")
            self.push_log("[CoreIOT] Đang lắng nghe RPC & Shared Attributes")

            # Truy vấn trạng thái auto_mode hiện tại từ CoreIOT ngay khi vừa kết nối
            client.publish(
                "v1/devices/me/attributes/request/1",
                json.dumps(
                    {"sharedKeys": "auto_mode,temp_threshhold,soil_threshhold,temp_threshold,soil_threshold"}),
                qos=1,
            )
            self.publish_actuator_state()
        else:
            self.state["mqtt_ok"] = False
            self.push_log(f"[CoreIOT] Kết nối thất bại, mã lỗi: {reason_code}")

    def _on_mqtt_disconnect(self, client, userdata, flags, reason_code, properties):
        self.state["mqtt_ok"] = False
        if self.running:
            self.push_log(
                f"[CoreIOT] Mất kết nối MQTT (code={reason_code}). Đang tự động kết nối lại..."
            )

    def _on_mqtt_message(self, client, userdata, msg):
        """Nhận lệnh RPC hoặc Shared Attribute từ CoreIOT -> Cập nhật Web & gửi xuống Node Center."""
        try:
            raw_payload = msg.payload.decode("utf-8")
            payload = json.loads(raw_payload)
            self.push_log(f"[CoreIOT RX] {msg.topic} -> {raw_payload}")

            downlink_cmd = None
            rpc_reply = {"status": "OK"}

            # 1. Xử lý cập nhật Shared Attributes từ CoreIOT (nút Auto Mode)
            if "attributes" in msg.topic:
                attr_data = payload.get("shared", payload) if isinstance(
                    payload, dict) else {}
                for k in ("auto_mode", "auto", "mode", "value"):
                    if k in attr_data:
                        is_auto = parse_bool_param(attr_data[k])
                        if is_auto != self.state["auto_mode"]:
                            self.state["auto_mode"] = is_auto
                            self.last_mode_cmd_time = time.time()
                            downlink_cmd = {"auto": is_auto}
                            self.push_log(
                                f"[CoreIOT -> Web & Center] Auto Mode = {is_auto}")
                        break
                for tk in ("temp_threshhold", "temp_threshold"):
                    if tk in attr_data:
                        new_temp_th = float(attr_data[tk])
                        if float(self.state.get("temp_threshold", 35.0)) != new_temp_th:
                            self.state["temp_threshold"] = new_temp_th
                            self.push_log(
                                f"[CoreIOT -> Web] Temp Threshold = {new_temp_th:g}°C")
                            self.send_command_to_center(
                                {"temp_threshold": new_temp_th})
                        break

                for sk in ("soil_threshhold", "soil_threshold"):
                    if sk in attr_data:
                        new_soil_th = int(float(attr_data[sk]))
                        if int(self.state.get("soil_threshold", 40)) != new_soil_th:
                            self.state["soil_threshold"] = new_soil_th
                            self.push_log(
                                f"[CoreIOT -> Web] Soil Threshold = {new_soil_th}%")
                            self.send_command_to_center(
                                {"soil_threshold": new_soil_th})
                        break
            # 2. Xử lý lệnh RPC từ CoreIOT (Water Pump / Ventilation Fan / RPC Switch)
            elif "rpc/request/" in msg.topic:
                method = str(payload.get("method", "")).strip()
                params = payload.get("params")

                if method in ("getValue", "getAutoMode", "getAuto"):
                    req_id = msg.topic.split("/")[-1]
                    client.publish(
                        f"v1/devices/me/rpc/response/{req_id}",
                        json.dumps(self.state["auto_mode"]),
                    )
                    return

                if method in ("setAutoMode", "setAuto", "setManualMode", "setMode", "auto_mode", "auto", "setValue"):
                    is_auto = parse_bool_param(params)
                    self.state["auto_mode"] = is_auto
                    self.last_mode_cmd_time = time.time()
                    downlink_cmd = {"auto": is_auto}
                    rpc_reply = is_auto

                elif method == "setPumpLevel":
                    if self.state["auto_mode"]:
                        self.push_log(
                            "[CoreIOT RPC] Đang ở chế độ AUTO, bỏ qua lệnh chỉnh Bơm tay.")
                    else:
                        level = max(0, min(2, int(params)))
                        self.state["pump_state"] = level > 0
                        downlink_cmd = {"pump": level > 0,
                                        "pump_level": level, "auto": False}

                elif method in ("setPump", "pump_state"):
                    if self.state["auto_mode"]:
                        self.push_log(
                            "[CoreIOT RPC] Đang ở chế độ AUTO, bỏ qua lệnh chỉnh Bơm tay.")
                    else:
                        is_on = parse_bool_param(params)
                        self.state["pump_state"] = is_on
                        downlink_cmd = {
                            "pump": is_on, "pump_level": 2 if is_on else 0, "auto": False}

                elif method in ("setFan", "fan_state"):
                    if self.state["auto_mode"]:
                        self.push_log(
                            "[CoreIOT RPC] Đang ở chế độ AUTO, bỏ qua lệnh chỉnh Quạt tay.")
                    else:
                        is_on = parse_bool_param(params)
                        self.state["fan_state"] = is_on
                        downlink_cmd = {"fan": is_on, "auto": False}

                req_id = msg.topic.split("/")[-1]
                resp_topic = f"v1/devices/me/rpc/response/{req_id}"
                client.publish(resp_topic, json.dumps(rpc_reply))

            if downlink_cmd is not None:
                self.send_command_to_center(downlink_cmd)
                self.publish_actuator_state()

        except Exception as e:
            self.push_log(f"[Lỗi xử lý CoreIOT] {e}")

    def send_command_to_center(self, cmd_dict: dict):
        raw_str = json.dumps(cmd_dict) + "\n"
        with self.serial_lock:
            ser = self.ser
            if ser and ser.is_open:
                try:
                    ser.write(raw_str.encode("utf-8"))
                    self.push_log(
                        f"[Gateway -> Serial] Đã gửi lệnh xuống Center: {raw_str.strip()}"
                    )
                except serial.SerialTimeoutException:
                    self.push_log(
                        "[Gateway -> Serial] Bỏ qua lệnh vì COM ghi chậm (Timeout)."
                    )
                except (serial.SerialException, OSError, AttributeError):
                    self.push_log(
                        "[Gateway -> Serial] Mất cổng COM -> Đang mở lại..."
                    )
                    try:
                        ser.close()
                    except Exception:
                        pass
                    self.ser = None
                    self.state["serial_ok"] = False
            else:
                self.push_log(
                    "[Gateway -> Serial] Cổng COM chưa sẵn sàng, đang tự kết nối lại..."
                )

    def publish_actuator_state(self):
        """Đẩy đồng thời lên Telemetry & Client Attributes của CoreIOT để Switch đồng bộ tức thì."""
        if self.state["mqtt_ok"]:
            telemetry_topic = self.cfg["coreiot"]["telemetry_topic"]
            sync_payload = {
                "pump_state": self.state["pump_state"],
                "pump_level": 2 if self.state["pump_state"] else 0,
                "fan_state": self.state["fan_state"],
                "auto_mode": self.state["auto_mode"],
                "auto": self.state["auto_mode"],
            }
            payload_str = json.dumps(sync_payload)
            self.mqtt_client.publish(telemetry_topic, payload_str, qos=1)
            self.mqtt_client.publish(
                "v1/devices/me/attributes", payload_str, qos=1)

    def set_from_web(self, device: str, value: bool):
        """Xử lý khi người dùng gạt công tắc trên Web -> gửi xuống Center & cập nhật CoreIOT."""
        if device == "auto":
            self.state["auto_mode"] = value
            self.last_mode_cmd_time = time.time()
            cmd = {"auto": value}
            desc = f"Chế độ tự động -> {'AUTO (Khóa nút tay)' if value else 'MANUAL (Mở khóa nút tay)'}"
        elif device in ("pump", "fan"):
            if self.state["auto_mode"]:
                self.push_log(
                    "[Web] Đang ở chế độ AUTO! Hãy tắt AUTO về MANUAL để điều khiển tay."
                )
                return
            if device == "pump":
                self.state["pump_state"] = value
                cmd = {"pump": value,
                       "pump_level": 2 if value else 0, "auto": False}
                desc = f"Máy bơm -> {'BẬT' if value else 'TẮT'}"
            else:
                self.state["fan_state"] = value
                cmd = {"fan": value, "auto": False}
                desc = f"Quạt thông gió -> {'BẬT' if value else 'TẮT'}"
        else:
            return

        self.push_log(f"[Web -> Center & CoreIOT] {desc}")
        self.send_command_to_center(cmd)
        self.publish_actuator_state()

    def set_threshold(self, key: str, value):
        """Cập nhật ngưỡng từ Web/Voice và đồng bộ lên CoreIOT + Node Center."""
        if key == "soil_threshold":
            value = int(round(float(value)))
        elif key == "temp_threshold":
            value = round(float(value), 1)
        self.state[key] = value
        label = "Ngưỡng nhiệt độ" if key == "temp_threshold" else "Ngưỡng độ ẩm đất"
        unit = "°C" if key == "temp_threshold" else "%"
        self.push_log(f"[Web -> Center & CoreIOT] {label} -> {value}{unit}")

        if key == "temp_threshold":
            mqtt_payload = {"temp_threshhold": value, "temp_threshold": value}
        else:
            mqtt_payload = {"soil_threshhold": value, "soil_threshold": value}

        payload_str = json.dumps(mqtt_payload)
        if self.mqtt_client and self.state.get("mqtt_ok"):
            r1 = self.mqtt_client.publish(
                self.cfg["coreiot"]["telemetry_topic"], payload_str, qos=1)
            r2 = self.mqtt_client.publish(
                "v1/devices/me/attributes", payload_str, qos=1)
            self.push_log(
                f"[Gateway -> CoreIOT] Đã đẩy {payload_str} (rc={r1.rc},{r2.rc})")

        self.send_command_to_center({key: value})

    def connect_serial(self):
        port = self.cfg["serial"]["port"]
        baud = int(self.cfg["serial"].get("baudrate", 115200))
        timeout = float(self.cfg["serial"].get("timeout", 1.0))

        while self.running:
            try:
                with self.serial_lock:
                    ser = serial.Serial()
                    ser.port = port
                    ser.baudrate = baud
                    ser.timeout = timeout
                    ser.write_timeout = 1
                    ser.dtr = False
                    ser.rts = False
                    ser.rtscts = False
                    ser.dsrdtr = False
                    ser.open()
                    self.ser = ser
                time.sleep(0.5)
                self.state["serial_ok"] = True
                self.push_log(f"[Serial] Đã mở cổng {port} @ {baud} bps")
                self.last_mode_cmd_time = time.time()
                self.send_command_to_center({
                    "temp_threshold": self.state["temp_threshold"],
                    "soil_threshold": self.state["soil_threshold"],
                })
                self.send_command_to_center({"auto": self.state["auto_mode"]})
                return
            except serial.SerialException as e:
                self.state["serial_ok"] = False
                self.push_log(
                    f"[Serial] Chưa mở được {port} ({e}). Thử lại sau 3s..."
                )
                time.sleep(3)

    def _serial_worker(self):
        self.connect_serial()
        telemetry_topic = self.cfg["coreiot"]["telemetry_topic"]

        while self.running:
            try:
                with self.serial_lock:
                    ser = self.ser

                if ser is None or not ser.is_open:
                    self.connect_serial()
                    continue

                raw_bytes = ser.readline()
                if not raw_bytes:
                    continue
                line = raw_bytes.decode("utf-8", errors="ignore").strip()
                if not line:
                    continue

                if line.startswith("{") and line.endswith("}"):
                    print(f"[Center JSON] {line}")
                    data = json.loads(line)
                    self.last_packet_time = time.time()

                    self.state["packet_id"] = data.get(
                        "packet_id", self.state["packet_id"])
                    self.state["temp"] = float(
                        data.get("temp", self.state["temp"]))
                    self.state["hum_air"] = float(
                        data.get("hum_air", self.state["hum_air"]))
                    self.state["hum_soil"] = int(
                        data.get("hum_soil", self.state["hum_soil"]))
                    self.state["light"] = int(
                        data.get("light", self.state["light"]))
                    self.state["nitrogen"] = int(
                        data.get("nitrogen", self.state["nitrogen"]))
                    self.state["phosphorus"] = int(
                        data.get("phosphorus", self.state["phosphorus"]))
                    self.state["potassium"] = int(
                        data.get("potassium", self.state["potassium"]))

                    if "pump_state" in data:
                        self.state["pump_state"] = bool(data["pump_state"])
                    elif "pump_level" in data:
                        self.state["pump_state"] = int(data["pump_level"]) > 0

                    if "fan_state" in data:
                        self.state["fan_state"] = bool(data["fan_state"])
                    if "auto_mode" in data and (time.time() - self.last_mode_cmd_time) > 3.0:
                        hw_auto = bool(data["auto_mode"])
                        if hw_auto != self.state["auto_mode"]:
                            self.state["auto_mode"] = hw_auto
                            self.push_log(
                                f"[Center -> Web & CoreIOT] Auto Mode = {hw_auto}")
                            self.publish_actuator_state()

                    self.history.append({
                        "time": datetime.now().strftime("%H:%M:%S"),
                        "temp": round(self.state["temp"], 1),
                        "hum_air": round(self.state["hum_air"], 1),
                        "hum_soil": self.state["hum_soil"],
                    })

                    data["auto_mode"] = self.state["auto_mode"]
                    data["auto"] = self.state["auto_mode"]

                    payload_str = json.dumps(data)
                    info = self.mqtt_client.publish(
                        telemetry_topic, payload_str, qos=1
                    )
                    if info.rc == mqtt.MQTT_ERR_SUCCESS:
                        self.push_log(
                            f"[Serial -> CoreIOT] PKT #{data.get('packet_id')}: {payload_str}"
                        )
                else:
                    print(f"[Center Log] {line}")
            except (serial.SerialException, OSError, TypeError, AttributeError):
                self.state["serial_ok"] = False
                self.push_log(
                    "[Serial] Mất kết nối cổng COM! Đang kết nối lại...")
                with self.serial_lock:
                    if self.ser:
                        try:
                            self.ser.close()
                        except Exception:
                            pass
                        self.ser = None
                time.sleep(1)
            except json.JSONDecodeError:
                pass

    def start(self):
        if self.running:
            return
        self.running = True
        self.mqtt_client.connect_async(
            self.cfg["coreiot"]["host"],
            int(self.cfg["coreiot"].get("port", 1883)),
            keepalive=60,
        )
        self.mqtt_client.loop_start()
        threading.Thread(target=self._serial_worker, daemon=True).start()
        print("[Gateway] Đang chạy nền cùng Web Server tại http://localhost:8080\n")

    def stop(self):
        print("\n[Gateway] Đang dừng chương trình...")
        self.running = False
        self.mqtt_client.loop_stop()
        self.mqtt_client.disconnect()
        if self.ser and self.ser.is_open:
            self.ser.close()


config = load_config()
gateway = FarmLabGateway(config)

from ui import landing_ui, login_ui, dashboard_ui  # noqa: E402, F401

dashboard_ui.init_dashboard(gateway)

app.on_startup(gateway.start)
app.on_shutdown(gateway.stop)

if __name__ in {"__main__", "__mp_main__"}:
    ui.run(
        title="Smart Greenhouse OS",
        storage_secret="co3037_smart_greenhouse_261",
        port=8080,
        reload=False,
    )

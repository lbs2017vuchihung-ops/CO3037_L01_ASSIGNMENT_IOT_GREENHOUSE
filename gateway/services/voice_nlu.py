import re

# Nhóm từ khóa nhận diện đối tượng điều khiển bật/tắt
PUMP_KEYWORDS = ("bơm", "tưới nước", "tưới cây", "cấp nước")
FAN_KEYWORDS = ("quạt", "thông gió", "làm mát", "hút gió")
AUTO_KEYWORDS = ("tự động", "auto")
MANUAL_KEYWORDS = ("thủ công", "manual", "điều khiển tay", "bằng tay")

# Nhóm từ khóa hành động bật/tắt
OFF_KEYWORDS = ("tắt", "đóng", "ngừng", "dừng", "ngắt")
ON_KEYWORDS = ("bật", "mở", "khởi động", "cho chạy", "kích hoạt", "tưới")

# Nhóm từ khóa ngưỡng & cảm biến
THRESHOLD_KEYWORDS = ("ngưỡng", "giới hạn", "mức cảnh báo", "threshold")
TEMP_KEYWORDS = ("nhiệt độ", "nóng", "lạnh")
HUM_KEYWORDS = ("độ ẩm", "ẩm")
LIGHT_KEYWORDS = ("ánh sáng", "độ sáng", "cường độ sáng", "chiếu sáng")


def normalize_text(text: str) -> str:
    """Chuẩn hóa câu tiếng Việt: viết thường, bỏ dấu câu thừa nhưng giữ dấu chấm/phẩy thập phân."""
    if not text:
        return ""
    cleaned = text.lower().strip()
    cleaned = re.sub(
        r"[^\w\s.,àáạảãâầấậẩẫăằắặẳẵèéẹẻẽêềếệểễìíịỉĩòóọỏõôồốộổỗơờớợởỡùúụủũưừứựửữỳýỵỷỹđ]",
        " ",
        cleaned,
    )
    return re.sub(r"\s+", " ", cleaned).strip()


def _contains_any(text: str, keywords: tuple[str, ...]) -> bool:
    return any(kw in text for kw in keywords)


def _extract_number(text: str) -> float | None:
    """Trích xuất giá trị số đầu tiên trong câu nói (hỗ trợ cả số thập phân 32.5 hoặc 32,5)."""
    match = re.search(r"(-?\d+(?:[.,]\d+)?)", text)
    if not match:
        return None
    try:
        return float(match.group(1).replace(",", "."))
    except ValueError:
        return None


def _evaluate_temperature(temp: float, temp_th: float) -> str:
    if temp > temp_th:
        return (
            f"Nhiệt độ hiện tại là {temp:.1f} độ C. "
            f"Cảnh báo nguy hiểm, nhiệt độ đã vượt ngưỡng {temp_th:g} độ C."
        )
    if temp >= temp_th - 5.0:
        return (
            f"Nhiệt độ hiện tại là {temp:.1f} độ C. "
            f"Mức cảnh báo hơi ấm, tiệm cận ngưỡng {temp_th:g} độ C."
        )
    return (
        f"Nhiệt độ hiện tại là {temp:.1f} độ C. "
        f"Trạng thái an toàn, không khí mát mẻ."
    )


def _evaluate_humidity(text: str, hum_air: float, hum_soil: int, soil_th: float) -> str:
    ask_soil = "đất" in text
    ask_air = "không khí" in text

    if ask_soil and not ask_air:
        if hum_soil < soil_th:
            return (
                f"Độ ẩm đất hiện tại là {hum_soil} phần trăm. "
                f"Cảnh báo nguy hiểm, đất đang khô dưới ngưỡng {soil_th:g} phần trăm, cần tưới nước."
            )
        if hum_soil > 85:
            return (
                f"Độ ẩm đất hiện tại là {hum_soil} phần trăm. "
                f"Cảnh báo nguy hiểm, độ ẩm đất quá cao dễ gây úng rễ."
            )
        return (
            f"Độ ẩm đất hiện tại là {hum_soil} phần trăm. "
            f"Trạng thái an toàn, độ ẩm đất ổn định."
        )

    if ask_air and not ask_soil:
        if hum_air < 40.0 or hum_air > 85.0:
            return (
                f"Độ ẩm không khí hiện tại là {hum_air:.1f} phần trăm. "
                f"Cảnh báo môi trường không khí đang ngoài vùng tối ưu."
            )
        return (
            f"Độ ẩm không khí hiện tại là {hum_air:.1f} phần trăm. "
            f"Trạng thái an toàn."
        )

    # Hỏi chung "độ ẩm bao nhiêu" -> đọc cả độ ẩm không khí và độ ẩm đất
    soil_danger = hum_soil < soil_th or hum_soil > 85
    air_danger = hum_air < 40.0 or hum_air > 85.0
    if soil_danger:
        status_note = (
            f"Cảnh báo nguy hiểm, độ ẩm đất {hum_soil} phần trăm đang lệch khỏi ngưỡng an toàn {soil_th:g} phần trăm."
        )
    elif air_danger:
        status_note = "Mức cảnh báo, độ ẩm không khí đang ngoài khoảng an toàn 40 đến 85 phần trăm."
    else:
        status_note = "Trạng thái an toàn, cả độ ẩm không khí và độ ẩm đất đều ổn định."

    return (
        f"Độ ẩm không khí là {hum_air:.1f} phần trăm, độ ẩm đất là {hum_soil} phần trăm. "
        f"{status_note}"
    )


def _evaluate_light(light: int) -> str:
    if light > 85:
        return (
            f"Cường độ ánh sáng hiện tại là {light} phần trăm. "
            f"Cảnh báo nguy hiểm, ánh sáng quá gắt dễ gây cháy lá."
        )
    if light < 15:
        return (
            f"Cường độ ánh sáng hiện tại là {light} phần trăm. "
            f"Cảnh báo thiếu sáng, nhà kính đang quá tối."
        )
    return (
        f"Cường độ ánh sáng hiện tại là {light} phần trăm. "
        f"Trạng thái an toàn, ánh sáng phù hợp cho cây phát triển."
    )


def parse_voice_command(raw_text: str, state: dict | None = None, current_auto_mode: bool = False) -> dict:
    """
    Phân tích câu lệnh tiếng Việt thành 3 nhóm hành động:
      - action = "control"       : Bật/tắt bơm, quạt, chế độ tự động
      - action = "set_threshold" : Thay đổi ngưỡng nhiệt độ / độ ẩm đất
      - action = "query_sensor"  : Trả lời nhiệt độ, độ ẩm, ánh sáng kèm đánh giá an toàn/nguy hiểm
    """
    st = state or {}
    is_auto = bool(st.get("auto_mode", current_auto_mode))

    text = normalize_text(raw_text)
    if not text:
        return {
            "ok": False,
            "action": "error",
            "device": None,
            "value": None,
            "reply": "Chưa nghe rõ câu lệnh, vui lòng nói lại.",
        }

    # =========================================================================
    # 1. NHÓM ĐẶT NGƯỠNG (THRESHOLD)
    # =========================================================================
    if _contains_any(text, THRESHOLD_KEYWORDS):
        num = _extract_number(text)
        if _contains_any(text, TEMP_KEYWORDS):
            if num is None:
                return {
                    "ok": False,
                    "action": "error",
                    "device": "temp_threshold",
                    "value": None,
                    "reply": "Bạn muốn đặt ngưỡng nhiệt độ là bao nhiêu độ C?",
                }
            if not (0 <= num <= 50):
                return {
                    "ok": False,
                    "action": "error",
                    "device": "temp_threshold",
                    "value": None,
                    "reply": "Ngưỡng nhiệt độ phải nằm trong khoảng từ 0 đến 50 độ C.",
                }
            clean_val = int(num) if num.is_integer() else round(num, 1)
            return {
                "ok": True,
                "action": "set_threshold",
                "device": "temp_threshold",
                "value": clean_val,
                "reply": f"Đã đặt ngưỡng nhiệt độ thành {clean_val} độ C.",
            }

        if _contains_any(text, HUM_KEYWORDS) or _contains_any(text, PUMP_KEYWORDS):
            if num is None:
                return {
                    "ok": False,
                    "action": "error",
                    "device": "soil_threshold",
                    "value": None,
                    "reply": "Bạn muốn đặt ngưỡng độ ẩm đất là bao nhiêu phần trăm?",
                }
            if not (0 <= num <= 100):
                return {
                    "ok": False,
                    "action": "error",
                    "device": "soil_threshold",
                    "value": None,
                    "reply": "Ngưỡng độ ẩm đất phải nằm trong khoảng từ 0 đến 100 phần trăm.",
                }
            clean_val = int(round(num))
            return {
                "ok": True,
                "action": "set_threshold",
                "device": "soil_threshold",
                "value": clean_val,
                "reply": f"Đã đặt ngưỡng độ ẩm đất thành {clean_val} phần trăm.",
            }

        return {
            "ok": False,
            "action": "error",
            "device": None,
            "value": None,
            "reply": "Vui lòng nói rõ đặt ngưỡng nhiệt độ hay ngưỡng độ ẩm đất.",
        }

    # =========================================================================
    # 2. NHÓM HỎI THÔNG SỐ CẢM BIẾN (NHIỆT ĐỘ / ĐỘ ẨM / ÁNH SÁNG)
    # =========================================================================
    if _contains_any(text, TEMP_KEYWORDS):
        temp = float(st.get("temp", 0.0))
        temp_th = float(st.get("temp_threshold", 35.0))
        return {
            "ok": True,
            "action": "query_sensor",
            "device": "temp",
            "value": temp,
            "reply": _evaluate_temperature(temp, temp_th),
        }

    if _contains_any(text, HUM_KEYWORDS):
        hum_air = float(st.get("hum_air", 0.0))
        hum_soil = int(st.get("hum_soil", 0))
        soil_th = float(st.get("soil_threshold", 40.0))
        return {
            "ok": True,
            "action": "query_sensor",
            "device": "humidity",
            "value": hum_soil,
            "reply": _evaluate_humidity(text, hum_air, hum_soil, soil_th),
        }

    if _contains_any(text, LIGHT_KEYWORDS):
        light = int(st.get("light", 0))
        return {
            "ok": True,
            "action": "query_sensor",
            "device": "light",
            "value": light,
            "reply": _evaluate_light(light),
        }

    # =========================================================================
    # 3. NHÓM ĐIỀU KHIỂN THIẾT BỊ & CHẾ ĐỘ AUTO / MANUAL
    # =========================================================================
    has_off = _contains_any(text, OFF_KEYWORDS)
    has_on = _contains_any(text, ON_KEYWORDS)
    has_auto_kw = _contains_any(text, AUTO_KEYWORDS)
    has_manual_kw = _contains_any(text, MANUAL_KEYWORDS)
    has_pump = _contains_any(text, PUMP_KEYWORDS)
    has_fan = _contains_any(text, FAN_KEYWORDS)

    if has_manual_kw or (has_auto_kw and has_off):
        return {
            "ok": True,
            "action": "control",
            "device": "auto",
            "value": False,
            "reply": "Đã chuyển sang chế độ thủ công.",
        }

    if has_auto_kw:
        return {
            "ok": True,
            "action": "control",
            "device": "auto",
            "value": True,
            "reply": "Đã bật chế độ tự động.",
        }

    if has_pump and has_fan:
        return {
            "ok": False,
            "action": "error",
            "device": None,
            "value": None,
            "reply": "Vui lòng ra lệnh từng thiết bị một: máy bơm hoặc quạt thông gió.",
        }

    if has_pump:
        device, device_label = "pump", "máy bơm"
    elif has_fan:
        device, device_label = "fan", "quạt thông gió"
    else:
        return {
            "ok": False,
            "action": "error",
            "device": None,
            "value": None,
            "reply": "Chưa rõ lệnh. Bạn có thể bật tắt thiết bị, đặt ngưỡng hoặc hỏi nhiệt độ, độ ẩm, ánh sáng.",
        }

    if has_off and not has_on:
        target_value = False
    elif has_on and not has_off:
        target_value = True
    elif has_off and has_on:
        target_value = False
    else:
        return {
            "ok": False,
            "action": "error",
            "device": device,
            "value": None,
            "reply": f"Bạn muốn bật hay tắt {device_label}?",
        }

    if is_auto:
        return {
            "ok": False,
            "action": "error",
            "device": device,
            "value": target_value,
            "reply": "Hệ thống đang ở chế độ tự động. Hãy nói chuyển sang thủ công trước.",
        }

    action_label = "bật" if target_value else "tắt"
    return {
        "ok": True,
        "action": "control",
        "device": device,
        "value": target_value,
        "reply": f"Đã {action_label} {device_label}.",
    }


if __name__ == "__main__":
    sample_state = {
        "temp": 36.8,
        "hum_air": 68.5,
        "hum_soil": 32,
        "light": 55,
        "auto_mode": False,
        "temp_threshold": 35.0,
        "soil_threshold": 40.0,
    }
    tests = [
        "Đặt ngưỡng nhiệt độ 32 độ",
        "Chỉnh ngưỡng độ ẩm đất thành 45 phần trăm",
        "Nhiệt độ bao nhiêu",
        "Độ ẩm bao nhiêu",
        "Ánh sáng bao nhiêu",
        "Bật máy bơm",
    ]
    for t in tests:
        print(t, "=>", parse_voice_command(t, state=sample_state))

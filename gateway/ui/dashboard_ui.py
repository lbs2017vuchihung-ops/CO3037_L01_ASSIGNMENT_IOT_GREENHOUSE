import json
import time
from nicegui import ui

try:
    from services.voice_nlu import parse_voice_command
except ImportError:
    from gateway.services.voice_nlu import parse_voice_command


def init_dashboard(gateway):
    @ui.page("/dashboard")
    def dashboard_page():
        ui.page_title("Smart Greenhouse Dashboard | CO3037")

        ui.add_head_html("""
            <style>
                .glass-card {
                    background: rgba(255, 255, 255, 0.88);
                    backdrop-filter: blur(16px);
                    border: 1px solid rgba(255, 255, 255, 0.5);
                    box-shadow: 0 10px 30px -10px rgba(16, 185, 129, 0.15);
                    transition: transform 0.3s ease, box-shadow 0.3s ease;
                }
                @keyframes heartbeat {
                    0%, 100% { transform: scale(1); filter: drop-shadow(0 0 12px rgba(34,197,94,0.6)); }
                    50% { transform: scale(1.12); filter: drop-shadow(0 0 24px rgba(34,197,94,1)); }
                }
                .animate-heartbeat { animation: heartbeat 1.5s ease-in-out infinite; }
                .terminal-crt { position: relative; overflow: hidden; }
                .terminal-crt::after {
                    content: " "; display: block; position: absolute; inset: 0;
                    background: linear-gradient(rgba(18, 16, 16, 0) 50%, rgba(0, 0, 0, 0.15) 50%);
                    z-index: 2; background-size: 100% 4px; pointer-events: none;
                }
            </style>
            <script>
                window._activeRecognition = null;
                window._isListening = false;

                window.speakVietnamese = function(text) {
                    if (!('speechSynthesis' in window) || !text) return;
                    window.speechSynthesis.cancel();
                    const utter = new SpeechSynthesisUtterance(text);
                    utter.lang = 'vi-VN';
                    utter.rate = 1.05;
                    window.speechSynthesis.speak(utter);
                };

                window.startVoiceControl = function() {
                    const SpeechRecognition = window.SpeechRecognition || window.webkitSpeechRecognition;
                    if (!SpeechRecognition) {
                        emitEvent('voice_error', { error: 'Trình duyệt không hỗ trợ Web Speech API (hãy dùng Chrome hoặc Edge).' });
                        return;
                    }

                    if ('speechSynthesis' in window) {
                        window.speechSynthesis.cancel();
                    }

                    if (window._isListening && window._activeRecognition) {
                        try { window._activeRecognition.stop(); } catch (e) {}
                        return;
                    }

                    if (window._activeRecognition) {
                        try { window._activeRecognition.abort(); } catch (e) {}
                        window._activeRecognition = null;
                    }

                    const recognition = new SpeechRecognition();
                    recognition.lang = 'vi-VN';
                    recognition.continuous = false;
                    recognition.interimResults = false;
                    recognition.maxAlternatives = 1;
                    window._activeRecognition = recognition;

                    recognition.onstart = function() {
                        window._isListening = true;
                        emitEvent('voice_state', { listening: true });
                    };

                    recognition.onresult = function(event) {
                        if (event.results && event.results[0] && event.results[0][0]) {
                            const transcript = event.results[0][0].transcript;
                            emitEvent('voice_command', { text: transcript });
                        }
                    };

                    recognition.onerror = function(event) {
                        window._isListening = false;
                        window._activeRecognition = null;
                        emitEvent('voice_state', { listening: false });

                        if (event.error === 'aborted') return;
                        let msg = 'Lỗi thu âm: ' + event.error;
                        if (event.error === 'not-allowed') {
                            msg = 'Trình duyệt bị chặn quyền Micro. Hãy cấp quyền Micro cho localhost:8080.';
                        } else if (event.error === 'no-speech') {
                            msg = 'Không nghe thấy giọng nói, hãy bấm Nói lệnh và nói lại.';
                        }
                        emitEvent('voice_error', { error: msg });
                    };

                    recognition.onend = function() {
                        window._isListening = false;
                        window._activeRecognition = null;
                        emitEvent('voice_state', { listening: false });
                    };

                    try {
                        recognition.start();
                    } catch (err) {
                        window._isListening = false;
                        window._activeRecognition = null;
                        emitEvent('voice_state', { listening: false });
                        emitEvent('voice_error', { error: 'Không thể bật Micro: ' + err.message });
                    }
                };
            </script>
        """)

        ui.query("body").classes(
            "bg-gradient-to-br from-slate-100 via-emerald-50/50 to-teal-50 min-h-screen p-4 md:p-8 font-sans text-gray-900 m-0"
        )
        card_style = "glass-card w-full rounded-3xl p-6"

        # 1. HEADER BAR
        with ui.row().classes("w-full justify-between items-center mb-6 glass-card p-4 px-8 rounded-full"):
            with ui.row().classes("items-center gap-3"):
                ui.icon("eco", size="md").classes("text-emerald-600")
                with ui.column().classes("gap-0"):
                    ui.label("SMART GREENHOUSE MONITOR").classes(
                        "text-xl md:text-2xl font-extrabold text-gray-900 tracking-tight"
                    )
                    ui.label("CO3037 - INTERNET OF THINGS • SEMESTER 261").classes(
                        "text-xs font-bold text-emerald-700 tracking-wider"
                    )

            with ui.row().classes("items-center gap-3"):
                badge_serial = ui.badge(
                    "SERIAL: --", color="grey").classes("text-xs px-3 py-1.5 font-bold rounded-full")
                badge_coreiot = ui.badge(
                    "COREIOT: --", color="grey").classes("text-xs px-3 py-1.5 font-bold rounded-full")
                ui.button("Đăng xuất", icon="logout", on_click=lambda: ui.navigate.to("/login")).props(
                    "flat text-color=red"
                ).classes("font-bold hover:bg-red-50 rounded-full transition-colors")

        # 2. BỐ CỤC CHÍNH 2 CỘT
        with ui.row().classes("w-full items-stretch gap-6 flex-wrap lg:flex-nowrap"):
            # --- CỘT TRÁI (40%) ---
            with ui.column().classes("w-full lg:w-[40%] gap-6"):
                with ui.card().classes(card_style):
                    ui.label("Giám Sát Kết Nối Hệ Thống").classes(
                        "text-xs font-extrabold text-gray-400 tracking-widest uppercase mb-3"
                    )
                    with ui.row().classes(
                        "w-full items-center justify-start p-5 bg-slate-900 rounded-2xl relative overflow-hidden border border-slate-700 shadow-xl"
                    ):
                        bg_glow = ui.element("div").classes(
                            "absolute -right-10 -top-10 w-40 h-40 bg-red-500/30 blur-[50px] rounded-full transition-colors duration-700"
                        )
                        status_icon = ui.icon("wifi_off", size="3.5rem").classes(
                            "text-red-500 z-10 mr-4")
                        with ui.column().classes("gap-1 z-10"):
                            status_text = ui.label("OFFLINE - CHỜ DỮ LIỆU").classes(
                                "text-lg font-black text-white tracking-wide"
                            )
                            status_subtext = ui.label("Đang chờ gói tin từ Node Center...").classes(
                                "text-red-300 font-medium text-xs"
                            )

                with ui.card().classes(card_style):
                    with ui.row().classes("w-full justify-between items-center mb-3"):
                        ui.label("Đèn Giao Thông Cảnh Báo Nhiệt Độ").classes(
                            "text-xs font-extrabold text-gray-400 tracking-widest uppercase"
                        )
                        lbl_traffic_status = ui.badge(
                            "MÁT MẺ (< 30°C)", color="green").classes("font-bold px-3 py-1")

                    with ui.row().classes("w-full justify-around items-center bg-slate-900 p-4 rounded-2xl"):
                        with ui.column().classes("items-center gap-1"):
                            light_green = ui.element("div").classes(
                                "w-10 h-10 rounded-full bg-green-500 shadow-[0_0_20px_rgba(34,197,94,0.9)] transition-all"
                            )
                            ui.label("Xanh (<30°C)").classes(
                                "text-xs text-slate-300 font-semibold")

                        with ui.column().classes("items-center gap-1"):
                            light_yellow = ui.element("div").classes(
                                "w-10 h-10 rounded-full bg-yellow-900/40 transition-all"
                            )
                            ui.label(
                                "Vàng (30-35°C)").classes("text-xs text-slate-300 font-semibold")

                        with ui.column().classes("items-center gap-1"):
                            light_red = ui.element("div").classes(
                                "w-10 h-10 rounded-full bg-red-900/40 transition-all"
                            )
                            ui.label("Đỏ (>35°C)").classes(
                                "text-xs text-slate-300 font-semibold")

                with ui.card().classes(card_style):
                    with ui.row().classes("w-full justify-between items-center mb-3"):
                        ui.label("Nhật Ký Gateway & CoreIOT").classes(
                            "text-xs font-extrabold text-gray-400 tracking-widest uppercase"
                        )
                        ui.button(
                            icon="delete_sweep",
                            on_click=lambda: (
                                gateway.ui_logs.clear(), sys_log.clear()),
                        ).props("flat dense round color=grey")

                    sys_log = ui.log(max_lines=25).classes(
                        "terminal-crt w-full h-72 bg-slate-950 text-emerald-400 p-4 rounded-2xl font-mono text-xs shadow-inner border border-slate-800 leading-relaxed"
                    )

            # --- CỘT PHẢI (60%) ---
            with ui.column().classes("w-full lg:w-[60%] gap-6"):
                with ui.card().classes(card_style):
                    ui.label("Thông Số Môi Trường Thời Gian Thực").classes(
                        "text-xs font-extrabold text-gray-400 tracking-widest uppercase mb-4"
                    )
                    with ui.grid(columns=4).classes("w-full gap-4"):
                        with ui.column().classes("items-center bg-orange-50/60 p-3 rounded-2xl"):
                            knob_temp = ui.knob(value=0, min=0, max=50, step=0.1, show_value=True, track_color="orange-100").props(
                                "readonly size=85px color=deep-orange thickness=0.25"
                            )
                            ui.label("Air Temp (°C)").classes(
                                "mt-2 font-extrabold text-gray-700 text-xs")

                        with ui.column().classes("items-center bg-amber-50/60 p-3 rounded-2xl"):
                            knob_light = ui.knob(value=0, min=0, max=100, show_value=True, track_color="amber-100").props(
                                "readonly size=85px color=amber-8 thickness=0.25"
                            )
                            ui.label("Light (%)").classes(
                                "mt-2 font-extrabold text-gray-700 text-xs")

                        with ui.column().classes("items-center bg-sky-50/60 p-3 rounded-2xl"):
                            knob_hum = ui.knob(value=0, min=0, max=100, step=0.1, show_value=True, track_color="light-blue-100").props(
                                "readonly size=85px color=light-blue-7 thickness=0.25"
                            )
                            ui.label("Air Humidity (%)").classes(
                                "mt-2 font-extrabold text-gray-700 text-xs")

                        with ui.column().classes("items-center bg-emerald-50/60 p-3 rounded-2xl"):
                            knob_soil = ui.knob(value=0, min=0, max=100, show_value=True, track_color="green-100").props(
                                "readonly size=85px color=green-6 thickness=0.25"
                            )
                            ui.label("Soil Moisture (%)").classes(
                                "mt-2 font-extrabold text-gray-700 text-xs")

                with ui.grid(columns=3).classes("w-full gap-4"):
                    with ui.card().classes("glass-card rounded-2xl p-4 items-center text-center"):
                        with ui.row().classes("items-center gap-1.5 text-green-700 font-bold text-sm"):
                            ui.icon("grass", size="sm")
                            ui.label("Nitrogen (N)")
                        lbl_n = ui.label(
                            "0 mg/kg").classes("text-2xl font-black text-green-600 mt-1")

                    with ui.card().classes("glass-card rounded-2xl p-4 items-center text-center"):
                        with ui.row().classes("items-center gap-1.5 text-amber-700 font-bold text-sm"):
                            ui.icon("spa", size="sm")
                            ui.label("Phosphorus (P)")
                        lbl_p = ui.label(
                            "0 mg/kg").classes("text-2xl font-black text-amber-600 mt-1")

                    with ui.card().classes("glass-card rounded-2xl p-4 items-center text-center"):
                        with ui.row().classes("items-center gap-1.5 text-purple-700 font-bold text-sm"):
                            ui.icon("local_florist", size="sm")
                            ui.label("Potassium (K)")
                        lbl_k = ui.label(
                            "0 mg/kg").classes("text-2xl font-black text-purple-600 mt-1")

                # 3. HÀNG CÔNG TẮC ĐIỀU KHIỂN (TỰ ĐỘNG KHÓA BƠM/QUẠT KHI BẬT AUTO)
                is_syncing_ui = False

                def apply_auto_lock(is_auto: bool):
                    if is_auto:
                        sw_fan.disable()
                        sw_pump.disable()
                        card_fan.classes(
                            add="opacity-45 pointer-events-none select-none")
                        card_pump.classes(
                            add="opacity-45 pointer-events-none select-none")
                        badge_fan_lock.set_text("KHÓA (AUTO)")
                        badge_fan_lock.props("color=negative")
                        badge_pump_lock.set_text("KHÓA (AUTO)")
                        badge_pump_lock.props("color=negative")
                    else:
                        sw_fan.enable()
                        sw_pump.enable()
                        card_fan.classes(
                            remove="opacity-45 pointer-events-none select-none")
                        card_pump.classes(
                            remove="opacity-45 pointer-events-none select-none")
                        badge_fan_lock.set_text("MANUAL")
                        badge_fan_lock.props("color=positive")
                        badge_pump_lock.set_text("MANUAL")
                        badge_pump_lock.props("color=positive")

                def handle_switch_change(device: str, val: bool):
                    if is_syncing_ui:
                        return
                    key_map = {"fan": "fan_state",
                               "pump": "pump_state", "auto": "auto_mode"}
                    if val == bool(gateway.state.get(key_map[device], False)):
                        return
                    if device == "auto":
                        apply_auto_lock(val)
                    gateway.set_from_web(device, val)

                with ui.grid(columns=3).classes("w-full gap-4"):
                    card_fan = ui.card().classes("glass-card rounded-2xl p-4 items-center transition-all")
                    with card_fan:
                        with ui.row().classes("w-full justify-between items-center"):
                            with ui.row().classes("items-center gap-1.5 font-bold text-gray-800"):
                                ui.icon("mode_fan_off", size="sm").classes(
                                    "text-cyan-600")
                                ui.label("Ventilation Fan")
                            badge_fan_lock = ui.badge("MANUAL", color="positive").classes(
                                "text-[10px] font-bold")
                        sw_fan = ui.switch(
                            "OFF / ON",
                            on_change=lambda e: handle_switch_change(
                                "fan", bool(e.value)),
                        ).props("color=green size=lg")

                    card_pump = ui.card().classes(
                        "glass-card rounded-2xl p-4 items-center transition-all")
                    with card_pump:
                        with ui.row().classes("w-full justify-between items-center"):
                            with ui.row().classes("items-center gap-1.5 font-bold text-gray-800"):
                                ui.icon("water_drop", size="sm").classes(
                                    "text-blue-600")
                                ui.label("Water Pump")
                            badge_pump_lock = ui.badge("MANUAL", color="positive").classes(
                                "text-[10px] font-bold")
                        sw_pump = ui.switch(
                            "OFF / ON",
                            on_change=lambda e: handle_switch_change(
                                "pump", bool(e.value)),
                        ).props("color=blue size=lg")

                    with ui.card().classes("glass-card rounded-2xl p-4 items-center"):
                        with ui.row().classes("items-center gap-2 font-bold text-gray-800"):
                            ui.icon("settings_suggest", size="sm").classes(
                                "text-emerald-600")
                            ui.label("Auto Mode")
                        sw_auto = ui.switch(
                            "MANUAL",
                            on_change=lambda e: handle_switch_change(
                                "auto", bool(e.value)),
                        ).props("color=teal size=lg")

                # 3.2. HÀNG NGƯỠNG CẢNH BÁO & TỰ ĐỘNG (THRESHOLD SLIDERS)
                def handle_threshold_slider(key: str, raw_val):
                    if is_syncing_ui:
                        return
                    if key == "temp_threshold":
                        val = round(float(raw_val), 1)
                        disp = int(val) if val.is_integer() else val
                        if float(gateway.state.get("temp_threshold", 35.0)) == float(disp):
                            return
                        lbl_temp_th.set_text(f"{disp} °C")
                        if hasattr(gateway, "set_threshold"):
                            gateway.set_threshold("temp_threshold", disp)
                    else:
                        val = int(round(float(raw_val)))
                        if int(gateway.state.get("soil_threshold", 38)) == val:
                            return
                        lbl_soil_th.set_text(f"{val} %")
                        if hasattr(gateway, "set_threshold"):
                            gateway.set_threshold("soil_threshold", val)

                with ui.grid(columns=2).classes("w-full gap-4"):
                    with ui.card().classes("glass-card rounded-2xl p-4"):
                        with ui.row().classes("w-full justify-between items-center"):
                            with ui.row().classes("items-center gap-1.5 font-bold text-gray-800 text-sm"):
                                ui.icon("thermostat", size="sm").classes(
                                    "text-orange-600")
                                ui.label("Temperature Threshold")
                            ui.badge("0 – 50 °C", color="orange").classes(
                                "text-[10px] font-bold")

                        lbl_temp_th = ui.label(
                            f"{int(gateway.state.get('temp_threshold', 35))} °C"
                        ).classes("text-3xl font-black text-orange-600 self-center my-1")

                        slider_temp_th = ui.slider(
                            min=0,
                            max=50,
                            step=1,
                            value=float(gateway.state.get(
                                "temp_threshold", 35)),
                            on_change=lambda e: handle_threshold_slider(
                                "temp_threshold", e.value),
                        ).props("color=deep-orange label")

                    with ui.card().classes("glass-card rounded-2xl p-4"):
                        with ui.row().classes("w-full justify-between items-center"):
                            with ui.row().classes("items-center gap-1.5 font-bold text-gray-800 text-sm"):
                                ui.icon("opacity", size="sm").classes(
                                    "text-emerald-600")
                                ui.label("Soil Moisture Threshold")
                            ui.badge("0 – 100 %", color="green").classes(
                                "text-[10px] font-bold")

                        lbl_soil_th = ui.label(
                            f"{int(gateway.state.get('soil_threshold', 38))} %"
                        ).classes("text-3xl font-black text-emerald-600 self-center my-1")

                        slider_soil_th = ui.slider(
                            min=0,
                            max=100,
                            step=1,
                            value=int(gateway.state.get("soil_threshold", 38)),
                            on_change=lambda e: handle_threshold_slider(
                                "soil_threshold", e.value),
                        ).props("color=green label")

                # 3.5. KHỐI ĐIỀU KHIỂN BẰNG GIỌNG NÓI TIẾNG VIỆT (WEB SPEECH API + NLU)
                with ui.card().classes("glass-card w-full rounded-2xl p-4"):
                    with ui.row().classes("w-full justify-between items-center mb-2"):
                        with ui.row().classes("items-center gap-2"):
                            ui.icon("record_voice_over", size="sm").classes(
                                "text-emerald-600")
                            ui.label("Điều Khiển Giọng Nói (Tiếng Việt)").classes(
                                "text-xs font-extrabold text-gray-500 tracking-widest uppercase"
                            )
                        badge_voice_status = ui.badge("SẴN SÀNG", color="teal").classes(
                            "text-[10px] font-bold px-2.5 py-0.5"
                        )

                    with ui.row().classes("w-full items-center gap-3 flex-wrap sm:flex-nowrap"):
                        btn_mic = ui.button(
                            "Nói lệnh",
                            icon="mic",
                            on_click=lambda: ui.run_javascript(
                                "window.startVoiceControl()"),
                        ).props("color=positive unelevated").classes(
                            "font-bold rounded-xl px-4 py-2 shrink-0 shadow-sm"
                        )

                        txt_voice_manual = ui.input(
                            placeholder='Ví dụ: "Đặt ngưỡng nhiệt độ 32 độ", "Nhiệt độ bao nhiêu"...'
                        ).props("outlined dense rounded").classes("w-full bg-white/80")

                        ui.button(
                            icon="send",
                            on_click=lambda: process_voice_input(
                                txt_voice_manual.value, clear_input=True),
                        ).props("flat round color=positive").tooltip("Gửi lệnh văn bản")

                    with ui.row().classes("w-full justify-between items-center mt-2 px-1 text-xs"):
                        lbl_voice_heard = ui.label("Chưa có lệnh thoại nào.").classes(
                            "text-gray-500 italic"
                        )
                        lbl_voice_reply = ui.label("").classes(
                            "font-bold text-emerald-700"
                        )

                def process_voice_input(raw_text: str, clear_input: bool = False):
                    nonlocal is_syncing_ui
                    text = (raw_text or "").strip()
                    if not text:
                        return
                    if clear_input:
                        txt_voice_manual.value = ""

                    lbl_voice_heard.set_text(f'Bạn nói: "{text}"')
                    res = parse_voice_command(text, state=gateway.state)
                    action = res.get("action")

                    if res["ok"] and action == "control":
                        device = res["device"]
                        val = bool(res["value"])
                        is_syncing_ui = True
                        if device == "auto":
                            sw_auto.value = val
                            apply_auto_lock(val)
                        elif device == "fan":
                            sw_fan.value = val
                        elif device == "pump":
                            sw_pump.value = val
                        is_syncing_ui = False

                        gateway.set_from_web(device, val)
                        gateway.push_log(
                            f'[Voice -> Web] "{text}" => {res["reply"]}')
                        lbl_voice_reply.classes(
                            replace="font-bold text-emerald-700"
                        ).set_text(res["reply"])

                    elif res["ok"] and action == "set_threshold":
                        key = res["device"]
                        val = res["value"]
                        is_syncing_ui = True
                        if key == "temp_threshold":
                            slider_temp_th.value = float(val)
                            lbl_temp_th.set_text(f"{val} °C")
                        elif key == "soil_threshold":
                            slider_soil_th.value = int(val)
                            lbl_soil_th.set_text(f"{val} %")
                        is_syncing_ui = False

                        if hasattr(gateway, "set_threshold"):
                            gateway.set_threshold(key, val)
                        else:
                            gateway.state[key] = val
                        gateway.push_log(
                            f'[Voice -> Threshold] "{text}" => {res["reply"]}')
                        lbl_voice_reply.classes(
                            replace="font-bold text-emerald-700"
                        ).set_text(res["reply"])

                    elif res["ok"] and action == "query_sensor":
                        gateway.push_log(
                            f'[Voice Query] "{text}" => {res["reply"]}')
                        is_danger = "nguy hiểm" in res["reply"].lower(
                        ) or "cảnh báo" in res["reply"].lower()
                        lbl_voice_reply.classes(
                            replace="font-bold text-red-600" if is_danger else "font-bold text-emerald-700"
                        ).set_text(res["reply"])

                    else:
                        gateway.push_log(f'[Voice] "{text}" => {res["reply"]}')
                        lbl_voice_reply.classes(
                            replace="font-bold text-amber-600"
                        ).set_text(res["reply"])

                    ui.run_javascript(
                        f"window.speakVietnamese({json.dumps(res['reply'])})")

                txt_voice_manual.on(
                    "keydown.enter",
                    lambda: process_voice_input(
                        txt_voice_manual.value, clear_input=True),
                )

                def on_voice_state(e):
                    listening = bool((e.args or {}).get("listening", False))
                    if listening:
                        btn_mic.props(remove="color=positive icon=mic",
                                      add="color=negative icon=graphic_eq")
                        btn_mic.set_text("Đang nghe...")
                        badge_voice_status.set_text("ĐANG THU ÂM")
                        badge_voice_status.props("color=negative")
                    else:
                        btn_mic.props(
                            remove="color=negative icon=graphic_eq", add="color=positive icon=mic")
                        btn_mic.set_text("Nói lệnh")
                        badge_voice_status.set_text("SẴN SÀNG")
                        badge_voice_status.props("color=teal")

                def on_voice_command(e):
                    transcript = (e.args or {}).get("text", "")
                    process_voice_input(transcript, clear_input=False)

                def on_voice_error(e):
                    err_msg = (e.args or {}).get(
                        "error", "Không nhận diện được giọng nói.")
                    lbl_voice_reply.classes(
                        replace="font-bold text-red-600"
                    ).set_text(err_msg)
                    gateway.push_log(f"[Voice Error] {err_msg}")

                ui.on("voice_state", on_voice_state)
                ui.on("voice_command", on_voice_command)
                ui.on("voice_error", on_voice_error)

                # 4. BIỂU ĐỒ THỜI GIAN THỰC
                with ui.grid(columns=2).classes("w-full gap-4"):
                    with ui.card().classes("glass-card rounded-3xl p-4"):
                        ui.label("Temperature Chart (°C)").classes(
                            "text-sm font-extrabold text-gray-700 mb-1")
                        temp_chart = ui.echart({
                            "tooltip": {"trigger": "axis"},
                            "grid": {"left": "12%", "right": "6%", "top": "15%", "bottom": "18%"},
                            "xAxis": {"type": "category", "data": []},
                            "yAxis": {"type": "value", "min": 0, "max": 50},
                            "series": [{
                                "name": "Air Temp",
                                "type": "line",
                                "smooth": True,
                                "data": [],
                                "itemStyle": {"color": "#f97316"},
                                "areaStyle": {"color": "rgba(249, 115, 22, 0.15)"},
                            }],
                        }).classes("w-full h-48")

                    with ui.card().classes("glass-card rounded-3xl p-4"):
                        ui.label("Humidity & Soil Chart (%)").classes(
                            "text-sm font-extrabold text-gray-700 mb-1")
                        hum_chart = ui.echart({
                            "tooltip": {"trigger": "axis"},
                            "legend": {"data": ["Air Humidity", "Soil Moisture"], "top": 0, "textStyle": {"fontSize": 10}},
                            "grid": {"left": "12%", "right": "6%", "top": "22%", "bottom": "18%"},
                            "xAxis": {"type": "category", "data": []},
                            "yAxis": {"type": "value", "min": 0, "max": 100},
                            "series": [
                                {
                                    "name": "Air Humidity",
                                    "type": "line",
                                    "smooth": True,
                                    "data": [],
                                    "itemStyle": {"color": "#0284c7"},
                                },
                                {
                                    "name": "Soil Moisture",
                                    "type": "line",
                                    "smooth": True,
                                    "data": [],
                                    "itemStyle": {"color": "#16a34a"},
                                },
                            ],
                        }).classes("w-full h-48")

        last_rendered_log = ""

        def refresh_dashboard():
            nonlocal is_syncing_ui, last_rendered_log
            st = gateway.state

            badge_serial.set_text(
                "SERIAL: OK" if st["serial_ok"] else "SERIAL: OFF")
            badge_serial.props(
                f"color={'positive' if st['serial_ok'] else 'negative'}")

            badge_coreiot.set_text(
                "COREIOT: ONLINE" if st["mqtt_ok"] else "COREIOT: OFFLINE")
            badge_coreiot.props(
                f"color={'positive' if st['mqtt_ok'] else 'negative'}")

            is_alive = st["serial_ok"] and (
                time.time() - gateway.last_packet_time < 10)
            if is_alive:
                status_icon.name = "settings_input_antenna"
                status_icon.classes(
                    replace="text-emerald-400 animate-heartbeat", remove="text-red-500")
                bg_glow.classes(replace="bg-emerald-500/30",
                                remove="bg-red-500/30")
                status_text.set_text("ONLINE - ĐANG GIÁM SÁT")
                status_subtext.classes(replace="text-emerald-300", remove="text-red-300").set_text(
                    f"Đã nhận gói #{st['packet_id']} từ Node Sensor"
                )
            else:
                status_icon.name = "wifi_off"
                status_icon.classes(replace="text-red-500",
                                    remove="text-emerald-400 animate-heartbeat")
                bg_glow.classes(replace="bg-red-500/30",
                                remove="bg-emerald-500/30")
                status_text.set_text("OFFLINE - CHỜ DỮ LIỆU")
                status_subtext.classes(replace="text-red-300", remove="text-emerald-300").set_text(
                    "Kiểm tra nguồn Node Sensor hoặc cổng Serial"
                )

            temp = st["temp"]
            temp_th = float(st.get("temp_threshold", 35.0))
            if temp > temp_th:
                lbl_traffic_status.set_text(f"QUÁ NÓNG (> {temp_th:g}°C)")
                lbl_traffic_status.props("color=negative")
                light_green.classes(
                    replace="bg-green-900/40", remove="bg-green-500 shadow-[0_0_20px_rgba(34,197,94,0.9)]")
                light_yellow.classes(
                    replace="bg-yellow-900/40", remove="bg-yellow-400 shadow-[0_0_20px_rgba(250,204,21,0.9)]")
                light_red.classes(
                    replace="bg-red-500 shadow-[0_0_20px_rgba(239,68,68,0.9)]", remove="bg-red-900/40")
            elif temp >= temp_th - 5.0:
                lbl_traffic_status.set_text(
                    f"CẢNH BÁO ẤM ({temp_th - 5:g}–{temp_th:g}°C)")
                lbl_traffic_status.props("color=warning")
                light_green.classes(
                    replace="bg-green-900/40", remove="bg-green-500 shadow-[0_0_20px_rgba(34,197,94,0.9)]")
                light_yellow.classes(
                    replace="bg-yellow-400 shadow-[0_0_20px_rgba(250,204,21,0.9)]", remove="bg-yellow-900/40")
                light_red.classes(
                    replace="bg-red-900/40", remove="bg-red-500 shadow-[0_0_20px_rgba(239,68,68,0.9)]")
            else:
                lbl_traffic_status.set_text(f"MÁT MẺ (< {temp_th - 5:g}°C)")
                lbl_traffic_status.props("color=positive")
                light_green.classes(
                    replace="bg-green-500 shadow-[0_0_20px_rgba(34,197,94,0.9)]", remove="bg-green-900/40")
                light_yellow.classes(
                    replace="bg-yellow-900/40", remove="bg-yellow-400 shadow-[0_0_20px_rgba(250,204,21,0.9)]")
                light_red.classes(
                    replace="bg-red-900/40", remove="bg-red-500 shadow-[0_0_20px_rgba(239,68,68,0.9)]")

            knob_temp.value = round(st["temp"], 1)
            knob_light.value = st["light"]
            knob_hum.value = round(st["hum_air"], 1)
            knob_soil.value = st["hum_soil"]

            lbl_n.set_text(f"{st['nitrogen']} mg/kg")
            lbl_p.set_text(f"{st['phosphorus']} mg/kg")
            lbl_k.set_text(f"{st['potassium']} mg/kg")

            is_syncing_ui = True
            is_auto = bool(st["auto_mode"])

            if sw_auto.value != is_auto:
                sw_auto.value = is_auto
            sw_auto.text = "AUTO (Tự động)" if is_auto else "MANUAL (Thủ công)"

            if sw_fan.value != bool(st["fan_state"]):
                sw_fan.value = bool(st["fan_state"])
            if sw_pump.value != bool(st["pump_state"]):
                sw_pump.value = bool(st["pump_state"])

            # Đồng bộ 2 thẻ ngưỡng lên giao diện Web
            cur_temp_th = round(float(st.get("temp_threshold", 35.0)), 1)
            disp_temp_th = int(
                cur_temp_th) if cur_temp_th.is_integer() else cur_temp_th
            lbl_temp_th.set_text(f"{disp_temp_th} °C")
            if slider_temp_th.value != disp_temp_th:
                slider_temp_th.value = disp_temp_th

            cur_soil_th = int(st.get("soil_threshold", 38))
            lbl_soil_th.set_text(f"{cur_soil_th} %")
            if slider_soil_th.value != cur_soil_th:
                slider_soil_th.value = cur_soil_th

            apply_auto_lock(is_auto)
            is_syncing_ui = False

            if gateway.history:
                times = [p["time"] for p in gateway.history]
                temp_chart.options["xAxis"]["data"] = times
                temp_chart.options["series"][0]["data"] = [
                    p["temp"] for p in gateway.history]
                temp_chart.update()

                hum_chart.options["xAxis"]["data"] = times
                hum_chart.options["series"][0]["data"] = [
                    p["hum_air"] for p in gateway.history]
                hum_chart.options["series"][1]["data"] = [
                    p["hum_soil"] for p in gateway.history]
                hum_chart.update()

            if gateway.ui_logs:
                newest = gateway.ui_logs[-1]
                if newest != last_rendered_log:
                    sys_log.clear()
                    for line in gateway.ui_logs:
                        sys_log.push(line)
                    last_rendered_log = newest

        ui.timer(0.5, refresh_dashboard)

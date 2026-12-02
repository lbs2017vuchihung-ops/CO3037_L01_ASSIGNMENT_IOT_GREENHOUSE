from nicegui import ui


@ui.page("/")
def landing_page():
    ui.page_title("Smart Greenhouse OS | Hệ thống Nhà kính IoT")

    ui.add_head_html("""
        <style>
            @keyframes float {
                0% { transform: translateY(0px); }
                50% { transform: translateY(-16px); }
                100% { transform: translateY(0px); }
            }
            .animate-float { animation: float 4s ease-in-out infinite; }
        </style>
    """)

    ui.query("body").classes(
        "bg-white text-gray-900 font-sans scroll-smooth m-0 p-0")
    ui.query(".q-page").style("padding: 0 !important; min-height: 100vh;")

    # 1. NAVBAR
    with ui.row().classes(
        "w-full justify-between items-center px-6 py-4 bg-slate-950/85 backdrop-blur-md fixed top-0 z-50 border-b border-slate-800"
    ):
        with ui.row().classes("items-center gap-2 cursor-pointer"):
            ui.icon("eco", size="md").classes("text-emerald-400")
            ui.label("Smart Greenhouse OS").classes(
                "text-2xl font-bold tracking-tight text-white")

        with ui.row().classes("hidden md:flex gap-8 text-sm font-medium text-gray-300"):
            ui.link("Tổng quan", "#").classes(
                "hover:text-emerald-400 no-underline transition")
            ui.link(
                "Kiến trúc", "#about-us").classes("hover:text-emerald-400 no-underline transition")
            ui.link("Quy trình vận hành", "#how-it-works").classes(
                "hover:text-emerald-400 no-underline transition")

        with ui.row().classes("items-center gap-4"):
            ui.button("Đăng nhập", on_click=lambda: ui.navigate.to("/login")).props("flat").classes(
                "text-white font-bold hover:text-emerald-400"
            )
            ui.button("Đăng ký", on_click=lambda: ui.navigate.to("/register")).classes(
                "bg-emerald-500 hover:bg-emerald-400 text-slate-950 font-extrabold rounded-full px-6 py-2 transition shadow-lg shadow-emerald-500/30"
            )

    # 2. HERO SECTION
    bg_image_url = "https://images.unsplash.com/photo-1585320806297-9794b3e4eeae?q=80&w=2000&auto=format&fit=crop"

    with ui.element("div").classes("relative w-full min-h-screen flex items-center pt-24 pb-28 m-0").style(
        f'background-image: url("{bg_image_url}"); background-size: cover; background-position: center;'
    ):
        ui.element("div").classes("absolute inset-0 bg-slate-950/80 z-0")

        with ui.row().classes(
            "w-full max-w-7xl mx-auto px-6 items-center justify-between gap-12 flex-wrap lg:flex-nowrap z-10"
        ):
            with ui.column().classes("max-w-2xl flex-1"):
                with ui.row().classes(
                    "items-center gap-2 border border-emerald-500/30 bg-emerald-500/10 backdrop-blur-sm rounded-full px-4 py-1.5 mb-6"
                ):
                    ui.icon("circle", size="10px").classes("text-emerald-400")
                    ui.label("CO3037 • Internet of Things • Semester 261").classes(
                        "text-emerald-300 text-xs font-bold tracking-wide"
                    )

                ui.html("""
                    <h1 style="font-size: 4rem; font-weight: 800; line-height: 1.1; letter-spacing: -0.02em; margin-bottom: 24px; color: #ffffff;">
                        Giám sát & điều khiển <br>
                        <span style="color: #10b981;">Smart Greenhouse</span>
                    </h1>
                """)

                ui.label(
                    "Hệ thống nhà kính thông minh đa nút sử dụng ESP32-S3 (Yolo:UNO), giao thức truyền không dây ESP-NOW, "
                    "PC Gateway đồng bộ thời gian thực với nền tảng CoreIOT."
                ).classes("text-gray-300 text-lg mb-10 leading-relaxed font-medium max-w-xl")

                with ui.row().classes("gap-4 items-center flex-wrap"):
                    ui.button("VÀO BẢNG ĐIỀU KHIỂN", on_click=lambda: ui.navigate.to("/login")).classes(
                        "bg-emerald-500 hover:bg-emerald-400 text-slate-950 rounded-full px-8 py-3.5 font-extrabold shadow-lg shadow-emerald-500/40 transition-all tracking-wide"
                    )
                    ui.button(
                        "Xem quy trình hoạt động",
                        on_click=lambda: ui.run_javascript(
                            'document.getElementById("how-it-works").scrollIntoView({behavior: "smooth"})'
                        ),
                    ).props("flat").classes(
                        "border-2 border-gray-400 hover:bg-white/10 text-white rounded-full px-8 py-3.5 font-bold transition-all"
                    )

            with ui.column().classes("flex-1 w-full flex justify-center lg:justify-end mt-10 lg:mt-0 relative"):
                ui.element("div").classes(
                    "absolute inset-0 bg-emerald-500/25 blur-[90px] rounded-full scale-105 z-0"
                )
                with ui.card().classes(
                    "animate-float w-full max-w-[460px] z-10 rounded-3xl bg-slate-900/90 border border-emerald-500/30 p-8 text-white shadow-2xl"
                ):
                    ui.label("THÔNG SỐ HỆ THỐNG").classes(
                        "text-xs font-bold text-emerald-400 tracking-widest uppercase mb-4"
                    )
                    for icon_name, title, sub in [
                        ("sensors", "Node Sensor (ESP32-S3)",
                         "DHT20, BH1750, Độ ẩm đất, NPK RS485"),
                        ("wifi_tethering", "Mạng nội bộ ESP-NOW",
                         "Truyền dữ liệu & lệnh 2 chiều độ trễ thấp"),
                        ("hub", "PC Gateway & CoreIOT",
                         "Đồng bộ Web Dashboard & Cloud Telemetry"),
                        ("water_drop", "Cơ cấu chấp hành",
                         "Máy bơm, Quạt thông gió & Đèn cảnh báo nhiệt"),
                    ]:
                        with ui.row().classes("items-center gap-4 py-3 border-b border-slate-800 last:border-0"):
                            ui.icon(icon_name, size="1.8rem").classes(
                                "text-emerald-400")
                            with ui.column().classes("gap-0"):
                                ui.label(title).classes(
                                    "font-bold text-base text-white")
                                ui.label(sub).classes("text-xs text-slate-400")

    # 3. KIẾN TRÚC HỆ THỐNG
    with ui.element("div").classes("w-full bg-slate-50 py-20").props('id="about-us"'):
        with ui.column().classes("w-full max-w-6xl mx-auto px-6 items-center text-center gap-4"):
            ui.label("KIẾN TRÚC ĐA TẦNG").classes(
                "text-emerald-600 font-bold tracking-widest text-sm uppercase")
            ui.label("Kết nối liền mạch từ Cảm biến đến Cloud").classes(
                "text-4xl font-extrabold text-gray-900")
            ui.label(
                "Thiết kế tách biệt Node đo đạc tại vườn và Node trung tâm giúp hệ thống hoạt động bền bỉ, "
                "đồng thời đảm bảo thao tác điều khiển trên Web và CoreIOT luôn đồng nhất."
            ).classes("text-gray-600 text-lg max-w-3xl leading-relaxed")

    # 4. QUY TRÌNH 4 BƯỚC TƯƠNG TÁC
    steps_data = [
        {
            "id": 1,
            "icon": "sensors",
            "title": "Thu Thập Cảm Biến",
            "step": "01 / 04",
            "desc": "Node Sensor đọc nhiệt độ, độ ẩm không khí (DHT20), ánh sáng (BH1750), độ ẩm đất và 3 chỉ số dinh dưỡng NPK qua chuẩn RS485.",
        },
        {
            "id": 2,
            "icon": "wifi_tethering",
            "title": "Truyền Không Dây ESP-NOW",
            "step": "02 / 04",
            "desc": "Gói tin telemetry được đóng gói nhị phân và gửi trực tiếp sang Node Center mỗi 2 giây qua giao thức ESP-NOW đã đồng bộ kênh Wi-Fi.",
        },
        {
            "id": 3,
            "icon": "cloud_sync",
            "title": "Cầu Nối Gateway & CoreIOT",
            "step": "03 / 04",
            "desc": "PC Gateway nhận chuỗi JSON qua USB Serial, hiển thị lên Web Dashboard và đẩy đồng thời lên CoreIOT qua giao thức MQTT.",
        },
        {
            "id": 4,
            "icon": "tune",
            "title": "Điều Khiển & Cảnh Báo",
            "step": "04 / 04",
            "desc": "Bật/tắt Máy bơm, Quạt thông gió hoặc chế độ Tự động từ Web/CoreIOT; Đèn giao thông tự đổi màu Xanh - Vàng - Đỏ theo nhiệt độ.",
        },
    ]
    active_step = steps_data[0]

    with ui.element("div").classes("w-full bg-white py-20").props('id="how-it-works"'):
        with ui.column().classes("w-full max-w-6xl mx-auto px-6 mb-12 items-center text-center gap-2"):
            ui.label("QUY TRÌNH HỆ THỐNG").classes(
                "text-emerald-600 font-bold tracking-widest text-sm uppercase")
            ui.label("Cách Smart Greenhouse Vận Hành").classes(
                "text-4xl font-extrabold text-gray-900")

        @ui.refreshable
        def render_interactive_steps():
            with ui.row().classes("w-full max-w-6xl mx-auto px-6 gap-8 flex-wrap lg:flex-nowrap items-stretch"):
                with ui.column().classes("w-full lg:w-[38%] gap-4"):
                    for step in steps_data:
                        is_active = step["id"] == active_step["id"]
                        bg_style = (
                            "bg-slate-900 text-white shadow-xl scale-[1.02]"
                            if is_active
                            else "bg-slate-50 text-gray-600 hover:bg-emerald-50"
                        )
                        icon_style = "text-emerald-400" if is_active else "text-gray-400"

                        with ui.row().classes(
                            f"relative w-full items-center p-5 rounded-2xl cursor-pointer transition-all duration-300 {bg_style}"
                        ).on("click", lambda s=step: change_step(s)):
                            ui.icon(step["icon"], size="sm").classes(
                                f"mr-3 {icon_style}")
                            ui.label(step["title"]).classes(
                                "font-bold text-base md:text-lg")
                            if is_active:
                                ui.element("div").classes(
                                    "absolute right-4 top-1/2 -translate-y-1/2 w-1.5 h-6 bg-emerald-400 rounded-full"
                                )

                with ui.column().classes("w-full lg:w-[62%]"):
                    with ui.card().classes(
                        "w-full h-full rounded-3xl shadow-xl border border-gray-100 p-8 md:p-10 bg-white flex flex-col justify-center"
                    ):
                        with ui.row().classes("items-center gap-4 mb-6"):
                            with ui.element("div").classes("p-3 rounded-2xl bg-emerald-50 text-emerald-600"):
                                ui.icon(active_step["icon"], size="md")
                            with ui.column().classes("gap-0"):
                                ui.label(active_step["step"]).classes(
                                    "text-xs font-bold text-gray-400 font-mono tracking-widest"
                                )
                                ui.label(active_step["title"]).classes(
                                    "text-2xl md:text-3xl font-extrabold text-gray-900 tracking-tight"
                                )
                        ui.label(active_step["desc"]).classes(
                            "text-gray-600 text-lg leading-relaxed")

        def change_step(new_step):
            nonlocal active_step
            active_step = new_step
            render_interactive_steps.refresh()

        render_interactive_steps()

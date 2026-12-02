from nicegui import ui
from services import database

try:
    database.init_db()
except Exception as e:
    print(f"Lỗi khởi tạo Database: {e}")


@ui.page("/login")
def login_page():
    ui.query("body").classes(
        "bg-gradient-to-br from-emerald-50 to-teal-100 min-h-screen flex items-center justify-center font-sans m-0"
    )

    def try_login():
        user = username_input.value.strip() if username_input.value else ""
        pwd = password_input.value if password_input.value else ""

        if not user or not pwd:
            ui.notify("Vui lòng nhập đầy đủ thông tin!",
                      type="warning", position="top")
            return

        if database.verify_login(user, pwd):
            database.log_user_login(user)
            ui.notify("Đăng nhập thành công!", type="positive", position="top")
            ui.navigate.to("/dashboard")
        else:
            ui.notify("Sai tên đăng nhập hoặc mật khẩu!",
                      type="negative", position="top")

    with ui.card().classes(
        "mt-6 w-full max-w-md p-10 flex flex-col items-center shadow-2xl rounded-3xl bg-white/95 backdrop-blur-sm mx-4 border border-emerald-100"
    ):
        ui.icon("eco", size="4rem").classes("text-emerald-600 mb-2")
        ui.label("Smart Greenhouse OS").classes(
            "text-3xl font-extrabold text-gray-900 tracking-tight mb-1")
        ui.label("Mặc định: admin / 123456").classes("text-xs text-gray-400 mb-6")

        with ui.column().classes("w-full gap-4"):
            username_input = ui.input("Tên đăng nhập").classes(
                "w-full text-lg").props("outlined")
            password_input = (
                ui.input("Mật khẩu", password=True,
                         password_toggle_button=True)
                .classes("w-full text-lg")
                .props("outlined")
                .on("keydown.enter", try_login)
            )

        ui.space().classes("h-2")
        ui.button("ĐĂNG NHẬP", on_click=try_login).classes(
            "w-full py-3.5 rounded-xl text-base font-bold shadow-md hover:scale-[1.02] transition-transform duration-200 bg-emerald-600 text-white"
        )

        ui.link("Chưa có tài khoản? Đăng ký ngay →", "/register").classes(
            "mt-5 text-sm text-emerald-700 font-semibold hover:underline"
        )
        ui.link("← Quay lại trang chủ", "/").classes(
            "mt-2 text-sm text-gray-500 font-medium hover:text-emerald-600 transition"
        )


@ui.page("/register")
def register_page():
    ui.query("body").classes(
        "bg-gradient-to-br from-emerald-50 to-teal-100 min-h-screen flex items-center justify-center font-sans m-0"
    )

    def try_register():
        user = reg_username_input.value.strip() if reg_username_input.value else ""
        pwd = reg_password_input.value if reg_password_input.value else ""
        confirm_pwd = reg_confirm_password_input.value

        if not user or not pwd or not confirm_pwd:
            ui.notify("Vui lòng nhập đầy đủ thông tin!",
                      type="warning", position="top")
            return

        if pwd != confirm_pwd:
            ui.notify("Mật khẩu xác nhận không khớp!",
                      type="negative", position="top")
            return

        if database.add_user(user, pwd):
            ui.notify("Đăng ký thành công! Đang chuyển đến Đăng nhập...",
                      type="positive", position="top")
            ui.navigate.to("/login")
        else:
            ui.notify("Tên tài khoản đã tồn tại!",
                      type="negative", position="top")

    with ui.card().classes(
        "mt-10 w-full max-w-md p-10 flex flex-col items-center shadow-2xl rounded-3xl bg-white/95 backdrop-blur-sm mx-4 border border-emerald-100"
    ):
        ui.icon("person_add", size="4rem").classes("text-emerald-600 mb-2")
        ui.label("Đăng Ký Tài Khoản").classes(
            "text-3xl font-extrabold text-gray-900 tracking-tight mb-6")

        with ui.column().classes("w-full gap-4"):
            reg_username_input = ui.input("Tên đăng nhập").classes(
                "w-full text-lg").props("outlined")
            reg_password_input = (
                ui.input("Mật khẩu", password=True, password_toggle_button=True).classes(
                    "w-full text-lg").props("outlined")
            )
            reg_confirm_password_input = (
                ui.input("Xác nhận lại Mật khẩu", password=True,
                         password_toggle_button=True)
                .classes("w-full text-lg")
                .props("outlined")
            )

        ui.space().classes("h-2")
        ui.button("ĐĂNG KÝ NGAY", on_click=try_register).classes(
            "w-full py-3.5 rounded-xl text-base font-bold shadow-md hover:scale-[1.02] transition-transform duration-200 bg-emerald-600 text-white"
        )

        ui.link("← Đã có tài khoản? Quay lại Đăng nhập", "/login").classes(
            "mt-6 text-sm text-gray-500 font-medium hover:text-emerald-600 transition"
        )

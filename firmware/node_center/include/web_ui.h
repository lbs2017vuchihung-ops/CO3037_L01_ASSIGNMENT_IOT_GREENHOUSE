#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>
#include "espnow.h"

bool web_ui_init(); //khởi tạo mutex và queue

//cập nhật dữ liệu sensor
void web_ui_update_telemetry(const struct_telemetry &data, uint32_t rx_count);

//lấy lệnh điều khiển 
bool web_ui_get_command(bool &has_pump, bool &pump_state, bool &has_fan, bool &fan_state);

//chạy webserver 
void main_server_task(void *pvParameters);


#endif
// console.h — Giao tiếp Serial song song qua USB CDC và UART0.

#pragma once

#include <stdint.h>

namespace slot {

// Khởi tạo cổng USB CDC và UART0 theo tốc độ baud
void consoleBegin(uint32_t uart_baud);

// In chuỗi ra cả hai cổng Serial
void consolePrint(const char* text);

// In chuỗi kèm xuống dòng ra cả hai cổng Serial
void consolePrintln(const char* text = "");

// In chuỗi định dạng kiểu printf ra cả hai cổng Serial
void consolePrintf(const char* format, ...) __attribute__((format(printf, 1, 2)));

// Đọc một ký tự từ cổng có dữ liệu, trả về -1 nếu rỗng
int consoleRead();

}  // namespace slot

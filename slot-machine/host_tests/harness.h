// harness.h — Khung kiểm thử đơn vị chạy trên máy tính.

#pragma once

#include <cstdio>

namespace testhost {

// Lưu tổng số phép kiểm tra và số lỗi
struct Results {
  int checks = 0;
  int failures = 0;
};

// Lấy tên tệp ngắn gọn từ đường dẫn đầy đủ
inline const char* baseName(const char* file) {
  const char* result = file;
  for (const char* p = file; *p != '\0'; ++p) {
    if (*p == '/' || *p == '\\') {
      result = p + 1;
    }
  }
  return result;
}

// Ghi nhận kết quả một biểu thức kiểm tra
inline void check(Results& r, bool ok, const char* expression, const char* file, int line) {
  ++r.checks;
  if (!ok) {
    ++r.failures;
    std::printf("  FAIL %s:%d: %s\n", baseName(file), line, expression);
  }
}

void runDisplayTests(Results& r);
void runInputTests(Results& r);
void runRngTests(Results& r);
void runFsmTests(Results& r);

}  // namespace testhost

#define CHECK(expression) ::testhost::check(r, (expression), #expression, __FILE__, __LINE__)

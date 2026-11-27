#include "../include/giaodien/GiaoDienConsole.h"
#include "../include/luutru/GhiFileAnToan.h"
#include <Windows.h>
#include <iostream>

using namespace std;

int main() {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);

  KhoaTienTrinh khoaApp;
  if (!khoaApp.daKhoaThanhCong()) {
    TienIchConsole::hienThiLoi("Hệ thống Quản lý Rạp Chiếu Phim đang chạy ở một cửa sổ khác!");
    TienIchConsole::hienThiLoi("Vui lòng đóng cửa sổ kia trước khi mở phiên mới để bảo vệ dữ liệu.");
    TienIchConsole::choPhimBatKy();
    return 1;
  }

  GiaoDienConsole app;
  app.chay();

  return 0;
}

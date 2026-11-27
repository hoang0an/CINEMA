#ifndef GHIFILEANTOAN_H
#define GHIFILEANTOAN_H

#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <string>

inline std::filesystem::path duongDanTuUtf8(const std::string &path) {
  if (path.empty()) return std::filesystem::path();
  int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(),
                                static_cast<int>(path.size()), nullptr, 0);
  if (len <= 0) return std::filesystem::path(path);
  std::wstring wstr(static_cast<size_t>(len), L'\0');
  if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(),
                          static_cast<int>(path.size()), &wstr[0], len) <= 0) {
    return std::filesystem::path(path);
  }
  return std::filesystem::path(wstr);
}

inline bool thayTheFileAnToan(const std::filesystem::path &tam,
                              const std::filesystem::path &dich) {
  return MoveFileExW(tam.c_str(), dich.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

// Chỉ thay file đích sau khi đã ghi và đóng thành công file tạm.
// Ứng dụng chỉ hỗ trợ một tiến trình ghi dữ liệu tại một thời điểm.
template <typename Ghi> bool ghiFileAnToan(const std::string &path, Ghi ghi,
                                          bool dayXuongDia = false) {
  const std::filesystem::path dich = duongDanTuUtf8(path);
  const std::filesystem::path tam = duongDanTuUtf8(path + ".writing");
  std::ofstream file(tam, std::ios::binary | std::ios::trunc);
  if (!file) return false;
  ghi(file);
  file.close();
  bool daGhi = !file.fail();
  if (daGhi && dayXuongDia) {
    HANDLE h = CreateFileW(tam.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    daGhi = h != INVALID_HANDLE_VALUE;
    if (daGhi) {
      daGhi = FlushFileBuffers(h) != 0;
      CloseHandle(h);
    }
  }
  if (daGhi && thayTheFileAnToan(tam, dich)) return true;
  std::error_code ec;
  std::filesystem::remove(tam, ec);
  return false;
}

// Khóa tiến trình duy nhất bằng Win32 Named Mutex (RAII) tránh 2 cửa sổ ghi đè phẳng cùng lúc.
class KhoaTienTrinh {
private:
  HANDLE hMutex = nullptr;
  bool soHuu = false;

public:
  explicit KhoaTienTrinh(const wchar_t *tenKhoa = L"Local\\RapChieuPhim_PBL2_SingleInstance") {
    SetLastError(ERROR_SUCCESS);
    hMutex = CreateMutexW(nullptr, FALSE, tenKhoa);
    if (hMutex != nullptr) {
      soHuu = (GetLastError() != ERROR_ALREADY_EXISTS);
      if (!soHuu) {
        CloseHandle(hMutex);
        hMutex = nullptr;
      }
    }
  }
  KhoaTienTrinh(const KhoaTienTrinh &) = delete;
  KhoaTienTrinh &operator=(const KhoaTienTrinh &) = delete;
  ~KhoaTienTrinh() {
    if (hMutex != nullptr) CloseHandle(hMutex);
  }
  bool daKhoaThanhCong() const { return soHuu; }
};
#endif

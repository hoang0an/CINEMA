#ifndef NHATKYGIAODICH_H
#define NHATKYGIAODICH_H

#include "GhiFileAnToan.h"
#include <cstdint>
#include <optional>

namespace NhatKyGiaoDich {
namespace fs = std::filesystem;

inline bool dongBo(const fs::path &path) {
  HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return false;
  bool ok = FlushFileBuffers(file) != 0;
  CloseHandle(file);
  return ok;
}

// FNV-1a nhận diện bản sao bị thiếu, cắt ngắn hoặc thuộc giao dịch khác.
inline std::optional<std::string> dauVanTay(const fs::path &path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return std::nullopt;
  uint64_t hash = 14695981039346656037ULL;
  char buf[8192];
  do {
    in.read(buf, sizeof(buf));
    for (std::streamsize i = 0; i < in.gcount(); ++i) {
      hash ^= static_cast<unsigned char>(buf[i]);
      hash *= 1099511628211ULL;
    }
  } while (in);
  if (in.bad() || !in.eof()) return std::nullopt;
  return std::to_string(hash);
}

inline std::optional<std::string> saoLuu(const std::string &path) {
  std::error_code ec;
  const auto src = duongDanTuUtf8(path);
  if (!fs::exists(src, ec)) {
    if (ec) return std::nullopt;
    return "-";
  }
  const auto bak = duongDanTuUtf8(path + ".bak");
  const auto tmp = duongDanTuUtf8(path + ".bak.writing");
  fs::copy_file(src, tmp, fs::copy_options::overwrite_existing, ec);
  if (ec || !dongBo(tmp) || !thayTheFileAnToan(tmp, bak)) return std::nullopt;
  return dauVanTay(bak);
}

inline bool banSaoHopLe(const std::string &path, const std::string &dau) {
  return dau == "-" || dauVanTay(duongDanTuUtf8(path + ".bak")) == dau;
}

inline bool batDau(const std::string &lich, const std::string &hoaDon,
                   const std::string &dauLich, const std::string &dauHD) {
  const auto tam = duongDanTuUtf8(lich + ".blocked.writing");
  std::ofstream out(tam, std::ios::binary | std::ios::trunc);
  out << "PBL2-UNDO-1\n" << hoaDon << '\n' << dauLich << '\n' << dauHD << '\n';
  out.close();
  return !out.fail() && dongBo(tam) && thayTheFileAnToan(tam, duongDanTuUtf8(lich + ".blocked"));
}

// Đổi tên bền vững là điểm kết thúc. Tệp .done còn sót không cần phát lại.
inline bool ketThuc(const std::string &lich) {
  auto done = duongDanTuUtf8(lich + ".done");
  if (!thayTheFileAnToan(duongDanTuUtf8(lich + ".blocked"), done)) return false;
  std::error_code ec;
  fs::remove(done, ec);
  return true;
}
}
#endif

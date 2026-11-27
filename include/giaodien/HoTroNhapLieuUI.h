#ifndef HOTRONHAPLIEUUI_H
#define HOTRONHAPLIEUUI_H

#include "../tienich/TienIchNgay.h"
#include <cstddef>
#include <string>

namespace HoTroNhapLieuUI {

inline bool laLenhHuy(const std::string &s) {
  return s == "0" || s.empty() || s == "q" || s == "Q" || s == "huy";
}

inline bool phanTichChiSoChon(const std::string &raw, size_t tongMuc, int &idxOut) {
  int stt = 0;
  if (!TienIchNgay::phanTichSoNguyenKhongAm(raw, stt) ||
      stt < 1 || static_cast<size_t>(stt) > tongMuc) {
    idxOut = -1;
    return false;
  }
  idxOut = stt - 1;
  return true;
}

} // namespace HoTroNhapLieuUI

#endif // HOTRONHAPLIEUUI_H

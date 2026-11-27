#ifndef DICHVULICHMAU_H
#define DICHVULICHMAU_H

#include "../luutru/QuanLyFile.h"
#include "../models/CaTrucMau.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

class DichVuLichMau {
private:
  std::vector<CaTrucMau> dsCaMau;
  std::string duongDanFile;
  bool duLieuHopLe = true;

public:
  DichVuLichMau(const std::string &duongDan = "dulieu/catruc_mau.txt") : duongDanFile(duongDan) {}

  void datDuongDanFile(const std::string &duongDan) { duongDanFile = duongDan; }
  std::string layDuongDanFile() const { return duongDanFile; }
  bool duLieuCoHopLe() const { return duLieuHopLe; }

  const std::vector<CaTrucMau> &layDanhSach() const { return dsCaMau; }

  // Khởi tạo 21 ca mẫu mặc định cho 7 ngày trong tuần
  void khoiTaoMauMacDinh() {
    dsCaMau.clear();
    for (int thu = 2; thu <= 8; ++thu) {
      dsCaMau.emplace_back(thu, "Ca Sáng", "08:00", "13:30");
      dsCaMau.emplace_back(thu, "Ca Chiều", "13:30", "18:30");
      dsCaMau.emplace_back(thu, "Ca Tối", "18:30", "23:30");
    }
  }

  bool docDanhSach(const std::string &duongDan,
                   const std::vector<std::string> &dsMaNV = {},
                   bool batBuocKiemTraNV = false) {
    duongDanFile = duongDan;
    const auto truoc = dsCaMau;
    dsCaMau.clear();
    std::ifstream file(duongDanTuUtf8(duongDan));
    if (!file.is_open()) {
      duLieuHopLe = true;
      khoiTaoMauMacDinh();
      if (!ghiDanhSach(duongDan)) {
        dsCaMau = truoc;
        duLieuHopLe = false;
        return false;
      }
      return true;
    }
    duLieuHopLe = false;

    std::string dong;
    int dongSo = 0;
    while (std::getline(file, dong)) {
      ++dongSo;
      if (!dong.empty() && dong.back() == '\r') {
        dong.pop_back();
      }
      if (dong.empty()) continue;

      std::vector<std::string> tokens;
      std::string token;
      std::stringstream ss(dong);
      while (std::getline(ss, token, '|')) {
        tokens.push_back(token);
      }
      if (dong.back() == '|') tokens.push_back("");

      auto baoLoi = [&](const std::string &lyDo) -> bool {
        std::cerr << lyDo << " at line " << dongSo << "\n";
        dsCaMau = truoc;
        return false;
      };

      if (tokens.size() != 5) return baoLoi("Invalid template columns");
      for (const auto &tok : tokens) {
        if (QuanLyFile::coKyTuDieuKhien(tok)) return baoLoi("Invalid control char in template");
      }

      int thu = 0;
      if (!TienIchNgay::phanTichSoNguyenKhongAm(tokens[0], thu) || thu < 2 || thu > 8) {
        return baoLoi("Invalid template weekday");
      }
      const std::string tenCa = QuanLyFile::trim(tokens[1]);
      const std::string gioBD = QuanLyFile::trim(tokens[2]);
      const std::string gioKT = QuanLyFile::trim(tokens[3]);
      const std::string maNV = QuanLyFile::trim(tokens[4]);

      if (!TienIchNgay::kiemTraDinhDangGio(gioBD) ||
          !TienIchNgay::kiemTraDinhDangGio(gioKT) || gioBD >= gioKT ||
          tenCa.empty() || maNV.empty() || timCaMau(thu, tenCa) != nullptr) {
        return baoLoi("Invalid template shift");
      }

      // Kiểm tra chồng khung giờ giữa các ca mẫu trong cùng một thứ
      for (const auto &cu : dsCaMau) {
        if (cu.layThu() == thu &&
            TienIchNgay::kiemTraChongLanGio(gioBD, gioKT, cu.layGioBatDau(), cu.layGioKetThuc())) {
          return baoLoi("Overlapping template shift");
        }
      }

      if ((batBuocKiemTraNV || !dsMaNV.empty()) && maNV != "TRONG" &&
          std::find(dsMaNV.begin(), dsMaNV.end(), maNV) == dsMaNV.end()) {
        return baoLoi("Unknown employee in template");
      }
      dsCaMau.emplace_back(thu, tenCa, gioBD, gioKT, maNV);
    }

    const bool streamBad = file.bad();
    file.close();
    if (streamBad || file.bad()) {
      dsCaMau = truoc;
      return false;
    }
    duLieuHopLe = true;

    if (dsCaMau.empty()) {
      khoiTaoMauMacDinh();
      if (!ghiDanhSach(duongDan)) {
        dsCaMau = truoc;
        duLieuHopLe = false;
        return false;
      }
    }
    return true;
  }

  bool ghiDanhSach(const std::string &duongDan) const {
    if (!duLieuHopLe) return false;
    return ghiFileAnToan(duongDan, [&](std::ostream &file) {

    for (const auto &c : dsCaMau) {
      file << c.layThu() << "|"
           << QuanLyFile::lamSachTruongGhi(c.layTenCa()) << "|"
           << QuanLyFile::lamSachTruongGhi(c.layGioBatDau()) << "|"
           << QuanLyFile::lamSachTruongGhi(c.layGioKetThuc()) << "|"
           << QuanLyFile::lamSachTruongGhi(c.layMaNV()) << "\n";
    }
    });
  }

  CaTrucMau *timCaMau(int thu, const std::string &tenCa) {
    for (auto &c : dsCaMau) {
      if (c.layThu() == thu && c.layTenCa() == tenCa) {
        return &c;
      }
    }
    return nullptr;
  }

  // Cập nhật phân công nhân viên cho một ca trong Lịch tuần chuẩn
  bool capNhatPhanCong(int thu, const std::string &tenCa, const std::string &maNVMoi) {
    if (!duLieuHopLe) return false;
    const std::string maClean = QuanLyFile::trim(maNVMoi);
    if (maClean.empty() || QuanLyFile::coKyTuDieuKhien(maClean) ||
        maClean.find('|') != std::string::npos) {
      return false;
    }
    CaTrucMau *c = timCaMau(thu, tenCa);
    if (c == nullptr) return false;
    const auto cu = *c;
    c->ganNhanVien(maClean);
    if (ghiDanhSach(duongDanFile)) return true;
    *c = cu;
    return false;
  }

  bool coThamChieuNhanVien(const std::string &ma) const {
    if (!duLieuHopLe) return true;
    for (const auto &ca : dsCaMau) if (ca.layMaNV() == ma) return true;
    return false;
  }

  // Đếm số ca còn trống (chưa phân công nhân viên) trong Lịch tuần chuẩn
  int demSoCaKhuyet() const {
    int dem = 0;
    for (const auto &cm : dsCaMau) {
      if (cm.layMaNV() == "TRONG" || cm.layMaNV().empty()) {
        dem++;
      }
    }
    return dem;
  }

  bool coCaKhuyet() const {
    return demSoCaKhuyet() > 0;
  }
};

#endif // DICHVULICHMAU_H

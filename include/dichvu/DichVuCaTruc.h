#ifndef DICHVUCATRUC_H
#define DICHVUCATRUC_H

#include "../cautruc/DanhSachLienKet.h"
#include "../luutru/QuanLyFile.h"
#include "../models/CaTruc.h"
#include "../models/NguoiDung.h"
#include "../tienich/TienIchNgay.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

class DichVuCaTruc {
private:
  std::vector<CaTruc> dsCaTruc;
  std::string duongDanFile;
  bool duLieuHopLe = true;
  static bool truongHopLe(const std::string &s) {
    return !QuanLyFile::trim(s).empty() && s.find('|') == std::string::npos &&
           !QuanLyFile::coKyTuDieuKhien(s);
  }

  static bool khoangChamCongHopLe(const CaTruc &ca, const std::string &vao, const std::string &ra) {
    return TienIchNgay::kiemTraDinhDangGio(vao) && TienIchNgay::kiemTraDinhDangGio(ra) &&
           vao <= ra && vao < ca.layGioKetThuc() &&
           (ra > ca.layGioBatDau() || (ra == vao && ra == ca.layGioBatDau()));
  }

  // Acknowledge an attendance operation only after the atomic file replacement succeeded.
  bool luuThayDoi(CaTruc &ca, CaTruc moi) {
    std::swap(ca, moi);
    if (ghiDanhSach(duongDanFile)) return true;
    std::swap(ca, moi);
    return false;
  }

public:
  DichVuCaTruc() : duongDanFile("dulieu/catruc.txt") {}

  double layDonGiaCa() const { return CaTruc::DON_GIA; }
  bool duLieuCoHopLe() const { return duLieuHopLe; }
  const std::vector<CaTruc>& layDanhSachCa() const { return dsCaTruc; }

  bool docDanhSach(const std::string &duongDan,
                   const std::vector<std::string> &dsMaNV = {},
                   bool batBuocKiemTraNV = false) {
    duongDanFile = duongDan;
    const auto truoc = dsCaTruc;
    dsCaTruc.clear();
    duLieuHopLe = false;
    std::ifstream file(duongDanTuUtf8(duongDan));
    if (!file.is_open()) {
      dsCaTruc = truoc;
      return false;
    }

    const std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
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

      auto thatBai = [&](const std::string &lyDo, const std::string &id = "") -> bool {
        std::cerr << lyDo << " at line " << dongSo;
        if (!id.empty()) std::cerr << " (" << id << ")";
        std::cerr << "\n";
        dsCaTruc = truoc;
        return false;
      };

      const bool coChamCong = tokens.size() == 15;
      if (tokens.size() < 7 || (tokens.size() > 10 && !coChamCong)) {
        return thatBai("Invalid shift columns");
      }
      for (const auto &tok : tokens) {
        if (QuanLyFile::coKyTuDieuKhien(tok)) {
          return thatBai("Invalid control character in shift");
        }
      }

      std::string maCa = QuanLyFile::trim(tokens[0]);
      std::string ngay = QuanLyFile::trim(tokens[1]);
      std::string tenCa = QuanLyFile::trim(tokens[2]);
      std::string gioBD = QuanLyFile::trim(tokens[3]);
      std::string gioKT = QuanLyFile::trim(tokens[4]);
      std::string nvPhanCong = QuanLyFile::trim(tokens[5]);
      std::string nvThucTe = QuanLyFile::trim(tokens[6]);
      double doanhThu = 0.0;
      std::optional<double> doanhThuCu;
      int ttLuong = 0;

      if (maCa.empty() || ngay.empty() || tenCa.empty() ||
          gioBD.empty() || gioKT.empty() ||
          nvPhanCong.empty() || nvThucTe.empty() ||
          nvPhanCong == "TRONG" || nvThucTe == "TRONG") {
        return thatBai("Invalid empty shift field", maCa);
      }

      try {
        if (tokens.size() > 7) {
          if (!QuanLyFile::phanTichSoThucKhongAm(tokens[7], doanhThu)) throw 0;
        }
        if (tokens.size() > 8) {
          if (!TienIchNgay::phanTichSoNguyenKhongAm(tokens[8], ttLuong)) throw 0;
        }
        if (tokens.size() >= 10 && !(coChamCong && tokens[9].empty())) {
          double cu = 0;
          if (!QuanLyFile::phanTichSoThucKhongAm(tokens[9], cu) || cu > doanhThu) throw 0;
          doanhThuCu = cu;
        }
        if (!TienIchNgay::kiemTraDinhDangGio(gioBD) ||
            !TienIchNgay::kiemTraDinhDangGio(gioKT) || gioBD >= gioKT) {
          throw 0;
        }
        std::tm t{};
        if (!std::isfinite(doanhThu) || doanhThu < 0 ||
            ttLuong < 0 || ttLuong > 1 || !TienIchNgay::phanTichISO(ngay, t)) {
          throw 0;
        }
        if (layCaTheoMa(maCa) != nullptr) throw 0;
      } catch (...) {
        return thatBai("Invalid shift", maCa);
      }

      if (kiemTraXungDotCa(ngay, gioBD, gioKT, nvThucTe) ||
          kiemTraXungDotKhungGio(ngay, gioBD, gioKT)) {
        return thatBai("Overlapping shift", maCa);
      }

      if (batBuocKiemTraNV || !dsMaNV.empty()) {
        const bool okPC = std::find(dsMaNV.begin(), dsMaNV.end(), nvPhanCong) != dsMaNV.end();
        const bool okTT = std::find(dsMaNV.begin(), dsMaNV.end(), nvThucTe) != dsMaNV.end();
        if (!okPC || !okTT) {
          return thatBai("Unknown employee in shift", maCa);
        }
      }

      if (ngay > ngayHienTai && ttLuong != 0) {
        ttLuong = 0;
      }

      dsCaTruc.emplace_back(maCa, ngay, tenCa, gioBD, gioKT, nvPhanCong, nvThucTe, doanhThu, ttLuong, doanhThuCu);
      if (coChamCong) {
        auto &ca = dsCaTruc.back();
        ca.nghi = tokens[10] == "1";
        ca.gioVao = tokens[11];
        ca.gioRa = tokens[12];
        ca.nguoiDuyet = tokens[13];
        ca.lyDoDuyet = tokens[14];
        if ((tokens[10] != "0" && !ca.nghi) ||
            (ca.nguoiDuyet.empty() != ca.lyDoDuyet.empty()) ||
            (!ca.nguoiDuyet.empty() && (!truongHopLe(ca.nguoiDuyet) || !truongHopLe(ca.lyDoDuyet)))) {
          return thatBai("Invalid attendance metadata", maCa);
        }
        if (ca.nghi) {
          if (!ca.gioVao.empty() || !ca.gioRa.empty() || ca.nguoiDuyet.empty() ||
              ca.daThanhToan() || ca.layDoanhThu() > 0) return thatBai("Invalid closed shift", maCa);
        } else if (ca.gioRa.empty()) {
          if (!TienIchNgay::kiemTraDinhDangGio(ca.gioVao) || ca.gioVao < gioBD || ca.gioVao >= gioKT ||
              !ca.nguoiDuyet.empty() || ca.daThanhToan()) return thatBai("Invalid open shift", maCa);
        } else if (!khoangChamCongHopLe(ca, ca.gioVao, ca.gioRa)) {
          return thatBai("Invalid attendance interval", maCa);
        }
      }
    }
    const bool streamBad = file.bad();
    file.close();
    if (streamBad || file.bad()) {
      dsCaTruc = truoc;
      return false;
    }
    duLieuHopLe = true;
    return true;
  }

  bool ghiDanhSach(const std::string &duongDan) const {
    if (!duLieuHopLe) return false;
    return ghiFileAnToan(duongDan, [&](std::ostream &file) {

    auto ghiTien = [&](double tien) {
      char buffer[384];
      const auto kq = std::to_chars(buffer, buffer + sizeof(buffer), tien, std::chars_format::fixed);
      if (kq.ec == std::errc{}) file.write(buffer, kq.ptr - buffer);
      else file.setstate(std::ios::failbit);
    };
    for (const auto &ca : dsCaTruc) {
      file << QuanLyFile::lamSachTruongGhi(ca.layMaCa()) << "|"
           << QuanLyFile::lamSachTruongGhi(ca.layNgay()) << "|"
           << QuanLyFile::lamSachTruongGhi(ca.layTenCa()) << "|"
           << QuanLyFile::lamSachTruongGhi(ca.layGioBatDau()) << "|"
           << QuanLyFile::lamSachTruongGhi(ca.layGioKetThuc()) << "|"
           << QuanLyFile::lamSachTruongGhi(ca.layMaNVPhanCong()) << "|"
           << QuanLyFile::lamSachTruongGhi(ca.layMaNVThucTe()) << "|";
      ghiTien(ca.layDoanhThu());
      file << "|" << ca.layTrangThaiLuong();
      const bool coChamCong = ca.daNghi() || !ca.layGioVao().empty();
      if (ca.layDoanhThuCu() || coChamCong) {
        file << "|";
        if (auto cu = ca.layDoanhThuCu()) ghiTien(*cu);
      }
      if (coChamCong)
        file << "|" << (ca.daNghi() ? 1 : 0) << "|" << ca.layGioVao() << "|" << ca.layGioRa()
             << "|" << ca.layNguoiDuyet() << "|" << ca.layLyDoDuyet();
      file << "\n";
    }
    }, true);
  }

  // Tìm ca trực theo mã ca
  const CaTruc *layCaTheoMa(const std::string &maCa) const {
    for (const auto &ca : dsCaTruc) {
      if (ca.layMaCa() == maCa) return &ca;
    }
    return nullptr;
  }

  // Kiểm tra xem trong ngày đã có ca trực nào của rạp bị chồng lấn khung giờ hay chưa (Tránh trùng ca tại rạp)
  bool kiemTraXungDotKhungGio(const std::string &ngay, const std::string &gioBD, const std::string &gioKT,
                              const std::string &maCaBoQua = "") const {
    for (const auto &ca : dsCaTruc) {
      if (ca.layNgay() == ngay) {
        if (!maCaBoQua.empty() && ca.layMaCa() == maCaBoQua) {
          continue;
        }
        if (TienIchNgay::kiemTraChongLanGio(gioBD, gioKT, ca.layGioBatDau(), ca.layGioKetThuc())) {
          return true;
        }
      }
    }
    return false;
  }

  // Kiểm tra xem nhân viên maNV có bị trùng giờ với bất kỳ ca nào khác trong ngày hay không
  bool kiemTraXungDotCa(const std::string &ngay, const std::string &gioBD, const std::string &gioKT,
                        const std::string &maNV, const std::string &maCaBoQua = "") const {
    for (const auto &ca : dsCaTruc) {
      if (ca.layNgay() == ngay) {
        if (!maCaBoQua.empty() && ca.layMaCa() == maCaBoQua) {
          continue;
        }
        // Kiểm tra xem nhân viên này có đang đứng quầy thực tế ở ca kia không
        if (ca.layMaNVThucTe() == maNV) {
          if (TienIchNgay::kiemTraChongLanGio(gioBD, gioKT, ca.layGioBatDau(), ca.layGioKetThuc())) {
            return true;
          }
        }
      }
    }
    return false;
  }

  // Đổi người trực thay (Thế ca) với kiểm tra an toàn:
  // Mã kết quả: 0: Thành công, 1: Không tìm thấy ca, 2: Ca đã thanh toán lương, 3: Nhân viên bị trùng ca, 4: Mã NV không hợp lệ
  int doiNguoiLamThayChiTiet(const std::string &maCa, const std::string &maNVThucTe) {
    if (!duLieuHopLe) return -1;
    const std::string nvClean = QuanLyFile::trim(maNVThucTe);
    if (nvClean.empty() || nvClean == "TRONG" ||
        QuanLyFile::coKyTuDieuKhien(nvClean) || nvClean.find('|') != std::string::npos) {
      return 4;
    }
    const auto truoc = dsCaTruc;
    std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
    for (auto &ca : dsCaTruc) {
      if (ca.layMaCa() == maCa) {
        if (ca.layNgay() <= ngayHienTai && ca.daThanhToan()) {
          return 2; // Ca đã thanh toán lương, cấm sửa đổi
        }
        if (!ca.layGioVao().empty() || ca.daNghi() ||
            (ca.layMaNVThucTe() != nvClean && ca.layDoanhThu() > 0)) return 5;
        if (kiemTraXungDotCa(ca.layNgay(), ca.layGioBatDau(), ca.layGioKetThuc(), nvClean, maCa)) {
          return 3; // Nhân viên làm thay đã có ca trùng giờ trong ngày
        }
        ca.ganNguoiLamThay(nvClean);
        if (!ghiDanhSach(duongDanFile)) { dsCaTruc = truoc; return -1; }
        return 0; // Thành công
      }
    }
    return 1; // Không tìm thấy ca
  }

  // Xóa ca trực khỏi hệ thống:
  // Mã kết quả: 0: Thành công, 1: Không tìm thấy ca, 2: Ca đã thanh toán lương (cấm xóa), 3: Ca đã có doanh thu bán vé
  int xoaCaTruc(const std::string &maCa, bool buocXoaNeuCoDoanhThu = false) {
    const auto truoc = dsCaTruc;
    std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
    for (auto it = dsCaTruc.begin(); it != dsCaTruc.end(); ++it) {
      if (it->layMaCa() == maCa) {
        if (it->daNghi() || !it->layGioVao().empty()) return 4;
        // Chỉ áp dụng khóa tài chính đối với các ca đã hoặc đang diễn ra (<= ngày hiện tại)
        // Ca trong tương lai là ca dự kiến, nhân viên chưa làm việc nên được phép xóa tự do
        if (it->layNgay() <= ngayHienTai) {
          if (it->daThanhToan()) {
            return 2; // Không được phép xóa ca đã thanh toán lương
          }
          if (it->layDoanhThu() > 0 && !buocXoaNeuCoDoanhThu) {
            return 3; // Ca đã có doanh thu bán vé thực tế
          }
        }
        dsCaTruc.erase(it);
        if (!ghiDanhSach(duongDanFile)) { dsCaTruc = truoc; return -1; }
        return 0; // Thành công
      }
    }
    return 1; // Không tìm thấy ca
  }

  const CaTruc *timCaDangLam(const std::string &maNV, const std::string &ngay,
                            const std::string &gio) const {
    for (const auto &ca : dsCaTruc)
      if (ca.dangMoChamCong() && ca.layNgay() == ngay && ca.layMaNVThucTe() == maNV &&
          ca.layGioVao() <= gio && gio < ca.layGioKetThuc()) return &ca;
    return nullptr;
  }

  enum class NhanCa { Moi, TiepTuc, KhongCoCa, Loi };

  NhanCa nhanCa(const std::string &maNV, const std::string &ngay, const std::string &gio,
                std::string &maCaOut) {
    maCaOut.clear();
    if (!duLieuHopLe || !TienIchNgay::kiemTraDinhDangGio(gio)) return NhanCa::Loi;
    for (auto &ca : dsCaTruc) {
      if (ca.layNgay() != ngay || ca.layMaNVThucTe() != maNV || ca.daNghi() ||
          ca.daGhiNhanCong() || gio < ca.layGioBatDau() || gio >= ca.layGioKetThuc()) continue;
      const bool dangMo = ca.dangMoChamCong();
      if (!dangMo) {
        auto moi = ca;
        moi.gioVao = gio;
        if (!luuThayDoi(ca, moi)) return NhanCa::Loi;
      } else if (gio < ca.gioVao) {
        return NhanCa::Loi;
      }
      maCaOut = ca.layMaCa();
      return dangMo ? NhanCa::TiepTuc : NhanCa::Moi;
    }
    return NhanCa::KhongCoCa;
  }

  bool ketCa(const std::string &maCa, const std::string &maNV, const std::string &ngay,
             const std::string &gio) {
    if (!duLieuHopLe) return false;
    for (auto &ca : dsCaTruc) {
      if (ca.layMaCa() != maCa || ca.layNgay() != ngay || ca.layMaNVThucTe() != maNV) continue;
      if (!khoangChamCongHopLe(ca, ca.gioVao, gio)) return false;
      if (!ca.gioRa.empty()) return ca.gioRa == gio;
      auto moi = ca;
      moi.gioRa = gio;
      return luuThayDoi(ca, moi);
    }
    return false;
  }

  static bool canXacMinh(const CaTruc &ca, const std::string &ngay, const std::string &gio) {
    return !ca.daNghi() && !ca.daGhiNhanCong() && caDaKetThucDenMoc(ca, ngay, gio);
  }

  bool xacMinhCa(const std::string &maCa, const std::string &maNV,
                 const std::string &vao, const std::string &ra, const std::string &nguoiDuyet,
                 const std::string &lyDo, const std::string &ngayMoc = "", const std::string &gioMoc = "") {
    if (!duLieuHopLe || !truongHopLe(nguoiDuyet) || !truongHopLe(lyDo) ||
        !truongHopLe(maNV) || maNV == "TRONG") return false;
    std::string ngay, gio;
    chuanHoaMocThoiGian(ngayMoc, gioMoc, ngay, gio);
    for (auto &ca : dsCaTruc) {
      if (ca.layMaCa() != maCa) continue;
      if (!canXacMinh(ca, ngay, gio) || !khoangChamCongHopLe(ca, vao, ra) ||
          (ca.layNgay() == ngay && ra > gio)) return false;
      if (ca.dangMoChamCong() && (ca.gioVao != vao || ca.layMaNVThucTe() != maNV)) return false;
      if (ca.layMaNVThucTe() != maNV && ca.layDoanhThu() > 0) return false;
      if (kiemTraXungDotCa(ca.layNgay(), vao, ra, maNV, maCa)) return false;
      auto moi = ca;
      moi.ganNguoiLamThay(maNV);
      moi.gioVao = vao;
      moi.gioRa = ra;
      moi.nguoiDuyet = nguoiDuyet;
      moi.lyDoDuyet = lyDo;
      return luuThayDoi(ca, moi);
    }
    return false;
  }

  int xacNhanRapNghi(const std::string &ngay, const std::string &nguoiDuyet,
                     const std::string &lyDo, const std::vector<std::string> &caCoHoaDon = {}) {
    std::tm t{};
    if (!duLieuHopLe || !TienIchNgay::phanTichISO(ngay, t) ||
        !truongHopLe(nguoiDuyet) || !truongHopLe(lyDo)) return -1;
    const auto truoc = dsCaTruc;
    int dem = 0;
    for (auto &ca : dsCaTruc) {
      if (ca.layNgay() != ngay || ca.daNghi() || ca.daGhiNhanCong() ||
          !ca.gioVao.empty() || ca.layDoanhThu() > 0 ||
          std::find(caCoHoaDon.begin(), caCoHoaDon.end(), ca.layMaCa()) != caCoHoaDon.end()) continue;
      ca.nghi = true;
      ca.nguoiDuyet = nguoiDuyet;
      ca.lyDoDuyet = lyDo;
      ++dem;
    }
    if (dem && !ghiDanhSach(duongDanFile)) { dsCaTruc = truoc; return -1; }
    return dem;
  }

  bool coThamChieuNhanVien(const std::string &ma) const {
    if (!duLieuHopLe) return true;
    for (const auto &ca : dsCaTruc)
      if (ca.layMaNVPhanCong() == ma || ca.layMaNVThucTe() == ma) return true;
    return false;
  }

  bool doiSoatDoanhThu(const std::string &maCa, double tongTien) {
    if (!duLieuHopLe || !std::isfinite(tongTien) || tongTien < 0) return false;
    for (auto &ca : dsCaTruc) if (ca.layMaCa() == maCa) {
      const auto cu = ca;
      if (tongTien < ca.layDoanhThuCu().value_or(0) || tongTien > 1e12 ||
          (ca.daNghi() && tongTien > 0)) return false;
      if (ca.layDoanhThu() == tongTien) return true;
      ca.capNhatDoanhThu(tongTien);
      if (ghiDanhSach(duongDanFile)) return true;
      ca = cu; return false;
    }
    return false;
  }

  // Cập nhật doanh thu nhiều ca trực trong một lần ghi nguyên tử (có rollback toàn bộ khi lỗi)
  struct CapNhatDoanhThu {
    std::string maCa;
    double tong;
    std::optional<double> phanCu;
  };
  bool doiSoatNhieuDoanhThu(const std::vector<CapNhatDoanhThu> &dsCapNhat) {
    if (!duLieuHopLe) return false;
    const auto truoc = dsCaTruc;
    bool coThayDoi = false;
    for (const auto &item : dsCapNhat) {
      if (!std::isfinite(item.tong) || item.tong < 0 || item.tong > 1e12) {
        dsCaTruc = truoc;
        return false;
      }
      bool timThay = false;
      for (auto &ca : dsCaTruc) {
        if (ca.layMaCa() == item.maCa) {
          if (ca.daNghi() && item.tong > 0) { dsCaTruc = truoc; return false; }
          timThay = true;
          if (item.phanCu && ca.layDoanhThuCu() != item.phanCu) {
            ca.ganDoanhThuCu(*item.phanCu);
            coThayDoi = true;
          }
          if (ca.layDoanhThu() != item.tong) {
            ca.capNhatDoanhThu(item.tong);
            coThayDoi = true;
          }
          break;
        }
      }
      if (!timThay) {
        dsCaTruc = truoc;
        return false;
      }
    }
    if (!coThayDoi) return true;
    if (!ghiDanhSach(duongDanFile)) {
      dsCaTruc = truoc;
      return false;
    }
    return true;
  }

  static void chuanHoaMocThoiGian(const std::string &ngayMoc, const std::string &gioMoc,
                                  std::string &mocNgayOut, std::string &mocGioOut) {
    const std::string homNay = TienIchNgay::layNgayHienTaiISO();
    mocNgayOut = ngayMoc.empty() ? homNay : TienIchNgay::chuanHoaISO(ngayMoc);
    if (!gioMoc.empty()) {
      mocGioOut = gioMoc;
    } else if (mocNgayOut == homNay) {
      mocGioOut = TienIchNgay::layGioHienTai();
    } else {
      mocGioOut = "24:00";
    }
  }

  static bool caDaKetThucDenMoc(const CaTruc &ca, const std::string &mocNgay,
                                const std::string &mocGio) {
    std::string ngayKT = ca.layNgay();
    const int bd = TienIchNgay::chuyenGioThanhPhut(ca.layGioBatDau());
    const int kt = TienIchNgay::chuyenGioThanhPhut(ca.layGioKetThuc());
    if (bd >= 0 && kt >= 0 && kt < bd) {
      ngayKT = TienIchNgay::congNgay(ngayKT, 1);
    }
    if (ngayKT < mocNgay) return true;
    if (ngayKT > mocNgay) return false;
    if (mocGio == "24:00") return true;
    const int moc = TienIchNgay::chuyenGioThanhPhut(mocGio);
    if (kt < 0 || moc < 0) return false;
    return kt <= moc;
  }

  // Tính lương cho một nhân viên cụ thể (chỉ tính các ca đã kết thúc đến ngày/giờ mốc)
  static bool coCongDenMoc(const CaTruc &ca, const std::string &ngay, const std::string &gio) {
    return ca.daGhiNhanCong() && caDaKetThucDenMoc(ca, ngay, gio) &&
           (ca.layNgay() < ngay || ca.layGioRa() <= gio);
  }

  void tinhLuongNhanVien(const std::string &maNV,
                         int &soCaChuaTra, double &tienLuongChuaTra,
                         int &soCaDaTra, double &tienLuongDaTra,
                         const std::string &ngayMoc = "",
                         const std::string &gioMoc = "") const {
    std::string mocNgay, mocGio;
    chuanHoaMocThoiGian(ngayMoc, gioMoc, mocNgay, mocGio);
    soCaChuaTra = 0;
    soCaDaTra = 0;
    tienLuongChuaTra = tienLuongDaTra = 0;

    for (const auto &ca : dsCaTruc) {
      if (ca.layMaNVThucTe() == maNV) {
        if (!coCongDenMoc(ca, mocNgay, mocGio)) {
          continue;
        }
        if (ca.layTrangThaiLuong() == 0) {
          soCaChuaTra++;
          tienLuongChuaTra += ca.tienCong();
        } else {
          soCaDaTra++;
          tienLuongDaTra += ca.tienCong();
        }
      }
    }
  }

  // Thanh toán lương cho nhân viên: chỉ chuyển các ca đã kết thúc đến ngày/giờ mốc thành đã trả
  int thanhToanLuongNhanVien(const std::string &maNV,
                             const std::string &ngayMoc = "",
                             const std::string &gioMoc = "") {
    if (!duLieuHopLe) return -1;
    const auto truoc = dsCaTruc;
    std::string mocNgay, mocGio;
    chuanHoaMocThoiGian(ngayMoc, gioMoc, mocNgay, mocGio);
    int dem = 0;
    for (auto &ca : dsCaTruc) {
      if (ca.layMaNVThucTe() == maNV &&
          coCongDenMoc(ca, mocNgay, mocGio) &&
          ca.layTrangThaiLuong() == 0) {
        ca.danhDauDaThanhToan();
        dem++;
      }
    }
    if (dem > 0) {
      if (!ghiDanhSach(duongDanFile)) { dsCaTruc = truoc; return -1; }
    }
    return dem;
  }

  // Lấy lịch sử ca trực của một nhân viên (sắp xếp từ mới nhất đến cũ nhất, chỉ ca đã kết thúc đến mốc)
  std::vector<CaTruc> layLichSuCaNhanVien(const std::string &maNV, bool chiChuaTra = false,
                                          const std::string &ngayMoc = "",
                                          const std::string &gioMoc = "") const {
    std::string mocNgay, mocGio;
    chuanHoaMocThoiGian(ngayMoc, gioMoc, mocNgay, mocGio);
    std::vector<CaTruc> ketQua;
    for (auto it = dsCaTruc.rbegin(); it != dsCaTruc.rend(); ++it) {
      if (it->layMaNVThucTe() == maNV) {
        if (!coCongDenMoc(*it, mocNgay, mocGio)) {
          continue;
        }
        if (!chiChuaTra || it->layTrangThaiLuong() == 0) {
          ketQua.push_back(*it);
        }
      }
    }
    return ketQua;
  }

  // Lấy danh sách ca trực theo ngày
  std::vector<CaTruc> layDanhSachCaTheoNgay(const std::string &ngay) const {
    std::vector<CaTruc> ketQua;
    for (const auto &ca : dsCaTruc) {
      if (ca.layNgay() == ngay) {
        ketQua.push_back(ca);
      }
    }
    return ketQua;
  }

  // Xếp ca mới với kiểm tra xung đột:
  // Mã kết quả: 0: Thành công, 1: Nhân viên đã có ca trùng giờ, 2: Tham số/giờ không hợp lệ, 3: Khung giờ của rạp đã có ca trực
  int xepCaMoiChiTiet(const std::string &ngay, const std::string &tenCa,
                      const std::string &gioBD, const std::string &gioKT,
                      const std::string &maNV, std::string *maCaTaoMoi = nullptr) {
    if (!duLieuHopLe) return -1;
    const std::string tenClean = QuanLyFile::trim(tenCa);
    const std::string nvClean = QuanLyFile::trim(maNV);
    if (tenClean.empty() || QuanLyFile::coKyTuDieuKhien(tenClean) ||
        tenClean.find('|') != std::string::npos ||
        nvClean.empty() || nvClean == "TRONG" ||
        QuanLyFile::coKyTuDieuKhien(nvClean) || nvClean.find('|') != std::string::npos) {
      return 2;
    }
    const auto truoc = dsCaTruc;
    if (!TienIchNgay::kiemTraDinhDangGio(gioBD) || !TienIchNgay::kiemTraDinhDangGio(gioKT)) {
      return 2;
    }
    if (TienIchNgay::chuyenGioThanhPhut(gioBD) >= TienIchNgay::chuyenGioThanhPhut(gioKT)) {
      return 2;
    }
    if (kiemTraXungDotKhungGio(ngay, gioBD, gioKT)) {
      return 3; // Rạp đã có ca trực trong khung giờ này
    }
    if (kiemTraXungDotCa(ngay, gioBD, gioKT, nvClean)) {
      return 1; // Xung đột giờ của nhân viên
    }

    std::tm parsed{};
    if (!TienIchNgay::phanTichISO(ngay, parsed)) return 2;
    std::string prefix = "CA" + ngay.substr(2, 2) + ngay.substr(5, 2) + ngay.substr(8, 2);
    int demCa = 1;
    for (const auto &c : dsCaTruc) {
      if (c.layNgay() == ngay) demCa++;
    }
    std::string stt = (demCa < 10) ? ("0" + std::to_string(demCa)) : std::to_string(demCa);
    std::string maCa = prefix + "-" + stt;

    // Đảm bảo không trùng mã ca nếu có ca trước đó bị xóa
    bool daTonTai = true;
    while (daTonTai) {
      daTonTai = false;
      for (const auto &c : dsCaTruc) {
        if (c.layMaCa() == maCa) {
          demCa++;
          stt = (demCa < 10) ? ("0" + std::to_string(demCa)) : std::to_string(demCa);
          maCa = prefix + "-" + stt;
          daTonTai = true;
          break;
        }
      }
    }

    dsCaTruc.emplace_back(maCa, ngay, tenClean, gioBD, gioKT, nvClean, nvClean, 0.0, 0);
    if (!ghiDanhSach(duongDanFile)) { dsCaTruc = truoc; return -1; }
    if (maCaTaoMoi != nullptr) {
      *maCaTaoMoi = maCa;
    }
    return 0;
  }

private:
  int quetCaKhuyetThucTe(const std::string &ngayBatDau, std::string *ngayKhuyetDauTien) const {
    if (ngayBatDau.empty()) return 0;
    std::string t2Nay = TienIchNgay::layNgayThuHaiCuaTuan(ngayBatDau);
    std::string cnNay = TienIchNgay::congNgay(t2Nay, 6);
    std::string t2Toi = TienIchNgay::congNgay(t2Nay, 7);
    std::string cnToi = TienIchNgay::congNgay(t2Toi, 6);

    bool tuanSauCoCa = false;
    for (const auto &ca : dsCaTruc) {
      if (ca.layNgay() >= t2Toi && ca.layNgay() <= cnToi) {
        tuanSauCoCa = true;
        break;
      }
    }
    std::string ngayKetThucQuet = tuanSauCoCa ? cnToi : cnNay;

    int demKhuyet = 0;
    const char *gioCa[3] = {"08:00", "13:30", "18:30"};
    const char *tenCa[3] = {"Ca Sáng", "Ca Chiều", "Ca Tối"};

    std::string curr = ngayBatDau;
    while (curr <= ngayKetThucQuet) {
      std::vector<CaTruc> dsNgay = layDanhSachCaTheoNgay(curr);
      for (int c = 0; c < 3; c++) {
        bool timThay = false;
        bool biTrong = false;
        for (const auto &ca : dsNgay) {
          if (ca.layTenCa() == tenCa[c] || ca.layGioBatDau() == gioCa[c]) {
            timThay = true;
            biTrong = (ca.layMaNVThucTe() == "TRONG" || ca.layMaNVThucTe().empty());
            break;
          }
        }
        if (!timThay || biTrong) {
          if (ngayKhuyetDauTien != nullptr) {
            *ngayKhuyetDauTien = curr;
            return 1;
          }
          demKhuyet++;
        }
      }
      std::string next = TienIchNgay::congNgay(curr, 1);
      if (next <= curr) break;
      curr = next;
    }
    return demKhuyet;
  }

public:
  // Đếm số ca khuyết thực tế (thiếu ca hoặc chưa phân công) từ ngayBatDau đến hết tuần hiện tại / tuần kế tiếp
  int demSoCaKhuyetThucTe(const std::string &ngayBatDau) const {
    return quetCaKhuyetThucTe(ngayBatDau, nullptr);
  }

  bool coCaKhuyetThucTe(const std::string &ngayBatDau) const {
    return demSoCaKhuyetThucTe(ngayBatDau) > 0;
  }

  // Tìm ngày sớm nhất bị khuyết ca để hỗ trợ tính năng nhảy nhanh [F]
  std::string timNgayKhuyetDauTien(const std::string &ngayBatDau) const {
    std::string ngayDau;
    quetCaKhuyetThucTe(ngayBatDau, &ngayDau);
    return ngayDau;
  }
};

#endif // DICHVUCATRUC_H

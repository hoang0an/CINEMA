#ifndef CATRUC_H
#define CATRUC_H

#include <string>
#include <optional>
#include "../tienich/TienIchNgay.h"

class CaTruc {
private:
  std::string maCa;
  std::string ngay;
  std::string tenCa;
  std::string gioBatDau;
  std::string gioKetThuc;
  std::string maNVPhanCong;
  std::string maNVThucTe;
  double doanhThu;
  std::optional<double> doanhThuCu;
  int trangThaiLuong; // 0: Chưa thanh toán, 1: Đã thanh toán
  bool nghi = false;
  std::string gioVao, gioRa, nguoiDuyet, lyDoDuyet;
  friend class DichVuCaTruc;

public:
  static constexpr double DON_GIA = 200000.0;
  const std::string &layGioVao() const { return gioVao; }
  const std::string &layGioRa() const { return gioRa; }
  const std::string &layNguoiDuyet() const { return nguoiDuyet; }
  const std::string &layLyDoDuyet() const { return lyDoDuyet; }
  bool daNghi() const { return nghi; }
  bool dangMoChamCong() const { return !gioVao.empty() && gioRa.empty(); }
  bool daGhiNhanCong() const { return daThanhToan() || !gioRa.empty(); }
  bool giamNuaLuong() const {
    if (gioRa.empty()) return false;
    return TienIchNgay::chuyenGioThanhPhut(gioVao) - TienIchNgay::chuyenGioThanhPhut(gioBatDau) > 10 ||
           TienIchNgay::chuyenGioThanhPhut(gioKetThuc) - TienIchNgay::chuyenGioThanhPhut(gioRa) > 10;
  }
  double tienCong() const {
    if (!daGhiNhanCong()) return 0;
    return giamNuaLuong() ? DON_GIA / 2 : DON_GIA;
  }
  CaTruc()
      : maCa(""), ngay(""), tenCa(""), gioBatDau(""), gioKetThuc(""),
        maNVPhanCong(""), maNVThucTe(""), doanhThu(0.0), trangThaiLuong(0) {}

  CaTruc(std::string ma, std::string ng, std::string ten,
         std::string gioBD, std::string gioKT,
         std::string nvPhanCong, std::string nvThucTe = "",
         double dt = 0.0, int ttLuong = 0, std::optional<double> dtCu = std::nullopt)
      : maCa(ma), ngay(ng), tenCa(ten), gioBatDau(gioBD), gioKetThuc(gioKT),
        maNVPhanCong(nvPhanCong),
        maNVThucTe(nvThucTe.empty() ? nvPhanCong : nvThucTe),
        doanhThu(dt), doanhThuCu(dtCu), trangThaiLuong(ttLuong) {}

  std::string layMaCa() const { return maCa; }
  std::string layNgay() const { return ngay; }
  std::string layTenCa() const { return tenCa; }
  std::string layGioBatDau() const { return gioBatDau; }
  std::string layGioKetThuc() const { return gioKetThuc; }
  std::string layMaNVPhanCong() const { return maNVPhanCong; }
  std::string layMaNVThucTe() const { return maNVThucTe; }
  double layDoanhThu() const { return doanhThu; }
  std::optional<double> layDoanhThuCu() const { return doanhThuCu; }
  void ganDoanhThuCu(double tien) { doanhThuCu = tien; }
  int layTrangThaiLuong() const { return trangThaiLuong; }

  bool daThanhToan() const { return trangThaiLuong == 1; }
  bool coLamThay() const {
    return (!maNVPhanCong.empty() && !maNVThucTe.empty() && maNVPhanCong != maNVThucTe);
  }

  void ganNguoiLamThay(const std::string &maNVMoi) {
    maNVThucTe = maNVMoi;
  }

  void capNhatDoanhThu(double dtMoi) {
    doanhThu = dtMoi;
  }

  void danhDauDaThanhToan() {
    trangThaiLuong = 1;
  }

  void datTrangThaiLuong(int tt) {
    trangThaiLuong = tt;
  }
};

#endif // CATRUC_H

#ifndef GIAODIENCHAMCONG_H
#define GIAODIENCHAMCONG_H

#include "../dichvu/DichVuCaTruc.h"
#include "../dichvu/DichVuDatVe.h"
#include "../dichvu/DichVuNguoiDung.h"
#include "HoTroNhapLieuUI.h"
#include "TienIchConsole.h"

class GiaoDienChamCong {
  DichVuCaTruc &dichVu;
  DichVuNguoiDung &nguoiDung;
  const DichVuDatVe &datVe;
  std::string maCaTrongPhien;

  static std::string nhap(const std::string &nhan) {
    std::cout << "\n\t\t" << nhan << " ";
    std::string s;
    std::getline(std::cin, s);
    return TienIchConsole::catKhoangTrang(s);
  }

public:
  GiaoDienChamCong(DichVuCaTruc &ca, DichVuNguoiDung &nd, const DichVuDatVe &ve)
      : dichVu(ca), nguoiDung(nd), datVe(ve) {}

  static std::string trangThai(const CaTruc &ca) {
    if (ca.daNghi()) return "Nghỉ do rạp đóng";
    if (ca.daGhiNhanCong()) {
      if (ca.layGioVao().empty()) return "Đã trả theo dữ liệu cũ";
      return ca.layGioVao() + " - " + ca.layGioRa() +
             (ca.giamNuaLuong() ? " | 50% công" : " | Đủ công");
    }
    if (DichVuCaTruc::canXacMinh(ca, TienIchNgay::layNgayHienTaiISO(), TienIchNgay::layGioHienTai()))
      return ca.dangMoChamCong() ? "Thiếu giờ ra, chờ xác minh" : "Chưa nhận ca, chờ xác minh";
    if (ca.dangMoChamCong()) return "Đã nhận lúc " + ca.layGioVao();
    return "Chưa nhận ca";
  }

  void nhanHoacTiepTuc(const std::string &maNV, bool tuDangNhap) {
    if (tuDangNhap) maCaTrongPhien.clear();
    if (!maCaTrongPhien.empty()) return;
    const auto kq = dichVu.nhanCa(maNV, TienIchNgay::layNgayHienTaiISO(),
                                  TienIchNgay::layGioHienTai(), maCaTrongPhien);
    if (kq == DichVuCaTruc::NhanCa::Loi) {
      TienIchConsole::hienThiLoi("Chưa ghi nhận được giờ vào. Hãy thử nhận ca lại.");
      TienIchConsole::choPhimBatKy();
    } else if (kq == DichVuCaTruc::NhanCa::KhongCoCa && !tuDangNhap) {
      TienIchConsole::hienThiLoiTamThoi("Hiện chưa có ca được phân công để nhận.", 1200);
    }
  }

  bool dangTrongCa() const { return !maCaTrongPhien.empty(); }

  void hienCaTrongPhien() const {
    const auto *ca = dichVu.layCaTheoMa(maCaTrongPhien);
    if (ca) TienIchConsole::veDong("Ca " + ca->layMaCa() + " | Đã nhận lúc " + ca->layGioVao());
  }

  bool roiPhien(const std::string &maNV) {
    if (!dangTrongCa()) return true;
    std::cout << "\n\t\t[1] Kết ca và đăng xuất   [2] Tạm đăng xuất"
              << "\n\t\t[0] Quay lại ca đang làm\n\t\t>> ";
    const int ch = TienIchConsole::docPhimDon();
    if (ch == '1') {
      if (!dichVu.ketCa(maCaTrongPhien, maNV, TienIchNgay::layNgayHienTaiISO(), TienIchNgay::layGioHienTai())) {
        TienIchConsole::hienThiLoi("Chưa lưu được giờ ra. Thử lại hoặc tạm đăng xuất để quản trị viên xác minh.");
        TienIchConsole::choPhimBatKy();
        return false;
      }
    } else if (ch != '2') {
      return false;
    }
    maCaTrongPhien.clear();
    return true;
  }

  int demChoXacMinh() const {
    const auto ngay = TienIchNgay::layNgayHienTaiISO(), gio = TienIchNgay::layGioHienTai();
    int dem = 0;
    for (const auto &ca : dichVu.layDanhSachCa())
      if (DichVuCaTruc::canXacMinh(ca, ngay, gio)) ++dem;
    return dem;
  }

  void doiSoat(const std::string &maQuanTri) {
    while (true) {
      const auto ngay = TienIchNgay::layNgayHienTaiISO(), gio = TienIchNgay::layGioHienTai();
      TienIchConsole::xoaManHinh();
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("XÁC MINH CHẤM CÔNG");
      TienIchConsole::veKhungDuoi();
      std::vector<CaTruc> choDuyet;
      for (const auto &ca : dichVu.layDanhSachCa())
        if (DichVuCaTruc::canXacMinh(ca, ngay, gio)) choDuyet.push_back(ca);
      for (size_t i = 0; i < choDuyet.size(); ++i) {
        const auto &ca = choDuyet[i];
        std::cout << "\n  [" << i + 1 << "] " << ca.layNgay() << "  " << ca.layTenCa()
                  << "  " << ca.layGioBatDau() << "-" << ca.layGioKetThuc()
                  << "  " << ca.layMaNVThucTe() << "  " << trangThai(ca);
      }
      if (choDuyet.empty()) std::cout << "\n  Không có ca chờ xác minh.";
      const auto chon = nhap("Chọn số thứ tự ca, [N] xác nhận ngày rạp nghỉ, [0] quay lại:");
      if (HoTroNhapLieuUI::laLenhHuy(chon)) return;
      if (chon == "N" || chon == "n") {
        const auto ngayNghi = nhap("Ngày rạp nghỉ (YYYY-MM-DD):");
        if (HoTroNhapLieuUI::laLenhHuy(ngayNghi)) continue;
        const auto lyDo = nhap("Lý do (0 để hủy):");
        if (HoTroNhapLieuUI::laLenhHuy(lyDo)) continue;
        std::vector<std::string> caCoHoaDon;
        for (const auto &ca : dichVu.layDanhSachCaTheoNgay(ngayNghi))
          if (datVe.coHoaDonCa(ca.layMaCa())) caCoHoaDon.push_back(ca.layMaCa());
        const auto dem = dichVu.xacNhanRapNghi(ngayNghi, maQuanTri, lyDo, caCoHoaDon);
        if (dem < 0) TienIchConsole::hienThiLoi("Ngày hoặc lý do không hợp lệ, hoặc chưa lưu được.");
        else TienIchConsole::hienThiThanhCong("Đã ghi nghỉ " + std::to_string(dem) + " ca. Ca có chấm công hoặc doanh thu cần kiểm tra riêng.");
      } else {
        int idx = -1;
        if (!HoTroNhapLieuUI::phanTichChiSoChon(chon, choDuyet.size(), idx)) continue;
        const auto &ca = choDuyet[idx];
        auto maNV = ca.layMaNVThucTe(), vao = ca.layGioVao();
        if (vao.empty()) {
          std::cout << "\n  Nhân viên hiện có:";
          for (const auto *nv : nguoiDung.layDanhSachNhanVien())
            std::cout << "\n    " << nv->layMa() << " - " << nv->layHoTen();
          maNV = nhap("Mã nhân viên thực sự làm ca (0 để hủy):");
          if (HoTroNhapLieuUI::laLenhHuy(maNV)) continue;
          const auto nhanVien = nguoiDung.layDanhSachMaNhanVien();
          if (std::find(nhanVien.begin(), nhanVien.end(), maNV) == nhanVien.end()) {
            TienIchConsole::hienThiLoiTamThoi("Mã nhân viên không hợp lệ.", 1000);
            continue;
          }
          vao = nhap("Giờ vào thực tế (HH:MM):");
          if (HoTroNhapLieuUI::laLenhHuy(vao)) continue;
        } else {
          std::cout << "\n  Đã ghi giờ vào " << vao << " cho " << maNV;
        }
        const auto ra = nhap("Giờ ra thực tế (HH:MM):");
        if (HoTroNhapLieuUI::laLenhHuy(ra)) continue;
        const auto lyDo = nhap("Lý do hoặc căn cứ xác minh (0 để hủy):");
        if (HoTroNhapLieuUI::laLenhHuy(lyDo)) continue;
        if (maNV != ca.layMaNVThucTe() && datVe.coHoaDonCa(ca.layMaCa()))
          TienIchConsole::hienThiLoi("Chưa thể đổi người khi có hóa đơn liên quan hoặc chưa đọc được hóa đơn.");
        else if (dichVu.xacMinhCa(ca.layMaCa(), maNV, vao, ra, maQuanTri, lyDo))
          TienIchConsole::hienThiThanhCong("Đã lưu chấm công cho " + maNV + ".");
        else TienIchConsole::hienThiLoi("Chưa lưu được. Kiểm tra giờ thực tế, nhân viên và trạng thái ca.");
      }
      TienIchConsole::choPhimBatKy();
    }
  }
};

#endif

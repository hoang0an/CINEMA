#ifndef GIAODIENDATVE_H
#define GIAODIENDATVE_H

#include "../dichvu/DichVuCaTruc.h"
#include "../dichvu/DichVuDatVe.h"
#include "../dichvu/DichVuPhim.h"
#include "../models/NguoiDung.h"
#include "../tienich/TienIchNgay.h"
#include "HoTroNhapLieuUI.h"
#include "TienIchConsole.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

class GiaoDienDatVe {
private:
  DichVuPhim &dvPhim;
  DichVuDatVe &dvDatVe;
  DichVuCaTruc &dvCaTruc;

public:
  GiaoDienDatVe(DichVuPhim &phim, DichVuDatVe &datVe, DichVuCaTruc &caTruc)
      : dvPhim(phim), dvDatVe(datVe), dvCaTruc(caTruc) {}

  void thucHienDatVe(NguoiDung *nguoiDungHienTai, const std::string &maSCGoiY = "") {
    if (dvDatVe.coKhoaGhi()) {
      TienIchConsole::hienThiLoi("Hệ thống đang khóa bán vé do lỗi đối soát/dữ liệu. Kiểm tra dữ liệu trước khi tiếp tục!");
      TienIchConsole::choPhimBatKy();
      return;
    }
    std::string maSC = maSCGoiY;
    if (maSC.empty()) {
      printf("\n\t\tNhập mã suất chiếu - ví dụ: 01, 30-01 - hoặc [0] để Quay lại: ");
      std::getline(std::cin, maSC);
      std::string sTrim = TienIchConsole::trim(maSC);
      if (HoTroNhapLieuUI::laLenhHuy(sTrim)) {
        return;
      }
    }

    SuatChieu *sc = dvDatVe.timSuatChieu(maSC);
    if (sc == nullptr) {
      TienIchConsole::hienThiLoiTamThoi("Không tìm thấy suất chiếu nào khớp!", 1000);
      return;
    }

    if (!dvDatVe.kiemTraThoiGianBan(sc)) {
      TienIchConsole::choPhimBatKy();
      return;
    }

    PhongChieu *phong = sc->layPhongChieu();
    if (phong == nullptr) {
      TienIchConsole::hienThiLoiTamThoi("Lỗi phòng chiếu không khả dụng!", 1000);
      return;
    }

    std::vector<std::pair<int, int>> dsGheChon;
    while (true) {
      TienIchConsole::xoaManHinh();
      phong->hienThiSoDo();

      printf("\n\t\t--------------------------------------------------");
      printf("\n\t\tĐANG ĐẶT VÉ : [%s] %s", sc->layMaSuatChieu().c_str(), sc->layTenPhim().c_str());
      printf("\n\t\tSuất chiếu   : %s  |  Ngày: %s",
             sc->layGioChieu().c_str(),
             TienIchNgay::dinhDangHienThi(sc->layNgayChieu()).c_str());
      printf("\n\t\tPhòng chiếu  : %s", phong->layTenPhong().c_str());
      printf("\n\t\tQuy tắc rạp  : Đặt tối đa 8 ghế LIỀN KỀ - ví dụ: B3, B3 B4, A3 A4 B4");
      printf("\n\t\t--------------------------------------------------");

      printf("\n\t\tNhập mã ghế muốn đặt - ví dụ: a2 a3 a4 b4 - hoặc [0] để HỦY BỎ: ");
      std::string inputGhe;
      std::getline(std::cin, inputGhe);

      dsGheChon.clear();
      std::string thongBaoLoi;
      int res = TienIchConsole::phanTichDanhSachMaGhe(inputGhe, dsGheChon, thongBaoLoi,
                                                      phong->laySoHang(), phong->laySoCot(),
                                                      TienIchConsole::MAX_VE_MAC_DINH);
      if (res == 0) {
        TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thao tác đặt vé! Dữ liệu được bảo toàn nguyên vẹn.", 1000);
        return;
      }

      if (res == -1) {
        TienIchConsole::hienThiLoiTamThoi(thongBaoLoi, 1800);
        continue;
      }

      bool biTrung = false;
      for (const auto &g : dsGheChon) {
        if (phong->kiemTraGheDaDat(g.first, g.second)) {
          char errBuf[128];
          snprintf(errBuf, sizeof(errBuf), "Ghế [%c%d] đã có người đặt trước! Vui lòng chọn dãy ghế khác.",
                   (char)('A' + g.first), g.second + 1);
          TienIchConsole::hienThiLoiTamThoi(errBuf, 1800);
          biTrung = true;
          break;
        }
      }
      if (biTrung) continue;

      break;
    }

    std::string chuoiDanhSachGhe = "";
    double tongTienDuKien = 0.0;
    for (size_t i = 0; i < dsGheChon.size(); i++) {
      if (i > 0) chuoiDanhSachGhe += ", ";
      char chuH = (char)('A' + dsGheChon[i].first);
      chuoiDanhSachGhe += std::string(1, chuH) + std::to_string(dsGheChon[i].second + 1);
      tongTienDuKien += phong->layGiaGhe(dsGheChon[i].first, dsGheChon[i].second);
    }

    printf("\n\t\t==================================================");
    printf("\n\t\tXÁC NHẬN GIAO DỊCH:");
    printf("\n\t\t  • Phim       : %s", sc->layTenPhim().c_str());
    printf("\n\t\t  • Suất chiếu : %s - %s", sc->layGioChieu().c_str(), TienIchNgay::dinhDangHienThi(sc->layNgayChieu()).c_str());
    printf("\n\t\t  • Phòng chiếu: %s", phong->layTenPhong().c_str());
    printf("\n\t\t  • Ghế đã chọn: %s - %zu vé", chuoiDanhSachGhe.c_str(), dsGheChon.size());
    printf("\n\t\t  • TỔNG TIỀN  : %s VNĐ", TienIchConsole::dinhDangTien(tongTienDuKien).c_str());
    printf("\n\t\t==================================================");
    printf("\n\t\tXác nhận thanh toán & in hóa đơn? [1/Y]: Đồng ý  |  [0/Khác]: Hủy bỏ: ");

    int xn = TienIchConsole::docPhimDon();
    if (xn != '1' && xn != 'y' && xn != 'Y') {
      TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thao tác đặt vé! Ghế vẫn giữ trạng thái trống.", 1000);
      return;
    }

    TienIchConsole::xoaManHinh();

    std::string ngayLap = TienIchNgay::dinhDangHienThi(TienIchNgay::layNgayHienTaiISO());
    std::string tenNV = (nguoiDungHienTai != nullptr) ? nguoiDungHienTai->layHoTen() : "Nhân viên quầy";

    const auto maNV = (nguoiDungHienTai != nullptr) ? nguoiDungHienTai->layMa() : "";
    const auto gioLap = TienIchNgay::layGioHienTai();
    const auto ca = dvCaTruc.timCaDangLam(maNV, TienIchNgay::layNgayHienTaiISO(), gioLap);
    const auto maCa = ca ? ca->layMaCa() : "";
    if (dvDatVe.datNhieuVe(sc->layMaSuatChieu(), dsGheChon, tenNV, ngayLap, maNV, maCa, gioLap)) {
      TienIchConsole::hienThiThanhCong("Giao dịch đặt vé hoàn tất! Hóa đơn đã được lập thành công.");
      if (!dvDatVe.dongBoDoanhThuCa(dvCaTruc))
        TienIchConsole::hienThiLoi("Vé đã lưu, nhưng chưa cập nhật được doanh thu ca. Không bán lại giao dịch này; đối soát khi mở lại ứng dụng.");
      if (!ca) TienIchConsole::hienThiLoi("Chưa có ca đang chấm công trong khung giờ này. Giao dịch đã ghi vào doanh số ngày.");
    }
    TienIchConsole::choPhimBatKy();
  }

  void xemLichChieuInteractive(NguoiDung *nguoiDungHienTai, bool cheDoAdmin = false) {
    int offsetTuan = 0;

    while (true) {
      TienIchConsole::xoaManHinh();
      std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
      int thuHienTai = TienIchNgay::layChiSoThu(ngayHienTai);

      std::vector<std::string> dsNgayTrongTuan;

      if (offsetTuan == 0) {
        int soNgayConLai = (thuHienTai == 0) ? 1 : (7 - thuHienTai + 1);
        for (int d = 0; d < soNgayConLai; d++) {
          dsNgayTrongTuan.push_back(TienIchNgay::congNgay(ngayHienTai, d));
        }
      } else {
        int ngayDenCN = (thuHienTai == 0) ? 0 : (7 - thuHienTai);
        std::string ngayT2TuanSau = TienIchNgay::congNgay(ngayHienTai, ngayDenCN + 1);
        for (int d = 0; d < 7; d++) {
          dsNgayTrongTuan.push_back(TienIchNgay::congNgay(ngayT2TuanSau, d));
        }
      }

      printf("\n");
      TienIchConsole::veKhungTren();
      std::string tieuDeTuan = (offsetTuan == 0) ? "LỊCH CHIẾU - TUẦN HIỆN TẠI" : "LỊCH CHIẾU - TUẦN TIẾP THEO";
      TienIchConsole::veDongGiua(tieuDeTuan);
      TienIchConsole::veDong("Tự sinh: hôm nay đến " + TienIchNgay::dinhDangHienThi(
          TienIchNgay::congNgay(ngayHienTai, DichVuDatVe::soNgayPhuLich() - 1)));
      TienIchConsole::veDong("Ngoài phạm vi này chỉ xem lịch đã có.");
      if (!dsNgayTrongTuan.empty()) {
        std::string phamViTuan = "  Khoảng: " + TienIchNgay::layNhanNgayKemThu(dsNgayTrongTuan.front()) +
                                 " đến " + TienIchNgay::layNhanNgayKemThu(dsNgayTrongTuan.back());
        TienIchConsole::veDong(phamViTuan);
      }
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();

      for (size_t i = 0; i < dsNgayTrongTuan.size(); i++) {
        char mucNgay[128];
        snprintf(mucNgay, sizeof(mucNgay), "  [%d] Xem lịch: %s",
                 (int)(i + 1),
                 TienIchNgay::layNhanNgayKemThu(dsNgayTrongTuan[i]).c_str());
        TienIchConsole::veDong(mucNgay);
      }

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungGiua();
      if (offsetTuan == 0) {
        TienIchConsole::veDong("[W]: Xem tuần tiếp theo >>");
      } else {
        TienIchConsole::veDong("[Q]: << Quay lại tuần hiện tại");
      }
      TienIchConsole::veDong("[0]: Quay lại Menu chính hoặc Esc");
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn [1-%d, W, Q, 0/Esc]: ", (int)dsNgayTrongTuan.size());
      int ch = TienIchConsole::docPhimDon();

      if (ch == '0' || ch == 27) {
        break;
      } else if (ch == 'w' || ch == 'W') {
        offsetTuan = 1;
      } else if (ch == 'q' || ch == 'Q') {
        offsetTuan = 0;
      } else if (ch >= '1' && ch <= '7') {
        int idx = ch - '1';
        if (idx >= 0 && idx < (int)dsNgayTrongTuan.size()) {
          std::string ngayDuocChon = dsNgayTrongTuan[idx];
          TienIchConsole::xoaManHinh();
          dvDatVe.hienThiLichChieuTheoNgay(ngayDuocChon, &dvPhim.layDanhSach());

          if (cheDoAdmin) {
            std::cout << "\n\t\t[1]: Xem sơ đồ & công suất ghế  |  [Khác]: Quay lại: ";
          } else {
            std::cout << "\n\t\t[1]: Chọn suất & Đặt vé  |  [2]: Xem sơ đồ ghế  |  [Khác]: Quay lại: ";
          }
          const int luaChon = TienIchConsole::docPhimDon();
          const bool datVe = !cheDoAdmin && luaChon == '1';
          const bool xemSoDo = luaChon == (cheDoAdmin ? '1' : '2');
          if (!datVe && !xemSoDo) continue;

          const char *mucDich = datVe ? " muốn đặt" : (cheDoAdmin ? "" : " muốn xem sơ đồ");
          printf("\n\t\tNhập mã suất chiếu%s hoặc [0] để quay lại - ví dụ 01: ", mucDich);
          std::string maSC;
          std::getline(std::cin, maSC);
          maSC = TienIchConsole::catKhoangTrang(maSC);
          if (HoTroNhapLieuUI::laLenhHuy(maSC)) continue;

          SuatChieu *sc = dvDatVe.timSuatChieu(maSC, ngayDuocChon);
          if (sc == nullptr || (xemSoDo && sc->layPhongChieu() == nullptr)) {
            TienIchConsole::hienThiLoiTamThoi(datVe ? "Không tìm thấy suất chiếu nào khớp!"
                                                    : "Không tìm thấy suất chiếu!", 1000);
          } else if (datVe) {
            thucHienDatVe(nguoiDungHienTai, sc->layMaSuatChieu());
          } else {
            TienIchConsole::xoaManHinh();
            sc->layPhongChieu()->hienThiSoDo();
            TienIchConsole::choPhimBatKy();
          }
        }
      }
    }
  }
};

#endif // GIAODIENDATVE_H

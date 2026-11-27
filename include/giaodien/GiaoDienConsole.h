#ifndef GIAODIENCONSOLE_H
#define GIAODIENCONSOLE_H

#include "../dichvu/DichVuCaTruc.h"
#include "../dichvu/DichVuDatVe.h"
#include "../dichvu/DichVuLichMau.h"
#include "../dichvu/DichVuNguoiDung.h"
#include "../dichvu/DichVuPhim.h"
#include "../luutru/QuanLyFile.h"
#include "../models/NguoiDung.h"
#include "../tienich/TienIchNgay.h"
#include "GiaoDienBaoCao.h"
#include "GiaoDienCaTruc.h"
#include "GiaoDienChamCong.h"
#include "GiaoDienDatVe.h"
#include "GiaoDienNhanSu.h"
#include "GiaoDienPhim.h"
#include "TienIchConsole.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

class GiaoDienConsole {
private:
  DichVuPhim dvPhim;
  DichVuDatVe dvDatVe;
  DichVuCaTruc dvCaTruc;
  DichVuLichMau dvLichMau;
  DichVuNguoiDung dvNguoiDung;
  NguoiDung *nguoiDungHienTai;
  int soLanDangNhapSai = 0;
  GiaoDienPhim gdPhim;
  GiaoDienDatVe gdDatVe;
  GiaoDienCaTruc gdCaTruc;
  GiaoDienNhanSu gdNhanSu;
  GiaoDienBaoCao gdBaoCao;
  GiaoDienChamCong gdChamCong;

public:
  GiaoDienConsole(const GiaoDienConsole &) = delete;
  GiaoDienConsole &operator=(const GiaoDienConsole &) = delete;

  GiaoDienConsole()
      : nguoiDungHienTai(nullptr),
        gdPhim(dvPhim, dvDatVe),
        gdDatVe(dvPhim, dvDatVe, dvCaTruc),
        gdCaTruc(dvCaTruc, dvLichMau, dvNguoiDung, dvDatVe),
        gdNhanSu(dvNguoiDung, dvCaTruc, dvLichMau, dvDatVe, gdCaTruc),
        gdBaoCao(dvDatVe, dvCaTruc), gdChamCong(dvCaTruc, dvNguoiDung, dvDatVe) {
    const bool napPhimOK = QuanLyFile::docDanhSachPhim("dulieu/phim.txt", dvPhim.layDanhSach());
    dvPhim.datDuLieuHopLe(napPhimOK);
    if (!napPhimOK) {
      TienIchConsole::hienThiLoi("Không đọc được đầy đủ danh sách phim. Đã khóa lưu phim; kiểm tra dulieu/phim.txt.");
      TienIchConsole::choPhimBatKy();
    }
    if (!dvNguoiDung.docDanhSach("dulieu/nguoidung.txt")) {
      TienIchConsole::hienThiLoi("Không đọc được đầy đủ tài khoản người dùng. Đã khóa lưu tài khoản; kiểm tra dulieu/nguoidung.txt.");
      TienIchConsole::choPhimBatKy();
    }

    const std::vector<std::string> dsMaNV = dvNguoiDung.layDanhSachMaNhanVien();
    const bool nguoiDungOK = dvNguoiDung.duLieuCoHopLe();

    // Khởi tạo ca trực và đối soát doanh thu
    if (!dvCaTruc.docDanhSach("dulieu/catruc.txt", dsMaNV, nguoiDungOK)) {
      TienIchConsole::hienThiLoi("Không đọc được đầy đủ ca trực. Đã khóa ghi ca để tránh mất dữ liệu.");
      TienIchConsole::choPhimBatKy();
    }

    // Nạp lịch tuần chuẩn cho rạp
    if (!dvLichMau.docDanhSach("dulieu/catruc_mau.txt", dsMaNV, nguoiDungOK)) {
      TienIchConsole::hienThiLoi("Không đọc/lưu được lịch mẫu. Đã khóa chỉnh sửa lịch mẫu; kiểm tra dữ liệu trước khi phân công.");
      TienIchConsole::choPhimBatKy();
    }

    // Nạp lịch chiếu bền vững từ file suatchieu.txt (nếu chưa có sẽ tự sinh 7 ngày)
    dvDatVe.khoiTaoLichChieu("dulieu/suatchieu.txt", dvPhim.layDanhSach());

    // Nạp lịch sử hóa đơn và vé bán từ file hoadon.txt
    if (!dvDatVe.docDanhSachHoaDon("dulieu/hoadon.txt")) {
      TienIchConsole::hienThiLoi("Không đọc được đầy đủ hóa đơn. Đã khóa bán vé; kiểm tra dữ liệu trước khi mở lại.");
      TienIchConsole::choPhimBatKy();
    } else {
      const auto lech = dvDatVe.kiemTraDoiSoat();
      if (!lech.empty()) {
        TienIchConsole::hienThiLoi("Có " + std::to_string(lech.size()) + " vé lệch lịch/ghế. Xem chi tiết trong thông báo bên dưới; không tự sửa lịch sử.");
        for (const auto &dong : lech) std::cerr << dong << "\n";
        TienIchConsole::choPhimBatKy();
      }
      if (!dvDatVe.dongBoDoanhThuCa(dvCaTruc)) {
        TienIchConsole::hienThiLoi("Chưa đồng bộ được doanh thu ca từ hóa đơn. Kiểm tra file ca trực.");
        TienIchConsole::choPhimBatKy();
      }
      if (!dvDatVe.hoanTatKhoiTao(dvPhim.layDanhSach(), napPhimOK)) {
        TienIchConsole::hienThiLoi("Bán vé đang bị khóa: chưa hoàn tất nạp/đối soát/lưu lịch. Kiểm tra dữ liệu và file .blocked trước khi mở lại.");
        TienIchConsole::choPhimBatKy();
      }
    }
  }

  ~GiaoDienConsole() = default;

  bool dangNhap() {
    std::string tk, mk;
    TienIchConsole::xoaManHinh();
    TienIchConsole::inBanner();

    printf("\n");
    if (!TienIchConsole::nhapDangNhapTrongKhung(tk, mk)) {
      return false;
    }

    nguoiDungHienTai = dvNguoiDung.dangNhap(tk, mk);
    if (nguoiDungHienTai != nullptr) {
      soLanDangNhapSai = 0;
      if (nguoiDungHienTai->layVaiTro() == "Nhân viên")
        gdChamCong.nhanHoacTiepTuc(nguoiDungHienTai->layMa(), true);
      TienIchConsole::hienThiThanhCongTamThoi(
          std::string("Xin chào: ") + nguoiDungHienTai->layHoTen() + " (" +
          nguoiDungHienTai->layVaiTro() + ")", 1500);
      return true;
    }

    ++soLanDangNhapSai;
    if (soLanDangNhapSai >= 5 && soLanDangNhapSai % 5 == 0) {
      int giayCho = (soLanDangNhapSai / 5) * 5;
      if (giayCho > 30) giayCho = 30;
      TienIchConsole::hienThiLoi(
          "Đăng nhập sai " + std::to_string(soLanDangNhapSai) +
          " lần liên tiếp! Tạm khóa " + std::to_string(giayCho) + " giây...");
      Sleep(static_cast<DWORD>(giayCho * 1000));
    } else {
      TienIchConsole::hienThiLoiTamThoi("Sai tài khoản hoặc mật khẩu!", 1500);
    }
    return false;
  }

  void menuAdmin() {
    bool dangOTrongMenu = true;
    while (dangOTrongMenu) {
      TienIchConsole::xoaManHinh();
      printf("\n");

      std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
      bool khuyetTT = dvCaTruc.coCaKhuyetThucTe(ngayHienTai);
      bool khuyetMau = dvLichMau.coCaKhuyet();
      bool coKhuyet = khuyetTT || khuyetMau;

      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("MENU QUẢN TRỊ VIÊN");
      TienIchConsole::veDong(std::string("Xin chào: ") +
                             nguoiDungHienTai->layHoTen());

      if (khuyetTT) {
        TienIchConsole::veKhungGiua();
        std::vector<TienIchConsole::DoanMau> dmb;
        dmb.push_back(TienIchConsole::DoanMau("  • [!] CẢNH BÁO: Rạp đang có ca trực bị khuyết!", TienIchConsole::MAU_DO));
        TienIchConsole::veDongNhieuMau(dmb);
      }

      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      if (!dvPhim.layCanhBaoQuota().empty()) {
        TienIchConsole::veDong(dvPhim.layCanhBaoQuota());
        TienIchConsole::veDong("Điều chỉnh danh mục trước khi thêm/mở thêm phim.");
        TienIchConsole::veKhungGiua();
      }
      TienIchConsole::veDong("1. Quản lý danh sách phim");
      TienIchConsole::veDong("2. Thêm phim mới");
      TienIchConsole::veDong("3. Sắp xếp phim theo thời lượng");
      TienIchConsole::veDong("4. Xem lịch chiếu 5 phòng");
      TienIchConsole::veDong("5. Thống kê kinh doanh & doanh thu");

      if (coKhuyet) {
        std::vector<TienIchConsole::DoanMau> dm;
        dm.push_back(TienIchConsole::DoanMau("6. Quản lý tài khoản nhân viên", TienIchConsole::MAU_MAC_DINH));
        dm.push_back(TienIchConsole::DoanMau("        [!] CÓ CA KHUYẾT", TienIchConsole::MAU_DO));
        TienIchConsole::veDongNhieuMau(dm);
      } else {
        TienIchConsole::veDong("6. Quản lý tài khoản nhân viên");
      }

      TienIchConsole::veDong("7. Xác minh chấm công | Chờ xử lý: " + std::to_string(gdChamCong.demChoXacMinh()));
      TienIchConsole::veDong("0. Đăng xuất");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      switch (ch) {
      case '1':
        gdPhim.moQuanLyDanhSachPhim();
        break;
      case '2':
        gdPhim.formThemPhimMoi();
        break;
      case '3':
        gdPhim.sapXepTheoThoiLuong();
        break;
      case '4':
        gdDatVe.xemLichChieuInteractive(nguoiDungHienTai, true);
        break;
      case '5':
        gdBaoCao.menuBaoCaoDoanhThuVaKinhDoanh();
        break;
      case '6':
        gdNhanSu.menuQuanLyNhanVien(nguoiDungHienTai);
        break;
      case '7':
        gdChamCong.doiSoat(nguoiDungHienTai->layMa());
        break;
      case '0':
      case 27:
        TienIchConsole::hienThiThanhCongTamThoi("Đăng xuất thành công!", 800);
        dangOTrongMenu = false;
        break;
      default:
        break;
      }
    }
  }

  void menuNhanVien() {
    bool dangOTrongMenu = true;
    while (dangOTrongMenu) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("MENU NHÂN VIÊN BÁN VÉ");
      std::string dongXinChao = std::string("Thu ngân: ") + nguoiDungHienTai->layHoTen() +
                                "  |  Ngày trực: " + TienIchNgay::dinhDangHienThi(TienIchNgay::layNgayHienTaiISO());
      TienIchConsole::veDong(dongXinChao);
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      TienIchConsole::veDong("1. Bán vé tại quầy");
      if (gdChamCong.dangTrongCa()) gdChamCong.hienCaTrongPhien();
      else TienIchConsole::veDong("2. Nhận ca đang được phân công");
      TienIchConsole::veDong("0. Đăng xuất");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      switch (ch) {
      case '1':
        gdDatVe.xemLichChieuInteractive(nguoiDungHienTai, false);
        break;
      case '2':
        gdChamCong.nhanHoacTiepTuc(nguoiDungHienTai->layMa(), false);
        break;

      case '0':
      case 27:
        if (!gdChamCong.roiPhien(nguoiDungHienTai->layMa())) break;
        TienIchConsole::hienThiThanhCongTamThoi("Đã đăng xuất.", 800);
        dangOTrongMenu = false;
        break;

      default:
        break;
      }
    }
  }

  void chay() {
    bool dangChay = true;
    while (dangChay) {
      if (dangNhap()) {
        if (nguoiDungHienTai->layVaiTro() == "Quản trị viên") {
          menuAdmin();
        } else if (nguoiDungHienTai->layVaiTro() == "Nhân viên") {
          menuNhanVien();
        }
        nguoiDungHienTai = nullptr;
      } else {
        if (std::cin.eof()) {
          dangChay = false;
          break;
        }
        while (true) {
          TienIchConsole::xoaManHinh();
          printf("\n");
          TienIchConsole::veKhungTren();
          TienIchConsole::veDongGiua("ĐĂNG NHẬP THẤT BẠI");
          TienIchConsole::veKhungGiua();
          TienIchConsole::veDongTrong();
          TienIchConsole::veDong("1. Thử đăng nhập lại");
          TienIchConsole::veDong("0. Thoát chương trình");
          TienIchConsole::veDongTrong();
          TienIchConsole::veKhungDuoi();

          printf("\n\t\t>> Nhấn phím để chọn: [1]: Thử lại | [0/Esc]: Thoát: ");
          int ch = TienIchConsole::docPhimDon();
          if (ch == '1') {
            dangChay = true;
            break;
          } else if (ch == '0' || ch == 27) {
            dangChay = false;
            break;
          }
        }
      }
    }

    TienIchConsole::xoaManHinh();
    printf("\n");
    TienIchConsole::veKhungTren();
    TienIchConsole::veDongTrong();
    TienIchConsole::veDongGiua("CẢM ƠN BẠN ĐÃ SỬ DỤNG HỆ THỐNG RẠP PHIM!");
    TienIchConsole::veDongTrong();
    TienIchConsole::veKhungDuoi();
    printf("\n");
  }
};

#endif // GIAODIENCONSOLE_H

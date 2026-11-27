#ifndef GIAODIENNHANSU_H
#define GIAODIENNHANSU_H

#include "../dichvu/DichVuCaTruc.h"
#include "../dichvu/DichVuDatVe.h"
#include "../dichvu/DichVuLichMau.h"
#include "../dichvu/DichVuNguoiDung.h"
#include "../luutru/QuanLyFile.h"
#include "../models/NguoiDung.h"
#include "../tienich/TienIchNgay.h"
#include "GiaoDienCaTruc.h"
#include "TienIchConsole.h"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

class GiaoDienNhanSu {
private:
  DichVuNguoiDung &dvNguoiDung;
  DichVuCaTruc &dvCaTruc;
  DichVuLichMau &dvLichMau;
  DichVuDatVe &dvDatVe;
  GiaoDienCaTruc &gdCaTruc;

public:
  GiaoDienNhanSu(DichVuNguoiDung &nguoiDung, DichVuCaTruc &caTruc,
                 DichVuLichMau &lichMau, DichVuDatVe &datVe,
                 GiaoDienCaTruc &caTrucUI)
      : dvNguoiDung(nguoiDung), dvCaTruc(caTruc), dvLichMau(lichMau),
        dvDatVe(datVe), gdCaTruc(caTrucUI) {}

  void manHinhDoiSoatVaThanhToanLuong(NguoiDung *nd) {
    if (nd == nullptr) return;

    int trang = 0;
    bool chiChuaTra = false;
    const int SO_CA_MOI_TRANG = 5;

    while (true) {
      TienIchConsole::xoaManHinh();
      printf("\n");

      std::vector<CaTruc> dsCa = dvCaTruc.layLichSuCaNhanVien(nd->layMa(), chiChuaTra);
      int soCaChuaTra = 0, soCaDaTra = 0;
      double tienChuaTra = 0.0, tienDaTra = 0.0;
      dvCaTruc.tinhLuongNhanVien(nd->layMa(), soCaChuaTra, tienChuaTra, soCaDaTra, tienDaTra);

      int tongSoCa = (int)dsCa.size();
      int tongTrang = (tongSoCa <= 0) ? 1 : ((tongSoCa + SO_CA_MOI_TRANG - 1) / SO_CA_MOI_TRANG);
      if (trang >= tongTrang) trang = tongTrang - 1;
      if (trang < 0) trang = 0;

      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("ĐỐI SOÁT VÀ THANH TOÁN LƯƠNG");
      std::string thongTinNV = "Nhân viên: " + nd->layHoTen() + " - Mã: " + nd->layMa();
      TienIchConsole::veDong(thongTinNV);
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();

      if (dsCa.empty()) {
        if (chiChuaTra) {
          TienIchConsole::veDong("  Không có ca làm việc nào đang chờ thanh toán.");
        } else {
          TienIchConsole::veDong("  Chưa có dữ liệu ca làm việc của nhân viên này.");
        }
        TienIchConsole::veDongTrong();
      } else {
        int batDau = trang * SO_CA_MOI_TRANG;
        int ketThuc = std::min(batDau + SO_CA_MOI_TRANG, tongSoCa);

        for (int i = batDau; i < ketThuc; i++) {
          const auto &ca = dsCa[i];
          char b1[128], bGio[128], bThu[128];
          snprintf(b1, sizeof(b1), "  %d. %s: %s",
                   (i + 1),
                   TienIchNgay::dinhDangHienThi(ca.layNgay()).c_str(),
                   ca.layTenCa().c_str());
          TienIchConsole::veDong(b1);

          snprintf(bGio, sizeof(bGio), "     Khung giờ      : %s đến %s",
                   ca.layGioBatDau().c_str(),
                   ca.layGioKetThuc().c_str());
          TienIchConsole::veDong(bGio);
          TienIchConsole::veDong("     Chấm công: " + GiaoDienChamCong::trangThai(ca));
          TienIchConsole::veDong("     Tiền công: " + TienIchConsole::dinhDangTien(ca.tienCong()) + " VNĐ");
          if (ca.giamNuaLuong()) {
            const int vao = TienIchNgay::chuyenGioThanhPhut(ca.layGioVao());
            const int ra = TienIchNgay::chuyenGioThanhPhut(ca.layGioRa());
            if (vao - TienIchNgay::chuyenGioThanhPhut(ca.layGioBatDau()) > 10)
              TienIchConsole::veDong("     Vào trễ quá 10 phút");
            if (TienIchNgay::chuyenGioThanhPhut(ca.layGioKetThuc()) - ra > 10)
              TienIchConsole::veDong("     Về sớm quá 10 phút");
          }

          snprintf(bThu, sizeof(bThu), "     Doanh thu ca   : %s VNĐ",
                   TienIchConsole::dinhDangTien(ca.layDoanhThu()).c_str());
          TienIchConsole::veDong(bThu);

          std::vector<TienIchConsole::DoanMau> cacDoan;
          cacDoan.push_back(TienIchConsole::DoanMau("     Trạng thái     : ", TienIchConsole::MAU_MAC_DINH));
          if (ca.layTrangThaiLuong() == 0) {
            cacDoan.push_back(TienIchConsole::DoanMau("Chưa thanh toán", TienIchConsole::MAU_DO));
          } else {
            cacDoan.push_back(TienIchConsole::DoanMau("Đã thanh toán", TienIchConsole::MAU_DANG_CHIEU));
          }
          TienIchConsole::veDongNhieuMau(cacDoan);

          if (ca.coLamThay()) {
            std::string noteThay = "     * Trực thay cho nhân viên: " + ca.layMaNVPhanCong();
            TienIchConsole::veDong(noteThay);
          }

          if (i + 1 < ketThuc) {
            TienIchConsole::veDuongKe();
          }
        }
      }

      TienIchConsole::veKhungGiua();
      char bNav[128];
      snprintf(bNav, sizeof(bNav), "Trang %d/%d  |  [N]: Trang sau  |  [P]: Trang trước",
               trang + 1, tongTrang);
      TienIchConsole::veDong(bNav);
      if (chiChuaTra) {
        TienIchConsole::veDong("[T]: Đang xem: Chỉ ca chưa thanh toán");
      } else {
        TienIchConsole::veDong("[T]: Đang xem: Toàn bộ lịch sử ca");
      }

      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      char bSummary1[128], bSummary2[128];
      snprintf(bSummary1, sizeof(bSummary1), "  Tổng số ca chưa thanh toán : %d ca", soCaChuaTra);
      snprintf(bSummary2, sizeof(bSummary2), "  Tiền lương cần thanh toán  : %s VNĐ",
               TienIchConsole::dinhDangTien(tienChuaTra).c_str());
      TienIchConsole::veDong(bSummary1);
      TienIchConsole::veDong(bSummary2);

      std::vector<TienIchConsole::DoanMau> doanTT;
      doanTT.push_back(TienIchConsole::DoanMau("  Trạng thái công nợ         : ", TienIchConsole::MAU_MAC_DINH));
      if (soCaChuaTra > 0) {
        doanTT.push_back(TienIchConsole::DoanMau("Chưa thanh toán", TienIchConsole::MAU_DO));
      } else {
        doanTT.push_back(TienIchConsole::DoanMau("Không có khoản chờ trả", TienIchConsole::MAU_DANG_CHIEU));
      }
      TienIchConsole::veDongNhieuMau(doanTT);
      TienIchConsole::veDong("  Chỉ quyết toán ca đã đủ căn cứ tính công.");

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("1. Xác nhận thanh toán lương");
      TienIchConsole::veDong("0. Quay lại");
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      if (ch == 'n' || ch == 'N') {
        if (trang + 1 < tongTrang) trang++;
      } else if (ch == 'p' || ch == 'P') {
        if (trang > 0) trang--;
      } else if (ch == 't' || ch == 'T') {
        chiChuaTra = !chiChuaTra;
        trang = 0;
      } else if (ch == '1') {
        if (!dvCaTruc.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa quyết toán lương do file catruc.txt lỗi!");
          TienIchConsole::choPhimBatKy();
          continue;
        }
        if (soCaChuaTra <= 0) {
          TienIchConsole::hienThiLoi("Nhân viên hiện không có ca làm việc nào cần thanh toán!");
          TienIchConsole::choPhimBatKy();
        } else {
          printf("\n\t\tXác nhận thanh toán %s VNĐ cho nhân viên %s? [1/Y]: Đồng ý | [0/Khác]: Hủy: ",
                 TienIchConsole::dinhDangTien(tienChuaTra).c_str(), nd->layHoTen().c_str());
          int xn = TienIchConsole::docPhimDon();
          if (xn == '1' || xn == 'y' || xn == 'Y') {
            if (dvCaTruc.thanhToanLuongNhanVien(nd->layMa()) < 0)
              TienIchConsole::hienThiLoi("Không lưu được thanh toán. Trạng thái lương được giữ nguyên.");
            else
              TienIchConsole::hienThiThanhCong("Đã lưu quyết toán lương thành công.");
            Sleep(1000);
          } else {
            TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thao tác thanh toán lương.", 800);
          }
        }
      } else if (ch == '0' || ch == 27) {
        break;
      }
    }
  }

  void xemChiTietNhanVien(NguoiDung *nd, NguoiDung *nguoiDungHienTai) {
    if (nd == nullptr) return;

    bool dangXem = true;
    while (dangXem) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("THÔNG TIN CHI TIẾT NHÂN VIÊN");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();

      TienIchConsole::veDong("  Mã nhân viên  : " + nd->layMa());
      TienIchConsole::veDong("  Họ và tên     : " + nd->layHoTen());
      TienIchConsole::veDong("  Tên đăng nhập : " + nd->layTaiKhoan());
      TienIchConsole::veDong("  Vai trò       : " + nd->layVaiTro());
      TienIchConsole::veDong("  Số CCCD       : " + nd->layCCCD());
      TienIchConsole::veDong("  Số điện thoại : " + nd->laySoDienThoai());

      std::string dc = nd->layDiaChi();
      if (TienIchConsole::doDaiHienThi(dc) > 36) {
        std::vector<std::string> dsDong = TienIchConsole::tachDongTuDong(dc, 36);
        for (size_t d = 0; d < dsDong.size(); d++) {
          if (d == 0) {
            TienIchConsole::veDong("  Địa chỉ       : " + dsDong[d]);
          } else {
            TienIchConsole::veDong("                  " + dsDong[d]);
          }
        }
      } else {
        TienIchConsole::veDong("  Địa chỉ       : " + dc);
      }

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("1. Tính và quyết toán lương");
      TienIchConsole::veDong("2. Đổi mật khẩu nhân viên");
      TienIchConsole::veDong("3. Xóa tài khoản nhân viên");
      TienIchConsole::veDong("0. Quay lại danh sách");
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      switch (ch) {
      case '1':
        manHinhDoiSoatVaThanhToanLuong(nd);
        break;

      case '2': {
        if (!dvNguoiDung.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa cập nhật tài khoản do file nguoidung.txt lỗi!");
          TienIchConsole::choPhimBatKy();
          break;
        }
        TienIchConsole::xoaManHinh();
        printf("\n");
        TienIchConsole::veKhungTren();
        TienIchConsole::veDongGiua("ĐỔI MẬT KHẨU NHÂN VIÊN");
        TienIchConsole::veKhungGiua();
        TienIchConsole::veDongTrong();
        TienIchConsole::veDong("  Nhân viên : " + nd->layHoTen() + " [" + nd->layMa() + "]");
        TienIchConsole::veDongTrong();
        TienIchConsole::veKhungDuoi();

        std::string mkMoi;
        std::cout << "\n\t\t>> Nhập mật khẩu mới ([0] hoặc Esc để hủy): ";
        if (!TienIchConsole::nhapMatKhauAn(mkMoi)) {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy đổi mật khẩu.", 800);
          break;
        }
        mkMoi = TienIchConsole::catKhoangTrang(mkMoi);
        if (mkMoi == "0" || mkMoi.empty()) {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy đổi mật khẩu.", 800);
          break;
        }
        if (!QuanLyFile::kiemTraMatKhauHopLe(mkMoi)) {
          TienIchConsole::hienThiLoi("Mật khẩu phải gồm 1-64 ký tự ASCII hiển thị và không chứa '|'!");
          TienIchConsole::choPhimBatKy();
          break;
        }

        if (dvNguoiDung.doiMatKhau(nd, mkMoi)) {
          TienIchConsole::hienThiThanhCong("Đổi mật khẩu tài khoản thành công!");
        } else {
          TienIchConsole::hienThiLoi("Không lưu được mật khẩu; mật khẩu cũ vẫn có hiệu lực.");
        }
        TienIchConsole::choPhimBatKy();
        break;
      }

      case '3': {
        if (!dvNguoiDung.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa xóa tài khoản do file nguoidung.txt lỗi!");
          TienIchConsole::choPhimBatKy();
          break;
        }
        if (nd->layMaVaiTro() == "ADMIN" || (nguoiDungHienTai != nullptr && nd->layMa() == nguoiDungHienTai->layMa())) {
          TienIchConsole::hienThiLoi("Bảo vệ hệ thống: Không được phép xóa tài khoản Quản trị viên!");
          TienIchConsole::choPhimBatKy();
          break;
        }

        printf("\n\t\tBạn có chắc muốn xóa nhân viên [%s] %s không? [1/Y]: Đồng ý | [0/Khác]: Hủy: ",
               nd->layMa().c_str(), nd->layHoTen().c_str());
        int xn = TienIchConsole::docPhimDon();
        if (xn == '1' || xn == 'y' || xn == 'Y') {
          if (dvCaTruc.coThamChieuNhanVien(nd->layMa()) || dvLichMau.coThamChieuNhanVien(nd->layMa()) ||
              dvDatVe.coHoaDonNhanVien(nd->layMa(), nd->layHoTen())) {
            TienIchConsole::hienThiLoi("Không thể xóa nhân viên còn ca trực, lịch mẫu hoặc hóa đơn. Giữ tài khoản để bảo toàn lịch sử và lương.");
            TienIchConsole::choPhimBatKy();
            break;
          }
          if (!dvNguoiDung.xoaNhanVien(nd)) {
            TienIchConsole::hienThiLoi("Không lưu được thay đổi. Nhân viên chưa bị xóa.");
            TienIchConsole::choPhimBatKy();
            break;
          }
          TienIchConsole::hienThiThanhCongTamThoi("Đã xóa tài khoản nhân viên thành công!", 1000);
          dangXem = false;
        } else {
          TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thao tác xóa nhân viên.", 800);
        }
        break;
      }

      case '0':
      case 27:
        dangXem = false;
        break;
      default:
        break;
      }
    }
  }

  void danhSachNhanVienInteractive(NguoiDung *nguoiDungHienTai) {
    int trang = 0;
    const int SO_NV_MOI_TRANG = 5;

    while (true) {
      TienIchConsole::xoaManHinh();
      printf("\n");

      std::vector<NguoiDung *> dsNV = dvNguoiDung.layDanhSachNhanVien();
      int tongNV = (int)dsNV.size();
      int tongTrang = (tongNV <= 0) ? 1 : ((tongNV + SO_NV_MOI_TRANG - 1) / SO_NV_MOI_TRANG);
      if (trang >= tongTrang) trang = tongTrang - 1;
      if (trang < 0) trang = 0;

      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("DANH SÁCH TÀI KHOẢN NHÂN VIÊN");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();

      if (dsNV.empty()) {
        TienIchConsole::veDong("  Hiện chưa có tài khoản nhân viên nào trong hệ thống.");
        TienIchConsole::veDongTrong();
      } else {
        int batDau = trang * SO_NV_MOI_TRANG;
        int ketThuc = std::min(batDau + SO_NV_MOI_TRANG, tongNV);

        for (int i = batDau; i < ketThuc; i++) {
          char buffer[128];
          snprintf(buffer, sizeof(buffer), "  %d. %s: %s - %s",
                   (int)(i - batDau + 1),
                   dsNV[i]->layMa().c_str(),
                   dsNV[i]->layHoTen().c_str(),
                   dsNV[i]->layTaiKhoan().c_str());
          TienIchConsole::veDong(buffer);
        }
      }

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungGiua();
      char bNav[128];
      snprintf(bNav, sizeof(bNav), "Trang %d/%d  |  [N]: Trang sau  |  [P]: Trang trước",
               trang + 1, tongTrang);
      TienIchConsole::veDong(bNav);
      if (!dsNV.empty()) {
        int soHien = std::min(SO_NV_MOI_TRANG, tongNV - trang * SO_NV_MOI_TRANG);
        char bPrompt[128];
        snprintf(bPrompt, sizeof(bPrompt), "Nhấn phím 1-%d để chọn nhân viên, hoặc [0]: Quay lại", soHien);
        TienIchConsole::veDong(bPrompt);
      } else {
        TienIchConsole::veDong("Nhấn [0]: Quay lại");
      }
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      if (ch == '0' || ch == 27) {
        break;
      } else if (ch == 'n' || ch == 'N') {
        if (trang + 1 < tongTrang) trang++;
      } else if (ch == 'p' || ch == 'P') {
        if (trang > 0) trang--;
      } else if (ch >= '1' && ch <= '5') {
        int idx = (ch - '1');
        int viTriThucTe = trang * SO_NV_MOI_TRANG + idx;
        if (viTriThucTe < tongNV) {
          xemChiTietNhanVien(dsNV[viTriThucTe], nguoiDungHienTai);
        }
      }
    }
  }

  void themNhanVienMoi() {
    if (!dvNguoiDung.duLieuCoHopLe()) {
      TienIchConsole::hienThiLoi("Hệ thống đang khóa thêm nhân viên do file nguoidung.txt lỗi!");
      TienIchConsole::choPhimBatKy();
      return;
    }
    TienIchConsole::xoaManHinh();
    printf("\n");
    TienIchConsole::veKhungTren();
    TienIchConsole::veDongGiua("THÊM TÀI KHOẢN NHÂN VIÊN MỚI");
    TienIchConsole::veKhungGiua();
    TienIchConsole::veDongTrong();

    std::string maMoi = dvNguoiDung.sinhMaNhanVienTiepTheo();
    TienIchConsole::veDong("  Mã nhân viên dự kiến : " + maMoi);
    TienIchConsole::veDongTrong();
    TienIchConsole::veKhungDuoi();

    std::string taiKhoan, matKhau, hoTen, cccd, sdt, diaChi;
    std::cout << "\n\t\t>> Nhập tên đăng nhập hoặc [0] để hủy: ";
    if (!std::getline(std::cin, taiKhoan)) return;
    taiKhoan = TienIchConsole::catKhoangTrang(taiKhoan);
    if (taiKhoan == "0" || taiKhoan == "q" || taiKhoan == "Q" || taiKhoan == "huy" || taiKhoan.empty()) {
      TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác thêm nhân viên.", 800);
      return;
    }

    if (!QuanLyFile::kiemTraTaiKhoanHopLe(taiKhoan)) {
      TienIchConsole::hienThiLoi("Tên đăng nhập chỉ gồm 1-30 ký tự ASCII không dấu, không khoảng trắng và không chứa '|'!");
      TienIchConsole::choPhimBatKy();
      return;
    }

    if (dvNguoiDung.daTonTaiTaiKhoan(taiKhoan)) {
      TienIchConsole::hienThiLoi("Tên đăng nhập đã tồn tại trong hệ thống!");
      TienIchConsole::choPhimBatKy();
      return;
    }

    std::cout << "\t\t>> Nhập mật khẩu ban đầu ([0] hoặc Esc để hủy): ";
    if (!TienIchConsole::nhapMatKhauAn(matKhau)) {
      TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác thêm nhân viên.", 800);
      return;
    }
    matKhau = TienIchConsole::catKhoangTrang(matKhau);
    if (matKhau == "0" || matKhau == "q" || matKhau == "Q" || matKhau == "huy") {
      TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác thêm nhân viên.", 800);
      return;
    }
    if (!QuanLyFile::kiemTraMatKhauHopLe(matKhau)) {
      TienIchConsole::hienThiLoi("Mật khẩu phải gồm 1-64 ký tự ASCII hiển thị và không chứa '|'!");
      TienIchConsole::choPhimBatKy();
      return;
    }

    std::cout << "\t\t>> Nhập họ và tên nhân viên hoặc [0] để hủy: ";
    if (!std::getline(std::cin, hoTen)) return;
    hoTen = TienIchConsole::catKhoangTrang(hoTen);
    if (hoTen == "0" || hoTen == "q" || hoTen == "Q" || hoTen == "huy") {
      TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác thêm nhân viên.", 800);
      return;
    }
    hoTen = TienIchConsole::catKhoangTrang(QuanLyFile::khuKyTuPhanCach(hoTen));
    if (hoTen.empty()) {
      TienIchConsole::hienThiLoi("Họ tên không được để trống!");
      TienIchConsole::choPhimBatKy();
      return;
    }

    auto nhapTruongTuyChon = [&](const std::string &loiNhac,
                                 bool (*kiemTra)(const std::string &),
                                 const std::string &loiDinhDang,
                                 std::string &giaTri) -> bool {
      while (true) {
        std::cout << loiNhac;
        if (!std::getline(std::cin, giaTri)) return false;
        giaTri = TienIchConsole::catKhoangTrang(giaTri);
        if (giaTri == "0" || giaTri == "q" || giaTri == "Q" || giaTri == "huy") {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác thêm nhân viên.", 800);
          return false;
        }
        if (giaTri.empty()) {
          giaTri = "Chưa cập nhật";
          return true;
        }
        if (kiemTra(giaTri)) return true;
        TienIchConsole::hienThiLoi(loiDinhDang);
      }
    };

    if (!nhapTruongTuyChon("\t\t>> Nhập số CCCD gồm đúng 12 chữ số, Enter để bỏ qua, hoặc [0] để hủy: ",
                           QuanLyFile::kiemTraCCCDHopLe,
                           "Số CCCD không hợp lệ (cần đúng 12 chữ số)!",
                           cccd)) {
      return;
    }

    if (!nhapTruongTuyChon("\t\t>> Nhập số điện thoại gồm 10 chữ số bắt đầu bằng 0, Enter để bỏ qua, hoặc [0] để hủy: ",
                           QuanLyFile::kiemTraSDTHopLe,
                           "Số điện thoại không hợp lệ (cần đúng 10 chữ số và bắt đầu bằng số 0)!",
                           sdt)) {
      return;
    }

    std::cout << "\t\t>> Nhập địa chỉ liên lạc, Enter để bỏ qua, hoặc [0] để hủy: ";
    if (!std::getline(std::cin, diaChi)) return;
    diaChi = TienIchConsole::catKhoangTrang(diaChi);
    if (diaChi == "0" || diaChi == "q" || diaChi == "Q" || diaChi == "huy") {
      TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác thêm nhân viên.", 800);
      return;
    }
    diaChi = TienIchConsole::catKhoangTrang(QuanLyFile::khuKyTuPhanCach(diaChi));
    if (diaChi.empty()) diaChi = "Chưa cập nhật";

    cccd = QuanLyFile::khuKyTuPhanCach(cccd);
    sdt = QuanLyFile::khuKyTuPhanCach(sdt);

    printf("\n\t\t==================================================");
    printf("\n\t\tXÁC NHẬN THÊM NHÂN VIÊN MỚI:");
    printf("\n\t\t  • Mã nhân viên : %s", maMoi.c_str());
    printf("\n\t\t  • Tên đăng nhập: %s", taiKhoan.c_str());
    printf("\n\t\t  • Họ và tên    : %s", hoTen.c_str());
    printf("\n\t\t  • Số CCCD      : %s", cccd.c_str());
    printf("\n\t\t  • Số điện thoại: %s", sdt.c_str());
    printf("\n\t\t==================================================");
    printf("\n\t\tXác nhận lưu tài khoản nhân viên? [1/Y]: Đồng ý  |  [0/Khác]: Hủy bỏ: ");
    int xn = TienIchConsole::docPhimDon();
    if (xn != '1' && xn != 'y' && xn != 'Y') {
      TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác thêm nhân viên.", 800);
      return;
    }

    if (dvNguoiDung.themNhanVien(maMoi, taiKhoan, matKhau, hoTen, cccd, sdt, diaChi)) {
      TienIchConsole::hienThiThanhCong("Thêm tài khoản nhân viên thành công!");
    } else {
      TienIchConsole::hienThiLoi("Lỗi lưu dữ liệu vào file nguoidung.txt!");
    }
    TienIchConsole::choPhimBatKy();
  }

  void bangTinhLuongNhanVien() {
    TienIchConsole::xoaManHinh();
    printf("\n");
    TienIchConsole::veKhungTren();
    TienIchConsole::veDongGiua("BẢNG TÍNH LƯƠNG NHÂN VIÊN");
    char bGia[128];
    snprintf(bGia, sizeof(bGia), "Đơn giá: %s VNĐ một ca trực",
             TienIchConsole::dinhDangTien(dvCaTruc.layDonGiaCa()).c_str());
    TienIchConsole::veDong(bGia);
    TienIchConsole::veDong("Trễ hoặc về sớm quá 10 phút: hưởng 50% một lần.");
    TienIchConsole::veKhungGiua();
    TienIchConsole::veDongTrong();

    std::vector<NguoiDung *> dsNV = dvNguoiDung.layDanhSachNhanVien();
    double tongQuyLuongCanChi = 0.0;

    if (dsNV.empty()) {
      TienIchConsole::veDong("  Hiện chưa có tài khoản nhân viên nào trong hệ thống.");
    } else {
      for (size_t i = 0; i < dsNV.size(); i++) {
        NguoiDung *nv = dsNV[i];
        int caChuaTra = 0, caDaTra = 0;
        double tienChuaTra = 0.0, tienDaTra = 0.0;
        dvCaTruc.tinhLuongNhanVien(nv->layMa(), caChuaTra, tienChuaTra, caDaTra, tienDaTra);
        tongQuyLuongCanChi += tienChuaTra;

        char b1[128], bCa[128], bLuong[128];
        snprintf(b1, sizeof(b1), "  %d. %s: %s", (int)(i + 1), nv->layMa().c_str(), nv->layHoTen().c_str());
        TienIchConsole::veDong(b1);

        snprintf(bCa, sizeof(bCa), "     Số ca chưa trả : %d ca", caChuaTra);
        TienIchConsole::veDong(bCa);

        snprintf(bLuong, sizeof(bLuong), "     Lương cần trả  : %s VNĐ",
                 TienIchConsole::dinhDangTien(tienChuaTra).c_str());
        TienIchConsole::veDong(bLuong);

        std::vector<TienIchConsole::DoanMau> dm;
        dm.push_back(TienIchConsole::DoanMau("     Trạng thái     : ", TienIchConsole::MAU_MAC_DINH));
        if (caChuaTra > 0) {
          dm.push_back(TienIchConsole::DoanMau("Chưa thanh toán", TienIchConsole::MAU_DO));
        } else {
          dm.push_back(TienIchConsole::DoanMau("Không có khoản chờ trả", TienIchConsole::MAU_DANG_CHIEU));
        }
        TienIchConsole::veDongNhieuMau(dm);

        if (i + 1 < dsNV.size()) {
          TienIchConsole::veDuongKe();
        }
      }
    }

    TienIchConsole::veDongTrong();
    TienIchConsole::veKhungGiua();
    char bTong[128];
    snprintf(bTong, sizeof(bTong), "Tổng quỹ lương cần thanh toán: %s VNĐ",
             TienIchConsole::dinhDangTien(tongQuyLuongCanChi).c_str());
    TienIchConsole::veDong(bTong);
    TienIchConsole::veKhungDuoi();
    TienIchConsole::choPhimBatKy();
  }

  void menuQuanLyNhanVien(NguoiDung *nguoiDungHienTai) {
    bool dangOTrongMenu = true;
    while (dangOTrongMenu) {
      TienIchConsole::xoaManHinh();
      printf("\n");

      std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
      bool khuyetTT = dvCaTruc.coCaKhuyetThucTe(ngayHienTai);
      bool khuyetMau = dvLichMau.coCaKhuyet();

      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("QUẢN LÝ TÀI KHOẢN NHÂN VIÊN");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      TienIchConsole::veDong("1. Danh sách nhân viên và xem chi tiết");
      TienIchConsole::veDong("2. Thêm tài khoản nhân viên mới");

      if (khuyetTT) {
        std::vector<TienIchConsole::DoanMau> dm;
        dm.push_back(TienIchConsole::DoanMau("3. Xếp lịch ca trực và đổi ca làm thay", TienIchConsole::MAU_MAC_DINH));
        dm.push_back(TienIchConsole::DoanMau("  [!] THIẾU CA", TienIchConsole::MAU_DO));
        TienIchConsole::veDongNhieuMau(dm);
      } else {
        TienIchConsole::veDong("3. Xếp lịch ca trực và đổi ca làm thay");
      }

      if (khuyetMau) {
        std::vector<TienIchConsole::DoanMau> dm;
        dm.push_back(TienIchConsole::DoanMau("4. Quản lý Lịch ca trực tuần chuẩn", TienIchConsole::MAU_MAC_DINH));
        dm.push_back(TienIchConsole::DoanMau("     [!] CÒN CA TRỐNG", TienIchConsole::MAU_DO));
        TienIchConsole::veDongNhieuMau(dm);
      } else {
        TienIchConsole::veDong("4. Quản lý Lịch ca trực tuần chuẩn");
      }

      TienIchConsole::veDong("5. Bảng tính lương nhân viên");
      TienIchConsole::veDong("0. Quay lại Menu Admin");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      switch (ch) {
      case '1':
        danhSachNhanVienInteractive(nguoiDungHienTai);
        break;
      case '2':
        themNhanVienMoi();
        break;
      case '3':
        gdCaTruc.xepLichCaTrucVaDoiCa();
        break;
      case '4':
        gdCaTruc.quanLyLichTuanMau();
        break;
      case '5':
        bangTinhLuongNhanVien();
        break;
      case '0':
      case 27:
        dangOTrongMenu = false;
        break;
      default:
        break;
      }
    }
  }
};

#endif // GIAODIENNHANSU_H

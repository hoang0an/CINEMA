#ifndef GIAODIENCATRUC_H
#define GIAODIENCATRUC_H

#include "../dichvu/DichVuCaTruc.h"
#include "../dichvu/DichVuDatVe.h"
#include "../dichvu/DichVuLichMau.h"
#include "../dichvu/DichVuNguoiDung.h"
#include "../models/NguoiDung.h"
#include "../tienich/TienIchNgay.h"
#include "HoTroNhapLieuUI.h"
#include "GiaoDienChamCong.h"
#include "TienIchConsole.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

class GiaoDienCaTruc {
private:
  DichVuCaTruc &dvCaTruc;
  DichVuLichMau &dvLichMau;
  DichVuNguoiDung &dvNguoiDung;
  DichVuDatVe &dvDatVe;

public:
  GiaoDienCaTruc(DichVuCaTruc &caTruc, DichVuLichMau &lichMau,
                 DichVuNguoiDung &nguoiDung, DichVuDatVe &datVe)
      : dvCaTruc(caTruc), dvLichMau(lichMau),
        dvNguoiDung(nguoiDung), dvDatVe(datVe) {}

  void xepLichCaTrucVaDoiCa() {
    std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
    int offsetNgay = 0;

    while (true) {
      TienIchConsole::xoaManHinh();
      printf("\n");

      std::string ngayXem = TienIchNgay::congNgay(ngayHienTai, offsetNgay);
      std::vector<CaTruc> dsCa = dvCaTruc.layDanhSachCaTheoNgay(ngayXem);

      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("LỊCH CA TRỰC VÀ BÀN GIAO THẾ CA");
      std::string headerNgay = "Ngày: " + TienIchNgay::layChuoiThu(ngayXem) + " - " + TienIchNgay::dinhDangHienThi(ngayXem);
      TienIchConsole::veDong(headerNgay);
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();

      if (dsCa.empty()) {
        TienIchConsole::veDong("  Ngày này chưa có ca trực nào được xếp.");
        TienIchConsole::veDong("  Cửa sổ cuộn 1 tuần: Các tuần xa hơn là lịch trống.");
        TienIchConsole::veDong("  Chọn [4] để xem hoặc chỉnh sửa Lịch tuần chuẩn.");
      } else {
        for (size_t i = 0; i < dsCa.size(); i++) {
          const auto &ca = dsCa[i];
          char b1[128];
          snprintf(b1, sizeof(b1), "  [%d] %s: %s đến %s",
                   (int)(i + 1), ca.layTenCa().c_str(),
                   ca.layGioBatDau().c_str(), ca.layGioKetThuc().c_str());
          TienIchConsole::veDong(b1);

          std::string nvPC = "      Phân công ban đầu : " + ca.layMaNVPhanCong();
          TienIchConsole::veDong(nvPC);

          if (ca.coLamThay()) {
            std::vector<TienIchConsole::DoanMau> dm;
            dm.push_back(TienIchConsole::DoanMau("      Người được nhận ca: ", TienIchConsole::MAU_MAC_DINH));
            dm.push_back(TienIchConsole::DoanMau(ca.layMaNVThucTe() + " - Làm thế ca", TienIchConsole::MAU_SAP_CHIEU));
            TienIchConsole::veDongNhieuMau(dm);
          } else {
            std::string nvTT = "      Người được nhận ca: " + ca.layMaNVThucTe();
            TienIchConsole::veDong(nvTT);
          }

          TienIchConsole::veDong("      Chấm công: " + GiaoDienChamCong::trangThai(ca));
          if (!ca.layNguoiDuyet().empty()) {
            TienIchConsole::veDong("      Người duyệt: " + ca.layNguoiDuyet());
            TienIchConsole::veDong("      Lý do: " + ca.layLyDoDuyet());
          }
          if (i + 1 < dsCa.size()) {
            TienIchConsole::veDuongKe();
          }
        }
      }

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungGiua();
      std::string ngayKhuyet = dvCaTruc.timNgayKhuyetDauTien(ngayHienTai);
      if (!ngayKhuyet.empty()) {
        std::vector<TienIchConsole::DoanMau> dmn;
        dmn.push_back(TienIchConsole::DoanMau("[N]: Sau | [P]: Trước | ", TienIchConsole::MAU_MAC_DINH));
        dmn.push_back(TienIchConsole::DoanMau("[F]: Nhảy tới ngày khuyết", TienIchConsole::MAU_DO));
        TienIchConsole::veDongNhieuMau(dmn);
      } else {
        TienIchConsole::veDong("[N]: Xem ngày kế tiếp  |  [P]: Xem ngày trước đó");
      }
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("1. Đổi nhân viên làm thế ca");
      TienIchConsole::veDong("2. Xếp ca làm việc mới");
      TienIchConsole::veDong("3. Hủy hoặc xóa ca làm việc");
      TienIchConsole::veDong("0. Quay lại");
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      if (ch == '0' || ch == 27) {
        break;
      } else if (ch == 'n' || ch == 'N') {
        offsetNgay++;
      } else if (ch == 'p' || ch == 'P') {
        offsetNgay--;
      } else if ((ch == 'f' || ch == 'F') && !ngayKhuyet.empty()) {
        int d = 0;
        std::string tmp = ngayHienTai;
        if (tmp <= ngayKhuyet) {
          while (tmp < ngayKhuyet && d < 60) {
            tmp = TienIchNgay::congNgay(tmp, 1);
            d++;
          }
        } else {
          while (tmp > ngayKhuyet && d > -60) {
            tmp = TienIchNgay::congNgay(tmp, -1);
            d--;
          }
        }
        offsetNgay = d;
      } else if (ch == '1') {
        if (!dvCaTruc.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa cập nhật ca trực do file catruc.txt lỗi!");
          TienIchConsole::choPhimBatKy();
          continue;
        }
        if (dsCa.empty()) {
          TienIchConsole::hienThiLoi("Ngày này không có ca trực nào để đổi!");
          TienIchConsole::choPhimBatKy();
          continue;
        }

        std::cout << "\n\t\tNhập số thứ tự ca muốn đổi người làm thay [1-" << dsCa.size() << "] hoặc [0] để hủy: ";
        std::string sChon;
        std::getline(std::cin, sChon);
        sChon = TienIchConsole::catKhoangTrang(sChon);
        int idx = -1;
        if (HoTroNhapLieuUI::laLenhHuy(sChon) || !HoTroNhapLieuUI::phanTichChiSoChon(sChon, dsCa.size(), idx)) {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác.", 800);
          continue;
        }

        if (dsCa[idx].layNgay() <= ngayHienTai && dsCa[idx].daThanhToan()) {
          TienIchConsole::hienThiLoi("Ca trực này đã thanh toán lương! Không thể đổi người làm thay.");
          TienIchConsole::choPhimBatKy();
          continue;
        }

        std::vector<NguoiDung *> dsNV = dvNguoiDung.layDanhSachNhanVien();
        if (dsNV.empty()) {
          TienIchConsole::hienThiLoi("Không có nhân viên thu ngân nào trong hệ thống!");
          TienIchConsole::choPhimBatKy();
          continue;
        }

        std::cout << "\n\t\tChọn nhân viên làm thế ca:\n";
        for (size_t k = 0; k < dsNV.size(); k++) {
          bool biTrung = dvCaTruc.kiemTraXungDotCa(dsCa[idx].layNgay(), dsCa[idx].layGioBatDau(),
                                                  dsCa[idx].layGioKetThuc(), dsNV[k]->layMa(),
                                                  dsCa[idx].layMaCa());
          std::cout << "\t\t  [" << (k + 1) << "] " << dsNV[k]->layMa() << " - " << dsNV[k]->layHoTen();
          if (biTrung) {
            std::cout << " - Đang có ca trùng giờ";
          }
          std::cout << "\n";
        }
        std::cout << "\t\t>> Nhập số thứ tự nhân viên làm thế ca hoặc [0] để hủy: ";
        std::string sNV;
        std::getline(std::cin, sNV);
        sNV = TienIchConsole::catKhoangTrang(sNV);
        if (HoTroNhapLieuUI::laLenhHuy(sNV)) {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác đổi người.", 800);
          continue;
        }
        int idxNV = -1;
        if (HoTroNhapLieuUI::phanTichChiSoChon(sNV, dsNV.size(), idxNV)) {
          if (dsCa[idx].layMaNVThucTe() != dsNV[idxNV]->layMa() && dvDatVe.coHoaDonCa(dsCa[idx].layMaCa())) {
            TienIchConsole::hienThiLoi("Chưa thể đổi người khi có hóa đơn liên quan hoặc chưa đọc được hóa đơn.");
            TienIchConsole::choPhimBatKy();
            continue;
          }
          int kq = dvCaTruc.doiNguoiLamThayChiTiet(dsCa[idx].layMaCa(), dsNV[idxNV]->layMa());
          if (kq == 0) {
            TienIchConsole::hienThiThanhCong("Đã đổi người được nhận ca. Nhân viên mới cần chấm công.");
          } else if (kq == 2) {
            TienIchConsole::hienThiLoi("Ca trực này đã chốt thanh toán lương! Không thể đổi người.");
          } else if (kq == 5) {
            TienIchConsole::hienThiLoi("Ca đã có chấm công hoặc đã xác nhận nghỉ.");
          } else if (kq == 3) {
            TienIchConsole::hienThiLoi("Nhân viên này đã có ca trực trùng giờ trong ngày! Không thể đổi.");
          } else if (kq == 4) {
            TienIchConsole::hienThiLoi("Mã nhân viên làm thế ca không hợp lệ!");
          } else if (kq == -1) {
            TienIchConsole::hienThiLoi("Không lưu được thay đổi ca trực! Dữ liệu được giữ nguyên.");
          } else {
            TienIchConsole::hienThiLoi("Lỗi đổi người làm thế ca!");
          }
        } else {
          TienIchConsole::hienThiLoi("Lựa chọn nhân viên không hợp lệ!");
        }
        Sleep(1000);
      } else if (ch == '2') {
        if (!dvCaTruc.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa xếp ca mới do file catruc.txt lỗi!");
          TienIchConsole::choPhimBatKy();
          continue;
        }
        std::cout << "\n\t\tChọn loại ca muốn xếp:\n";
        std::cout << "\t\t  [1] Ca Sáng: 08:00 đến 13:30\n";
        std::cout << "\t\t  [2] Ca Chiều: 13:30 đến 18:30\n";
        std::cout << "\t\t  [3] Ca Tối: 18:30 đến 23:30\n";
        std::cout << "\t\t  [4] Ca tùy chọn: Tự đặt tên ca và giờ làm việc\n";
        std::cout << "\t\t  [0] Hủy bỏ\n";
        std::cout << "\t\t>> Chọn ca: ";
        int cCa = TienIchConsole::docPhimDon();
        std::string tenCa, gBD, gKT;
        if (cCa == '1') {
          tenCa = "Ca Sáng"; gBD = "08:00"; gKT = "13:30";
        } else if (cCa == '2') {
          tenCa = "Ca Chiều"; gBD = "13:30"; gKT = "18:30";
        } else if (cCa == '3') {
          tenCa = "Ca Tối"; gBD = "18:30"; gKT = "23:30";
        } else if (cCa == '4') {
          std::cout << "\n\t\t>> Nhập tên ca làm việc hoặc [0] để hủy, Enter lấy mặc định Ca Tăng Cường: ";
          std::getline(std::cin, tenCa);
          tenCa = TienIchConsole::catKhoangTrang(tenCa);
          if (tenCa == "0" || tenCa == "q" || tenCa == "Q" || tenCa == "huy") {
            TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác xếp ca.", 800);
            continue;
          }
          if (tenCa.empty()) tenCa = "Ca Tăng Cường";

          std::cout << "\t\t>> Nhập giờ bắt đầu định dạng HH:MM hoặc [0] để hủy - ví dụ 09:00: ";
          std::getline(std::cin, gBD);
          gBD = TienIchConsole::catKhoangTrang(gBD);
          if (gBD == "0" || gBD == "q" || gBD == "Q" || gBD == "huy") {
            TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác xếp ca.", 800);
            continue;
          }

          std::cout << "\t\t>> Nhập giờ kết thúc định dạng HH:MM hoặc [0] để hủy - ví dụ 14:00: ";
          std::getline(std::cin, gKT);
          gKT = TienIchConsole::catKhoangTrang(gKT);
          if (gKT == "0" || gKT == "q" || gKT == "Q" || gKT == "huy") {
            TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác xếp ca.", 800);
            continue;
          }

          if (!TienIchNgay::kiemTraDinhDangGio(gBD) || !TienIchNgay::kiemTraDinhDangGio(gKT)) {
            TienIchConsole::hienThiLoiTamThoi("Định dạng giờ không hợp lệ! Vui lòng nhập đúng chuẩn HH:MM.", 1200);
            continue;
          }
          if (TienIchNgay::chuyenGioThanhPhut(gBD) >= TienIchNgay::chuyenGioThanhPhut(gKT)) {
            TienIchConsole::hienThiLoiTamThoi("Giờ bắt đầu phải trước giờ kết thúc!", 1200);
            continue;
          }
        } else {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác xếp ca.", 800);
          continue;
        }

        if (dvCaTruc.kiemTraXungDotKhungGio(ngayXem, gBD, gKT)) {
          TienIchConsole::hienThiLoi("Trùng lịch rạp: Ngày này đã có ca trực trong khung giờ " + gBD + " đến " + gKT + "!");
          TienIchConsole::choPhimBatKy();
          continue;
        }

        std::vector<NguoiDung *> dsNV = dvNguoiDung.layDanhSachNhanVien();
        if (dsNV.empty()) {
          TienIchConsole::hienThiLoi("Chưa có nhân viên thu ngân nào trong hệ thống!");
          TienIchConsole::choPhimBatKy();
          continue;
        }

        std::cout << "\n\t\tChọn nhân viên phân công:\n";
        for (size_t k = 0; k < dsNV.size(); k++) {
          bool biTrung = dvCaTruc.kiemTraXungDotCa(ngayXem, gBD, gKT, dsNV[k]->layMa());
          std::cout << "\t\t  [" << (k + 1) << "] " << dsNV[k]->layMa() << " - " << dsNV[k]->layHoTen();
          if (biTrung) {
            std::cout << " - Đang có ca trùng giờ";
          }
          std::cout << "\n";
        }
        std::cout << "\t\t>> Nhập số thứ tự nhân viên hoặc [0] để hủy: ";
        std::string sNV;
        std::getline(std::cin, sNV);
        sNV = TienIchConsole::catKhoangTrang(sNV);
        if (HoTroNhapLieuUI::laLenhHuy(sNV)) {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác xếp ca.", 800);
          continue;
        }
        int idxNV = -1;
        if (HoTroNhapLieuUI::phanTichChiSoChon(sNV, dsNV.size(), idxNV)) {
          std::string maCaTaoMoi;
          int kq = dvCaTruc.xepCaMoiChiTiet(ngayXem, tenCa, gBD, gKT, dsNV[idxNV]->layMa(), &maCaTaoMoi);
          if (kq == 0) {
            TienIchConsole::hienThiThanhCong("Xếp ca làm việc mới thành công! Mã ca: " + maCaTaoMoi);
          } else if (kq == 1) {
            TienIchConsole::hienThiLoi("Xung đột lịch trực: Nhân viên này đã có ca trực trùng giờ trong ngày!");
          } else if (kq == 3) {
            TienIchConsole::hienThiLoi("Trùng lịch rạp: Ngày này đã có ca trực trong khung giờ " + gBD + " đến " + gKT + "!");
          } else if (kq == -1) {
            TienIchConsole::hienThiLoi("Không lưu được ca trực mới! Dữ liệu được giữ nguyên.");
          } else {
            TienIchConsole::hienThiLoi("Lỗi tham số ca trực không hợp lệ!");
          }
        } else {
          TienIchConsole::hienThiLoi("Lựa chọn nhân viên không hợp lệ!");
        }
        Sleep(1200);
      } else if (ch == '3') {
        if (!dvCaTruc.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa xóa ca trực do file catruc.txt lỗi!");
          TienIchConsole::choPhimBatKy();
          continue;
        }
        if (dsCa.empty()) {
          TienIchConsole::hienThiLoi("Ngày này không có ca trực nào để xóa!");
          TienIchConsole::choPhimBatKy();
          continue;
        }

        std::cout << "\n\t\tNhập số thứ tự ca muốn xóa [1-" << dsCa.size() << "] hoặc [0] để hủy: ";
        std::string sChon;
        std::getline(std::cin, sChon);
        sChon = TienIchConsole::catKhoangTrang(sChon);
        int idx = -1;
        if (HoTroNhapLieuUI::laLenhHuy(sChon) || !HoTroNhapLieuUI::phanTichChiSoChon(sChon, dsCa.size(), idx)) {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác xóa ca.", 800);
          continue;
        }

        const auto &caCanXoa = dsCa[idx];
        if (dvDatVe.coHoaDonCa(caCanXoa.layMaCa())) {
          TienIchConsole::hienThiLoi("Không xóa ca đang được hóa đơn tham chiếu.");
          TienIchConsole::choPhimBatKy();
          continue;
        }
        if (caCanXoa.layNgay() <= ngayHienTai && caCanXoa.daThanhToan()) {
          TienIchConsole::hienThiLoi("Bảo vệ tài chính: Không được phép xóa ca đã thanh toán lương!");
          TienIchConsole::choPhimBatKy();
          continue;
        }

        if (caCanXoa.layDoanhThu() > 0) {
          printf("\n\t\tCẢNH BÁO: Ca này đã phát sinh doanh thu %s VNĐ! Xác nhận xóa? [1/Y]: Đồng ý | [0/Khác]: Hủy: ",
                 TienIchConsole::dinhDangTien(caCanXoa.layDoanhThu()).c_str());
          int xn = TienIchConsole::docPhimDon();
          if (xn == '1' || xn == 'y' || xn == 'Y') {
            if (dvCaTruc.xoaCaTruc(caCanXoa.layMaCa(), true) == 0)
              TienIchConsole::hienThiThanhCong("Đã xóa ca trực thành công!");
            else
              TienIchConsole::hienThiLoi("Không xóa/lưu được ca. Dữ liệu được giữ nguyên.");
          } else {
            TienIchConsole::hienThiLoi("Đã hủy thao tác xóa ca.");
          }
        } else {
          printf("\n\t\tBạn có chắc muốn xóa ca [%s] %s không? [1/Y]: Đồng ý | [0/Khác]: Hủy: ",
                 caCanXoa.layMaCa().c_str(), caCanXoa.layTenCa().c_str());
          int xn = TienIchConsole::docPhimDon();
          if (xn == '1' || xn == 'y' || xn == 'Y') {
            if (dvCaTruc.xoaCaTruc(caCanXoa.layMaCa(), false) == 0)
              TienIchConsole::hienThiThanhCong("Đã xóa ca trực thành công!");
            else
              TienIchConsole::hienThiLoi("Không xóa/lưu được ca. Dữ liệu được giữ nguyên.");
          } else {
            TienIchConsole::hienThiLoi("Đã hủy thao tác xóa ca.");
          }
        }
        Sleep(1000);
      }
    }
  }

  void hienThiMaTranLichMau() {
    int trang = 0;
    while (true) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("MA TRẬN LỊCH CA TRỰC TUẦN CHUẨN");
      char bSub[128];
      snprintf(bSub, sizeof(bSub), "Trang %d/2: %s", trang + 1,
               (trang == 0 ? "Thứ Hai đến Thứ Năm" : "Thứ Sáu đến Chủ Nhật"));
      TienIchConsole::veDong(bSub);
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();

      int thuBatDau = (trang == 0) ? 2 : 6;
      int thuKetThuc = (trang == 0) ? 5 : 8;

      for (int thu = thuBatDau; thu <= thuKetThuc; thu++) {
        std::string tenThu = TienIchNgay::layTenThuDayDu(thu);
        std::string headerThu = "► " + tenThu + ":";
        TienIchConsole::veDong(headerThu);

        const char *caNames[3] = {"Ca Sáng", "Ca Chiều", "Ca Tối"};
        const char *gioCa[3] = {"08:00-13:30", "13:30-18:30", "18:30-23:30"};
        for (int c = 0; c < 3; c++) {
          const CaTrucMau *cm = dvLichMau.timCaMau(thu, caNames[c]);
          std::string maNV = (cm != nullptr) ? cm->layMaNV() : "TRONG";
          std::string tenNV = "";
          if (maNV != "TRONG" && !maNV.empty()) {
            NguoiDung *nd = dvNguoiDung.timTheoMa(maNV);
            if (nd != nullptr) {
              tenNV = " - " + TienIchConsole::catChuoiTheoTu(nd->layHoTen(), 16);
            } else {
              tenNV = " - " + maNV;
            }
          } else {
            tenNV = " - Chưa phân công";
          }

          char bCa[128];
          snprintf(bCa, sizeof(bCa), "  • %-8s [%s]: %s%s", caNames[c], gioCa[c],
                   maNV.c_str(), tenNV.c_str());
          TienIchConsole::veDong(bCa);
        }

        if (thu < thuKetThuc) {
          TienIchConsole::veDuongKe();
        }
      }

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("[N]: Trang sau  |  [P]: Trang trước  |  [0/Esc]: Quay lại");
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chuyển trang hoặc quay lại: ");
      int ch = TienIchConsole::docPhimDon();
      if (ch == '0' || ch == 27) {
        break;
      } else if (ch == 'n' || ch == 'N' || ch == 'p' || ch == 'P') {
        trang = 1 - trang;
      }
    }
  }

  void phanCongLichMauInteractive() {
    if (!dvLichMau.duLieuCoHopLe()) {
      TienIchConsole::hienThiLoi("Hệ thống đang khóa chỉnh sửa lịch mẫu do file catruc_mau.txt lỗi!");
      TienIchConsole::choPhimBatKy();
      return;
    }
    while (true) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("PHÂN CÔNG LỊCH TUẦN CHUẨN");
      TienIchConsole::veDong("Thứ tự thao tác: Ngày trong tuần -> Ca trực -> Nhân viên");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      TienIchConsole::veDong("Bước 1: Chọn ngày trong tuần để xếp lịch:");
      TienIchConsole::veDong("  [2] Thứ Hai");
      TienIchConsole::veDong("  [3] Thứ Ba");
      TienIchConsole::veDong("  [4] Thứ Tư");
      TienIchConsole::veDong("  [5] Thứ Năm");
      TienIchConsole::veDong("  [6] Thứ Sáu");
      TienIchConsole::veDong("  [7] Thứ Bảy");
      TienIchConsole::veDong("  [8] Chủ Nhật");
      TienIchConsole::veDong("  [0] Quay lại");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhập thứ [2-8] hoặc [0] để quay lại: ");
      int cThu = TienIchConsole::docPhimDon();
      if (cThu == '0' || cThu == 27) {
        break;
      }
      if (cThu < '2' || cThu > '8') {
        TienIchConsole::hienThiLoiTamThoi("Lựa chọn thứ không hợp lệ!", 800);
        continue;
      }
      int thu = cThu - '0';

      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("PHÂN CÔNG LỊCH TUẦN CHUẨN");
      std::string infoThu = "Ngày đã chọn: " + TienIchNgay::layTenThuDayDu(thu);
      TienIchConsole::veDong(infoThu);
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      TienIchConsole::veDong("Bước 2: Chọn ca trực muốn phân công:");

      const char *caNames[3] = {"Ca Sáng", "Ca Chiều", "Ca Tối"};
      const char *gioCa[3] = {"08:00 đến 13:30", "13:30 đến 18:30", "18:30 đến 23:30"};
      for (int c = 0; c < 3; c++) {
        const CaTrucMau *cm = dvLichMau.timCaMau(thu, caNames[c]);
        std::string hienTaiNV = (cm != nullptr && cm->coNhanVien()) ? cm->layMaNV() : "Chưa phân công";
        char bDongCa[128];
        snprintf(bDongCa, sizeof(bDongCa), "  [%d] %-8s : %s | Hiện tại: %s",
                 c + 1, caNames[c], gioCa[c], hienTaiNV.c_str());
        TienIchConsole::veDong(bDongCa);
      }
      TienIchConsole::veDong("  [0] Hủy và quay lại");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhập ca trực [1-3] hoặc [0] để hủy: ");
      int cCa = TienIchConsole::docPhimDon();
      if (cCa == '0' || cCa == 27) {
        continue;
      }
      if (cCa < '1' || cCa > '3') {
        TienIchConsole::hienThiLoiTamThoi("Lựa chọn ca trực không hợp lệ!", 800);
        continue;
      }
      std::string tenCa = caNames[cCa - '1'];

      std::vector<NguoiDung *> dsNV = dvNguoiDung.layDanhSachNhanVien();
      if (dsNV.empty()) {
        TienIchConsole::hienThiLoi("Chưa có tài khoản nhân viên nào trong hệ thống!");
        TienIchConsole::choPhimBatKy();
        continue;
      }

      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("PHÂN CÔNG LỊCH TUẦN CHUẨN");
      std::string infoCa = "Mục tiêu: " + TienIchNgay::layTenThuDayDu(thu) + " - " + tenCa;
      TienIchConsole::veDong(infoCa);
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      TienIchConsole::veDong("Bước 3: Chọn nhân viên phụ trách ca:");
      for (size_t i = 0; i < dsNV.size(); i++) {
        char bNV[128];
        snprintf(bNV, sizeof(bNV), "  [%d] %s - %s", (int)(i + 1),
                 dsNV[i]->layMa().c_str(), dsNV[i]->layHoTen().c_str());
        TienIchConsole::veDong(bNV);
      }
      TienIchConsole::veDong("  [X] Để trống ca này - Bỏ phân công");
      TienIchConsole::veDong("  [0] Hủy và quay lại");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      std::cout << "\n\t\t>> Nhập số thứ tự nhân viên [1-" << dsNV.size() << "], [X] để trống, hoặc [0] để hủy: ";
      std::string sChon;
      std::getline(std::cin, sChon);
      sChon = TienIchConsole::catKhoangTrang(sChon);
      if (sChon == "0" || sChon == "q" || sChon == "Q" || sChon == "huy") {
        TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác phân công ca.", 800);
        continue;
      }

      std::string maNVChon = "TRONG";
      if (sChon == "x" || sChon == "X") {
        maNVChon = "TRONG";
      } else {
        int idx = -1;
        if (!HoTroNhapLieuUI::phanTichChiSoChon(sChon, dsNV.size(), idx)) {
          TienIchConsole::hienThiLoiTamThoi("Lựa chọn nhân viên không hợp lệ!", 800);
          continue;
        }
        maNVChon = dsNV[idx]->layMa();
      }

      if (!dvLichMau.capNhatPhanCong(thu, tenCa, maNVChon)) {
        TienIchConsole::hienThiLoi("Không lưu được lịch mẫu. Dữ liệu được giữ nguyên.");
        TienIchConsole::choPhimBatKy();
        continue;
      }
      TienIchConsole::hienThiThanhCongTamThoi("Đã lưu phân công trong lịch tuần mẫu.", 1400);
    }
  }

  void quanLyLichTuanMau() {
    bool dangOTrong = true;
    while (dangOTrong) {
      TienIchConsole::xoaManHinh();
      printf("\n");

      bool khuyetMau = dvLichMau.coCaKhuyet();

      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("QUẢN LÝ LỊCH CA TRỰC TUẦN CHUẨN");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();
      TienIchConsole::veDong("1. Xem ma trận lịch tuần chuẩn");

      if (khuyetMau) {
        std::vector<TienIchConsole::DoanMau> dm;
        dm.push_back(TienIchConsole::DoanMau("2. Chỉnh sửa lịch chuẩn", TienIchConsole::MAU_MAC_DINH));
        dm.push_back(TienIchConsole::DoanMau("                 [!] CÒN CA TRỐNG", TienIchConsole::MAU_DO));
        TienIchConsole::veDongNhieuMau(dm);
      } else {
        TienIchConsole::veDong("2. Chỉnh sửa lịch chuẩn");
      }

      TienIchConsole::veDong("0. Quay lại");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      switch (ch) {
      case '1':
        hienThiMaTranLichMau();
        break;
      case '2':
        phanCongLichMauInteractive();
        break;
      case '0':
      case 27:
        dangOTrong = false;
        break;
      default:
        break;
      }
    }
  }
};

#endif // GIAODIENCATRUC_H

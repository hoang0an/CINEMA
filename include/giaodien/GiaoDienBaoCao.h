#ifndef GIAODIENBAOCAO_H
#define GIAODIENBAOCAO_H

#include "../dichvu/DichVuCaTruc.h"
#include "../dichvu/DichVuDatVe.h"
#include "../tienich/TienIchNgay.h"
#include "TienIchConsole.h"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

class GiaoDienBaoCao {
private:
  DichVuDatVe &dvDatVe;
  DichVuCaTruc &dvCaTruc;

  static int soNgayTrongThang(int thang, int nam) {
    if (thang == 2) {
      bool nhuan = (nam % 4 == 0 && nam % 100 != 0) || (nam % 400 == 0);
      return nhuan ? 29 : 28;
    }
    if (thang == 4 || thang == 6 || thang == 9 || thang == 11) {
      return 30;
    }
    return 31;
  }

public:
  GiaoDienBaoCao(DichVuDatVe &datVe, DichVuCaTruc &caTruc)
      : dvDatVe(datVe), dvCaTruc(caTruc) {}

  void manHinhChiTietPhimTheoKy(const ThongKeKyVM &tk) {
    int trangHienTai = 0;
    const int SO_PHIM_MOI_TRANG = 4;
    int tongPhim = static_cast<int>(tk.dsPhim.size());
    int tongSoTrang = (tongPhim == 0) ? 1 : ((tongPhim + SO_PHIM_MOI_TRANG - 1) / SO_PHIM_MOI_TRANG);

    bool dangXem = true;
    while (dangXem) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("DOANH SỐ CHI TIẾT THEO PHIM");
      char bufKy[128];
      snprintf(bufKy, sizeof(bufKy), "%s - Trang %d / %d", tk.tieuDeKy.c_str(), trangHienTai + 1, tongSoTrang);
      TienIchConsole::veDongGiua(bufKy);
      TienIchConsole::veKhungGiua();

      if (tk.dsPhim.empty()) {
        TienIchConsole::veDongTrong();
        TienIchConsole::veDongGiua("Chưa có vé nào được bán trong kỳ này");
        TienIchConsole::veDongTrong();
      } else {
        int batDau = trangHienTai * SO_PHIM_MOI_TRANG;
        int ketThuc = std::min(batDau + SO_PHIM_MOI_TRANG, tongPhim);

        for (int i = batDau; i < ketThuc; i++) {
          const auto &p = tk.dsPhim[i];
          char bTen[128], bChiTiet[128], bDT[128];
          std::string tenRutGon = TienIchConsole::catChuoiTheoTu(p.tenPhim, 46);
          snprintf(bTen, sizeof(bTen), "  %d. %s", i + 1, tenRutGon.c_str());
          snprintf(bChiTiet, sizeof(bChiTiet), "     Số vé: %d vé - Tỷ trọng: %.1f %%", p.soVe, p.tyTrong);
          snprintf(bDT, sizeof(bDT), "     Doanh thu: %s VNĐ",
                   TienIchConsole::dinhDangTien(p.doanhThu).c_str());

          TienIchConsole::veDong(bTen);
          TienIchConsole::veDong(bChiTiet);
          TienIchConsole::veDong(bDT);
          if (i + 1 < ketThuc) {
            TienIchConsole::veDuongKe();
          }
        }
      }

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Phím chọn: [N]: Tiếp | [P]: Trước | [0]: Quay lại: ");
      int cmd = TienIchConsole::docPhimDon();
      if ((cmd == 'n' || cmd == 'N') && trangHienTai + 1 < tongSoTrang) {
        trangHienTai++;
      } else if ((cmd == 'p' || cmd == 'P') && trangHienTai > 0) {
        trangHienTai--;
      } else if (cmd == '0' || cmd == 27) {
        dangXem = false;
      }
    }
  }

  void manHinhChiTietBaoCaoKy(const std::string &tuNgayISO,
                              const std::string &denNgayISO,
                              const std::string &tieuDeKy) {
    ThongKeKyVM tk = dvDatVe.tinhThongKeTheoKy(tuNgayISO, denNgayISO, tieuDeKy, dvCaTruc);

    bool dangXem = true;
    while (dangXem) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua(tk.tieuDeKy);
      char bufRange[128];
      snprintf(bufRange, sizeof(bufRange), "Từ: %s  Đến: %s",
               TienIchNgay::dinhDangHienThi(tk.tuNgay).c_str(),
               TienIchNgay::dinhDangHienThi(tk.denNgay).c_str());
      TienIchConsole::veDongGiua(bufRange);
      TienIchConsole::veKhungGiua();

      TienIchConsole::veDong("1. DOANH THU BÁN VÉ");
      char bVe[128], bHD[128], bDT[128];
      snprintf(bVe, sizeof(bVe), "  • Số vé đã bán:          %d vé", tk.tongSoVe);
      snprintf(bHD, sizeof(bHD), "  • Số hóa đơn đã lập:     %d hóa đơn", tk.tongSoHoaDon);
      snprintf(bDT, sizeof(bDT), "  • Doanh thu bán vé:      %s VNĐ",
               TienIchConsole::dinhDangTien(tk.tongDoanhThuVe).c_str());
      TienIchConsole::veDong(bVe);
      TienIchConsole::veDong(bHD);
      TienIchConsole::veDong(bDT);

      TienIchConsole::veKhungGiua();

      TienIchConsole::veDong("2. CHI PHÍ NHÂN SỰ VẬN HÀNH");
      char bCa[128], bLTra[128], bLNo[128], bLTong[128];
      snprintf(bCa, sizeof(bCa), "  • Số ca đã thực hiện:    %d ca", tk.tongSoCaTrongKy);
      snprintf(bLTra, sizeof(bLTra), "  • Lương đã chi trả:      %s VNĐ",
               TienIchConsole::dinhDangTien(tk.tienLuongDaTra).c_str());
      snprintf(bLNo, sizeof(bLNo), "  • Lương công nợ chờ trả: %s VNĐ",
               TienIchConsole::dinhDangTien(tk.tienLuongChuaTra).c_str());
      snprintf(bLTong, sizeof(bLTong), "  • Tổng chi phí lương:    %s VNĐ",
               TienIchConsole::dinhDangTien(tk.tongChiPhiLuong).c_str());
      TienIchConsole::veDong(bCa);
      TienIchConsole::veDong("  • Ca chờ xác minh:       " + std::to_string(tk.soCaChoXacMinh) + " ca");
      TienIchConsole::veDong(bLTra);
      TienIchConsole::veDong(bLNo);
      TienIchConsole::veDong(bLTong);

      TienIchConsole::veKhungGiua();

      TienIchConsole::veDong("3. HIỆU QUẢ TÀI CHÍNH & LỢI NHUẬN");
      char bTS[128], bDTThuc[128];
      snprintf(bTS, sizeof(bTS), "  • Tỷ suất lợi nhuận:     %.1f %%", tk.tySuatLoiNhuan);
      snprintf(bDTThuc, sizeof(bDTThuc), "  • Dòng tiền thuần:       %s VNĐ",
               TienIchConsole::dinhDangTien(tk.dongTienThucTe).c_str());

      std::vector<TienIchConsole::DoanMau> dmLN;
      dmLN.push_back(TienIchConsole::DoanMau("  • Lợi nhuận ròng:        ", TienIchConsole::MAU_MAC_DINH));
      dmLN.push_back(TienIchConsole::DoanMau(TienIchConsole::dinhDangTien(tk.loiNhuanRong) + " VNĐ",
                     (tk.loiNhuanRong >= 0) ? TienIchConsole::MAU_DANG_CHIEU : TienIchConsole::MAU_DO));
      TienIchConsole::veDongNhieuMau(dmLN);

      TienIchConsole::veDong(bTS);
      TienIchConsole::veDong(bDTThuc);

      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Phím lệnh: [P]: Xem chi tiết theo phim | [0]: Quay lại: ");
      int cmd = TienIchConsole::docPhimDon();
      if (cmd == 'p' || cmd == 'P') {
        manHinhChiTietPhimTheoKy(tk);
      } else if (cmd == '0' || cmd == 27) {
        dangXem = false;
      }
    }
  }

  void menuBaoCaoDoanhThuVaKinhDoanh() {
    bool dangOTrongMenu = true;
    while (dangOTrongMenu) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("BÁO CÁO DOANH THU & HIỆU QUẢ KINH DOANH");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDongTrong();

      std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
      int namHienTai = 2026;
      int thangHienTai = 11;
      if (ngayHienTai.length() >= 7) {
        try {
          namHienTai = std::stoi(ngayHienTai.substr(0, 4));
          thangHienTai = std::stoi(ngayHienTai.substr(5, 2));
        } catch (...) {}
      }

      char opt1[128], opt2[128];
      snprintf(opt1, sizeof(opt1), "1. Tháng hiện tại: Tháng %02d/%04d", thangHienTai, namHienTai);
      snprintf(opt2, sizeof(opt2), "2. Hôm nay: %s", TienIchNgay::dinhDangHienThi(ngayHienTai).c_str());

      TienIchConsole::veDong(opt1);
      TienIchConsole::veDong(opt2);
      TienIchConsole::veDong("3. Tra cứu theo tháng năm bất kỳ");
      TienIchConsole::veDong("4. Toàn bộ tích lũy từ ngày đầu đến nay");
      TienIchConsole::veDong("0. Quay lại Menu Admin");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để chọn: ");
      int ch = TienIchConsole::docPhimDon();

      switch (ch) {
      case '1': {
        int soNgay = soNgayTrongThang(thangHienTai, namHienTai);
        char tuISO[32], denISO[32], tieuDe[64];
        snprintf(tuISO, sizeof(tuISO), "%04d-%02d-01", namHienTai, thangHienTai);
        snprintf(denISO, sizeof(denISO), "%04d-%02d-%02d", namHienTai, thangHienTai, soNgay);
        snprintf(tieuDe, sizeof(tieuDe), "BÁO CÁO THÁNG %02d/%04d", thangHienTai, namHienTai);
        manHinhChiTietBaoCaoKy(tuISO, denISO, tieuDe);
        break;
      }
      case '2': {
        char tieuDe[64];
        snprintf(tieuDe, sizeof(tieuDe), "BÁO CÁO HÔM NAY - %s", TienIchNgay::dinhDangHienThi(ngayHienTai).c_str());
        manHinhChiTietBaoCaoKy(ngayHienTai, ngayHienTai, tieuDe);
        break;
      }
      case '3': {
        TienIchConsole::xoaManHinh();
        printf("\n");
        TienIchConsole::veKhungTren();
        TienIchConsole::veDongGiua("TRA CỨU BÁO CÁO THEO THÁNG NĂM");
        TienIchConsole::veKhungGiua();
        TienIchConsole::veDongTrong();
        TienIchConsole::veDong("  Nhập tháng và năm theo định dạng MM/YYYY");
        TienIchConsole::veDong("  Ví dụ: 10/2026 hoặc 11/2026");
        TienIchConsole::veDong("  Nhấn Enter để trống hoặc [0] để hủy");
        TienIchConsole::veDongTrong();
        TienIchConsole::veKhungDuoi();

        printf("\n\t\t>> Nhập MM/YYYY: ");
        std::string input;
        std::getline(std::cin, input);
        while (!input.empty() && (input.front() == ' ' || input.front() == '\t')) input.erase(0, 1);
        while (!input.empty() && (input.back() == ' ' || input.back() == '\t' || input.back() == '\r')) input.pop_back();

        if (input.empty() || input == "0") {
          break;
        }

        if (input.length() != 7 || input[2] != '/') {
          TienIchConsole::hienThiLoiTamThoi("Định dạng không hợp lệ! Vui lòng dùng MM/YYYY", 1200);
          break;
        }

        int m = 0, y = 0;
        if (!TienIchNgay::phanTichSoNguyenKhongAm(input.substr(0, 2), m) ||
            !TienIchNgay::phanTichSoNguyenKhongAm(input.substr(3, 4), y)) {
          TienIchConsole::hienThiLoiTamThoi("Dữ liệu tháng năm phải là số nguyên!", 1200);
          break;
        }

        if (m < 1 || m > 12 || y < 2000 || y > 2100) {
          TienIchConsole::hienThiLoiTamThoi("Tháng [1-12] hoặc năm không nằm trong phạm vi hợp lệ!", 1200);
          break;
        }

        int soNgay = soNgayTrongThang(m, y);
        char tuISO[32], denISO[32], tieuDe[64];
        snprintf(tuISO, sizeof(tuISO), "%04d-%02d-01", y, m);
        snprintf(denISO, sizeof(denISO), "%04d-%02d-%02d", y, m, soNgay);
        snprintf(tieuDe, sizeof(tieuDe), "BÁO CÁO THÁNG %02d/%04d", m, y);
        manHinhChiTietBaoCaoKy(tuISO, denISO, tieuDe);
        break;
      }
      case '4': {
        std::string ngayDau = dvDatVe.layNgayDauTienCoDuLieuISO(dvCaTruc);
        manHinhChiTietBaoCaoKy(ngayDau, ngayHienTai, "BÁO CÁO TOÀN BỘ THỜI GIAN");
        break;
      }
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

#endif // GIAODIENBAOCAO_H

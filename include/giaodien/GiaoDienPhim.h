#ifndef GIAODIENPHIM_H
#define GIAODIENPHIM_H

#include "../dichvu/DichVuDatVe.h"
#include "../dichvu/DichVuPhim.h"
#include "../luutru/QuanLyFile.h"
#include "../tienich/TienIchNgay.h"
#include "TienIchConsole.h"
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

class GiaoDienPhim {
private:
  DichVuPhim &dvPhim;
  DichVuDatVe &dvDatVe;

  static void nhapTrangMoi(int &trangHienTai, int tongTrang) {
    printf("\n\t\tNhập số trang muốn đến [1-%d] hoặc [0] / Enter để hủy: ", tongTrang);
    std::string sTrang;
    if (!std::getline(std::cin, sTrang)) return;
    sTrang = TienIchConsole::catKhoangTrang(sTrang);
    if (sTrang == "0" || sTrang.empty() || sTrang == "q" || sTrang == "Q" || sTrang == "huy") {
      return;
    }
    int trangNhap = 0;
    if (TienIchNgay::phanTichSoNguyenKhongAm(sTrang, trangNhap) &&
        trangNhap >= 1 && trangNhap <= tongTrang) {
      trangHienTai = trangNhap;
    } else {
      TienIchConsole::hienThiLoiTamThoi("Số trang không hợp lệ!", 1200);
    }
  }

  static void veThePhim(const Phim &p) {
    TienIchConsole::veDongPhimTieuDe(p.layMaPhim(), p.layTenPhim());

    const int maxInside = TienIchConsole::DO_RONG - 4;
    const std::string suffixThoiLuong = " | " + std::to_string(p.layThoiLuong()) + " phút";
    const std::string prefixTl = "  Thể loại: ";
    int maxTl = maxInside - (TienIchConsole::doDaiHienThi(prefixTl) + TienIchConsole::doDaiHienThi(suffixThoiLuong));
    if (maxTl < 5) maxTl = 5;
    std::string tlIn = p.layTheLoai();
    if (TienIchConsole::doDaiHienThi(tlIn) > maxTl) {
      tlIn = TienIchConsole::catChuoiTheoTu(tlIn, maxTl);
    }
    TienIchConsole::veDong(prefixTl + tlIn + suffixThoiLuong);

    TienIchConsole::veDongPhimDaoDienVaTrangThai(p.layDaoDien(),
                                                 p.layTrangThai(),
                                                 p.layChuoiTrangThai());
    TienIchConsole::veDong("  Khởi chiếu: " + TienIchNgay::dinhDangHienThi(p.layNgayKhoiChieu()) +
                           " | Hết đợt: " + TienIchNgay::dinhDangHienThi(p.layNgayKetThuc()));
  }

  bool baoLoiNeuLichBiKhoa() const {
    if (!dvDatVe.coKhoaGhi()) return false;
    TienIchConsole::hienThiLoi("Lịch chiếu đang bị khóa. Hãy kiểm tra dữ liệu và mở lại ứng dụng trước khi thay đổi phim có liên quan đến lịch.");
    TienIchConsole::choPhimBatKy();
    return true;
  }

  void xuLyHauDoiTrangThai(const std::string &maPhim, int trangThaiMoi) {
    if (trangThaiMoi == 0) {
      std::vector<std::string> thongBaoGiuLai;
      int soHuy = dvDatVe.xuLyKhiPhimNgungChieu(maPhim, thongBaoGiuLai);
      if (soHuy < 0) {
        TienIchConsole::hienThiLoi("Đã lưu trạng thái phim nhưng chưa lưu được lịch hủy. Bán vé bị khóa; kiểm tra và mở lại ứng dụng.");
        TienIchConsole::choPhimBatKy();
        return;
      }
      std::cout << "\n\t\t";
      TienIchConsole::datMau(TienIchConsole::MAU_SAP_CHIEU);
      std::cout << "[HỆ THỐNG BẢO VỆ SUẤT CHIẾU KHI PHIM NGỪNG CHIẾU]:\n";
      TienIchConsole::resetMau();
      std::cout << "\t\t• Đã tự động hủy " << soHuy << " suất chiếu tương lai chưa có vé để giải phóng phòng.\n";
      if (!thongBaoGiuLai.empty()) {
        std::cout << "\t\t• Giữ lại " << thongBaoGiuLai.size() << " suất chiếu đã có khách mua vé:\n";
        for (const auto &tb : thongBaoGiuLai) {
          std::cout << "\t\t   - " << tb << "\n";
        }
      }
      TienIchConsole::choPhimBatKy();
    } else if (trangThaiMoi == 2) {
      const auto pMoi = dvPhim.timPhimTheoMa(maPhim);
      int soHuyCu = 0;
      std::vector<std::string> giuLai;
      if (pMoi != nullptr) {
        soHuyCu = dvDatVe.xuLyKhiPhimDoiDotChieu(*pMoi, giuLai);
        if (soHuyCu < 0) {
          TienIchConsole::hienThiLoi("Đã lưu trạng thái phim nhưng không dọn/lưu được lịch cũ. Bán vé bị khóa; kiểm tra và mở lại ứng dụng.");
          TienIchConsole::choPhimBatKy();
          return;
        }
      }
      dvDatVe.sinhLichChieuTuDong(dvPhim.layDanhSach(), DichVuDatVe::soNgayPhuLich());
      if (!dvDatVe.luuLichChieu()) {
        TienIchConsole::hienThiLoi("Đã lưu đợt phim nhưng không lưu được lịch. Cần kiểm tra trước khi bán vé.");
      } else {
        const auto p = dvPhim.timPhimTheoMa(maPhim);
        const auto homNay = TienIchNgay::layNgayHienTaiISO();
        const auto denNgay = TienIchNgay::congNgay(homNay, DichVuDatVe::soNgayPhuLich() - 1);
        if (soHuyCu > 0) {
          std::cout << "\n\t\t• Đã tự động hủy " << soHuyCu << " suất chiếu cũ nằm ngoài đợt chiếu mới.\n";
        }
        if (!giuLai.empty()) {
          std::cout << "\t\t• Giữ lại " << giuLai.size() << " suất chiếu đã có khách mua vé:\n";
          for (const auto &tb : giuLai) std::cout << "\t\t   - " << tb << "\n";
        }
        if (p && p->layNgayKhoiChieu() > denNgay) {
          TienIchConsole::hienThiThanhCong("Đã lưu Sắp chiếu. Ngày khởi chiếu nằm ngoài phạm vi lịch hiện tại.");
        } else if (p && dvDatVe.demSuatTheoPhim(maPhim, p->layNgayKhoiChieu(), denNgay) == 0) {
          TienIchConsole::hienThiLoi("Đã lưu Sắp chiếu nhưng chưa có suất từ ngày khởi chiếu trong lịch hiện tại. Không còn khung giờ trống phù hợp; hãy chọn ngày khác hoặc điều chỉnh lịch.");
        } else {
          TienIchConsole::hienThiThanhCong("Đã lưu Sắp chiếu và đồng bộ lịch chiếu.");
        }
      }
      TienIchConsole::choPhimBatKy();
    }
  }

public:
  GiaoDienPhim(DichVuPhim &phim, DichVuDatVe &datVe)
      : dvPhim(phim), dvDatVe(datVe) {
    dvPhim.coLichTuongLai = [&datVe](const std::string &ma) { return datVe.coSuatTuongLai(ma); };
    dvPhim.coLichSauNgay = [&datVe](const std::string &ma, const std::string &ngay) { return datVe.coSuatSauNgay(ma, ngay); };
    dvPhim.coLichDaBanNgoaiDot = [&datVe](const Phim &p) { return datVe.coSuatDaBanNgoaiDot(p); };
  }

  void formThemPhimMoi() {
    if (!dvPhim.duLieuCoHopLe()) {
      TienIchConsole::hienThiLoi("Hệ thống đang khóa thêm phim do file phim.txt lỗi! Kiểm tra dữ liệu trước khi tiếp tục.");
      TienIchConsole::choPhimBatKy();
      return;
    }

    std::string maP = dvPhim.sinhMaPhimTuDong();
    if (maP.empty()) {
      TienIchConsole::hienThiLoi("Đã hết dải mã phim hợp lệ trong năm hiện tại!");
      TienIchConsole::choPhimBatKy();
      return;
    }

    std::string tenP = "", theLoai = "", daoDien = "";
    int thoiLuong = 0;
    int trangThai = 1;
    std::string ngayKC = TienIchNgay::layNgayHienTaiISO();
    int soNgayChieu = 30;

    auto veForm = [&](int buocHienTai) {
      TienIchConsole::xoaManHinh();
      printf("\n");
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("THÊM PHIM MỚI VÀO HỆ THỐNG");
      TienIchConsole::veKhungGiua();
      std::vector<TienIchConsole::DoanMau> dm;
      dm.push_back(TienIchConsole::DoanMau("Trạng thái: ", TienIchConsole::MAU_MAC_DINH));
      dm.push_back(TienIchConsole::DoanMau("Đang nhập liệu", TienIchConsole::MAU_SAP_CHIEU));
      dm.push_back(TienIchConsole::DoanMau(" - Nhập [0] để hủy bất kỳ lúc nào", TienIchConsole::MAU_MAC_DINH));
      TienIchConsole::veDongNhieuMau(dm);
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Mã phim: ");
      TienIchConsole::inChuCoMau("[" + maP + "]", TienIchConsole::MAU_MA_PHIM);
      printf(" - Hệ thống tự động sinh\n");

      if (buocHienTai > 1) printf("\t\t>> Tên phim: %s\n", tenP.c_str());
      if (buocHienTai > 2) printf("\t\t>> Thể loại: %s\n", theLoai.c_str());
      if (buocHienTai > 3) printf("\t\t>> Đạo diễn: %s\n", daoDien.c_str());
      if (buocHienTai > 4) printf("\t\t>> Thời lượng: %d phút\n", thoiLuong);
      if (buocHienTai > 5) {
        printf("\t\t>> Trạng thái: %s\n",
               trangThai == 1 ? "Đang chiếu" : (trangThai == 2 ? "Sắp chiếu" : "Ngừng chiếu"));
      }
      if (buocHienTai > 6) {
        printf("\t\t>> Khởi chiếu: %s\n", TienIchNgay::dinhDangHienThi(ngayKC).c_str());
      }
    };

    bool huy = false;

    // Bước 1: Tên phim
    veForm(1);
    if (!TienIchConsole::nhapChuoiGioiHan(tenP, 45, "\t\tNhập tên phim",
        QuanLyFile::kiemTraTenPhimHopLe,
        "Trạng thái: [LỖI: Tên phim phải chứa chữ hoặc số hợp lệ!]")) {
      huy = true;
    } else {
      tenP = QuanLyFile::khuKyTuPhanCach(tenP);
    }
    if (huy) {
      TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thêm phim!", 800);
      return;
    }

    // Bước 2: Thể loại
    veForm(2);
    if (!TienIchConsole::nhapChuoiGioiHan(theLoai, 30, "\t\tNhập thể loại",
        QuanLyFile::kiemTraTheLoaiHopLe,
        "Trạng thái: [LỖI: Thể loại phải chứa chữ cái, không được là số thuần túy!]")) {
      huy = true;
    } else {
      theLoai = QuanLyFile::khuKyTuPhanCach(theLoai);
    }
    if (huy) {
      TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thêm phim!", 800);
      return;
    }

    // Bước 3: Đạo diễn
    veForm(3);
    if (!TienIchConsole::nhapChuoiGioiHan(daoDien, 25, "\t\tNhập đạo diễn",
        QuanLyFile::kiemTraDaoDienHopLe,
        "Trạng thái: [LỖI: Đạo diễn phải chứa chữ cái, không được là số thuần túy!]")) {
      huy = true;
    } else {
      daoDien = QuanLyFile::khuKyTuPhanCach(daoDien);
    }
    if (huy) {
      TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thêm phim!", 800);
      return;
    }

    // Bước 4: Thời lượng
    while (true) {
      veForm(4);
      printf("\t\tNhập thời lượng [1 - 600 phút] hoặc [0] để hủy: ");
      if (!TienIchConsole::docSoNguyen(thoiLuong)) {
        if (std::cin.eof()) return;
        TienIchConsole::hienThiLoiTamThoi("Thời lượng phải là số nguyên dương từ 1 đến 600 phút!", 1500);
        continue;
      }
      if (thoiLuong == 0) { huy = true; break; }
      if (thoiLuong < 1 || thoiLuong > 600) {
        TienIchConsole::hienThiLoiTamThoi("Thời lượng phải nằm trong khoảng từ 1 đến 600 phút!", 1500);
        continue;
      }
      break;
    }
    if (huy) {
      TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thêm phim!", 800);
      return;
    }

    // Bước 5: Trạng thái (ngày quyết định đang/sắp chiếu; 0 chỉ dùng ngừng chiếu)
    while (true) {
      veForm(5);
      std::cout << "Trạng thái [1: Tự động theo ngày, 0: Ngừng chiếu, Enter: 1, Q: hủy]: ";
      std::string chon;
      if (!std::getline(std::cin, chon)) return;
      chon = QuanLyFile::trim(chon);
      if (chon == "q" || chon == "Q") return;
      if (chon.empty() || chon == "1") { trangThai = 1; break; }
      if (chon == "0") { trangThai = 0; break; }
      TienIchConsole::hienThiLoiTamThoi("Chỉ nhận 0, 1 hoặc Q.", 1000);
    }

    // Bước 6: Ngày khởi chiếu
    while (true) {
      veForm(6);
      std::cout << "Ngày khởi chiếu YYYY-MM-DD hoặc DD/MM/YYYY [Enter: hôm nay, Q: hủy]: ";
      std::string nhap;
      if (!std::getline(std::cin, nhap)) return;
      nhap = QuanLyFile::trim(nhap);
      if (nhap == "q" || nhap == "Q") return;
      if (nhap.empty()) { ngayKC = TienIchNgay::layNgayHienTaiISO(); break; }
      const auto iso = TienIchNgay::chuanHoaISO(nhap);
      std::tm parsed{};
      if (TienIchNgay::phanTichISO(iso, parsed)) { ngayKC = iso; break; }
      TienIchConsole::hienThiLoiTamThoi("Ngày không hợp lệ; hãy nhập lại.", 1000);
    }

    // Bước 7: Số ngày chiếu
    while (true) {
      veForm(7);
      std::cout << "Số ngày chiếu, tính cả ngày đầu [1–365, Enter: 30, Q: hủy]: ";
      std::string nhap;
      if (!std::getline(std::cin, nhap)) return;
      nhap = QuanLyFile::trim(nhap);
      if (nhap == "q" || nhap == "Q") return;
      if (nhap.empty()) { soNgayChieu = 30; break; }
      int so = 0;
      if (TienIchNgay::phanTichSoNguyenKhongAm(nhap, so) && so >= 1 && so <= 365) {
        soNgayChieu = so;
        break;
      }
      TienIchConsole::hienThiLoiTamThoi("Số ngày phải là số nguyên từ 1 đến 365.", 1000);
    }

    printf("\n\t\tXác nhận thêm phim [%s] %s vào hệ thống? [1/Y]: Đồng ý  |  [0/Khác]: Hủy bỏ: ",
           maP.c_str(), tenP.c_str());
    int xn = TienIchConsole::docPhimDon();
    if (xn != '1' && xn != 'y' && xn != 'Y') {
      TienIchConsole::hienThiThanhCongTamThoi("Đã hủy thêm phim!", 800);
      return;
    }

    Phim phimMoi(maP, tenP, theLoai, daoDien, thoiLuong, trangThai, ngayKC, soNgayChieu);
    if (dvPhim.themPhim(phimMoi)) {
      if (!dvPhim.luuDanhSach()) {
        dvPhim.layDanhSach().xoaTheoGiaTri(phimMoi);
        TienIchConsole::hienThiLoi("Không lưu được phim. Đã hủy thêm phim.");
      } else {
        dvDatVe.sinhLichChieuTuDong(dvPhim.layDanhSach(), DichVuDatVe::soNgayPhuLich());
        if (!dvDatVe.luuLichChieu())
          TienIchConsole::hienThiLoi("Đã lưu phim nhưng chưa lưu được lịch; đã khóa bán vé. Kiểm tra file và mở lại ứng dụng.");
        else
          TienIchConsole::hienThiThanhCong("Thêm phim thành công! Mã phim: [" + maP + "]");
      }
    } else {
      TienIchConsole::hienThiLoi("Thêm phim thất bại - Mã đã tồn tại, vi phạm hạn ngạch hoặc dữ liệu không hợp lệ!");
    }
    Sleep(1200);
  }

  void moQuanLyDanhSachPhim(int pageSize = 5, const std::string &tuKhoaKhoiTao = "", bool cheDoAdmin = true) {
    if (dvPhim.laySoLuong() == 0) {
      TienIchConsole::xoaManHinh();
      std::cout << "\n";
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("DANH SÁCH PHIM HIỆN CÓ");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("Hiện tại hệ thống chưa có bộ phim nào!");
      TienIchConsole::veKhungDuoi();
      TienIchConsole::choPhimBatKy();
      return;
    }

    bool dangTimKiem = false;
    std::string tuKhoa = "";
    DanhSachLienKet<Phim> dsKetQua;
    int trangHienTai = 1;

    if (!tuKhoaKhoiTao.empty()) {
      dsKetQua = dvPhim.timKiemPhim(tuKhoaKhoiTao);
      if (dsKetQua.laySoLuong() == 0) {
        TienIchConsole::hienThiLoiTamThoi("Không tìm thấy phim nào khớp với: '" + tuKhoaKhoiTao + "'!", 1500);
      } else {
        dangTimKiem = true;
        tuKhoa = tuKhoaKhoiTao;
      }
    }

    while (true) {
      const DanhSachLienKet<Phim> &dsHienThi = dangTimKiem ? dsKetQua : dvPhim.layDanhSach();
      int tongPhim = dsHienThi.laySoLuong();
      int tongTrang = (tongPhim + pageSize - 1) / pageSize;
      if (tongTrang == 0) tongTrang = 1;
      if (trangHienTai > tongTrang) trangHienTai = tongTrang;

      TienIchConsole::xoaManHinh();
      std::cout << "\n";
      TienIchConsole::veKhungTren();
      char tieuDe[128];
      if (dangTimKiem) {
        snprintf(tieuDe, sizeof(tieuDe), "KẾT QUẢ TÌM: \"%s\" [%d/%d - Khớp: %d]",
                 TienIchConsole::catChuoi(tuKhoa, 15).c_str(),
                 trangHienTai, tongTrang, tongPhim);
      } else {
        snprintf(tieuDe, sizeof(tieuDe), "QUẢN LÝ DANH SÁCH PHIM [Trang %d/%d - Tổng: %d]",
                 trangHienTai, tongTrang, tongPhim);
      }
      TienIchConsole::veDongGiua(tieuDe);
      TienIchConsole::veKhungGiua();
      if (cheDoAdmin && !dvPhim.layCanhBaoQuota().empty()) {
        TienIchConsole::veDong(dvPhim.layCanhBaoQuota());
        TienIchConsole::veDong("Phim đến ngày khởi chiếu vẫn chuyển đúng trạng thái.");
        TienIchConsole::veDong("Hãy điều chỉnh trước khi thêm hoặc mở thêm phim.");
        TienIchConsole::veKhungGiua();
      }

      Nut<Phim> *hienTai = dsHienThi.layDau();
      int boQua = (trangHienTai - 1) * pageSize;
      for (int i = 0; i < boQua && hienTai != nullptr; i++) {
        hienTai = hienTai->tiepTheo;
      }

      int demTrongTrang = 0;
      while (hienTai != nullptr && demTrongTrang < pageSize) {
        if (demTrongTrang > 0) TienIchConsole::veDuongKe();
        veThePhim(hienTai->duLieu);
        demTrongTrang++;
        hienTai = hienTai->tiepTheo;
      }

      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("[N]: Trang sau           [P]: Trang trước");
      if (cheDoAdmin) {
        TienIchConsole::veDong("[F]: Tìm kiếm phim       [G]: Nhảy đến trang");
        TienIchConsole::veDong("[S]: Đổi trạng thái      [D]: Xóa vĩnh viễn");
        TienIchConsole::veDong("[E]: Sửa thông tin phim");
      } else {
        TienIchConsole::veDong("[F]: Tìm kiếm phim       [G]: Nhảy đến trang");
      }
      if (dangTimKiem) {
        TienIchConsole::veDong("[R]: Xem tất cả phim     [0]: Quay lại Menu chính");
      } else {
        TienIchConsole::veDong("[0]: Quay lại Menu chính");
      }
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để thao tác: ");
      int ch = TienIchConsole::docPhimDieuHuong();

      if (ch == 'n' || ch == 'N') {
        if (trangHienTai < tongTrang) trangHienTai++;
      } else if (ch == 'p' || ch == 'P') {
        if (trangHienTai > 1) trangHienTai--;
      } else if (ch == 'f' || ch == 'F') {
        printf("\n\t\tNhập từ khóa tìm kiếm hoặc [0] / Enter để hủy: ");
        std::string kw;
        if (!TienIchConsole::docDongUtf8(kw)) break;
        std::string trimmedKw = QuanLyFile::trim(kw);
        if (!trimmedKw.empty()) {
          if (trimmedKw == "0" || trimmedKw == "q" || trimmedKw == "Q" || trimmedKw == "huy") {
            continue;
          }
          DanhSachLienKet<Phim> kq = dvPhim.timKiemPhim(trimmedKw);
          if (kq.laySoLuong() == 0) {
            TienIchConsole::hienThiLoiTamThoi("Không tìm thấy phim nào khớp với: '" + trimmedKw + "'!", 1500);
          } else {
            dsKetQua = kq;
            dangTimKiem = true;
            tuKhoa = trimmedKw;
            trangHienTai = 1;
          }
        }
      } else if ((ch == 'e' || ch == 'E') && cheDoAdmin) {
        if (!dvPhim.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa sửa phim do file phim.txt lỗi!");
          TienIchConsole::choPhimBatKy();
          continue;
        }
        std::string ma, ten, loai, dd, tl, hetDot;
        std::cout << "Mã phim [0 / Enter: hủy]: ";
        if (!std::getline(std::cin, ma)) break;
        ma = QuanLyFile::trim(ma);
        if (ma.empty() || ma == "0") continue;
        Phim *p = dvPhim.timPhimTheoMa(ma);
        if (!p) {
          TienIchConsole::hienThiLoiTamThoi("Không tìm thấy mã phim '" + ma + "'!", 1200); continue;
        }
        Phim cu = *p;
        std::cout << "Nhấn Enter để giữ nguyên từng mục.\n";
        std::cout << "Tên phim [" << p->layTenPhim() << "]: ";
        if (!std::getline(std::cin, ten)) break;
        std::cout << "Thể loại [" << p->layTheLoai() << "]: ";
        if (!std::getline(std::cin, loai)) break;
        std::cout << "Đạo diễn [" << p->layDaoDien() << "]: ";
        if (!std::getline(std::cin, dd)) break;
        std::cout << "Thời lượng phút [" << p->layThoiLuong() << "]: ";
        if (!std::getline(std::cin, tl)) break;
        std::cout << "Ngày hết đợt YYYY-MM-DD hoặc DD/MM/YYYY ["
                  << TienIchNgay::dinhDangHienThi(p->layNgayKetThuc()) << "]: ";
        if (!std::getline(std::cin, hetDot)) break;
        if (QuanLyFile::trim(ten).empty() && QuanLyFile::trim(loai).empty() &&
            QuanLyFile::trim(dd).empty() && QuanLyFile::trim(tl).empty() && QuanLyFile::trim(hetDot).empty()) {
          TienIchConsole::hienThiThanhCong("Đã giữ nguyên thông tin phim."); Sleep(1000); continue;
        }
        if ((!QuanLyFile::trim(ten).empty() || !QuanLyFile::trim(tl).empty() ||
             !QuanLyFile::trim(hetDot).empty()) && baoLoiNeuLichBiKhoa()) continue;
        if (!dvPhim.suaMotPhanThongTinPhim(ma, ten, loai, dd, tl, hetDot)) {
          TienIchConsole::hienThiLoi("Dữ liệu không hợp lệ hoặc thay đổi xung đột lịch đã xếp.");
          TienIchConsole::hienThiLoi("Tên <= 45, thể loại <= 30, đạo diễn <= 25 ký tự (không chứa '|'); hết đợt 1-365 ngày.");
          TienIchConsole::choPhimBatKy(); continue;
        }
        if (!dvPhim.luuDanhSach()) {
          *p = cu; TienIchConsole::hienThiLoi("Lưu thất bại!"); TienIchConsole::choPhimBatKy(); continue;
        }
        if (p->layTenPhim() != cu.layTenPhim() && !dvDatVe.capNhatTenPhimSuatChieu(ma, p->layTenPhim())) {
          TienIchConsole::hienThiLoi("Đã lưu phim nhưng chưa đồng bộ được tên trong lịch. Bán vé bị khóa; kiểm tra file và mở lại ứng dụng.");
          TienIchConsole::choPhimBatKy(); continue;
        }
        if (p->layNgayKetThuc() > cu.layNgayKetThuc()) {
          dvDatVe.sinhLichChieuTuDong(dvPhim.layDanhSach(), DichVuDatVe::soNgayPhuLich());
          if (!dvDatVe.luuLichChieu()) {
            TienIchConsole::hienThiLoi("Đã lưu phim nhưng chưa đồng bộ/lưu được lịch chiếu cho phần ngày mở rộng. Kiểm tra lại dữ liệu!");
            TienIchConsole::choPhimBatKy(); continue;
          }
        }
        if (dangTimKiem) dsKetQua = dvPhim.timKiemPhim(tuKhoa);
        TienIchConsole::hienThiThanhCong("Đã sửa thông tin phim!"); Sleep(1000);
      } else if (ch == 's' || ch == 'S') {
        if (!cheDoAdmin) {
          TienIchConsole::hienThiLoiTamThoi("Chức năng chỉ dành cho Quản trị viên!", 1000); continue;
        }
        if (!dvPhim.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa đổi trạng thái phim do file phim.txt lỗi!");
          TienIchConsole::choPhimBatKy(); continue;
        }
        if (baoLoiNeuLichBiKhoa()) continue;
        printf("\n\t\t>> Nhập mã phim cần đổi trạng thái hoặc [0] / Enter để hủy - ví dụ 260001: ");
        std::string maP;
        if (!std::getline(std::cin, maP)) break;
        std::string trimmedMa = QuanLyFile::trim(maP);
        if (trimmedMa.empty() || trimmedMa == "0") continue;

        Phim *p = dvPhim.timPhimTheoMa(trimmedMa);
        if (p == nullptr) {
          TienIchConsole::hienThiLoiTamThoi("Không tìm thấy mã phim '" + trimmedMa + "'!", 1200); continue;
        }

        std::cout << "\n\t\tPhim: ";
        TienIchConsole::inChuCoMau("[" + p->layMaPhim() + "] ", TienIchConsole::MAU_MA_PHIM);
        std::cout << p->layTenPhim() << " | Trạng thái hiện tại: ";
        TienIchConsole::inChuCoMau("[" + p->layChuoiTrangThai() + "]\n",
                                   TienIchConsole::layMauTheoTrangThai(p->layTrangThai()));

        std::cout << "\t\tChọn trạng thái mới:\n";
        std::cout << "\t\tĐang chiếu: tự động khi đến ngày khởi chiếu.\n";
        std::cout << "\t\t  1: ";
        TienIchConsole::inChuCoMau("Sắp chiếu\n", TienIchConsole::MAU_SAP_CHIEU);
        std::cout << "\t\t  0: ";
        TienIchConsole::inChuCoMau("Ngừng chiếu\n", TienIchConsole::MAU_NGUNG_CHIEU);
        std::cout << "\t\t  [Enter] hoặc [9]: Giữ nguyên và hủy bỏ\n";
        std::cout << "\t\t>> Lựa chọn của bạn: ";

        std::string sChonTt;
        if (!std::getline(std::cin, sChonTt)) break;
        sChonTt = TienIchConsole::catKhoangTrang(sChonTt);
        if (sChonTt.empty() || sChonTt == "9" || sChonTt == "q" || sChonTt == "Q" || sChonTt == "huy") {
          TienIchConsole::hienThiThanhCongTamThoi("Đã giữ nguyên trạng thái cũ của phim.", 800); continue;
        }

        int chonTt = -1;
        if (sChonTt == "1") chonTt = 2;
        else if (sChonTt == "0") chonTt = 0;
        if (chonTt != 0 && chonTt != 2) {
          TienIchConsole::hienThiLoiTamThoi("Lựa chọn trạng thái không hợp lệ!", 1000); continue;
        }

        std::string loiGioiHan;
        if (!dvPhim.kiemTraGioiHanTrangThai(chonTt, loiGioiHan, p->layMaPhim())) {
          TienIchConsole::hienThiLoiTamThoi(loiGioiHan, 2000); continue;
        }

        Phim truoc = *p;
        Phim duKien = *p;
        if (chonTt == 2) {
          std::string ngayMoi, soNgay;
          std::cout << "LÊN LỊCH SẮP CHIẾU — Ngày khởi chiếu phải sau hôm nay.\n";
          std::cout << "Ngày khởi chiếu YYYY-MM-DD hoặc DD/MM/YYYY [Enter: hủy]: ";
          if (!std::getline(std::cin, ngayMoi)) break;
          ngayMoi = QuanLyFile::trim(ngayMoi);
          if (ngayMoi.empty()) {
            TienIchConsole::hienThiThanhCong("Đã hủy đổi trạng thái."); Sleep(800); continue;
          }
          std::cout << "Thời hạn chiếu 1-365 ngày [Enter: hủy]: ";
          if (!std::getline(std::cin, soNgay)) break;
          soNgay = QuanLyFile::trim(soNgay);
          if (soNgay.empty()) {
            TienIchConsole::hienThiThanhCong("Đã hủy đổi trạng thái."); Sleep(800); continue;
          }
          int sn = 0;
          TienIchNgay::phanTichSoNguyenKhongAm(soNgay, sn);
          if (!DichVuPhim::lapDotChieuMoi(*p, chonTt, ngayMoi, sn, duKien)) {
            TienIchConsole::hienThiLoiTamThoi("Ngày khởi chiếu phải hợp lệ và sau hôm nay; thời hạn 1-365 ngày.", 1500); continue;
          }
        }
        if (chonTt != 0 && duKien.tinhTrangThaiTheoNgay(TienIchNgay::layNgayHienTaiISO()) != chonTt) {
          TienIchConsole::hienThiLoi("Ngày và thời hạn không khớp trạng thái đã chọn."); Sleep(1500); continue;
        }
        if (chonTt == 2 && dvDatVe.coSuatDaBanNgoaiDot(duKien)) {
          TienIchConsole::hienThiLoi("Đã có vé bán cho suất chiếu nằm ngoài đợt chiếu mới! Không thể dời sang Sắp chiếu.");
          TienIchConsole::choPhimBatKy(); continue;
        }
        duKien.setTrangThai(chonTt);
        if (duKien.layTrangThai() == truoc.layTrangThai() &&
            duKien.layNgayKhoiChieu() == truoc.layNgayKhoiChieu() &&
            duKien.laySoNgayChieu() == truoc.laySoNgayChieu()) {
          TienIchConsole::hienThiThanhCong("Đã giữ nguyên trạng thái phim."); Sleep(800); continue;
        }
        std::cout << "\nXÁC NHẬN ĐỔI TRẠNG THÁI: " << p->layTenPhim()
                  << "\n  " << truoc.layChuoiTrangThai() << " -> " << duKien.layChuoiTrangThai()
                  << "\n  Khởi chiếu: " << duKien.layNgayKhoiChieu()
                  << " | Hết đợt: " << TienIchNgay::dinhDangHienThi(duKien.layNgayKetThuc())
                  << " | Số ngày: " << duKien.laySoNgayChieu() << "\n";
        if (chonTt == 0) std::cout << "Suất tương lai chưa bán vé sẽ hủy; giữ suất đã bán và lịch sử.\n";
        else std::cout << "Ngày khởi chiếu chưa bảo đảm có suất. Lịch đã xếp được giữ nguyên;\n"
                          "phim mới chỉ được bổ sung vào khung giờ trống phù hợp.\n";
        if (chonTt == 2) {
          const int duKienDangChieu = dvPhim.demPhimDangChieuDuKien(duKien);
          std::cout << "Dự kiến ngày " << duKien.layNgayKhoiChieu() << ": " << duKienDangChieu
                    << "/" << DichVuPhim::GIOI_HAN_DANG_CHIEU << " phim đang chiếu.\n";
          if (duKienDangChieu > DichVuPhim::GIOI_HAN_DANG_CHIEU)
            std::cout << "CẢNH BÁO: Vượt quota. Hãy đổi ngày hoặc chủ động ngừng phim khác;\n"
                         "chương trình không tự ngừng phim để đủ quota.\n";
        }
        std::cout << "[1/Y]: Xác nhận | [Enter/Khác]: Hủy: ";
        std::string xacNhan;
        if (!std::getline(std::cin, xacNhan)) break;
        xacNhan = QuanLyFile::trim(xacNhan);
        if (xacNhan != "1" && xacNhan != "y" && xacNhan != "Y") {
          TienIchConsole::hienThiThanhCong("Đã hủy đổi trạng thái. Dữ liệu được giữ nguyên."); Sleep(1000); continue;
        }
        *p = duKien;
        p->setTrangThai(truoc.layTrangThai());
        if (!dvPhim.doiTrangThaiPhim(p->layMaPhim(), chonTt)) {
          *p = truoc;
          TienIchConsole::hienThiLoiTamThoi("Đợt chiếu không hợp lệ. Cập nhật ngày khởi chiếu và thời hạn trước khi mở lại.", 1500); continue;
        }
        if (!dvPhim.luuDanhSach()) {
          *p = truoc; TienIchConsole::hienThiLoi("Lưu phim thất bại!"); TienIchConsole::choPhimBatKy(); continue;
        }
        if (dangTimKiem) dsKetQua = dvPhim.timKiemPhim(tuKhoa);
        xuLyHauDoiTrangThai(p->layMaPhim(), chonTt);
      } else if (ch == 'd' || ch == 'D') {
        if (!cheDoAdmin) {
          TienIchConsole::hienThiLoiTamThoi("Chức năng chỉ dành cho Quản trị viên!", 1000); continue;
        }
        if (!dvPhim.duLieuCoHopLe()) {
          TienIchConsole::hienThiLoi("Hệ thống đang khóa xóa phim do file phim.txt lỗi!");
          TienIchConsole::choPhimBatKy(); continue;
        }
        if (baoLoiNeuLichBiKhoa()) continue;
        printf("\n\t\t>> Nhập mã phim cần xóa vĩnh viễn hoặc [0] / Enter để hủy - ví dụ 260001: ");
        std::string maP;
        if (!std::getline(std::cin, maP)) break;
        std::string trimmedMa = QuanLyFile::trim(maP);
        if (trimmedMa.empty() || trimmedMa == "0") continue;

        Phim *p = dvPhim.timPhimTheoMa(trimmedMa);
        if (p == nullptr) {
          TienIchConsole::hienThiLoiTamThoi("Không tìm thấy mã phim '" + trimmedMa + "'!", 1200); continue;
        }
        std::cout << "\n\t\t!! CẢNH BÁO: Xóa vĩnh viễn phim ";
        TienIchConsole::inChuCoMau("[" + p->layMaPhim() + "] ", TienIchConsole::MAU_MA_PHIM);
        std::cout << p->layTenPhim() << "\n";
        printf("\t\t>> Bạn có chắc chắn muốn xóa không? [y/Y: Đồng ý | Phím khác/Enter: Hủy]: ");
        std::string xacNhan;
        if (!std::getline(std::cin, xacNhan)) break;
        xacNhan = QuanLyFile::trim(xacNhan);
        if (xacNhan == "y" || xacNhan == "Y") {
          const auto truoc = dvPhim.layDanhSach();
          if (!dvPhim.xoaPhim(trimmedMa)) {
            TienIchConsole::hienThiLoi("Không thể xóa phim còn suất tương lai!"); Sleep(1500); continue;
          }
          if (!dvPhim.luuDanhSach()) {
            dvPhim.layDanhSach() = truoc;
            TienIchConsole::hienThiLoi("Không lưu được thay đổi. Phim chưa bị xóa.");
            TienIchConsole::choPhimBatKy(); continue;
          }
          if (dangTimKiem) dsKetQua = dvPhim.timKiemPhim(tuKhoa);
          TienIchConsole::hienThiThanhCongTamThoi("Đã xóa vĩnh viễn bộ phim khỏi hệ thống!", 1200);
        } else {
          TienIchConsole::hienThiLoiTamThoi("Đã hủy thao tác xóa!", 800);
        }
      } else if (ch == 'r' || ch == 'R') {
        if (dangTimKiem) {
          dangTimKiem = false;
          tuKhoa = "";
          trangHienTai = 1;
        }
      } else if (ch == 'g' || ch == 'G') {
        nhapTrangMoi(trangHienTai, tongTrang);
      } else if (ch == '0' || ch == 27) {
        break;
      }
    }
  }

  void sapXepTheoThoiLuong(int pageSize = 5) {
    const std::vector<Phim> mang = dvPhim.sapXepMangTheoThoiLuong();
    const int n = static_cast<int>(mang.size());
    if (n == 0) {
      TienIchConsole::xoaManHinh();
      std::cout << "\n";
      TienIchConsole::veKhungTren();
      TienIchConsole::veDongGiua("SẮP XẾP PHIM THEO THỜI LƯỢNG");
      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("Hiện tại hệ thống chưa có bộ phim nào!");
      TienIchConsole::veKhungDuoi();
      TienIchConsole::choPhimBatKy();
      return;
    }

    int tongTrang = (n + pageSize - 1) / pageSize;
    if (tongTrang == 0) tongTrang = 1;
    int trangHienTai = 1;

    while (true) {
      if (trangHienTai > tongTrang) trangHienTai = tongTrang;
      if (trangHienTai < 1) trangHienTai = 1;

      TienIchConsole::xoaManHinh();
      std::cout << "\n";
      TienIchConsole::veKhungTren();
      char tieuDe[128];
      snprintf(tieuDe, sizeof(tieuDe), "PHIM THEO THỜI LƯỢNG (Trang %d/%d – Tăng dần)",
               trangHienTai, tongTrang);
      TienIchConsole::veDongGiua(tieuDe);
      TienIchConsole::veKhungGiua();

      int batDau = (trangHienTai - 1) * pageSize;
      int ketThuc = batDau + pageSize;
      if (ketThuc > n) ketThuc = n;

      int demTrongTrang = 0;
      for (int i = batDau; i < ketThuc; i++) {
        if (demTrongTrang > 0) TienIchConsole::veDuongKe();
        veThePhim(mang[i]);
        demTrongTrang++;
      }

      TienIchConsole::veKhungGiua();
      TienIchConsole::veDong("[N]: Trang sau           [P]: Trang trước");
      TienIchConsole::veDong("[G]: Nhảy đến trang      [0]: Quay lại Menu chính");
      TienIchConsole::veKhungDuoi();

      printf("\n\t\t>> Nhấn phím để thao tác hoặc nhấn Esc để thoát: ");
      int ch = TienIchConsole::docPhimDieuHuong();

      if (ch == 'n' || ch == 'N') {
        if (trangHienTai < tongTrang) trangHienTai++;
      } else if (ch == 'p' || ch == 'P') {
        if (trangHienTai > 1) trangHienTai--;
      } else if (ch == 'g' || ch == 'G') {
        nhapTrangMoi(trangHienTai, tongTrang);
      } else if (ch == '0' || ch == 27) {
        break;
      }
    }
  }
};

#endif // GIAODIENPHIM_H

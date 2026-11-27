#ifndef QUANLYFILE_H
#define QUANLYFILE_H
#include "GhiFileAnToan.h"

#include "../cautruc/DanhSachLienKet.h"
#include "../giaodien/TienIchConsole.h"
#include "../models/NguoiDung.h"
#include "../models/NhanVien.h"
#include "../models/Phim.h"
#include "../models/QuanTriVien.h"
#include "../models/SuatChieu.h"
#include "../tienich/TienIchNgay.h"
#include <cctype>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <set>
#include <string>
#include <vector>

class QuanLyFile {
public:
  // Khử ký tự phân cách '|' và ký tự xuống dòng để chống phá hoại cấu trúc file CSV/delimited
  static std::string khuKyTuPhanCach(const std::string &s) {
    std::string ketQua = s;
    for (size_t i = 0; i < ketQua.length(); i++) {
      if (ketQua[i] == '|' || ketQua[i] == '\r' || ketQua[i] == '\n') {
        ketQua[i] = '-';
      }
    }
    return ketQua;
  }

  // Khử ký tự điều khiển (ASCII < 32 và 127) như null, bell (\a), backspace (\b), ANSI escape
  // nhưng bảo toàn 100% byte mở rộng UTF-8 (>= 128) để tiếng Việt không bị suy hao
  static std::string khuKyTuDieuKhien(const std::string &s) {
    std::string clean = "";
    for (unsigned char c : s) {
      if (c >= 32 && c != 127) {
        clean += static_cast<char>(c);
      }
    }
    return clean;
  }

  static std::string lamSachTruongGhi(const std::string &s) {
    return khuKyTuDieuKhien(khuKyTuPhanCach(s));
  }

  // Kiểm tra mã phim chuẩn định dạng hệ thống: đúng 6 ký số (YYXXXX, ví dụ: 260001)
  static bool kiemTraMaPhimHopLe(const std::string &ma) {
    if (ma.length() != 6) return false;
    for (char c : ma) {
      if (!std::isdigit(static_cast<unsigned char>(c))) {
        return false;
      }
    }
    return true;
  }

  // KIỂM TRA CHUỖI HỢP LỆ THEO BỘ 4 TIÊU CHÍ HÌNH THÁI HỌC ĐIỆN ẢNH (Dev-Team Consensus):
  // 1. Tiêu chí 1: Ngưỡng tối thiểu
  //    - choPhepSo = true (Tên phim): Cần ít nhất 2 chữ hoặc số (hỗ trợ "IT", "UP", "300", "1917"...)
  //    - choPhepSo = false (Thể loại, Đạo diễn): Bắt buộc cần ít nhất 2 chữ cái (không thể là số thuần túy)
  // 2. Tiêu chí 2: Chống đè phím spam ký tự (Anti-mash)
  //    - Không ký tự nào được lặp lại liên tiếp >= 4 lần (ví dụ: aaaa, oooo, xxxx...)
  // 3. Tiêu chí 3: Chống spam dấu câu liên tiếp
  //    - Dấu câu không được lặp lại >= 2 lần liên tiếp (,, !!, ??, --, //, __...)
  //    - Riêng dấu chấm '.' được phép tối đa 3 lần liên tiếp (...) cho dấu chấm lửng
  // 4. Tiêu chí 4: Tỷ lệ mật độ chữ cái (Alphanumeric Density >= 50%)
  //    - Số lượng chữ cái/chữ số phải chiếm ít nhất 50% tổng số ký tự hiển thị (loại trừ khoảng trắng)
  static bool kiemTraChuoiHopLe(const std::string &s, bool choPhepSo = true) {
    if (s.empty()) return false;

    int soChuCai = 0;
    int soChuSo = 0;
    int tongKyTuKhongTrang = 0;

    std::string kyTuTruoc = "";
    int soLanLapKyTu = 0;

    char dauCauTruoc = '\0';
    int soLanLapDauCau = 0;

    size_t i = 0;
    while (i < s.length()) {
      unsigned char c = static_cast<unsigned char>(s[i]);
      std::string kyTuHienTai = "";
      size_t byteLen = 1;

      if ((c & 0x80) == 0) {
        byteLen = 1;
        kyTuHienTai = s.substr(i, 1);
      } else if ((c & 0xE0) == 0xC0) {
        byteLen = 2;
        kyTuHienTai = s.substr(i, (i + 2 <= s.length()) ? 2 : 1);
      } else if ((c & 0xF0) == 0xE0) {
        byteLen = 3;
        kyTuHienTai = s.substr(i, (i + 3 <= s.length()) ? 3 : 1);
      } else if ((c & 0xF8) == 0xF0) {
        byteLen = 4;
        kyTuHienTai = s.substr(i, (i + 4 <= s.length()) ? 4 : 1);
      } else {
        byteLen = 1;
        kyTuHienTai = s.substr(i, 1);
      }
      i += byteLen;

      // Ký tự điều khiển và dấu '|' phân tách file bị từ chối tuyệt đối
      if (byteLen == 1 && (c < 0x20 || c == '|')) {
        return false;
      }

      // Xử lý khoảng trắng
      if (byteLen == 1 && std::isspace(c)) {
        dauCauTruoc = '\0';
        soLanLapDauCau = 0;
        kyTuTruoc = "";
        soLanLapKyTu = 0;
        continue;
      }

      tongKyTuKhongTrang++;

      // Tiêu chí 2: Kiểm tra lặp ký tự liên tiếp (Anti-mash)
      if (kyTuHienTai == kyTuTruoc) {
        soLanLapKyTu++;
        if (soLanLapKyTu >= 4) {
          return false; // Spam 1 ký tự >= 4 lần (vd: aaaa, oooo)
        }
      } else {
        kyTuTruoc = kyTuHienTai;
        soLanLapKyTu = 1;
      }

      // Phân loại ký tự
      if (byteLen > 1) {
        // Ký tự đa byte UTF-8 (tiếng Việt có dấu: á, à, ệ, ơ, Đ, đ...)
        soChuCai++;
        dauCauTruoc = '\0';
        soLanLapDauCau = 0;
      } else if (std::isalpha(c)) {
        soChuCai++;
        dauCauTruoc = '\0';
        soLanLapDauCau = 0;
      } else if (std::isdigit(c)) {
        soChuSo++;
        dauCauTruoc = '\0';
        soLanLapDauCau = 0;
      } else {
        // Dấu câu hoặc ký hiệu đặc biệt
        char dauCau = static_cast<char>(c);
        if (dauCau == dauCauTruoc) {
          soLanLapDauCau++;
          if (dauCau == '.' && soLanLapDauCau > 3) {
            return false; // Quá 3 dấu chấm liên tiếp
          }
          if (dauCau != '.' && soLanLapDauCau >= 2) {
            return false; // Dấu câu khác lặp >= 2 lần (,, !!, ??, --...)
          }
        } else {
          dauCauTruoc = dauCau;
          soLanLapDauCau = 1;
        }
      }
    }

    // Tiêu chí 1: Ngưỡng tối thiểu
    int tongChuVaSo = soChuCai + soChuSo;
    if (choPhepSo) {
      if (tongChuVaSo < 2) return false; // Tên phim cần >= 2 chữ hoặc số
    } else {
      if (soChuCai < 2) return false; // Thể loại / Đạo diễn bắt buộc có >= 2 chữ cái
    }

    // Tiêu chí 4: Tỷ lệ mật độ chữ cái / chữ số >= 50%
    if (tongKyTuKhongTrang == 0) return false;
    double tyLe = static_cast<double>(tongChuVaSo) / tongKyTuKhongTrang;
    if (tyLe < 0.5) {
      return false; // Ký tự chữ số bị loãng dưới 50% (ví dụ: a,,,,,,,,,,,,,,)
    }

    return true;
  }

  static bool kiemTraTenPhimHopLe(const std::string &s) {
    return kiemTraChuoiHopLe(s, true);
  }

  static bool kiemTraTheLoaiHopLe(const std::string &s) {
    return kiemTraChuoiHopLe(s, false);
  }

  static bool kiemTraDaoDienHopLe(const std::string &s) {
    return kiemTraChuoiHopLe(s, false);
  }

  // Khái quát hoá tương thích ngược
  static bool coNoiDungCoNghia(const std::string &s) {
    return kiemTraTenPhimHopLe(s);
  }

  static bool chiGomChuSo(const std::string &s, size_t doDai) {
    if (s.size() != doDai) return false;
    for (unsigned char ch : s) {
      if (ch < '0' || ch > '9') return false;
    }
    return true;
  }

  static bool kiemTraCCCDHopLe(const std::string &cccd) {
    return chiGomChuSo(trim(cccd), 12);
  }

  static bool kiemTraSDTHopLe(const std::string &sdt) {
    const std::string clean = trim(sdt);
    return chiGomChuSo(clean, 10) && clean[0] == '0';
  }

  static bool kiemTraTaiKhoanHopLe(const std::string &tk) {
    if (tk.empty() || tk.size() > TienIchConsole::MAX_TAI_KHOAN) return false;
    for (unsigned char c : tk) {
      if (c < 33 || c > 126 || c == '|') return false;
    }
    return true;
  }

  static bool kiemTraMatKhauHopLe(const std::string &mk) {
    if (mk.empty() || mk.size() > TienIchConsole::MAX_MAT_KHAU) return false;
    if (trim(mk).empty()) return false;
    for (unsigned char c : mk) {
      if (c < 32 || c > 126 || c == '|') return false;
    }
    return true;
  }

  // Phân tích số thực không âm chuẩn thập phân (từ chối '+', ký tự lạ, dạng khoa học, hex-float, NaN/Inf)
  static bool phanTichSoThucKhongAm(const std::string &raw, double &ketQua,
                                    double gioiHanToiDa = 1000000000000.0) {
    const std::string s = trim(raw);
    if (s.empty()) return false;
    bool coDauCham = false;
    bool coChuSo = false;
    for (char ch : s) {
      if (ch >= '0' && ch <= '9') {
        coChuSo = true;
      } else if (ch == '.' && !coDauCham) {
        coDauCham = true;
      } else {
        return false;
      }
    }
    if (!coChuSo) return false;
    try {
      size_t used = 0;
      double val = std::stod(s, &used);
      if (used != s.size() || !std::isfinite(val) || val < 0.0 || val > gioiHanToiDa) {
        return false;
      }
      ketQua = val;
      return true;
    } catch (...) {
      return false;
    }
  }

  // Trim khoảng trắng đầu cuối
  static std::string trim(const std::string &str) {
    size_t dau = str.find_first_not_of(" \t\r\n");
    if (dau == std::string::npos) return "";
    size_t cuoi = str.find_last_not_of(" \t\r\n");
    return str.substr(dau, cuoi - dau + 1);
  }

  static bool ghiDanhSachPhim(const std::string &duongDan,
                              const DanhSachLienKet<Phim> &dsPhim) {
    return ghiFileAnToan(duongDan, [&](std::ostream &file) {

    Nut<Phim> *hienTai = dsPhim.layDau();
    while (hienTai != nullptr) {
      file << lamSachTruongGhi(hienTai->duLieu.layMaPhim()) << "|"
           << lamSachTruongGhi(hienTai->duLieu.layTenPhim()) << "|"
           << lamSachTruongGhi(hienTai->duLieu.layTheLoai()) << "|"
           << lamSachTruongGhi(hienTai->duLieu.layDaoDien()) << "|"
           << hienTai->duLieu.layThoiLuong() << "|"
           << hienTai->duLieu.layTrangThai() << "|"
           << hienTai->duLieu.layNgayKhoiChieu() << "|"
           << hienTai->duLieu.laySoNgayChieu() << "|days-v2\n";
      hienTai = hienTai->tiepTheo;
    }

    });
  }

  // Đọc danh sách phim với Màng Lọc Phòng Thủ 3 Tầng Toàn Diện (Defensive Ingestion Pipeline):
  // 1. TẦNG CẤU TRÚC: Hỗ trợ linh hoạt cả 6 cột cũ và 8 cột mới (Vòng đời rạp phim)
  // 2. TẦNG NGỮ NGHĨA: Từ chối chuỗi vô nghĩa/ký tự rác (toàn dấu phẩy, ký hiệu lạ), thời lượng 1-600 phút
  // 3. TẦNG BIÊN AN TOÀN: Tự động kẹp biên độ dài (45 / 30 / 25) và đồng bộ trạng thái thời gian thực
  static bool docDanhSachPhim(const std::string &duongDan,
                              DanhSachLienKet<Phim> &dsPhim) {
    std::ifstream file(duongDanTuUtf8(duongDan));
    if (!file.is_open()) {
      return false;
    }
    bool hopLe = true;
    std::vector<Phim> tam;
    std::set<std::string> maDaCo;
    std::string dong;
    std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();
    int dongSo = 0;

    while (std::getline(file, dong)) {
      ++dongSo;
      if (!dong.empty() && dong.back() == '\r') {
        dong.pop_back();
      }
      if (dong.empty()) {
        continue;
      }

      std::vector<std::string> cols;
      std::stringstream ss(dong);
      std::string tok;
      while (std::getline(ss, tok, '|')) {
        cols.push_back(tok);
      }
      if (dong.back() == '|') cols.push_back("");
      auto baoLoiDong = [&]() {
        std::cerr << "Phim khong hop le tai dong " << dongSo << ".\n";
        hopLe = false;
      };
      if (cols.size() < 5 || cols.size() > 9) {
        baoLoiDong();
        continue;
      }

      std::string maPhim = cols[0], tenPhim = cols[1], theLoai = cols[2], daoDien = cols[3];
      std::string chuoiThoiLuong = cols[4];
      std::string chuoiTrangThai = (cols.size() > 5) ? cols[5] : "";
      std::string chuoiNgayKC = (cols.size() > 6) ? cols[6] : "";
      std::string chuoiSoNgayChieu = (cols.size() > 7) ? cols[7] : "";
      std::string phienBan = (cols.size() > 8) ? trim(khuKyTuDieuKhien(cols[8])) : "";

      // TẦNG 1: Khử ký tự điều khiển và chuẩn hóa khoảng trắng thừa
      maPhim = trim(khuKyTuDieuKhien(maPhim));
      // Khử UTF-8 BOM (0xEF, 0xBB, 0xBF) nếu xuất hiện ở đầu dòng 1
      if (maPhim.length() >= 3 &&
          static_cast<unsigned char>(maPhim[0]) == 0xEF &&
          static_cast<unsigned char>(maPhim[1]) == 0xBB &&
          static_cast<unsigned char>(maPhim[2]) == 0xBF) {
        maPhim = maPhim.substr(3);
      }
      tenPhim = trim(khuKyTuDieuKhien(tenPhim));
      theLoai = trim(khuKyTuDieuKhien(theLoai));
      daoDien = trim(khuKyTuDieuKhien(daoDien));

      // Kiểm tra định dạng mã phim (bắt buộc đúng 6 ký số YYXXXX)
      if (!kiemTraMaPhimHopLe(maPhim)) {
        baoLoiDong();
        continue;
      }

      // TẦNG 2: Kiểm tra nội dung hợp lệ theo bộ 4 tiêu chí hình thái học điện ảnh
      if (!kiemTraTenPhimHopLe(tenPhim) || !kiemTraTheLoaiHopLe(theLoai) || !kiemTraDaoDienHopLe(daoDien)) {
        baoLoiDong();
        continue;
      }

      // Kiểm tra và ép kiểu thời lượng an toàn (bắt buộc đúng nguyên chuỗi)
      int thoiLuong = 0;
      if (!TienIchNgay::phanTichSoNguyenToanPhan(chuoiThoiLuong, thoiLuong) || thoiLuong <= 0 || thoiLuong > 600) {
        baoLoiDong();
        continue;
      }

      // Kiểm tra trạng thái (0: Ngừng chiếu, 1: Đang chiếu, 2: Sắp chiếu)
      int trangThai = 1;
      if (!trim(chuoiTrangThai).empty()) {
        if (!TienIchNgay::phanTichSoNguyenToanPhan(chuoiTrangThai, trangThai) ||
            (trangThai != 0 && trangThai != 1 && trangThai != 2)) {
          baoLoiDong();
          continue;
        }
      }

      // Ngày khởi chiếu và số ngày chiếu (Tương thích ngược 6 cột -> mặc định)
      std::string ngayKC = trim(chuoiNgayKC);
      if (ngayKC.empty()) {
        ngayKC = "2026-10-24";
      } else {
        ngayKC = TienIchNgay::chuanHoaISO(ngayKC);
        std::tm parsedKC{};
        if (!TienIchNgay::phanTichISO(ngayKC, parsedKC)) {
          baoLoiDong();
          continue;
        }
      }

      int soNgayChieu = 30;
      if (!trim(chuoiSoNgayChieu).empty()) {
        if (!TienIchNgay::phanTichSoNguyenToanPhan(chuoiSoNgayChieu, soNgayChieu) || soNgayChieu < 1 || soNgayChieu > 365) {
          baoLoiDong();
          continue;
        }
      }

      if (!phienBan.empty() && phienBan != "days-v2") {
        baoLoiDong();
        continue;
      }
      // Dữ liệu cũ lưu khoảng cách ngày; giữ nguyên ngày cuối và không vượt trần 365 ngày.
      if (phienBan != "days-v2") {
        ++soNgayChieu;
        if (soNgayChieu > 365) soNgayChieu = 365;
      }

      // TẦNG 3: Kẹp biên an toàn (Bounds Clamping) chống tràn dữ liệu giao diện
      tenPhim = TienIchConsole::catChuoi(tenPhim, 45);
      theLoai = TienIchConsole::catChuoi(theLoai, 30);
      daoDien = TienIchConsole::catChuoi(daoDien, 25);

      // Chống trùng lặp mã phim trong file
      if (!maDaCo.insert(maPhim).second) {
        baoLoiDong();
        continue;
      }

      Phim p(maPhim, tenPhim, theLoai, daoDien, thoiLuong, trangThai, ngayKC, soNgayChieu);
      p.dongBoTrangThaiThoiGianThuc(ngayHienTai);
      tam.push_back(p);
    }
    const bool streamBad = file.bad();
    file.close();
    if (!hopLe || streamBad || file.bad()) {
      return false;
    }
    dsPhim = DanhSachLienKet<Phim>();
    for (const auto &p : tam) {
      dsPhim.themCuoi(p);
    }
    return true;
  }

  // Đọc danh sách suất chiếu từ file dulieu/suatchieu.txt (nạp nguyên khối qua bộ đệm tạm)
  static bool docDanhSachSuatChieu(const std::string &duongDan,
                                   DanhSachLienKet<SuatChieu *> &dsSuatChieu) {
    std::ifstream file(duongDanTuUtf8(duongDan));
    if (!file.is_open()) {
      return false;
    }
    std::vector<SuatChieu *> tam;
    auto donTam = [&]() {
      for (SuatChieu *sc : tam) delete sc;
      tam.clear();
    };
    std::set<std::string> maDaCo;
    std::set<std::string> kheDaCo;
    std::string dong;
    int dongSo = 0;

    while (std::getline(file, dong)) {
      ++dongSo;
      if (!dong.empty() && dong.back() == '\r') {
        dong.pop_back();
      }
      if (dong.empty()) continue;

      std::vector<std::string> tokens;
      std::stringstream ss(dong);
      std::string tok;
      while (std::getline(ss, tok, '|')) {
        tokens.push_back(tok);
      }
      if (dong.back() == '|') tokens.push_back("");

      auto baoLoi = [&](const std::string &nhan, const std::string &id = "") -> bool {
        std::cerr << nhan << " at line " << dongSo;
        if (!id.empty()) std::cerr << " (" << id << ")";
        std::cerr << "\n";
        donTam();
        return false;
      };

      if (tokens.size() != 10) return baoLoi("Invalid show columns");
      for (const auto &t : tokens) {
        if (coKyTuDieuKhien(t)) return baoLoi("Invalid control char in show");
      }

      const std::string maSC = trim(tokens[0]);
      const std::string maPhim = trim(tokens[1]);
      const std::string tenPhim = trim(tokens[2]);
      const std::string ngayChieu = trim(tokens[3]);
      const std::string gioChieu = trim(tokens[4]);
      const std::string maPhong = trim(tokens[5]);
      const std::string tenPhong = trim(tokens[6]);
      const std::string chuoiSoHang = tokens[7];
      const std::string chuoiSoCot = tokens[8];
      const std::string chuoiGhe = tokens[9];

      int soHang = 0, soCot = 0;
      if (!TienIchNgay::phanTichSoNguyenKhongAm(chuoiSoHang, soHang) ||
          !TienIchNgay::phanTichSoNguyenKhongAm(chuoiSoCot, soCot) ||
          soHang < 1 || soHang > 26 || soCot < 1 || soCot > 100) {
        return baoLoi("Invalid room", maSC);
      }

      std::tm parsed{};
      if (maSC.empty() || maPhim.empty() || tenPhim.empty() ||
          maPhong.empty() || tenPhong.empty() ||
          !TienIchNgay::kiemTraDinhDangGio(gioChieu) ||
          !TienIchNgay::phanTichISO(ngayChieu, parsed) ||
          !maDaCo.insert(maSC).second ||
          !kheDaCo.insert(maPhong + "|" + ngayChieu + "|" + gioChieu).second ||
          chuoiGhe.size() != static_cast<size_t>(soHang * soCot) ||
          chuoiGhe.find_first_not_of("01") != std::string::npos) {
        return baoLoi("Invalid show", maSC);
      }

      SuatChieu *sc = new SuatChieu(maSC, maPhim, tenPhim, ngayChieu, gioChieu,
                                    maPhong, tenPhong, soHang, soCot);
      if (sc->layPhongChieu() != nullptr) {
        sc->layPhongChieu()->napChuoiTrangThaiGhe(chuoiGhe);
      }
      tam.push_back(sc);
    }

    const bool streamBad = file.bad();
    file.close();
    if (streamBad || file.bad()) {
      donTam();
      return false;
    }

    while (dsSuatChieu.layDau() != nullptr) {
      delete dsSuatChieu.layDau()->duLieu;
      dsSuatChieu.xoaDau();
    }
    for (SuatChieu *sc : tam) {
      dsSuatChieu.themCuoi(sc);
    }
    return true;
  }

  // Ghi danh sách suất chiếu và toàn bộ trạng thái ghế vào file dulieu/suatchieu.txt
  static bool ghiDanhSachSuatChieu(const std::string &duongDan,
                                   const DanhSachLienKet<SuatChieu *> &dsSuatChieu) {
    return ghiFileAnToan(duongDan, [&](std::ostream &file) {
    Nut<SuatChieu *> *hienTai = dsSuatChieu.layDau();
    while (hienTai != nullptr) {
      SuatChieu *sc = hienTai->duLieu;
      if (sc != nullptr && sc->layPhongChieu() != nullptr) {
        file << sc->layMaSuatChieu() << "|"
             << sc->layMaPhim() << "|"
             << lamSachTruongGhi(sc->layTenPhim()) << "|"
             << sc->layNgayChieu() << "|"
             << sc->layGioChieu() << "|"
             << sc->layPhongChieu()->layMaPhong() << "|"
             << lamSachTruongGhi(sc->layPhongChieu()->layTenPhong()) << "|"
             << sc->layPhongChieu()->laySoHang() << "|"
             << sc->layPhongChieu()->laySoCot() << "|"
             << sc->layPhongChieu()->xuatChuoiTrangThaiGhe() << "\n";
      }
      hienTai = hienTai->tiepTheo;
    }
    });
  }

  static bool coKyTuDieuKhien(const std::string &s) {
    for (unsigned char c : s) {
      if (c < 32 || c == 127) return true;
    }
    return false;
  }

  static std::string vietThuongAscii(const std::string &s) {
    std::string kq = s;
    for (char &c : kq) {
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return kq;
  }

  static bool docDanhSachNguoiDung(const std::string &duongDan,
                                   DanhSachLienKet<NguoiDung *> &dsNguoiDung) {
    std::ifstream file(duongDanTuUtf8(duongDan));
    if (!file.is_open()) {
      return false;
    }

    std::vector<NguoiDung *> tam;
    auto donTam = [&]() {
      for (NguoiDung *nd : tam) delete nd;
      tam.clear();
    };

    std::set<std::string> maDaCo;
    std::set<std::string> tkDaCo;
    std::string dong;
    int dongSo = 0;

    while (std::getline(file, dong)) {
      ++dongSo;
      if (!dong.empty() && dong.back() == '\r') {
        dong.pop_back();
      }
      if (dong.empty()) {
        continue;
      }

      std::vector<std::string> tokens;
      std::string token;
      std::stringstream ss(dong);
      while (std::getline(ss, token, '|')) {
        tokens.push_back(token);
      }
      if (dong.back() == '|') tokens.push_back("");

      auto baoLoi = [&]() -> bool {
        std::cerr << "Tai khoan khong hop le tai dong " << dongSo << ".\n";
        donTam();
        return false;
      };

      if (tokens.size() < 5 || tokens.size() > 8) return baoLoi();
      for (const auto &t : tokens) {
        if (coKyTuDieuKhien(t)) return baoLoi();
      }

      std::string ma = trim(tokens[0]);
      std::string taiKhoan = trim(tokens[1]);
      std::string matKhau = trim(tokens[2]);
      std::string hoTen = trim(tokens[3]);
      std::string vaiTro = trim(tokens[4]);

      if (ma.empty() || taiKhoan.empty() || matKhau.empty() || hoTen.empty()) return baoLoi();
      if (vaiTro != "ADMIN" && vaiTro != "NHANVIEN") return baoLoi();
      if (!maDaCo.insert(vietThuongAscii(ma)).second ||
          !tkDaCo.insert(vietThuongAscii(taiKhoan)).second) {
        return baoLoi();
      }

      std::string cccd = (tokens.size() > 5 && !trim(tokens[5]).empty()) ? trim(tokens[5]) : "Chưa cập nhật";
      std::string sdt = (tokens.size() > 6 && !trim(tokens[6]).empty()) ? trim(tokens[6]) : "Chưa cập nhật";
      std::string diaChi = (tokens.size() > 7 && !trim(tokens[7]).empty()) ? trim(tokens[7]) : "Chưa cập nhật";

      if (vaiTro == "ADMIN") {
        tam.push_back(new QuanTriVien(ma, taiKhoan, matKhau, hoTen,
                                      (cccd == "Chưa cập nhật" ? "Hệ thống" : cccd),
                                      (sdt == "Chưa cập nhật" ? "Hệ thống" : sdt),
                                      (diaChi == "Chưa cập nhật" ? "Hệ thống" : diaChi)));
      } else {
        tam.push_back(new NhanVien(ma, taiKhoan, matKhau, hoTen, cccd, sdt, diaChi));
      }
    }

    const bool streamBad = file.bad();
    file.close();
    if (streamBad || file.bad()) {
      std::cerr << "Loi luong doc file nguoi dung.\n";
      donTam();
      return false;
    }

    while (dsNguoiDung.layDau() != nullptr) {
      delete dsNguoiDung.layDau()->duLieu;
      dsNguoiDung.xoaDau();
    }
    for (NguoiDung *nd : tam) {
      dsNguoiDung.themCuoi(nd);
    }
    return true;
  }

  static bool ghiDanhSachNguoiDung(const std::string &duongDan,
                                   const DanhSachLienKet<NguoiDung *> &dsNguoiDung) {
    return ghiFileAnToan(duongDan, [&](std::ostream &file) {

    Nut<NguoiDung *> *hienTai = dsNguoiDung.layDau();
    while (hienTai != nullptr) {
      NguoiDung *nd = hienTai->duLieu;
      if (nd != nullptr) {
        file << lamSachTruongGhi(nd->layMa()) << "|"
             << lamSachTruongGhi(nd->layTaiKhoan()) << "|"
             << lamSachTruongGhi(nd->layMatKhau()) << "|"
             << lamSachTruongGhi(nd->layHoTen()) << "|"
             << nd->layMaVaiTro() << "|"
             << lamSachTruongGhi(nd->layCCCD()) << "|"
             << lamSachTruongGhi(nd->laySoDienThoai()) << "|"
             << lamSachTruongGhi(nd->layDiaChi()) << "\n";
      }
      hienTai = hienTai->tiepTheo;
    }
    });
  }
};

#endif

#ifndef DICHVUPHIM_H
#define DICHVUPHIM_H

#include "../cautruc/DanhSachLienKet.h"
#include "../giaodien/TienIchConsole.h"
#include "../luutru/QuanLyFile.h"
#include "../models/Phim.h"
#include <cstddef>
#include <cstdio>
#include <ctime>
#include <functional>
#include <vector>

class DichVuPhim {
public:
  static const int GIOI_HAN_DANG_CHIEU = 5;
  static const int GIOI_HAN_SAP_CHIEU = 5;

private:
  DanhSachLienKet<Phim> dsPhim;
  bool duLieuHopLe = true;

  static void hoanDoi(Phim &a, Phim &b) {
    Phim temp = a;
    a = b;
    b = temp;
  }

  static int phanHoach(Phim arr[], int thap, int cao) {
    hoanDoi(arr[thap + (cao - thap) / 2], arr[cao]);
    int chot = arr[cao].layThoiLuong();
    int i = thap - 1;
    for (int j = thap; j < cao; j++) {
      if (arr[j].layThoiLuong() < chot) {
        i++;
        hoanDoi(arr[j], arr[i]);
      }
    }
    hoanDoi(arr[i + 1], arr[cao]);
    return i + 1;
  }

  static void quickSort(Phim arr[], int thap, int cao) {
    if (thap < cao) {
      int pi = phanHoach(arr, thap, cao);
      quickSort(arr, thap, pi - 1);
      quickSort(arr, pi + 1, cao);
    }
  }

public:
  // Thuat toan tu dong sinh ma phim 6 chu so theo chuan YYXXXX (2 so nam + 4 so thu tu)
  // Vi du: nam 2026 -> bat dau tu 260001 den 269999 (dung luong 10.000 phim/nam)
  std::string sinhMaPhimTuDong() const {
    time_t bayGio = time(nullptr);
    tm *thoiGian = localtime(&bayGio);
    int namHienTai = (thoiGian != nullptr) ? ((thoiGian->tm_year + 1900) % 100) : 26;

    char prefix[4];
    snprintf(prefix, sizeof(prefix), "%02d", namHienTai);
    std::string strPrefix = prefix;

    int maxSeq = 0;
    Nut<Phim> *hienTai = dsPhim.layDau();
    while (hienTai != nullptr) {
      std::string ma = hienTai->duLieu.layMaPhim();
      // Kiem tra ma co dung 6 ky tu va bat dau bang nam hien tai (vd "260001")
      if (ma.length() == 6 && ma.substr(0, 2) == strPrefix) {
        try {
          int seq = std::stoi(ma.substr(2));
          if (seq > maxSeq) {
            maxSeq = seq;
          }
        } catch (...) {}
      }
      hienTai = hienTai->tiepTheo;
    }

    int nextSeq = maxSeq + 1;
    if (nextSeq > 9999) {
      nextSeq = 1;
      while (nextSeq <= 9999) {
        char cand[16];
        snprintf(cand, sizeof(cand), "%02d%04d", namHienTai, nextSeq);
        bool trung = false;
        for (auto n = dsPhim.layDau(); n != nullptr; n = n->tiepTheo) {
          if (n->duLieu.layMaPhim() == cand) { trung = true; break; }
        }
        if (!trung) return std::string(cand);
        ++nextSeq;
      }
      return "";
    }
    char buf[16];
    snprintf(buf, sizeof(buf), "%02d%04d", namHienTai, nextSeq);
    return std::string(buf);
  }

  Phim *timPhimTheoMa(const std::string &maPhim) {
    Nut<Phim> *hienTai = dsPhim.layDau();

    while (hienTai != nullptr) {
      if (hienTai->duLieu.layMaPhim() == maPhim) {
        return &(hienTai->duLieu);
      }
      hienTai = hienTai->tiepTheo;
    }
    return nullptr;
  }

  // Đếm số lượng phim theo từng trạng thái (1: Đang chiếu, 2: Sắp chiếu, 0: Ngừng chiếu)
  int demSoPhimTheoTrangThai(int tt) const {
    int dem = 0;
    Nut<Phim> *cur = dsPhim.layDau();
    while (cur != nullptr) {
      if (cur->duLieu.layTrangThai() == tt) {
        dem++;
      }
      cur = cur->tiepTheo;
    }
    return dem;
  }

  std::string layCanhBaoQuota() const {
    const int dang=demSoPhimTheoTrangThai(1), sap=demSoPhimTheoTrangThai(2);
    if (dang<=GIOI_HAN_DANG_CHIEU && sap<=GIOI_HAN_SAP_CHIEU) return "";
    return "CẢNH BÁO QUOTA: Đang chiếu " + std::to_string(dang) + "/" +
           std::to_string(GIOI_HAN_DANG_CHIEU) + "; Sắp chiếu " + std::to_string(sap) + "/" +
           std::to_string(GIOI_HAN_SAP_CHIEU);
  }

  int demPhimDangChieuDuKien(const Phim &phimMoi) const {
    const std::string ngayBatDau = phimMoi.layNgayKhoiChieu();
    const std::string ngayKetThuc = phimMoi.layNgayKetThuc();
    std::tm tBD{}, tKT{};
    if (!TienIchNgay::phanTichISO(ngayBatDau, tBD) ||
        !TienIchNgay::phanTichISO(ngayKetThuc, tKT) ||
        ngayBatDau > ngayKetThuc) {
      return 1;
    }
    int maxDangChieu = 1;
    std::string curr = ngayBatDau;
    while (curr <= ngayKetThuc) {
      int count = 1; // Phim đang lập đợt sẽ đang chiếu vào ngày curr.
      for (auto n = dsPhim.layDau(); n; n = n->tiepTheo) {
        const auto &p = n->duLieu;
        if (p.layMaPhim() != phimMoi.layMaPhim() && p.layTrangThai() != 0 &&
            p.tinhTrangThaiTheoNgay(curr) == 1) {
          ++count;
        }
      }
      if (count > maxDangChieu) maxDangChieu = count;
      const std::string next = TienIchNgay::congNgay(curr, 1);
      if (next <= curr) break;
      curr = next;
    }
    return maxDangChieu;
  }

  // Kiểm soát hạn ngạch tối đa số lượng phim đang chiếu và sắp chiếu tại cụm rạp
  bool kiemTraGioiHanTrangThai(int trangThaiMoi, std::string &thongBaoLoi,
                               const std::string &maPhimHienTai = "") const {
    if (trangThaiMoi == 0) {
      return true; // Luôn cho phép chuyển về Ngừng chiếu để giải phóng hạn ngạch
    }

    if (!maPhimHienTai.empty()) {
      Nut<Phim> *cur = dsPhim.layDau();
      while (cur != nullptr) {
        if (cur->duLieu.layMaPhim() == maPhimHienTai) {
          if (cur->duLieu.layTrangThai() == trangThaiMoi) {
            return true; // Giữ nguyên trạng thái hiện tại
          }
          break;
        }
        cur = cur->tiepTheo;
      }
    }

    if (trangThaiMoi == 1) {
      int soHienTai = demSoPhimTheoTrangThai(1);
      if (soHienTai >= GIOI_HAN_DANG_CHIEU) {
        char buf[256];
        snprintf(buf, sizeof(buf),
                 "Đã đạt giới hạn tối đa %d phim ĐANG CHIẾU! Vui lòng chuyển bớt phim sang 'Ngừng chiếu' trước.",
                 GIOI_HAN_DANG_CHIEU);
        thongBaoLoi = std::string(buf);
        return false;
      }
    } else if (trangThaiMoi == 2) {
      int soHienTai = demSoPhimTheoTrangThai(2);
      if (soHienTai >= GIOI_HAN_SAP_CHIEU) {
        char buf[256];
        snprintf(buf, sizeof(buf),
                 "Đã đạt giới hạn tối đa %d phim SẮP CHIẾU! Vui lòng chuyển bớt phim cũ trước.",
                 GIOI_HAN_SAP_CHIEU);
        thongBaoLoi = std::string(buf);
        return false;
      }
    }
    return true;
  }

  static bool kiemTraNoiDungPhim(const std::string &ten, const std::string &theLoai,
                                 const std::string &daoDien, int thoiLuong) {
    return QuanLyFile::kiemTraTenPhimHopLe(ten) &&
           QuanLyFile::kiemTraTheLoaiHopLe(theLoai) &&
           QuanLyFile::kiemTraDaoDienHopLe(daoDien) &&
           thoiLuong >= 1 && thoiLuong <= 600 &&
           TienIchConsole::doDaiHienThi(ten) <= 45 &&
           TienIchConsole::doDaiHienThi(theLoai) <= 30 &&
           TienIchConsole::doDaiHienThi(daoDien) <= 25;
  }

  bool themPhim(const Phim &dauVao) {
    Phim p = dauVao;
    std::tm date{};
    if (p.layMaPhim().empty() || QuanLyFile::coKyTuDieuKhien(p.layMaPhim()) ||
        p.layMaPhim().find('|') != std::string::npos ||
        !TienIchNgay::phanTichISO(p.layNgayKhoiChieu(), date) ||
        p.laySoNgayChieu() < 1 || p.laySoNgayChieu() > 365 ||
        p.layTrangThai() < 0 || p.layTrangThai() > 2) return false;
    p.dongBoTrangThaiThoiGianThuc(TienIchNgay::layNgayHienTaiISO());
    if (timPhimTheoMa(p.layMaPhim()) != nullptr) {
      return false;
    }
    // Lớp bảo vệ thứ 2: Xác thực ngữ nghĩa & độ dài hiển thị khớp chuẩn lưu file
    if (!kiemTraNoiDungPhim(p.layTenPhim(), p.layTheLoai(), p.layDaoDien(), p.layThoiLuong())) {
      return false;
    }
    // Lớp bảo vệ thứ 3: Kiểm soát trần hạn ngạch số lượng phim Đang chiếu / Sắp chiếu
    std::string loiGioiHan;
    if (!kiemTraGioiHanTrangThai(p.layTrangThai(), loiGioiHan)) {
      return false;
    }
    dsPhim.themCuoi(p);
    return true;
  }

  std::function<bool(const std::string&)> coLichTuongLai;
  std::function<bool(const std::string&, const std::string&)> coLichSauNgay;
  std::function<bool(const Phim&)> coLichDaBanNgoaiDot;

  void datDuLieuHopLe(bool hopLe) { duLieuHopLe = hopLe; }
  bool duLieuCoHopLe() const { return duLieuHopLe; }
  bool luuDanhSach(const std::string &duongDan = "dulieu/phim.txt") const {
    if (!duLieuHopLe) return false;
    return QuanLyFile::ghiDanhSachPhim(duongDan, dsPhim);
  }

  bool xoaPhim(const std::string &maPhim) {
    if (!coLichTuongLai || coLichTuongLai(maPhim)) return false;
    Phim mau(maPhim, "", "", "", 0);
    if (timPhimTheoMa(maPhim) == nullptr) {
      return false;
    } else {
      return dsPhim.xoaTheoGiaTri(mau);
    }
  }

  bool suaThongTinPhim(const std::string &ma, const std::string &ten,
                        const std::string &theLoai, const std::string &daoDien, int thoiLuong) {
    Phim *p = timPhimTheoMa(ma);
    if (!p || !kiemTraNoiDungPhim(ten, theLoai, daoDien, thoiLuong)) return false;
    if (thoiLuong != p->layThoiLuong() && (!coLichTuongLai || coLichTuongLai(ma))) return false;
    *p = Phim(ma,ten,theLoai,daoDien,thoiLuong,p->layTrangThai(),p->layNgayKhoiChieu(),p->laySoNgayChieu());
    return true;
  }

  bool suaMotPhanThongTinPhim(const std::string &ma, const std::string &ten,
                             const std::string &loai, const std::string &dd,
                             const std::string &chuoiPhut, const std::string &ngayHetDot = "") {
    const std::string maTrim = QuanLyFile::trim(ma);
    Phim *p = timPhimTheoMa(maTrim); if (!p) return false;
    const auto t = QuanLyFile::trim(ten), l = QuanLyFile::trim(loai);
    const auto d = QuanLyFile::trim(dd), ph = QuanLyFile::trim(chuoiPhut);
    int phut = p->layThoiLuong();
    if (!ph.empty() && !TienIchNgay::phanTichSoNguyenKhongAm(ph, phut)) return false;
    Phim duKien=*p;
    const auto ngay=QuanLyFile::trim(ngayHetDot);
    if (!ngay.empty()) {
      if (!duKien.setNgayKetThuc(ngay)) return false;
      if (duKien.layTrangThai()!=0 && duKien.layNgayKetThuc()<TienIchNgay::layNgayHienTaiISO()) return false;
      if (duKien.layNgayKetThuc()<p->layNgayKetThuc() &&
          (!coLichSauNgay || coLichSauNgay(maTrim,duKien.layNgayKetThuc()))) return false;
    }
    if (!suaThongTinPhim(maTrim,t.empty()?p->layTenPhim():t,
                        l.empty()?p->layTheLoai():l,d.empty()?p->layDaoDien():d,phut)) return false;
    p->setSoNgayChieu(duKien.laySoNgayChieu());
    return true;
  }

  static bool lapDotChieuMoi(const Phim &cu, int trangThai, const std::string &ngay,
                            int soNgay, Phim &duKien) {
    if (trangThai!=2 || soNgay<1 || soNgay>365) return false;
    const auto homNay=TienIchNgay::layNgayHienTaiISO();
    const auto batDau=TienIchNgay::chuanHoaISO(QuanLyFile::trim(ngay));
    std::tm t{};
    if (!TienIchNgay::phanTichISO(batDau,t) || (trangThai==2 && batDau<=homNay)) return false;
    Phim moi=cu; moi.setNgayKhoiChieu(batDau); moi.setSoNgayChieu(soNgay); moi.setTrangThai(trangThai);
    duKien=moi; return true;
  }

  // Thay doi trang thai cua phim: 1 = Dang chieu, 2 = Sap chieu, 0 = Ngung chieu
  bool doiTrangThaiPhim(const std::string &maPhim, int trangThaiMoi) {
    Phim *p = timPhimTheoMa(maPhim);
    if (p == nullptr) {
      return false;
    }
    if (trangThaiMoi!=0 && trangThaiMoi!=2) return false; // Đang chiếu chỉ chuyển tự động theo ngày.
    if (trangThaiMoi != 0 && p->tinhTrangThaiTheoNgay(TienIchNgay::layNgayHienTaiISO()) != trangThaiMoi) return false;
    if (trangThaiMoi == 2 && coLichDaBanNgoaiDot && coLichDaBanNgoaiDot(*p)) return false;
    std::string loi;
    if (!kiemTraGioiHanTrangThai(trangThaiMoi, loi, maPhim)) return false;
    p->setTrangThai(trangThaiMoi);
    return true;
  }

private:
  static std::wstring sangUnicode(const std::string &s) {
    if (s.empty()) return {};
    const int bytes = static_cast<int>(s.size());
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                          s.data(), bytes, nullptr, 0);
    if (count <= 0) return {};
    std::wstring wide(count, L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), bytes,
                             wide.data(), count)) return {};
    return wide;
  }

public:
  DanhSachLienKet<Phim> timKiemPhim(const std::string &tuKhoa) const {
    DanhSachLienKet<Phim> ketQua;
    const std::wstring khoa = sangUnicode(tuKhoa);
    if (!tuKhoa.empty() && khoa.empty()) return ketQua;
    const auto khop = [&](const std::string &truong) {
      if (khoa.empty()) return true;
      const std::wstring giaTri = sangUnicode(truong);
      return !giaTri.empty() &&
             FindNLSStringEx(LOCALE_NAME_INVARIANT,
                             FIND_FROMSTART | NORM_IGNORECASE | NORM_IGNORENONSPACE,
                             giaTri.data(), static_cast<int>(giaTri.size()),
                             khoa.data(), static_cast<int>(khoa.size()),
                             nullptr, nullptr, nullptr, 0) >= 0;
    };
    Nut<Phim> *hienTai = dsPhim.layDau();
    while (hienTai != nullptr) {
      const Phim &phim = hienTai->duLieu;
      if (khop(phim.layMaPhim()) || khop(phim.layTenPhim()) ||
          khop(phim.layTheLoai()) || khop(phim.layDaoDien()) ||
          khop(phim.layChuoiTrangThai())) {
        ketQua.themCuoi(hienTai->duLieu);
      }
      hienTai = hienTai->tiepTheo;
    }
    return ketQua;
  }

  int laySoLuong() const { return dsPhim.laySoLuong(); }

  // Trả về bản sao danh sách phim đã sắp xếp tăng dần theo thời lượng (QuickSort O(N log N))
  std::vector<Phim> sapXepMangTheoThoiLuong() const {
    const int n = dsPhim.laySoLuong();
    std::vector<Phim> mang;
    if (n <= 0) return mang;
    mang.reserve(static_cast<size_t>(n));
    for (Nut<Phim> *hienTai = dsPhim.layDau(); hienTai != nullptr; hienTai = hienTai->tiepTheo) {
      mang.push_back(hienTai->duLieu);
    }
    if (mang.size() > 1) {
      quickSort(mang.data(), 0, static_cast<int>(mang.size()) - 1);
    }
    return mang;
  }

  DanhSachLienKet<Phim> &layDanhSach() { return dsPhim; }
  const DanhSachLienKet<Phim> &layDanhSach() const { return dsPhim; }
};

#endif

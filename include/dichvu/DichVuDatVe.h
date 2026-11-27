#ifndef DICHVUDATVE_H
#define DICHVUDATVE_H

#include "../cautruc/DanhSachLienKet.h"
#include "../giaodien/TienIchConsole.h"
#include "../luutru/QuanLyFile.h"
#include "../luutru/NhatKyGiaoDich.h"
#include "../models/HoaDon.h"
#include "../models/Phim.h"
#include "../models/SuatChieu.h"
#include "../models/ThongKeKyVM.h"
#include "../models/Ve.h"
#include "../tienich/TienIchNgay.h"
#include "DichVuCaTruc.h"
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

class DichVuDatVe {
private:
  DanhSachLienKet<SuatChieu *> dsSuatChieu;
  DanhSachLienKet<HoaDon *> dsHoaDon;
  bool khoaGhi = false;
  bool daNapHoaDon = false;
  int demVe;
  int demHD;
  std::string duongDanFile;
  std::string duongDanFileHD;
  const DanhSachLienKet<Phim> *dsPhimRef;

  static bool chuaBatDau(const SuatChieu &sc, const std::string &homNay, const std::string &gio) {
    return sc.layNgayChieu() > homNay || (sc.layNgayChieu() == homNay && sc.layGioChieu() > gio);
  }

  static bool laSuatTuongLaiCuaPhim(const SuatChieu *sc, const std::string &maPhim,
                                    const std::string &homNay, const std::string &gioHienTai) {
    return sc && sc->layMaPhim() == maPhim && chuaBatDau(*sc, homNay, gioHienTai);
  }

  static bool suatHopLeTrongDotChieu(const SuatChieu *sc, const Phim &phimMoi) {
    if (!sc) return false;
    const int ttNgay = phimMoi.tinhTrangThaiTheoNgay(sc->layNgayChieu());
    if (ttNgay == 1) return true;
    return sc->laPhongVIP() && ttNgay == 2 && phimMoi.coTheChieuSom(sc->layNgayChieu());
  }

  static bool phanTichToaDoGheChuan(const std::string &maGhe, int &hang, int &cot) {
    if (maGhe.size() < 2 || maGhe[0] < 'A' || maGhe[0] > 'Z') return false;
    if (maGhe.find_first_not_of("0123456789", 1) != std::string::npos) return false;
    try {
      size_t pos = 0;
      int so = std::stoi(maGhe.substr(1), &pos);
      if (pos != maGhe.size() - 1 || so < 1 || so == std::numeric_limits<int>::max()) return false;
      hang = maGhe[0] - 'A';
      cot = so - 1;
      return true;
    } catch (...) {
      return false;
    }
  }

  bool coMaSuatChieu(const std::string &maSC) const {
    for (auto n = dsSuatChieu.layDau(); n != nullptr; n = n->tiepTheo) {
      if (n->duLieu && n->duLieu->layMaSuatChieu() == maSC) return true;
    }
    return false;
  }

  const SuatChieu *timSuatChongGio(const SuatChieu *sc) const {
    const int b = TienIchNgay::chuyenGioThanhPhut(sc->layGioChieu());
    int durSc = layThoiLuongPhim(sc->layMaPhim());
    constexpr int thoiLuongToiDa = 600; // Giới hạn thời lượng của danh mục phim.
    if (durSc <= 0) durSc = 180;
    const long long s1 = b;
    const long long e1 = s1 + durSc;
    const auto ngay = sc->layNgayChieu();
    const auto homTruoc = TienIchNgay::congNgay(ngay, -1);
    const auto homSau = TienIchNgay::congNgay(ngay, 1);

    for (auto n = dsSuatChieu.layDau(); n != nullptr; n = n->tiepTheo) {
      const auto cu = n->duLieu;
      if (!cu || cu == sc || !cu->layPhongChieu()) continue;
      if (cu->layPhongChieu()->layMaPhong() != sc->layPhongChieu()->layMaPhong()) continue;
      const auto ngayCu = cu->layNgayChieu();
      if (ngayCu < homTruoc || ngayCu > homSau) continue;
      const int a = TienIchNgay::chuyenGioThanhPhut(cu->layGioChieu());
      if (a < 0) continue;
      int durCu = layThoiLuongPhim(cu->layMaPhim());
      if (durCu <= 0) {
        // Suất đã bắt đầu có thể còn chiếm phòng sau khi phim bị xóa.
        // Suất thiếu phim trong lịch tương lai sẽ bị khóa khi nạp.
        durCu = chuaBatDau(*cu, TienIchNgay::layNgayHienTaiISO(), TienIchNgay::layGioHienTai())
            ? 180 : thoiLuongToiDa;
      }
      long long s2 = a;
      if (ngayCu < ngay) s2 -= 1440;
      if (ngayCu > ngay) s2 += 1440;
      const long long e2 = s2 + durCu;
      if (s1 < e2 && s2 < e1) return cu;
    }
    return nullptr;
  }

  std::string sinhMaSuatChieuTiepTheo(const std::string &ngayISO, int &caThuTrongNgay) const {
    if (caThuTrongNgay < 1) caThuTrongNgay = 1;
    std::string maSC = TienIchNgay::sinhMaSuatChieu(ngayISO, caThuTrongNgay);
    while (coMaSuatChieu(maSC)) {
      ++caThuTrongNgay;
      maSC = TienIchNgay::sinhMaSuatChieu(ngayISO, caThuTrongNgay);
    }
    return maSC;
  }

  int huySuatTuongLaiTheoDieuKien(const std::string &maPhim,
                                  const std::function<bool(const SuatChieu *)> &canKiemTraHuy,
                                  std::vector<std::string> &thongBaoGiuLai) {
    if (khoaGhi) return -1;
    const std::string homNay = TienIchNgay::layNgayHienTaiISO();
    const std::string gioHienTai = TienIchNgay::layGioHienTai();
    int soSuatDaHuy = 0;
    const auto truoc = dsSuatChieu;
    std::vector<SuatChieu *> daGo;

    Nut<SuatChieu *> *hienTai = dsSuatChieu.layDau();
    while (hienTai != nullptr) {
      SuatChieu *sc = hienTai->duLieu;
      if (laSuatTuongLaiCuaPhim(sc, maPhim, homNay, gioHienTai) && canKiemTraHuy(sc)) {
        if (sc->demSoGheDaDat() == 0) {
          hienTai = hienTai->tiepTheo;
          dsSuatChieu.xoaTheoGiaTri(sc);
          daGo.push_back(sc);
          ++soSuatDaHuy;
          continue;
        }
        char tb[256];
        snprintf(tb, sizeof(tb),
                 "Suất [%s] ngày %s (%s) có %d vé đã bán -> GIỮ LẠI ĐỂ CHIẾU VÉT",
                 sc->layMaSuatChieu().c_str(),
                 TienIchNgay::dinhDangHienThi(sc->layNgayChieu()).c_str(),
                 sc->layGioChieu().c_str(),
                 sc->demSoGheDaDat());
        thongBaoGiuLai.push_back(std::string(tb));
      }
      hienTai = hienTai->tiepTheo;
    }

    if (soSuatDaHuy > 0 && !luuLichChieu()) {
      dsSuatChieu = truoc;
      return -1;
    }
    for (auto sc : daGo) delete sc;
    return soSuatDaHuy;
  }

public:
  DichVuDatVe(const DichVuDatVe&) = delete;
  DichVuDatVe& operator=(const DichVuDatVe&) = delete;
  DichVuDatVe()
      : demVe(0), demHD(0), duongDanFile("dulieu/suatchieu.txt"),
        duongDanFileHD("dulieu/hoadon.txt"), dsPhimRef(nullptr) {}

  DanhSachLienKet<SuatChieu *> &layDanhSachSuatChieu() { return dsSuatChieu; }
  const DanhSachLienKet<SuatChieu *> &layDanhSachSuatChieu() const { return dsSuatChieu; }

  void themSuatChieu(SuatChieu *sc) { dsSuatChieu.themCuoi(sc); }

  void ganDanhSachPhim(const DanhSachLienKet<Phim> *dsP) {
    dsPhimRef = dsP;
  }

  int layThoiLuongPhim(const std::string &maPhim, const DanhSachLienKet<Phim> *dsP = nullptr) const {
    const DanhSachLienKet<Phim> *ds = (dsP != nullptr) ? dsP : dsPhimRef;
    if (ds == nullptr) return 0;
    Nut<Phim> *cur = ds->layDau();
    while (cur != nullptr) {
      if (cur->duLieu.layMaPhim() == maPhim) {
        return cur->duLieu.layThoiLuong();
      }
      cur = cur->tiepTheo;
    }
    return 0;
  }

  // Khởi tạo lịch chiếu: Đọc từ file dulieu/suatchieu.txt, nếu chưa có thì tự động sinh 7 ngày tới
  void khoiTaoLichChieu(const std::string &duongDan, DanhSachLienKet<Phim> &dsPhim,
                        const std::string &hoaDon = "dulieu/hoadon.txt") {
    duongDanFile = duongDan;
    std::error_code ecShow;
    khoaGhi = !phucHoiGiaoDich(duongDan, hoaDon);
    dsPhimRef = &dsPhim;
    const bool fileTonTai = std::filesystem::exists(duongDanTuUtf8(duongDanFile), ecShow);
    if (ecShow) {
      khoaGhi = true;
    } else if (fileTonTai) {
      if (!QuanLyFile::docDanhSachSuatChieu(duongDanFile, dsSuatChieu)) {
        khoaGhi = true;
      } else {
        const auto loi = kiemTraLichSapChieu();
        if (!loi.empty()) {
          std::cerr << loi << "\n";
          khoaGhi = true;
        }
      }
    }
    // Chưa ghi file khi chưa nạp và đối soát hóa đơn.
  }

  bool hoanTatKhoiTao(DanhSachLienKet<Phim> &dsPhim, bool danhMucPhimHopLe = true) {
    if (!danhMucPhimHopLe) khoaGhi = true;
    kiemTraDoiSoat();
    if (khoaGhi || !daNapHoaDon) return false;
    for (auto p = dsPhim.layDau(); p; p = p->tiepTheo) {
      const Phim &phim = p->duLieu;
      std::vector<std::string> giuLai;
      const int soHuy = phim.layTrangThai() == 0
          ? xuLyKhiPhimNgungChieu(phim.layMaPhim(), giuLai)
          : xuLyKhiPhimDoiDotChieu(phim, giuLai);
      if (soHuy < 0) return false;
    }
    for (auto n = dsSuatChieu.layDau(); n; n = n->tiepTheo) {
      if (n->duLieu == nullptr) continue;
      for (auto p = dsPhim.layDau(); p; p = p->tiepTheo)
        if (n->duLieu->layMaPhim() == p->duLieu.layMaPhim()) {
          n->duLieu->setTenPhim(p->duLieu.layTenPhim()); break;
        }
    }
    sinhLichChieuTuDong(dsPhim, soNgayPhuLich());
    return luuLichChieu();
  }

  static int soNgayPhuLich() {
    return 7; // Hôm nay và sáu ngày tiếp theo.
  }

  std::string kiemTraLichSapChieu() const {
    const auto homNay = TienIchNgay::layNgayHienTaiISO();
    const auto gio = TienIchNgay::layGioHienTai();
    for (auto n = dsSuatChieu.layDau(); n; n = n->tiepTheo) {
      const auto sc = n->duLieu;
      if (!chuaBatDau(*sc, homNay, gio)) continue;
      if (!layThoiLuongPhim(sc->layMaPhim()))
        return "Suất " + sc->layMaSuatChieu() + " thiếu mã phim " + sc->layMaPhim() + " trong danh mục.";
      if (const auto trung = timSuatChongGio(sc))
        return "Hai suất " + sc->layMaSuatChieu() + " và " + trung->layMaSuatChieu() +
               " chồng giờ tại phòng " + sc->layPhongChieu()->layMaPhong() + ".";
    }
    return {};
  }

  bool coKhoaGhi() const { return khoaGhi; }

  int demSuatTheoPhim(const std::string &maPhim, const std::string &tuNgay,
                     const std::string &denNgay) const {
    int count=0;
    for (auto n=dsSuatChieu.layDau();n;n=n->tiepTheo) {
      const auto sc=n->duLieu;
      if (sc->layMaPhim()==maPhim && sc->layNgayChieu()>=tuNgay && sc->layNgayChieu()<=denNgay) ++count;
    }
    return count;
  }

  bool coSuatSauNgay(const std::string &maPhim, const std::string &ngayCuoi) const {
    if (khoaGhi) return true; // Chưa thể xác nhận lịch cho phép rút ngắn đợt.
    for (auto n=dsSuatChieu.layDau();n;n=n->tiepTheo)
      if (n->duLieu->layMaPhim()==maPhim && n->duLieu->layNgayChieu()>ngayCuoi) return true;
    return false;
  }

  bool coSuatTuongLai(const std::string &maPhim) const {
    if (khoaGhi) return true; // Chặn xóa phim hoặc đổi thời lượng khi lịch chưa đáng tin cậy.
    const std::string homNay = TienIchNgay::layNgayHienTaiISO();
    const std::string gioHienTai = TienIchNgay::layGioHienTai();
    for (auto n = dsSuatChieu.layDau(); n; n = n->tiepTheo)
      if (laSuatTuongLaiCuaPhim(n->duLieu, maPhim, homNay, gioHienTai)) return true;
    return false;
  }

  bool coSuatDaBanNgoaiDot(const Phim &phimMoi) const {
    if (khoaGhi) return true;
    const std::string homNay = TienIchNgay::layNgayHienTaiISO();
    const std::string gioHienTai = TienIchNgay::layGioHienTai();
    for (auto n = dsSuatChieu.layDau(); n != nullptr; n = n->tiepTheo) {
      const SuatChieu *sc = n->duLieu;
      if (laSuatTuongLaiCuaPhim(sc, phimMoi.layMaPhim(), homNay, gioHienTai) &&
          !suatHopLeTrongDotChieu(sc, phimMoi) && sc->demSoGheDaDat() > 0) {
        return true;
      }
    }
    return false;
  }

  // Lưu bền vững lịch chiếu và toàn bộ trạng thái ghế vào file
  bool luuLichChieu() {
    if (khoaGhi) return false;
    if (QuanLyFile::ghiDanhSachSuatChieu(duongDanFile, dsSuatChieu)) return true;
    khoaGhi = true; return false;
  }

  // Đồng bộ tên phim mới sang các suất chiếu hiện hành khi Admin sửa tên phim (có rollback nếu lưu thất bại)
  bool capNhatTenPhimSuatChieu(const std::string &maPhim, const std::string &tenMoi) {
    if (khoaGhi) return false;
    std::vector<std::pair<SuatChieu *, std::string>> truoc;
    for (auto n = dsSuatChieu.layDau(); n; n = n->tiepTheo) {
      if (n->duLieu != nullptr && n->duLieu->layMaPhim() == maPhim &&
          n->duLieu->layTenPhim() != tenMoi) {
        truoc.push_back({n->duLieu, n->duLieu->layTenPhim()});
        n->duLieu->setTenPhim(tenMoi);
      }
    }
    if (!truoc.empty() && !duongDanFile.empty()) {
      if (!luuLichChieu()) {
        for (const auto &item : truoc) {
          item.first->setTenPhim(item.second);
        }
        return false;
      }
    }
    return true;
  }

  // Thuật toán Sinh lịch chiếu Lai (Hybrid Auto-Scheduler) cho 5 phòng chiếu trong n ngày tới
  void sinhLichChieuTuDong(DanhSachLienKet<Phim> &dsPhim, int soNgayToi = 7) {
    if (khoaGhi) return;
    dsPhimRef = &dsPhim;
    if (dsPhim.laySoLuong() == 0 || soNgayToi<=0) return;
    soNgayToi=std::min(soNgayToi,soNgayPhuLich());

    std::string ngayHienTai = TienIchNgay::layNgayHienTaiISO();

    // 5 Phòng chiếu chuẩn hóa
    struct PhongMau {
      std::string maPhong;
      std::string tenPhong;
      int soHang;
      int soCot;
    };
    PhongMau danhSachPhong[5] = {
      {"P01", "Phòng Chiếu 01", 8, 6},
      {"P02", "Phòng Chiếu 02", 8, 6},
      {"P03", "Phòng Chiếu 03", 8, 6},
      {"P04", "Phòng Chiếu 04", 8, 6},
      {"P05", "Phòng VIP 05", 4, 6}
    };

    // Khung giờ chiếu chuẩn trong ngày cho phòng thường (4 ca) và phòng VIP (5 ca)
    std::string gioChieuChuan[4] = {"09:30", "13:00", "16:00", "19:00"};
    std::string gioChieuVIP[5] = {"10:00", "13:30", "16:30", "19:30", "22:00"};

    for (int d = 0; d < soNgayToi; d++) {
      std::string ngayMucTieu = TienIchNgay::congNgay(ngayHienTai, d);

      // Thu thập danh sách phim đang chiếu và phim có suất chiếu sớm
      std::vector<Phim> dsPhimDangChieu;
      std::vector<Phim> dsPhimChieuSom;

      Nut<Phim> *curPhim = dsPhim.layDau();
      while (curPhim != nullptr) {
        int tt = curPhim->duLieu.layTrangThai() == 0 ? 0 : curPhim->duLieu.tinhTrangThaiTheoNgay(ngayMucTieu);
        if (tt == 1) {
          dsPhimDangChieu.push_back(curPhim->duLieu);
        } else if (tt == 2 && curPhim->duLieu.coTheChieuSom(ngayMucTieu)) {
          dsPhimChieuSom.push_back(curPhim->duLieu);
        }
        curPhim = curPhim->tiepTheo;
      }

      if (dsPhimDangChieu.empty() && dsPhimChieuSom.empty()) {
        continue;
      }

      int caThuTrongNgay = 1;

      // 1. Lập lịch cho Phòng VIP P05 (Ưu tiên Suất chiếu sớm Sneak Show 180k)
      for (int k = 0; k < 5; k++) {
        Phim phimChon;
        bool coPhim = false;

        if (!dsPhimChieuSom.empty()) {
          // Ưu tiên chiếu sớm các phim Sneak Show ở P05
          phimChon = dsPhimChieuSom[k % dsPhimChieuSom.size()];
          coPhim = true;
        } else if (!dsPhimDangChieu.empty()) {
          // Nếu không có phim chiếu sớm, chiếu phim đang hot ở trải nghiệm VIP
          phimChon = dsPhimDangChieu[k % dsPhimDangChieu.size()];
          coPhim = true;
        }

        if (coPhim) {
          std::string maSC = sinhMaSuatChieuTiepTheo(ngayMucTieu, caThuTrongNgay);
          SuatChieu *sc = new SuatChieu(
              maSC, phimChon.layMaPhim(), phimChon.layTenPhim(),
              ngayMucTieu, gioChieuVIP[k],
              danhSachPhong[4].maPhong, danhSachPhong[4].tenPhong,
              danhSachPhong[4].soHang, danhSachPhong[4].soCot);
          if (themSuatNeuTrong(sc)) {
            ++caThuTrongNgay;
          }
        }
      }

      // 2. Lập lịch cho các Phòng Tiêu Chuẩn P01 - P04 (48 ghế)
      if (!dsPhimDangChieu.empty()) {
        size_t idxPhim = 0;
        for (int p = 0; p < 4; p++) {
          for (int k = 0; k < 4; k++) { // 4 ca mỗi phòng tiêu chuẩn
            Phim phimChon = dsPhimDangChieu[(idxPhim++) % dsPhimDangChieu.size()];
            std::string maSC = sinhMaSuatChieuTiepTheo(ngayMucTieu, caThuTrongNgay);
            SuatChieu *sc = new SuatChieu(
                maSC, phimChon.layMaPhim(), phimChon.layTenPhim(),
                ngayMucTieu, gioChieuChuan[k],
                danhSachPhong[p].maPhong, danhSachPhong[p].tenPhong,
                danhSachPhong[p].soHang, danhSachPhong[p].soCot);
            if (themSuatNeuTrong(sc)) {
              ++caThuTrongNgay;
            }
          }
        }
      }
    }
  }

  bool themSuatNeuTrong(SuatChieu *sc) {
    if (!sc) return false;
    if (!sc->layPhongChieu() || !TienIchNgay::kiemTraDinhDangGio(sc->layGioChieu()) ||
        coMaSuatChieu(sc->layMaSuatChieu()) || timSuatChongGio(sc)) {
      delete sc;
      return false;
    }
    dsSuatChieu.themCuoi(sc);
    return true;
  }

  // Tìm suất chiếu hỗ trợ đối sánh mờ thông minh (Fuzzy match: 'SC261030-01', '30-01', '01'...)
  SuatChieu *timSuatChieu(const std::string &inputRaw, const std::string &ngayISO = "") {
    if (inputRaw.empty()) return nullptr;
    SuatChieu *ketQua = nullptr;
    for (auto n = dsSuatChieu.layDau(); n; n = n->tiepTheo) {
      auto sc = n->duLieu;
      if (!ngayISO.empty() && sc->layNgayChieu() != ngayISO) continue;
      if (sc->layMaSuatChieu() == inputRaw ||
          TienIchNgay::khopMaSuatChieu(sc->layMaSuatChieu(), inputRaw)) {
        if (ketQua) return nullptr; // Không chọn tùy tiện khi mã mơ hồ.
        ketQua = sc;
      }
    }
    return ketQua;
  }

  // Cơ chế Bảo vệ khi Ngừng chiếu đột xuất (Early Pull-out Protection):
  // Xóa các suất tương lai chưa có vé, giữ lại các suất đã có vé và báo cáo
  int xuLyKhiPhimNgungChieu(const std::string &maPhim, std::vector<std::string> &thongBaoGiuLai) {
    return huySuatTuongLaiTheoDieuKien(maPhim, [](const SuatChieu *) { return true; }, thongBaoGiuLai);
  }

  // Dọn các suất tương lai chưa bán vé nằm ngoài đợt chiếu mới khi đổi trạng thái/lịch phim
  int xuLyKhiPhimDoiDotChieu(const Phim &phimMoi, std::vector<std::string> &thongBaoGiuLai) {
    return huySuatTuongLaiTheoDieuKien(
        phimMoi.layMaPhim(),
        [&](const SuatChieu *sc) { return !suatHopLeTrongDotChieu(sc, phimMoi); },
        thongBaoGiuLai);
  }

  bool laSuatChieuSom(const SuatChieu *sc, const DanhSachLienKet<Phim> *dsNgoai = nullptr) const {
    if (!sc || !sc->laPhongVIP()) return false;
    const auto ds = dsNgoai ? dsNgoai : dsPhimRef;
    if (!ds) return false;
    for (auto n=ds->layDau(); n; n=n->tiepTheo) {
      const auto &p=n->duLieu;
      if (p.layMaPhim()==sc->layMaPhim())
        return p.tinhTrangThaiTheoNgay(sc->layNgayChieu())==2 && p.coTheChieuSom(sc->layNgayChieu());
    }
    return false;
  }

  // Hiển thị lịch chiếu phân tách theo ngày chuẩn Movie-Centric (Gom nhóm theo Phim & Phòng)
  void hienThiLichChieuTheoNgay(const std::string &ngayISO,
                                const DanhSachLienKet<Phim> *dsPhimNgoai = nullptr) const {
    printf("\n");
    TienIchConsole::veKhungTren();
    std::string nhanNgay = TienIchNgay::layNhanNgayKemThu(ngayISO);
    TienIchConsole::veDongGiua("LỊCH CHIẾU - " + nhanNgay);
    TienIchConsole::veKhungGiua();

    // 1. Cấu trúc gom nhóm theo Phim và Phòng chiếu trong ngày
    struct CaChieuVM {
      std::string maSC;
      std::string gioChieu;
      std::string gioKetThuc;
      int soGheTrong;
      int tongGhe;
    };

    struct PhongChieuVM {
      std::string maPhong;
      std::string tenPhong;
      bool laVIP;
      std::vector<CaChieuVM> dsCa;
    };

    struct NhomPhimVM {
      std::string maPhim;
      std::string tenPhim;
      int thoiLuong;
      bool laSneakVIP;
      std::vector<PhongChieuVM> dsPhong;
    };

    std::vector<NhomPhimVM> dsNhom;

    // 2. Thuật toán Two-Pass Grouping gom nhóm theo từng bộ phim
    Nut<SuatChieu *> *cur = dsSuatChieu.layDau();
    while (cur != nullptr) {
      SuatChieu *sc = cur->duLieu;
      if (sc != nullptr && sc->layNgayChieu() == ngayISO && sc->layPhongChieu() != nullptr) {
        int idxPhim = -1;
        for (size_t i = 0; i < dsNhom.size(); i++) {
          if (dsNhom[i].maPhim == sc->layMaPhim()) {
            idxPhim = (int)i;
            break;
          }
        }
        if (idxPhim == -1) {
          NhomPhimVM np;
          np.maPhim = sc->layMaPhim();
          np.tenPhim = sc->layTenPhim();
          np.thoiLuong = layThoiLuongPhim(sc->layMaPhim(), dsPhimNgoai);
          np.laSneakVIP = laSuatChieuSom(sc, dsPhimNgoai);
          dsNhom.push_back(np);
          idxPhim = (int)dsNhom.size() - 1;
        } else {
          if (laSuatChieuSom(sc, dsPhimNgoai)) {
            dsNhom[idxPhim].laSneakVIP = true;
          }
        }

        std::string maP = sc->layPhongChieu()->layMaPhong();
        int idxPhong = -1;
        for (size_t j = 0; j < dsNhom[idxPhim].dsPhong.size(); j++) {
          if (dsNhom[idxPhim].dsPhong[j].maPhong == maP) {
            idxPhong = (int)j;
            break;
          }
        }
        if (idxPhong == -1) {
          PhongChieuVM pc;
          pc.maPhong = maP;
          pc.tenPhong = sc->layPhongChieu()->layTenPhong();
          pc.laVIP = sc->laPhongVIP();
          dsNhom[idxPhim].dsPhong.push_back(pc);
          idxPhong = (int)dsNhom[idxPhim].dsPhong.size() - 1;
        }

        CaChieuVM ca;
        ca.maSC = sc->layMaSuatChieu();
        ca.gioChieu = sc->layGioChieu();
        ca.gioKetThuc = TienIchNgay::tinhGioKetThuc(ca.gioChieu, dsNhom[idxPhim].thoiLuong);
        ca.soGheTrong = sc->demSoGheTrong();
        ca.tongGhe = sc->layTongSoGhe();
        dsNhom[idxPhim].dsPhong[idxPhong].dsCa.push_back(ca);
      }
      cur = cur->tiepTheo;
    }

    if (dsNhom.empty()) {
      TienIchConsole::veDongTrong();
      TienIchConsole::veDongGiua("Không có suất chiếu nào trong ngày này!");
      TienIchConsole::veDongTrong();
      TienIchConsole::veKhungDuoi();
      return;
    }

    // 3. Hiển thị từng khối phim tinh gọn, chuyên nghiệp
    for (size_t i = 0; i < dsNhom.size(); i++) {
      if (i > 0) {
        TienIchConsole::veDuongKe();
      }

      const NhomPhimVM &np = dsNhom[i];

      // Dòng 1: Tiêu đề phim duy nhất 1 lần (kèm thời lượng và nhãn Sneak VIP nếu có)
      std::string dongTieuDe = "▶ [" + np.maPhim + "] " + np.tenPhim;
      if (np.thoiLuong > 0) {
        dongTieuDe += " (" + std::to_string(np.thoiLuong) + " phút)";
      }
      if (np.laSneakVIP) {
        dongTieuDe += " - [SNEAK SHOW VIP]";
      }
      TienIchConsole::veDong(dongTieuDe);

      // Duyệt qua các phòng chiếu của phim
      for (const auto &phong : np.dsPhong) {
        const bool motSuat = phong.dsCa.size() == 1;
        const std::string tenPhong = "  • " + phong.tenPhong;
        if (!motSuat) {
          TienIchConsole::veDong(tenPhong + (phong.laVIP ? " (VIP Suite - 180k):" : ":"));
        }
        const std::string tienTo = motSuat ? tenPhong + ": " : "    ";
        for (const auto &ca : phong.dsCa) {
          const auto viTriGach = ca.maSC.rfind('-');
          const std::string maTat = viTriGach == std::string::npos ? ca.maSC : ca.maSC.substr(viTriGach + 1);
          std::string gioHienThi = ca.gioChieu;
          if (!ca.gioKetThuc.empty() && ca.gioKetThuc != ca.gioChieu) {
            gioHienThi += " - " + ca.gioKetThuc;
          }

          char dongCa[128];
          snprintf(dongCa, sizeof(dongCa), "%s%s [%s] (%d trống)",
                   tienTo.c_str(), gioHienThi.c_str(), maTat.c_str(), ca.soGheTrong);
          TienIchConsole::veDong(dongCa);
        }
      }
    }

    TienIchConsole::veKhungDuoi();
  }

  int layTongSoVeDaBan() const { return demVe; }
  int layTongSoHoaDon() const { return dsHoaDon.laySoLuong(); }

  double tinhTongDoanhThu() const {
    Nut<HoaDon *> *hienTai = dsHoaDon.layDau();
    double tong = 0;
    while (hienTai != nullptr) {
      if (hienTai->duLieu != nullptr) {
        tong += hienTai->duLieu->layTongTien();
      }
      hienTai = hienTai->tiepTheo;
    }
    return tong;
  }

  bool coHoaDonNhanVien(const std::string &maNV, const std::string &ten) const {
    if (!daNapHoaDon) return true; // Chưa đủ dữ liệu để chứng minh có thể xóa.
    for (auto n = dsHoaDon.layDau(); n; n = n->tiepTheo)
      if (n->duLieu != nullptr &&
          (n->duLieu->layMaNhanVien() == maNV ||
           (n->duLieu->layMaNhanVien().empty() && n->duLieu->layTenNhanVien() == ten))) return true;
    return false;
  }

  bool coHoaDonCa(const std::string &maCa) const {
    if (!daNapHoaDon) return true; // Fail-closed giống coHoaDonNhanVien
    for (auto n = dsHoaDon.layDau(); n; n = n->tiepTheo)
      if (n->duLieu != nullptr && !maCa.empty() && n->duLieu->layMaCa() == maCa) return true;
    return false;
  }

  bool dongBoDoanhThuCa(DichVuCaTruc &dvCa) const {
    if (khoaGhi || !daNapHoaDon || !dvCa.duLieuCoHopLe()) return false;
    std::map<std::string, std::map<int, double>> hoaDonTheoCa;
    std::set<std::string> ngayCoHoaDonCu;
    for (auto n = dsHoaDon.layDau(); n; n = n->tiepTheo) {
      const auto hd = n->duLieu;
      if (!hd) continue;
      if (!hd->layMaCa().empty()) {
        if (!dvCa.layCaTheoMa(hd->layMaCa())) return false;
        const int soHD = std::stoi(hd->layMaHoaDon().substr(2));
        hoaDonTheoCa[hd->layMaCa()][soHD] = hd->layTongTien();
      } else if (hd->layMaNhanVien().empty()) {
        std::string ngayHD = TienIchNgay::chuanHoaISO(hd->layNgayLap());
        if (!ngayHD.empty()) ngayCoHoaDonCu.insert(ngayHD);
      }
    }
    std::vector<DichVuCaTruc::CapNhatDoanhThu> capNhat;
    bool duThongTin = true;
    for (const auto &ca : dvCa.layDanhSachCa()) {
      double hoaDonMoi = 0;
      bool trungTongDaGhi = false;
      for (const auto &hd : hoaDonTheoCa[ca.layMaCa()]) {
        hoaDonMoi += hd.second;
        if (hoaDonMoi > 0 && hoaDonMoi == ca.layDoanhThu()) trungTongDaGhi = true;
      }
      auto phanCu = ca.layDoanhThuCu();
      if (!phanCu && ngayCoHoaDonCu.count(ca.layNgay())) {
        // Bản cũ từng ghi đè bằng tổng hóa đơn có mã ca tại thời điểm đồng bộ.
        // Nếu trùng một tổng như vậy, tệp cũ không đủ thông tin để tách hai phần.
        if (trungTongDaGhi) {
          std::cerr << "Ca " << ca.layMaCa() << " cần đối chiếu doanh thu cũ với bản sao lưu. "
                    << "Giữ nguyên doanh thu ca cho đến khi xác nhận cột 10 của catruc.txt.\n";
          duThongTin = false;
          continue;
        }
        phanCu = ca.layDoanhThu();
      }
      capNhat.push_back({ca.layMaCa(), phanCu.value_or(0) + hoaDonMoi, phanCu});
    }
    return dvCa.doiSoatNhieuDoanhThu(capNhat) && duThongTin;
  }

  // Nạp toàn bộ hoặc từ chối toàn bộ; không ghi đè sau khi đọc thiếu dữ liệu.
  bool docDanhSachHoaDon(const std::string &duongDan = "dulieu/hoadon.txt") {
    daNapHoaDon = false;
    duongDanFileHD = duongDan;
    std::ifstream file(duongDanTuUtf8(duongDan));
    if (!file) { khoaGhi = true; return false; }
    std::vector<std::unique_ptr<HoaDon>> moi;
    std::set<std::string> maVeDaCo, gheDaCo;
    std::map<int, std::string> maHoaDonChuan;
    int maxHD = 0, maxVe = 0, dongSo = 0;
    auto soMa = [](const std::string &ma, const std::string &prefix) {
      if (ma.size() <= 2 || ma.substr(0, 2) != prefix ||
          ma.find_first_not_of("0123456789", 2) != std::string::npos) throw 0;
      int n = std::stoi(ma.substr(2));
      if (n < 1 || n == std::numeric_limits<int>::max()) throw 0;
      return n;
    };
    std::string dong;
    try {
      while (std::getline(file, dong)) {
        ++dongSo;
        if (!dong.empty() && dong.back() == '\r') dong.pop_back();
        if (dong.empty()) continue;
        std::vector<std::string> t;
        std::stringstream ss(dong); std::string token;
        while (std::getline(ss, token, '|')) t.push_back(token);
        if (dong.back() == '|') t.push_back("");
        if (t.size() != 11 && t.size() != 14) throw 0;
        for (const auto &col : t) {
          if (QuanLyFile::coKyTuDieuKhien(col)) throw 0;
        }
        const bool legacy = t.size() == 11;
        t.resize(14);
        double gia = 0.0;
        if (!QuanLyFile::phanTichSoThucKhongAm(t[10], gia, 1000000000.0)) throw 0;
        std::tm date{};
        if (!TienIchNgay::phanTichISO(TienIchNgay::chuanHoaISO(t[1]), date) ||
            !TienIchNgay::phanTichISO(TienIchNgay::chuanHoaISO(t[7]), date) ||
            !TienIchNgay::kiemTraDinhDangGio(t[8]) ||
            QuanLyFile::trim(t[2]).empty() || QuanLyFile::trim(t[4]).empty() ||
            QuanLyFile::trim(t[5]).empty() || QuanLyFile::trim(t[6]).empty()) throw 0;
        if (!legacy && (!t[11].empty() || !t[12].empty() || !t[13].empty()) &&
            (t[11].empty() || !TienIchNgay::kiemTraDinhDangGio(t[13]))) throw 0;
        if (t[9].size() < 2 || t[9][0] < 'A' || t[9][0] > 'Z' ||
            t[9].find_first_not_of("0123456789", 1) != std::string::npos || std::stoi(t[9].substr(1)) < 1) throw 0;
        const int idHD = soMa(t[0], "HD"), idVe = soMa(t[3], "VE");
        const auto idCu = maHoaDonChuan.find(idHD);
        if (idCu != maHoaDonChuan.end() && idCu->second != t[0]) throw 0;
        maHoaDonChuan[idHD] = t[0];
        if (!maVeDaCo.insert(std::to_string(idVe)).second ||
            !gheDaCo.insert(t[4] + "|" + t[9].substr(0, 1) + std::to_string(std::stoi(t[9].substr(1)))).second) throw 0;
        maxHD = (std::max)(maxHD, idHD); maxVe = (std::max)(maxVe, idVe);
        HoaDon *hd = nullptr;
        for (auto &h : moi) if (h->layMaHoaDon() == t[0]) { hd = h.get(); break; }
        if (hd && (hd->layNgayLap() != t[1] || hd->layTenNhanVien() != t[2] ||
                   hd->layMaNhanVien() != t[11] || hd->layMaCa() != t[12] || hd->layGioLap() != t[13])) throw 0;
        if (!hd) { moi.emplace_back(new HoaDon(t[0], t[1], t[2], t[11], t[12], t[13])); hd = moi.back().get(); }
        hd->themVe(Ve(t[3], t[4], t[5], t[6], t[7], t[8], t[9], gia));
      }
      if (file.bad()) throw 0;
    } catch (...) {
      std::cerr << "Hoa don khong hop le tai dong " << dongSo << ". Da khoa ghi.\n";
      khoaGhi = true; return false;
    }
    for (auto n = dsHoaDon.layDau(); n; n = n->tiepTheo) delete n->duLieu;
    dsHoaDon = DanhSachLienKet<HoaDon *>();
    for (auto &h : moi) dsHoaDon.themCuoi(h.release());
    demVe = maxVe; demHD = maxHD; daNapHoaDon = true;
    return true;
  }

  // Chỉ kiểm tra; không tự suy diễn hay sửa hóa đơn lịch sử.
  std::vector<std::string> kiemTraDoiSoat() {
    std::vector<std::string> loi;
    const auto homNay = TienIchNgay::layNgayHienTaiISO();
    for (auto n = dsHoaDon.layDau(); n; n = n->tiepTheo) {
      if (n->duLieu == nullptr) continue;
      for (auto v = n->duLieu->layDanhSachVe().layDau(); v; v = v->tiepTheo) {
        const auto &ve = v->duLieu;
        SuatChieu *sc = nullptr;
        for (auto p = dsSuatChieu.layDau(); p; p = p->tiepTheo)
          if (p->duLieu != nullptr && p->duLieu->layMaSuatChieu() == ve.layMaSuatChieu()) { sc = p->duLieu; break; }
        int hang = -1, cot = -1;
        const bool gheHopLe = phanTichToaDoGheChuan(ve.layMaGhe(), hang, cot);
        const bool khop = gheHopLe && sc && sc->layPhongChieu() &&
          hang >= 0 && hang < sc->layPhongChieu()->laySoHang() &&
          cot >= 0 && cot < sc->layPhongChieu()->laySoCot() &&
          sc->layPhongChieu()->kiemTraGheDaDat(hang, cot) &&
          sc->layNgayChieu() == TienIchNgay::chuanHoaISO(ve.layNgayChieu()) && sc->layGioChieu() == ve.layGioChieu() &&
          sc->layPhongChieu()->layTenPhong() == ve.layPhongChieu();
        if (!khop) {
          loi.push_back(ve.layMaVe() + ": " + ve.layMaSuatChieu() + " / " + ve.layMaGhe());
          if (TienIchNgay::chuanHoaISO(ve.layNgayChieu()) >= homNay || (sc && sc->layNgayChieu() >= homNay)) khoaGhi = true;
        }
      }
    }
    return loi;
  }

  // Lưu toàn bộ danh sách hóa đơn hiện tại
  bool luuToanBoHoaDon(const std::string &duongDan = "") const {
    if (khoaGhi) return false;
    std::string path = duongDan.empty() ? duongDanFileHD : duongDan;
    return ghiFileAnToan(path, [&](std::ostream &file) {

    Nut<HoaDon *> *curHD = dsHoaDon.layDau();
    while (curHD != nullptr) {
      HoaDon *hd = curHD->duLieu;
      if (hd != nullptr) {
        Nut<Ve> *curVe = hd->layDanhSachVe().layDau();
        while (curVe != nullptr) {
          const Ve &v = curVe->duLieu;
          file << QuanLyFile::lamSachTruongGhi(hd->layMaHoaDon()) << "|"
               << QuanLyFile::lamSachTruongGhi(hd->layNgayLap()) << "|"
               << QuanLyFile::lamSachTruongGhi(hd->layTenNhanVien()) << "|"
               << QuanLyFile::lamSachTruongGhi(v.layMaVe()) << "|"
               << QuanLyFile::lamSachTruongGhi(v.layMaSuatChieu()) << "|"
               << QuanLyFile::lamSachTruongGhi(v.layTenPhim()) << "|"
               << QuanLyFile::lamSachTruongGhi(v.layPhongChieu()) << "|"
               << QuanLyFile::lamSachTruongGhi(v.layNgayChieu()) << "|"
               << QuanLyFile::lamSachTruongGhi(v.layGioChieu()) << "|"
               << QuanLyFile::lamSachTruongGhi(v.layMaGhe()) << "|"
               << (long long)v.layGiaVe() << "|"
               << QuanLyFile::lamSachTruongGhi(hd->layMaNhanVien()) << "|"
               << QuanLyFile::lamSachTruongGhi(hd->layMaCa()) << "|"
               << QuanLyFile::lamSachTruongGhi(hd->layGioLap()) << "\n";
          curVe = curVe->tiepTheo;
        }
      }
      curHD = curHD->tiepTheo;
    }
    });
  }

  // Tính toán báo cáo kinh doanh và thống kê đa chiều theo khoảng thời gian [tuNgayISO, denNgayISO]
  ThongKeKyVM tinhThongKeTheoKy(const std::string &tuNgayISO, const std::string &denNgayISO,
                                const std::string &tieuDeKy,
                                const DichVuCaTruc &dvCaTruc,
                                const std::string &ngayMoc = "",
                                const std::string &gioMoc = "") const {
    ThongKeKyVM kq;
    kq.tieuDeKy = tieuDeKy;
    kq.tuNgay = tuNgayISO;
    kq.denNgay = denNgayISO;
    std::string mocNgay, mocGio;
    DichVuCaTruc::chuanHoaMocThoiGian(ngayMoc, gioMoc, mocNgay, mocGio);

    // 1. Quét hóa đơn và vé trong dsHoaDon
    std::map<std::string, std::pair<int, double>> mapPhim;

    Nut<HoaDon *> *curHD = dsHoaDon.layDau();
    while (curHD != nullptr) {
      HoaDon *hd = curHD->duLieu;
      if (hd != nullptr) {
        std::string ngayLapISO = TienIchNgay::chuanHoaISO(hd->layNgayLap());
        if (ngayLapISO >= tuNgayISO && ngayLapISO <= denNgayISO) {
          kq.tongSoHoaDon++;
          kq.tongSoVe += hd->laySoLuongVe();
          kq.tongDoanhThuVe += hd->layTongTien();

          Nut<Ve> *curVe = hd->layDanhSachVe().layDau();
          while (curVe != nullptr) {
            std::string tp = curVe->duLieu.layTenPhim();
            double gv = curVe->duLieu.layGiaVe();
            mapPhim[tp].first += 1;
            mapPhim[tp].second += gv;
            curVe = curVe->tiepTheo;
          }
        }
      }
      curHD = curHD->tiepTheo;
    }

    // Chuyển mapPhim sang danh sách và sắp xếp giảm dần theo doanh thu
    for (const auto &pair : mapPhim) {
      PhimDoanhThuVM pvm;
      pvm.tenPhim = pair.first;
      pvm.soVe = pair.second.first;
      pvm.doanhThu = pair.second.second;
      pvm.tyTrong = (kq.tongDoanhThuVe > 0) ? (pvm.doanhThu / kq.tongDoanhThuVe * 100.0) : 0.0;
      kq.dsPhim.push_back(pvm);
    }
    std::sort(kq.dsPhim.begin(), kq.dsPhim.end(), [](const PhimDoanhThuVM &a, const PhimDoanhThuVM &b) {
      if (a.doanhThu != b.doanhThu) return a.doanhThu > b.doanhThu;
      return a.soVe > b.soVe;
    });

    // 2. Quét ca trực và tính chi phí nhân sự trong kỳ
    // Chỉ tính các ca trong kỳ đã kết thúc đến ngày/giờ mốc
    for (const auto &ca : dvCaTruc.layDanhSachCa()) {
      std::string ngayCa = ca.layNgay();
      if (ngayCa < tuNgayISO || ngayCa > denNgayISO) continue;
      if (DichVuCaTruc::canXacMinh(ca, mocNgay, mocGio)) ++kq.soCaChoXacMinh;
      if (DichVuCaTruc::coCongDenMoc(ca, mocNgay, mocGio)) {
        kq.tongSoCaTrongKy++;
        if (ca.layTrangThaiLuong() == 1) {
          kq.soCaDaTra++;
          kq.tienLuongDaTra += ca.tienCong();
        } else {
          kq.soCaChuaTra++;
          kq.tienLuongChuaTra += ca.tienCong();
        }
      }
    }
    kq.tongChiPhiLuong = kq.tienLuongDaTra + kq.tienLuongChuaTra;

    // 3. Hiệu quả tài chính
    kq.loiNhuanRong = kq.tongDoanhThuVe - kq.tongChiPhiLuong;
    kq.tySuatLoiNhuan = (kq.tongDoanhThuVe > 0) ? (kq.loiNhuanRong / kq.tongDoanhThuVe * 100.0) : 0.0;
    kq.dongTienThucTe = kq.tongDoanhThuVe - kq.tienLuongDaTra;

    return kq;
  }

  // Lấy ngày sớm nhất có phát sinh dữ liệu (hóa đơn bán vé hoặc ca trực thực tế)
  std::string layNgayDauTienCoDuLieuISO(const DichVuCaTruc &dvCaTruc) const {
    std::string minDate = "";
    Nut<HoaDon *> *curHD = dsHoaDon.layDau();
    while (curHD != nullptr) {
      if (curHD->duLieu != nullptr) {
        std::string ngayLapISO = TienIchNgay::chuanHoaISO(curHD->duLieu->layNgayLap());
        if (!ngayLapISO.empty()) {
          if (minDate.empty() || ngayLapISO < minDate) {
            minDate = ngayLapISO;
          }
        }
      }
      curHD = curHD->tiepTheo;
    }

    for (const auto &ca : dvCaTruc.layDanhSachCa()) {
      std::string ngayCa = ca.layNgay();
      if (!ngayCa.empty()) {
        if (minDate.empty() || ngayCa < minDate) {
          minDate = ngayCa;
        }
      }
    }

    if (minDate.empty()) {
      minDate = TienIchNgay::layNgayHienTaiISO();
    }
    return minDate;
  }

  // Dùng chung khi chọn suất và ngay trước khi lập hóa đơn.
  bool kiemTraThoiGianBan(const SuatChieu *sc) const {
    if (!sc || !sc->layPhongChieu() || khoaGhi) return false;
    const auto homNay = TienIchNgay::layNgayHienTaiISO();
    const auto gioHienTai = TienIchNgay::layGioHienTai();
    if (!chuaBatDau(*sc, homNay, gioHienTai)) {
      TienIchConsole::hienThiLoi("Suất chiếu " + sc->layGioChieu() + " ngày " +
          TienIchNgay::dinhDangHienThi(sc->layNgayChieu()) +
          " đã bắt đầu hoặc đã qua. Không thể đặt vé. Vui lòng chọn suất tương lai.");
      return false;
    }
    if (dsPhimRef) {
      for (auto p = dsPhimRef->layDau(); p; p = p->tiepTheo) {
        const Phim &phim = p->duLieu;
        if (phim.layMaPhim() != sc->layMaPhim()) continue;
        if (phim.layTrangThai() == 0 || !suatHopLeTrongDotChieu(sc, phim)) {
          TienIchConsole::hienThiLoi("Suất này thuộc phim đã ngừng chiếu hoặc nằm ngoài đợt chiếu. Đã đóng bán vé.");
          return false;
        }
        if (const auto trung = timSuatChongGio(sc)) {
          TienIchConsole::hienThiLoi("Suất " + sc->layMaSuatChieu() + " chồng giờ với " +
                                    trung->layMaSuatChieu() + " trong cùng phòng.");
          return false;
        }
        return true;
      }
    }
    TienIchConsole::hienThiLoi("Suất " + sc->layMaSuatChieu() + " thiếu mã phim " +
                              sc->layMaPhim() + " trong danh mục. Đã đóng bán vé.");
    return false;
  }

  // Nghiệp vụ đặt nhiều vé cùng lúc trong 1 giao dịch: Đảm bảo tính nguyên tử (All-or-Nothing)
  bool datNhieuVe(const std::string &maSCInput,
                  const std::vector<std::pair<int, int>> &dsGhe,
                  const std::string &tenNV, const std::string &ngayLap,
                   const std::string &maNV, const std::string &maCa, const std::string &gioLap,
                   bool inHoaDon = true) {
    if (khoaGhi) {
      TienIchConsole::hienThiLoi("Hệ thống đang khóa bán vé do lỗi đối soát/dữ liệu. Kiểm tra lại dữ liệu!");
      return false;
    }
    if (!daNapHoaDon || dsGhe.empty() || maNV.empty() ||
        !TienIchNgay::kiemTraDinhDangGio(gioLap) ||
        TienIchNgay::chuanHoaISO(ngayLap) != TienIchNgay::layNgayHienTaiISO()) {
      TienIchConsole::hienThiLoi("Dữ liệu đặt vé hoặc hóa đơn hiện hành không hợp lệ!");
      return false;
    }
    if (demHD == std::numeric_limits<int>::max() ||
        dsGhe.size() > static_cast<size_t>(std::numeric_limits<int>::max() - demVe)) {
      TienIchConsole::hienThiLoi("Số thứ tự hóa đơn/vé đã đạt giới hạn hệ thống!");
      return false;
    }

    SuatChieu *sc = timSuatChieu(maSCInput);
    if (sc == nullptr) {
      TienIchConsole::hienThiLoi("Không tìm thấy suất chiếu!");
      return false;
    }
    if (!kiemTraThoiGianBan(sc)) return false;
    PhongChieu *phong = sc->layPhongChieu();
    if (phong == nullptr) {
      TienIchConsole::hienThiLoi("Lỗi phòng chiếu không khả dụng!");
      return false;
    }

    // 1. Kiểm tra tính khả dụng: Toàn bộ ghế phải còn trống
    std::set<std::pair<int,int>> duyNhat;
    for (const auto &g : dsGhe) {
      if (g.first < 0 || g.second < 0 || g.first >= phong->laySoHang() ||
          g.second >= phong->laySoCot() || !duyNhat.insert(g).second) {
        TienIchConsole::hienThiLoi("Danh sách ghế chọn không hợp lệ hoặc bị trùng lặp!");
        return false;
      }
      if (phong->kiemTraGheDaDat(g.first, g.second)) {
        char buf[128];
        snprintf(buf, sizeof(buf), "Ghế [%c%d] đã có người đặt trước!",
                 (char)('A' + g.first), g.second + 1);
        TienIchConsole::hienThiLoi(buf);
        return false;
      }
    }

    const auto gheCu = phong->xuatChuoiTrangThaiGhe();
    const int veCu = demVe, hdCu = demHD;
    // 2. Tạo 1 hóa đơn duy nhất cho cả lượt đặt
    demHD++;
    std::string tientoHD = (demHD < 10) ? "HD00" : (demHD < 100 ? "HD0" : "HD");
    std::string maHD = tientoHD + std::to_string(demHD);
    HoaDon *hd = new HoaDon(maHD, ngayLap, tenNV, maNV, maCa, gioLap);

    // 3. Đặt từng ghế và tạo các vé tương ứng
    for (const auto &g : dsGhe) {
      if (!phong->datGhe(g.first, g.second)) {
        phong->napChuoiTrangThaiGhe(gheCu); demVe = veCu; demHD = hdCu; delete hd;
        TienIchConsole::hienThiLoi("Không thể cập nhật trạng thái ghế đã chọn!");
        return false;
      }

      char chuHang = 'A' + g.first;
      std::string maGhe = std::string(1, chuHang) + std::to_string(g.second + 1);
      double giaVe = phong->layGiaGhe(g.first, g.second);

      demVe++;
      std::string tienTo = (demVe < 10) ? "VE00" : (demVe < 100 ? "VE0" : "VE");
      std::string maVe = tienTo + std::to_string(demVe);

      Ve ve(maVe, sc->layMaSuatChieu(), sc->layTenPhim(), phong->layTenPhong(),
            TienIchNgay::dinhDangHienThi(sc->layNgayChieu()), sc->layGioChieu(), maGhe, giaVe);
      hd->themVe(ve);
    }

    dsHoaDon.themCuoi(hd);

    // 4. Lưu bền vững ngay vào file dulieu/suatchieu.txt và dulieu/hoadon.txt
    if (!luuGiaoDich()) {
      phong->napChuoiTrangThaiGhe(gheCu);
      dsHoaDon.xoaTheoGiaTri(hd); delete hd;
      demVe = veCu; demHD = hdCu;
      TienIchConsole::hienThiLoi("Luu giao dich that bai. Neu phuc hoi loi, dung ban ve va kiem tra tep .bak.");
      return false;
    }

    // 5. In hóa đơn lên console
    if (inHoaDon) hd->inHoaDon();
    return true;
  }

  // Chỉ xác nhận giao dịch sau khi cả hai tệp đã được thay và nhật ký đã đóng.
  bool luuGiaoDich() {
    namespace fs = std::filesystem;
    if (khoaGhi) return false;
    const std::string a = duongDanFile, b = duongDanFileHD;
    if (a == b) return false;
    const fs::path pa = duongDanTuUtf8(a), pb = duongDanTuUtf8(b);
    const fs::path paTmp = duongDanTuUtf8(a + ".tmp"), pbTmp = duongDanTuUtf8(b + ".tmp");
    std::error_code ec;
    if (fs::exists(duongDanTuUtf8(a + ".blocked"), ec) || ec) {
      khoaGhi = true;
      return false;
    }

    struct DonFileTam {
      const fs::path &p1;
      const fs::path &p2;
      ~DonFileTam() {
        std::error_code ec;
        fs::remove(p1, ec);
        fs::remove(p2, ec);
      }
    } donTam{paTmp, pbTmp};

    if (!QuanLyFile::ghiDanhSachSuatChieu(a + ".tmp", dsSuatChieu) ||
        !luuToanBoHoaDon(b + ".tmp")) return false;
    if (!NhatKyGiaoDich::dongBo(paTmp) || !NhatKyGiaoDich::dongBo(pbTmp)) return false;
    auto dauLich = NhatKyGiaoDich::saoLuu(a);
    auto dauHD = NhatKyGiaoDich::saoLuu(b);
    if (!dauLich || !dauHD || !NhatKyGiaoDich::batDau(a, b, *dauLich, *dauHD)) return false;
    if (!congBoTep(paTmp, pa)) {
      khoaGhi = !NhatKyGiaoDich::ketThuc(a);
      return false;
    }
    if (!congBoTep(pbTmp, pb)) {
      khoaGhi = !phucHoiLich(a, *dauLich != "-") || !NhatKyGiaoDich::ketThuc(a);
      return false;
    }
    if (NhatKyGiaoDich::ketThuc(a)) return true;
    khoaGhi = !phucHoiGiaoDich(a, b);
    return false;
  }

private:
  bool phucHoiGiaoDich(const std::string &lich, const std::string &hoaDon) {
    const auto marker = duongDanTuUtf8(lich + ".blocked");
    std::error_code ec;
    if (!std::filesystem::exists(marker, ec)) return !ec;
    std::ifstream in(marker, std::ios::binary);
    std::string version, dich, dauLich, dauHD;
    if (!std::getline(in, version) || version != "PBL2-UNDO-1" ||
        !std::getline(in, dich) || dich != hoaDon ||
        !std::getline(in, dauLich) || !std::getline(in, dauHD) ||
        in.peek() != std::char_traits<char>::eof() || in.bad()) return false;
    in.close();
    if (!NhatKyGiaoDich::banSaoHopLe(lich, dauLich) ||
        !NhatKyGiaoDich::banSaoHopLe(hoaDon, dauHD)) return false;
    return phucHoiLich(lich, dauLich != "-") && phucHoiLich(hoaDon, dauHD != "-") &&
           NhatKyGiaoDich::ketThuc(lich);
  }

protected:
  virtual bool congBoTep(const std::filesystem::path &tam, const std::filesystem::path &dich) {
    return thayTheFileAnToan(tam, dich);
  }
  // Điểm thay thế I/O và nạp fixture kiểm thử qua lớp kế thừa.
  void themHoaDonNoiBo(HoaDon *hd) { dsHoaDon.themCuoi(hd); }
  virtual bool phucHoiLich(const std::string &path, bool existed) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path dst = duongDanTuUtf8(path);
    if (!existed) {
      if (!fs::exists(dst, ec)) return !ec;
      if (!fs::is_regular_file(dst, ec) || ec) return false;
      const auto bo = duongDanTuUtf8(path + ".discard");
      if (!thayTheFileAnToan(dst, bo)) return false;
      fs::remove(bo, ec);
      return true;
    }
    const fs::path bak = duongDanTuUtf8(path + ".bak");
    const fs::path restore = duongDanTuUtf8(path + ".restore");
    fs::copy_file(bak, restore, fs::copy_options::overwrite_existing, ec);
    if (ec) {
      fs::remove(restore, ec);
      return false;
    }
    if (!NhatKyGiaoDich::dongBo(restore) || !thayTheFileAnToan(restore, dst)) {
      fs::remove(restore, ec);
      return false;
    }
    return true;
  }
public:
  virtual ~DichVuDatVe() {
    Nut<SuatChieu *> *hienTai = dsSuatChieu.layDau();
    while (hienTai != nullptr) {
      delete hienTai->duLieu;
      hienTai = hienTai->tiepTheo;
    }
    Nut<HoaDon *> *hienTaiHD = dsHoaDon.layDau();
    while (hienTaiHD != nullptr) {
      delete hienTaiHD->duLieu;
      hienTaiHD = hienTaiHD->tiepTheo;
    }
  }
};

#endif // DICHVUDATVE_H

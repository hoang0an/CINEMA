#ifndef DICHVUNGUOIDUNG_H
#define DICHVUNGUOIDUNG_H

#include "../cautruc/DanhSachLienKet.h"
#include "../luutru/QuanLyFile.h"
#include "../models/NguoiDung.h"
#include "../models/NhanVien.h"
#include "../tienich/BamMatKhau.h"
#include "../tienich/TienIchNgay.h"
#include <string>
#include <vector>

// Quan ly danh sach tai khoan nguoi dung voi khoa ghi khi nap du lieu loi (RAII).
class DichVuNguoiDung {
private:
  DanhSachLienKet<NguoiDung *> dsNguoiDung;
  std::string duongDanFile;
  bool duLieuHopLe;

  static void donBoNho(DanhSachLienKet<NguoiDung *> &ds) {
    while (ds.layDau() != nullptr) {
      delete ds.layDau()->duLieu;
      ds.xoaDau();
    }
  }

public:
  explicit DichVuNguoiDung(const std::string &duongDan = "dulieu/nguoidung.txt")
      : duongDanFile(duongDan), duLieuHopLe(true) {}

  ~DichVuNguoiDung() { donBoNho(dsNguoiDung); }

  DichVuNguoiDung(const DichVuNguoiDung &) = delete;
  DichVuNguoiDung &operator=(const DichVuNguoiDung &) = delete;

  bool duLieuCoHopLe() const { return duLieuHopLe; }
  void datDuLieuHopLe(bool hopLe) { duLieuHopLe = hopLe; }
  const DanhSachLienKet<NguoiDung *> &layDanhSach() const { return dsNguoiDung; }

  bool docDanhSach(const std::string &duongDan) {
    duongDanFile = duongDan;
    duLieuHopLe = false;
    if (!QuanLyFile::docDanhSachNguoiDung(duongDan, dsNguoiDung)) {
      return false;
    }
    duLieuHopLe = true;
    return true;
  }

  bool luuDanhSach() const { return luuDanhSach(duongDanFile); }

  bool luuDanhSach(const std::string &duongDan) const {
    if (!duLieuHopLe) return false;
    return QuanLyFile::ghiDanhSachNguoiDung(duongDan, dsNguoiDung);
  }

  NguoiDung *dangNhap(const std::string &tk, const std::string &mk) const {
    Nut<NguoiDung *> *hienTai = dsNguoiDung.layDau();
    while (hienTai != nullptr) {
      if (hienTai->duLieu != nullptr && hienTai->duLieu->kiemTraDangNhap(tk, mk)) {
        return hienTai->duLieu;
      }
      hienTai = hienTai->tiepTheo;
    }
    return nullptr;
  }

  bool daTonTaiTaiKhoan(const std::string &tk) const {
    const std::string target = QuanLyFile::vietThuongAscii(QuanLyFile::trim(tk));
    Nut<NguoiDung *> *node = dsNguoiDung.layDau();
    while (node != nullptr) {
      if (node->duLieu != nullptr &&
          QuanLyFile::vietThuongAscii(node->duLieu->layTaiKhoan()) == target) {
        return true;
      }
      node = node->tiepTheo;
    }
    return false;
  }

  NguoiDung *timTheoMa(const std::string &ma) const {
    const std::string target = QuanLyFile::vietThuongAscii(QuanLyFile::trim(ma));
    Nut<NguoiDung *> *node = dsNguoiDung.layDau();
    while (node != nullptr) {
      if (node->duLieu != nullptr &&
          QuanLyFile::vietThuongAscii(node->duLieu->layMa()) == target) {
        return node->duLieu;
      }
      node = node->tiepTheo;
    }
    return nullptr;
  }

  std::vector<NguoiDung *> layDanhSachNhanVien() const {
    std::vector<NguoiDung *> ds;
    Nut<NguoiDung *> *node = dsNguoiDung.layDau();
    while (node != nullptr) {
      if (node->duLieu != nullptr && node->duLieu->layMaVaiTro() == "NHANVIEN") {
        ds.push_back(node->duLieu);
      }
      node = node->tiepTheo;
    }
    return ds;
  }

  std::vector<std::string> layDanhSachMaNhanVien() const {
    std::vector<std::string> dsMa;
    for (NguoiDung *nv : layDanhSachNhanVien()) {
      dsMa.push_back(nv->layMa());
    }
    return dsMa;
  }

  std::string sinhMaNhanVienTiepTheo() const {
    int maxIndex = 0;
    Nut<NguoiDung *> *node = dsNguoiDung.layDau();
    while (node != nullptr) {
      if (node->duLieu != nullptr) {
        std::string ma = node->duLieu->layMa();
        if (ma.length() >= 3 && (ma[0] == 'N' || ma[0] == 'n') &&
            (ma[1] == 'V' || ma[1] == 'v')) {
          int idx = 0;
          if (TienIchNgay::phanTichSoNguyenKhongAm(ma.substr(2), idx) && idx > maxIndex) {
            maxIndex = idx;
          }
        }
      }
      node = node->tiepTheo;
    }
    int nextIdx = maxIndex + 1;
    std::string suffix = (nextIdx < 10) ? ("0" + std::to_string(nextIdx)) : std::to_string(nextIdx);
    return "NV" + suffix;
  }

  bool themNhanVien(const std::string &ma, const std::string &taiKhoan,
                    const std::string &matKhau, const std::string &hoTen,
                    const std::string &cccd, const std::string &sdt,
                    const std::string &diaChi) {
    const std::string maClean = QuanLyFile::trim(ma);
    const std::string tkClean = QuanLyFile::trim(taiKhoan);
    const std::string mkClean = QuanLyFile::trim(matKhau);
    const std::string tenClean = QuanLyFile::trim(hoTen);
    const std::string cccdClean = QuanLyFile::trim(cccd);
    const std::string sdtClean = QuanLyFile::trim(sdt);
    const std::string dcClean = QuanLyFile::trim(diaChi);

    if (!duLieuHopLe || maClean.empty() || tenClean.empty() ||
        !QuanLyFile::kiemTraTaiKhoanHopLe(tkClean) ||
        !QuanLyFile::kiemTraMatKhauHopLe(mkClean) ||
        QuanLyFile::coKyTuDieuKhien(maClean) || maClean.find('|') != std::string::npos ||
        QuanLyFile::coKyTuDieuKhien(tenClean) || tenClean.find('|') != std::string::npos ||
        QuanLyFile::coKyTuDieuKhien(cccdClean) || cccdClean.find('|') != std::string::npos ||
        QuanLyFile::coKyTuDieuKhien(sdtClean) || sdtClean.find('|') != std::string::npos ||
        QuanLyFile::coKyTuDieuKhien(dcClean) || dcClean.find('|') != std::string::npos) {
      return false;
    }
    if (timTheoMa(maClean) != nullptr || daTonTaiTaiKhoan(tkClean)) {
      return false;
    }
    const std::string mkDaBam = BamMatKhau::bamMatKhau(mkClean);
    NguoiDung *nvMoi = new NhanVien(maClean, tkClean, mkDaBam, tenClean,
                                    cccdClean.empty() ? "Chưa cập nhật" : cccdClean,
                                    sdtClean.empty() ? "Chưa cập nhật" : sdtClean,
                                    dcClean.empty() ? "Chưa cập nhật" : dcClean);
    dsNguoiDung.themCuoi(nvMoi);
    if (!luuDanhSach()) {
      dsNguoiDung.xoaTheoGiaTri(nvMoi);
      delete nvMoi;
      return false;
    }
    return true;
  }

  bool doiMatKhau(NguoiDung *nd, const std::string &mkMoi) {
    const std::string mkClean = QuanLyFile::trim(mkMoi);
    if (!duLieuHopLe || nd == nullptr || !QuanLyFile::kiemTraMatKhauHopLe(mkClean)) {
      return false;
    }
    const std::string mkCu = nd->layMatKhau();
    nd->doiMatKhau(BamMatKhau::bamMatKhau(mkClean));
    if (!luuDanhSach()) {
      nd->doiMatKhau(mkCu);
      return false;
    }
    return true;
  }

  bool xoaNhanVien(NguoiDung *nd) {
    if (!duLieuHopLe || nd == nullptr || nd->layMaVaiTro() == "ADMIN") {
      return false;
    }
    auto truoc = dsNguoiDung;
    if (!dsNguoiDung.xoaTheoGiaTri(nd)) {
      return false;
    }
    if (!luuDanhSach()) {
      dsNguoiDung = truoc;
      return false;
    }
    delete nd;
    return true;
  }
};

#endif // DICHVUNGUOIDUNG_H

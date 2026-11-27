#ifndef MATRAN_H
#define MATRAN_H

#include <iostream>
template <typename T> class MaTran {
private:
  int soHang;
  int soCot;
  T **duLieu;

public:
  MaTran(const MaTran&) = delete;
  MaTran& operator=(const MaTran&) = delete;
  MaTran(int soHang, int soCot) {
    if (soHang <= 0 || soCot <= 0) {
      this->soHang = 0;
      this->soCot = 0;
      this->duLieu = nullptr;
      return;
    }
    this->soHang = soHang;
    this->soCot = soCot;
    this->duLieu = new T *[soHang]();
    int daCapPhat = 0;
    try {
      for (; daCapPhat < soHang; daCapPhat++) {
        this->duLieu[daCapPhat] = new T[soCot]();
      }
    } catch (...) {
      for (int k = 0; k < daCapPhat; k++) {
        delete[] this->duLieu[k];
      }
      delete[] this->duLieu;
      this->duLieu = nullptr;
      this->soHang = 0;
      this->soCot = 0;
      throw;
    }
  }

  ~MaTran() {
    if (duLieu != nullptr) {
      for (int i = 0; i < soHang; i++) {
        delete[] duLieu[i];
      }
      delete[] duLieu;
    }
  }

  int laySoHang() const { return soHang; }
  int laySoCot() const { return soCot; }

  bool datGiaTri(int hang, int cot, T giaTri) {
    if (0 <= hang && hang < soHang && 0 <= cot && cot < soCot && duLieu != nullptr) {
      duLieu[hang][cot] = giaTri;
      return true;
    }
    return false;
  }

  T layGiaTri(int hang, int cot) const {
    if (0 <= hang && hang < soHang && 0 <= cot && cot < soCot && duLieu != nullptr) {
      return duLieu[hang][cot];
    }
    return T();
  }

  void hienThi() const {
    for (int i = 0; i < soHang; i++) {
      for (int j = 0; j < soCot; j++) {
        std::cout << duLieu[i][j] << " ";
      }
      std::cout << std::endl;
    }
  }
};
#endif
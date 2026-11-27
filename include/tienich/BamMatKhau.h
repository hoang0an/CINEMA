#ifndef BAMMATKHAU_H
#define BAMMATKHAU_H

#include <Windows.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

class BamMatKhau {
private:
  static constexpr int SO_VONG_LAP = 10000;

  static inline uint32_t rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32u - n));
  }

  static std::array<uint8_t, 32> sha256Bytes(const uint8_t *data, size_t len) {
    static constexpr uint32_t K[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
        0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
        0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
        0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
        0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
        0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
        0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
        0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
        0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

    uint32_t h[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};

    const uint64_t bitLen = static_cast<uint64_t>(len) * 8ULL;
    size_t paddedLen = ((len + 9 + 63) / 64) * 64;
    std::vector<uint8_t> buf(paddedLen, 0);
    if (len > 0) std::memcpy(buf.data(), data, len);
    buf[len] = 0x80u;
    for (int i = 0; i < 8; ++i) {
      buf[paddedLen - 1 - static_cast<size_t>(i)] =
          static_cast<uint8_t>((bitLen >> (8 * i)) & 0xFFu);
    }

    uint32_t w[64];
    for (size_t offset = 0; offset < paddedLen; offset += 64) {
      for (int i = 0; i < 16; ++i) {
        const size_t idx = offset + static_cast<size_t>(i) * 4;
        w[i] = (static_cast<uint32_t>(buf[idx]) << 24) |
               (static_cast<uint32_t>(buf[idx + 1]) << 16) |
               (static_cast<uint32_t>(buf[idx + 2]) << 8) |
               static_cast<uint32_t>(buf[idx + 3]);
      }
      for (int i = 16; i < 64; ++i) {
        const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
      }

      uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
      uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];

      for (int i = 0; i < 64; ++i) {
        const uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        const uint32_t ch = (e & f) ^ ((~e) & g);
        const uint32_t temp1 = hh + S1 + ch + K[i] + w[i];
        const uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t temp2 = S0 + maj;

        hh = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
      }

      h[0] += a; h[1] += b; h[2] += c; h[3] += d;
      h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::array<uint8_t, 32> out{};
    for (int i = 0; i < 8; ++i) {
      out[static_cast<size_t>(i) * 4 + 0] = static_cast<uint8_t>((h[i] >> 24) & 0xFFu);
      out[static_cast<size_t>(i) * 4 + 1] = static_cast<uint8_t>((h[i] >> 16) & 0xFFu);
      out[static_cast<size_t>(i) * 4 + 2] = static_cast<uint8_t>((h[i] >> 8) & 0xFFu);
      out[static_cast<size_t>(i) * 4 + 3] = static_cast<uint8_t>(h[i] & 0xFFu);
    }
    return out;
  }

  static std::string toHex(const uint8_t *bytes, size_t len) {
    static constexpr char HEX[] = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
      out.push_back(HEX[(bytes[i] >> 4) & 0x0Fu]);
      out.push_back(HEX[bytes[i] & 0x0Fu]);
    }
    return out;
  }

  static bool chiGomHexThuong(const std::string &s) {
    if (s.empty()) return false;
    for (char c : s) {
      const bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
      if (!ok) return false;
    }
    return true;
  }

public:
  static std::string sha256Hex(const std::string &input) {
    const auto digest = sha256Bytes(reinterpret_cast<const uint8_t *>(input.data()), input.size());
    return toHex(digest.data(), digest.size());
  }

  static bool soSanhHangThoiGian(const std::string &a, const std::string &b) {
    const size_t maxLen = (a.size() > b.size()) ? a.size() : b.size();
    unsigned char diff = static_cast<unsigned char>(a.size() != b.size());
    for (size_t i = 0; i < maxLen; ++i) {
      const unsigned char ca = (i < a.size()) ? static_cast<unsigned char>(a[i]) : 0u;
      const unsigned char cb = (i < b.size()) ? static_cast<unsigned char>(b[i]) : 0u;
      diff |= static_cast<unsigned char>(ca ^ cb);
    }
    return diff == 0u;
  }

  static std::string taoSaltNgauNhien() {
    static uint64_t boDem = 0;
    ++boDem;
    std::random_device rd;
    uint64_t seedA = (static_cast<uint64_t>(rd()) << 32) ^ static_cast<uint64_t>(rd());
    uint64_t seedB = GetTickCount64() ^ (static_cast<uint64_t>(GetCurrentProcessId()) << 16) ^ boDem;
    std::mt19937_64 gen(seedA ^ (seedB * 0x9e3779b97f4a7c15ULL));
    uint8_t raw[16];
    for (int i = 0; i < 2; ++i) {
      uint64_t v = gen();
      for (int b = 0; b < 8; ++b) {
        raw[i * 8 + b] = static_cast<uint8_t>((v >> (8 * b)) & 0xFFu);
      }
    }
    return toHex(raw, sizeof(raw));
  }

  static bool laMatKhauDaBam(const std::string &luuTru) {
    if (luuTru.rfind("sha256$", 0) != 0) return false;
    const size_t sep = luuTru.find('$', 7);
    if (sep == std::string::npos || luuTru.find('$', sep + 1) != std::string::npos) return false;
    const std::string salt = luuTru.substr(7, sep - 7);
    const std::string digest = luuTru.substr(sep + 1);
    return salt.size() >= 16 && digest.size() == 64 &&
           chiGomHexThuong(salt) && chiGomHexThuong(digest);
  }

  static std::string bamMatKhau(const std::string &matKhau, const std::string &saltTuyChon = "") {
    const std::string salt = saltTuyChon.empty() ? taoSaltNgauNhien() : saltTuyChon;
    std::string payload = salt + ":" + matKhau;
    std::array<uint8_t, 32> digest =
        sha256Bytes(reinterpret_cast<const uint8_t *>(payload.data()), payload.size());
    std::vector<uint8_t> stepBuf(salt.size() + 1 + 32);
    std::memcpy(stepBuf.data(), salt.data(), salt.size());
    stepBuf[salt.size()] = ':';
    for (int r = 1; r < SO_VONG_LAP; ++r) {
      std::memcpy(stepBuf.data() + salt.size() + 1, digest.data(), 32);
      digest = sha256Bytes(stepBuf.data(), stepBuf.size());
    }
    return "sha256$" + salt + "$" + toHex(digest.data(), digest.size());
  }

  static bool kiemTraMatKhau(const std::string &matKhauNhap, const std::string &matKhauLuuTru) {
    if (matKhauLuuTru.rfind("sha256$", 0) == 0) {
      if (!laMatKhauDaBam(matKhauLuuTru)) return false;
      const size_t sep = matKhauLuuTru.find('$', 7);
      const std::string salt = matKhauLuuTru.substr(7, sep - 7);
      const std::string expected = bamMatKhau(matKhauNhap, salt);
      return soSanhHangThoiGian(expected, matKhauLuuTru);
    }
    // Tương thích ngược với tài khoản demo dạng văn bản thuần hiện có trong dulieu/nguoidung.txt
    return soSanhHangThoiGian(matKhauNhap, matKhauLuuTru);
  }
};

#endif // BAMMATKHAU_H

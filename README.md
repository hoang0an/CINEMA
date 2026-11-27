# Quản lý rạp chiếu phim — PBL2

**Nhóm 13:** Thái Nhật Hoàng Ân – Phan Nhật Hoàng.

Ứng dụng C++17 chạy trên Windows Console, phục vụ học tập lập trình hướng đối tượng và cấu trúc dữ liệu.

## Build và chạy

Repository chỉ cần nội dung của **`Rap chieu phim`**. Không cần báo cáo, `artifacts` hoặc công cụ ở thư mục cha.

Yêu cầu: Windows, PowerShell, terminal hỗ trợ UTF-8 và MinGW-w64 có `g++` hỗ trợ C++17. Máy kiểm thử sử dụng GCC 15.2.0. Không cần Python, CMake hay thư viện bên ngoài.

Giải nén repository nếu tải ZIP. Mở PowerShell **tại thư mục có README này, `include`, `source` và `dulieu`**, rồi chạy:

```powershell
g++ --version
g++ -std=c++17 -Wall -Wextra -Wpedantic -static -I include source/main.cpp -o rapchieuphim.exe
if ($LASTEXITCODE -eq 0) { .\rapchieuphim.exe }
```

Nếu không tìm thấy `g++`, thêm thư mục `bin` của MinGW-w64 vào `PATH`, mở lại PowerShell và kiểm tra `g++ --version`.

Ứng dụng dùng Win32 API nên không build trực tiếp trên Linux/macOS. Đường dẫn `dulieu/` tính theo thư mục làm việc hiện tại: luôn chạy EXE từ thư mục dự án như trên. Chỉ chạy một bản ứng dụng trên một bộ dữ liệu tại một thời điểm.

## Tài khoản demo

| Vai trò | Tài khoản | Mật khẩu |
|---|---|---|
| Quản trị viên | admin | admin123 |
| Thu ngân | nhanvien1 | 123456 |
| Thu ngân | nhanvien2 | 123456 |
| Thu ngân | nhanvien3 | 123456 |

Dữ liệu nhân viên là giả. Mật khẩu lưu văn bản cho demo offline; không sử dụng mật khẩu thật.

## Chức năng và quy tắc

- Quản lý phim: thêm, sửa, xóa, tìm kiếm và sắp xếp theo thời lượng. Khi thêm, chọn tự động xác định trạng thái theo ngày hoặc ngừng chiếu; `Q` hủy.
- Ngày nhận `YYYY-MM-DD` hoặc `DD/MM/YYYY`. Số ngày chiếu tính cả ngày đầu; một ngày chiếu có ngày kết thúc trùng ngày khởi chiếu. Đọc dữ liệu phim cũ vẫn giữ nguyên ngày kết thúc cũ.
- Sửa phim: Enter giữ nguyên trường; không thay thời lượng khi còn suất tương lai hoặc rút ngắn đợt qua suất đã xếp. Mở lại phim qua menu trạng thái cần ngày khởi chiếu tương lai.
- Quota khi thêm/đổi trạng thái: 5 phim đang chiếu và 5 phim sắp chiếu. Nếu chuyển ngày làm vượt quota thì cảnh báo, không tự ngừng phim.
- Tự bổ sung lịch cho 5 phòng trong 7 ngày, gồm hôm nay; giữ suất đã có và kiểm tra chồng thời lượng. VIP có suất chiếu sớm. Phim có thể chưa có suất nếu lịch kín.
- Bán nhiều vé trong một hóa đơn; chặn ghế trùng/đã bán và suất đã bắt đầu. Hóa đơn mới lưu mã nhân viên, mã ca nếu có ca đang làm và giờ lập. Bán ngoài ca vẫn ghi doanh số ngày, không tự gán vào ca khác.
- Thu ngân bán vé tại quầy và đăng xuất. Quản trị viên xem báo cáo kinh doanh theo kỳ, kể cả doanh thu từ hóa đơn cũ.
- Quản lý ca, làm thay, lịch tuần mẫu và quyết toán lương. Không xóa nhân viên còn tham chiếu ca/lịch mẫu/hóa đơn hoặc ca được hóa đơn mới tham chiếu.
- Lịch tuần mẫu lưu phân công thường lệ theo thứ và khung giờ. Quản trị viên xếp ca thực tế theo từng ngày sau khi xác nhận nhân viên có thể làm việc.

## Kiểm tra dữ liệu khi khởi động

Khởi động ứng dụng sẽ cảnh báo dữ liệu lệch. Sai lệch ngày hiện tại/tương lai khóa bán vé; sai lệch chỉ thuộc lịch sử được giữ để tra cứu. Không tự sửa hóa đơn nhằm làm mất cảnh báo.

## Lưu trữ và khôi phục

File UTF-8 trong `dulieu`, phân tách trường bằng `|`:

| File | Nội dung |
|---|---|
| `phim.txt` | Phim; bản mới thêm cột `days-v2` nhận diện cách tính ngày |
| `suatchieu.txt` | Suất, phòng, trạng thái ghế (`0`: trống, `1`: đã đặt) |
| `hoadon.txt` | Mỗi dòng một vé; 11 cột cũ hoặc 14 cột mới, thêm mã nhân viên, mã ca, giờ lập |
| `nguoidung.txt` | Tài khoản và nhân viên |
| `catruc.txt` | Ca, doanh thu, trạng thái lương |
| `catruc_mau.txt` | Lịch mẫu theo thứ |

Trước khi chỉnh dữ liệu/nâng phiên bản, đóng ứng dụng và sao lưu cả `dulieu`. Không dùng EXE cũ để ghi lại dữ liệu đã chuyển định dạng mới.

Mỗi lượt bán vé chuẩn bị cả hai tệp mới, sao lưu lịch và hóa đơn hiện có rồi ghi nhật ký `.blocked` trước khi thay tệp lịch. Chương trình yêu cầu Windows đẩy dữ liệu xuống thiết bị lưu trữ trước khi công bố từng bước. Sau khi thay cả lịch và hóa đơn, chương trình đổi tên nhật ký thành `.done` rồi mới xác nhận bán thành công. Nếu tiến trình dừng khi nhật ký còn mở, lần khởi động sau kiểm tra các bản sao và tự đưa cả lịch lẫn hóa đơn về trước lượt bán. Có thể thực hiện lại bước này nếu việc khôi phục cũng bị ngắt. Giao dịch đã xác nhận được giữ lại.

Nếu nhật ký thuộc phiên bản cũ, bản sao bị hỏng hoặc tệp không thể phục hồi, chương trình khóa ghi. Khi đó, sao lưu hiện trạng và đối chiếu lịch, hóa đơn cùng các bản sao trước khi mở bán. Giữ nguyên nhật ký để có thể thử khôi phục lại.

Khi nạp lịch, ứng dụng kiểm tra mã phim và thời gian sử dụng phòng của các suất sắp chiếu, kể cả suất kéo qua nửa đêm. Nếu phát hiện thiếu phim hoặc chồng giờ, ứng dụng báo mã suất và khóa bán vé cho đến khi lịch hợp lệ được nạp lại.

Doanh thu ca gồm phần đã ghi nhận từ hóa đơn cũ và tổng hóa đơn có mã ca. Cột 10 tùy chọn của `catruc.txt` lưu riêng phần doanh thu cũ để đối soát lại sau khi mở ứng dụng. Bản mới vẫn đọc tệp ca 7–9 cột.

Nếu một ca chưa có cột 10 và số tiền đã lưu trùng với một tổng mà bản cũ có thể đã ghi từ hóa đơn có mã ca, ứng dụng giữ số tiền hiện có và báo mã ca cần đối chiếu. Khi khôi phục từ chứng từ hoặc bản sao lưu, cột 8 là tổng doanh thu ca và cột 10 là riêng phần doanh thu cũ đã xác nhận. Ví dụ, với 100.000 đồng từ chứng từ cũ, 80.000 đồng từ hóa đơn có mã ca và lương chưa thanh toán, ba cột cuối là `180000|0|100000`. Nếu vé đã lưu nhưng cập nhật ca thất bại, đối soát lại ca sau khi mở ứng dụng và tránh thực hiện lại giao dịch bán vé.

## Cấu trúc và GitHub

```text
include/
  cautruc/     # Danh sách liên kết, ma trận
  models/      # Phim, suất, ghế, vé, hóa đơn, người dùng, ca
  dichvu/      # Nghiệp vụ
  luutru/      # Đọc dữ liệu, ghi file an toàn
  giaodien/    # Windows Console
  tienich/     # Ngày và thời gian
source/main.cpp
docs/          # Ghi chú sửa lỗi
dulieu/        # Dữ liệu demo
```

Lấy nội dung thư mục này làm gốc repository GitHub. Giữ mã nguồn và dữ liệu demo; `.gitignore` loại EXE, build, file tạm và bản sao lưu. Người tải về build lại EXE bằng lệnh đầu README.

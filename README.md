# 🎬 CINEMA · Quản lý rạp chiếu phim

Đồ án PBL2 của **Nhóm 13**, thực hiện bởi **Thái Nhật Hoàng Ân** và **Phan Nhật Hoàng**. Chương trình viết bằng C++17, chạy trên Windows Console và lưu dữ liệu vào tệp văn bản.

## Bài toán và chức năng

Một ghế có thể đã bán ở suất chiều nhưng vẫn còn trống ở suất tối trong cùng phòng. Vì vậy, chương trình quản lý ghế theo **từng suất chiếu**. Khi thu ngân bán vé, hệ thống kiểm tra giờ chiếu và ghế trống, ghi vé vào hóa đơn rồi dùng dữ liệu đó để tổng hợp doanh thu.

| Người sử dụng | Công việc trong chương trình |
| --- | --- |
| Quản trị viên | Thêm, sửa, tìm và sắp xếp phim theo thời lượng. Xem lịch chiếu của 5 phòng, quản lý tài khoản nhân viên, xếp ca, phân công làm thay và quyết toán lương. |
| Quản trị viên | Tra cứu số vé, số hóa đơn, doanh thu và chi phí nhân sự theo kỳ. |
| Thu ngân | Chọn suất chưa bắt đầu, xem sơ đồ phòng, chọn một hoặc nhiều ghế trống và xác nhận bán vé trong cùng một hóa đơn. |

Chương trình tự bổ sung lịch trong 7 ngày tính từ hôm nay, giữ các suất đã xếp và kiểm tra thời gian sử dụng phòng theo thời lượng phim. Khi bán vé trong ca, hóa đơn ghi nhận nhân viên và mã ca. Vé bán ngoài ca vẫn được tính vào doanh số ngày.

## Thiết kế hướng đối tượng và cấu trúc dữ liệu

```mermaid
classDiagram
    class NguoiDung {
        <<abstract>>
        +layVaiTro() string
        +layMaVaiTro() string
    }
    NguoiDung <|-- QuanTriVien
    NguoiDung <|-- NhanVien
    SuatChieu *-- PhongChieu : sơ đồ phòng của suất
    PhongChieu *-- Ghe : ma trận ghế
    HoaDon *-- Ve : danh sách vé
```

| Khái niệm | Ví dụ trong mã nguồn |
| --- | --- |
| Trừu tượng và kế thừa | `NguoiDung` khai báo phương thức thuần ảo `layVaiTro()`. Hai lớp `QuanTriVien` và `NhanVien` kế thừa thông tin tài khoản và cài đặt phương thức này. |
| Đa hình | Sau khi đăng nhập, giao diện gọi `layVaiTro()` qua con trỏ `NguoiDung` để mở đúng menu của người dùng hiện tại. |
| Đóng gói | Lớp `Ghe` giữ trạng thái đặt ghế ở thuộc tính riêng. Mã bán vé đọc trạng thái qua `kiemTraDaDat()` và đánh dấu ghế bằng `datGhe()`. |
| Ma trận | `PhongChieu` dùng `MaTran<Ghe>` để lưu sơ đồ theo hàng và cột. Mỗi `SuatChieu` sở hữu một sơ đồ phòng riêng. |
| Danh sách liên kết | `DichVuPhim` dùng `DanhSachLienKet<Phim>` để quản lý danh mục. `HoaDon` dùng `DanhSachLienKet<Ve>` vì số vé thay đổi theo mỗi lần mua. |

## Cấu trúc mã nguồn

```text
CINEMA/
├── source/
│   └── main.cpp                      Bật UTF-8, kiểm tra ứng dụng đã mở chưa và khởi chạy giao diện.
├── include/
│   ├── cautruc/
│   │   ├── DanhSachLienKet.h         Cài đặt danh sách liên kết với thao tác thêm, xóa và duyệt nút.
│   │   └── MaTran.h                  Lưu phần tử theo hàng và cột, dùng để biểu diễn sơ đồ ghế.
│   ├── models/
│   │   ├── Phim.h                    Lưu thông tin phim, thời lượng, đợt chiếu và trạng thái chiếu.
│   │   ├── SuatChieu.h               Gắn phim với ngày, giờ và sơ đồ phòng riêng cho mỗi suất.
│   │   ├── PhongChieu.h              Quản lý ma trận ghế và hiển thị sơ đồ phòng.
│   │   ├── Ghe.h                     Lưu mã, vị trí, loại, giá và trạng thái đặt của một ghế.
│   │   ├── Ve.h                      Ghi thông tin và hiển thị vé cho một ghế ở một suất chiếu.
│   │   ├── HoaDon.h                  Gom các vé trong một lần mua và tính tổng tiền.
│   │   ├── NguoiDung.h               Định nghĩa lớp tài khoản chung và phương thức xác định vai trò.
│   │   ├── QuanTriVien.h             Kế thừa NguoiDung và xác định vai trò quản trị viên.
│   │   ├── NhanVien.h                Kế thừa NguoiDung và xác định vai trò nhân viên bán vé.
│   │   ├── CaTruc.h                  Biểu diễn ca làm thực tế, nhân viên phụ trách, doanh thu và trạng thái trả lương.
│   │   ├── CaTrucMau.h               Biểu diễn một phân công lặp lại theo thứ và khung giờ.
│   │   └── ThongKeKyVM.h             Chứa số vé, doanh thu theo phim, chi phí lương và lợi nhuận của kỳ báo cáo.
│   ├── dichvu/
│   │   ├── DichVuPhim.h              Thêm, sửa, xóa, tìm phim và sắp xếp theo thời lượng.
│   │   ├── DichVuDatVe.h             Xếp lịch chiếu, kiểm tra ghế và ghi nhận giao dịch bán vé.
│   │   ├── DichVuNguoiDung.h         Quản lý tài khoản nhân viên và xử lý đổi mật khẩu.
│   │   ├── DichVuCaTruc.h            Quản lý ca thực tế, người làm thay, doanh thu ca và trả lương.
│   │   └── DichVuLichMau.h           Cập nhật phân công trong lịch tuần mẫu và phát hiện ca khuyết.
│   ├── giaodien/
│   │   ├── GiaoDienConsole.h         Xử lý đăng nhập và mở menu theo vai trò người dùng.
│   │   ├── GiaoDienPhim.h            Hiển thị danh mục, biểu mẫu thêm hoặc sửa phim và kết quả sắp xếp.
│   │   ├── GiaoDienDatVe.h           Hiển thị lịch chiếu và hướng dẫn chọn suất, chọn ghế, xác nhận mua.
│   │   ├── GiaoDienNhanSu.h          Quản lý tài khoản nhân viên, hiển thị bảng lương và xử lý thanh toán lương.
│   │   ├── GiaoDienCaTruc.h          Xếp ca theo ngày, đổi ca và chỉnh phân công trong lịch tuần mẫu.
│   │   ├── GiaoDienBaoCao.h          Cho chọn kỳ và hiển thị doanh thu, chi phí nhân sự, lợi nhuận.
│   │   ├── HoTroNhapLieuUI.h         Nhận biết lệnh hủy và kiểm tra số thứ tự người dùng nhập.
│   │   └── TienIchConsole.h          Vẽ khung, tô màu, đọc phím và hiển thị thông báo trên console.
│   ├── luutru/
│   │   ├── QuanLyFile.h              Đọc, kiểm tra và ghi các bản ghi như phim, suất chiếu, hóa đơn và tài khoản.
│   │   ├── GhiFileAnToan.h           Ghi qua tệp tạm và ngăn hai bản chương trình chạy cùng lúc.
│   │   └── NhatKyGiaoDich.h          Đánh dấu tiến độ bán vé và kiểm tra bản sao phục vụ khôi phục.
│   └── tienich/
│       ├── TienIchNgay.h             Kiểm tra, chuẩn hóa và tính toán ngày giờ cho lịch chiếu và ca trực.
│       └── BamMatKhau.h              Tạo giá trị băm có salt và kiểm tra mật khẩu khi xác thực.
├── dulieu/
│   ├── phim.txt                      Lưu danh mục phim, thời lượng và đợt chiếu.
│   ├── suatchieu.txt                 Lưu lịch chiếu, phòng và trạng thái ghế của từng suất.
│   ├── hoadon.txt                    Lưu mỗi vé trên một dòng, dùng mã hóa đơn để nhóm vé cùng lần mua.
│   ├── nguoidung.txt                 Lưu tài khoản đăng nhập, vai trò và thông tin nhân viên.
│   ├── catruc.txt                    Lưu phân công theo ngày, doanh thu ca và trạng thái trả lương.
│   └── catruc_mau.txt                Lưu phân công thường lệ theo thứ và khung giờ.
├── docs/
│   ├── BAN_GIAO_CA_20261112.md       Ghi lại tiến độ rà soát, sửa lỗi và việc bàn giao ngày 12/11/2026.
│   └── SUA_LOI_20261112.md           Tổng hợp lỗi đã sửa và kết quả đối soát vé, ghế, hóa đơn ngày 12/11/2026.
├── .gitignore                        Quy định các tệp Git bỏ qua, gồm bản biên dịch, tệp tạm và bản sao lưu.
└── README.md                         Giới thiệu đồ án và hướng dẫn biên dịch, đăng nhập, chạy demo.
```

## Biên dịch và chạy trên Windows

Cần PowerShell, terminal hỗ trợ UTF-8 và MinGW-w64 có `g++` hỗ trợ C++17. Dự án đã được biên dịch bằng GCC 15.2.0. Giao diện sử dụng Win32 API.

**1. Tải mã nguồn.** Nếu dùng Git, chạy hai lệnh sau. Nếu tải ZIP từ GitHub, hãy giải nén và mở PowerShell trong thư mục chứa `source`, `include` và `dulieu`.

```powershell
git clone https://github.com/hoang0an/CINEMA.git
cd CINEMA
```

**2. Biên dịch và mở chương trình.** Chạy từ thư mục gốc của dự án để chương trình tìm thấy `dulieu/`.

```powershell
g++ --version
g++ -std=c++17 -Wall -Wextra -Wpedantic -static -I include source/main.cpp -o rapchieuphim.exe
if ($LASTEXITCODE -eq 0) { .\rapchieuphim.exe }
```

Nếu PowerShell không tìm thấy `g++`, thêm thư mục `bin` của MinGW-w64 vào `PATH` rồi mở lại PowerShell.

### Tài khoản và thao tác demo

| Vai trò | Tên đăng nhập | Mật khẩu demo |
| --- | --- | --- |
| Quản trị viên | `admin` | `admin123` |
| Thu ngân | `nhanvien1`, `nhanvien2`, `nhanvien3` | `123456` |

1. Đăng nhập bằng `admin`, chọn **4. Xem lịch chiếu 5 phòng** để tìm một suất chưa bắt đầu. Lịch phụ thuộc vào ngày trên máy. Nếu danh mục mẫu đã hết đợt chiếu, dùng **2. Thêm phim mới** để thêm phim có đợt chiếu phù hợp.
2. Đăng xuất, vào bằng `nhanvien1`, chọn **1. Bán vé tại quầy**. Chọn suất, chọn ghế trống và xác nhận. Mở lại cùng suất để xem các ghế vừa bán đã được đánh dấu.
3. Đăng nhập lại bằng `admin`, chọn **5. Thống kê kinh doanh & doanh thu** và xem kỳ chứa ngày vừa bán vé.

## Dữ liệu và khôi phục giao dịch

Các tệp trong `dulieu/` dùng UTF-8, các trường được phân cách bằng ký tự `|`. Trước khi chỉnh dữ liệu demo, hãy đóng chương trình và sao lưu cả thư mục để có thể đưa lịch, ghế và hóa đơn về cùng một thời điểm.

| Tệp | Nội dung |
| --- | --- |
| `phim.txt` | Danh mục phim, thời lượng và đợt chiếu |
| `suatchieu.txt` | Ngày giờ, phòng và trạng thái ghế cho từng suất |
| `hoadon.txt` | Mỗi dòng lưu một vé. Các vé cùng giao dịch dùng chung mã hóa đơn. |
| `nguoidung.txt` | Tài khoản đăng nhập và thông tin nhân viên |
| `catruc.txt` | Ca thực tế, doanh thu ca và trạng thái trả lương |
| `catruc_mau.txt` | Phân công thường lệ theo thứ và khung giờ |

Một lượt bán vé cập nhật cả sơ đồ ghế lẫn hóa đơn. Trước khi thay hai tệp, chương trình sao lưu dữ liệu và ghi nhật ký giao dịch. Nếu ứng dụng bị đóng giữa chừng, lần mở sau sẽ dùng nhật ký để khôi phục hai tệp về trước lượt bán dang dở. Nếu dữ liệu hiện tại hoặc tương lai có sai lệch ảnh hưởng đến bán vé, chương trình khóa bán và hiển thị thông tin để đối chiếu.

<details>
<summary>Quy tắc nhập liệu và tương thích với dữ liệu cũ</summary>

- Ngày chiếu chấp nhận `YYYY-MM-DD` và `DD/MM/YYYY`. Thời gian chiếu tính cả ngày đầu. Tệp phim cũ giữ nguyên ngày kết thúc đã lưu.
- Khi thêm phim hoặc đổi trạng thái, chương trình giới hạn 5 phim đang chiếu và 5 phim sắp chiếu. Nếu việc chuyển ngày làm vượt giới hạn, quản trị viên nhận được cảnh báo. Khi sửa phim, thời lượng được giữ cố định nếu còn suất tương lai và ngày kết thúc phải bao phủ các suất đã xếp.
- Hóa đơn cũ có 11 cột. Hóa đơn mới có 14 cột, bổ sung mã nhân viên, mã ca và giờ lập. Trường mã ca có thể trống khi bán ngoài ca.
- Doanh thu ca gồm doanh thu cũ và tổng hóa đơn có mã ca. Chương trình đọc được tệp ca cũ có 7–9 cột. Với bản ghi 10 cột, cột 8 lưu tổng doanh thu ca, cột 10 lưu riêng phần doanh thu cũ đã xác nhận. Nếu chưa xác định được phần này, chương trình giữ số đã lưu và báo mã ca cần đối chiếu.
- Nhật ký `.blocked` đánh dấu lượt bán đang xử lý. Sau khi ghi xong cả lịch và hóa đơn, chương trình đổi nhật ký sang `.done`. Nếu bản sao hỏng hoặc nhật ký cũ không thể khôi phục tự động, hãy giữ nhật ký, sao lưu hiện trạng và đối chiếu hai tệp trước khi tiếp tục bán. Nếu vé đã lưu nhưng cập nhật ca thất bại, hãy đối soát ca sau khi mở lại ứng dụng để tránh bán lặp.

</details>

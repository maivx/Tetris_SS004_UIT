# Tetris — C++ Console Game

## 1. Thông tin môn học & Nhóm thực hiện
- **Đồ án:** Trò chơi Tetris trên Windows Console (C++)
- **Môn học:** Kỹ năng nghề nghiệp (SS004) — Học kỳ 1, Năm học 2026–2027
- **Trường:** Đại học Công nghệ Thông tin — ĐHQG-HCM (UIT)
- **Giảng viên hướng dẫn:** [Điền tên giảng viên hướng dẫn]

| STT | Họ và tên | MSSV | Vai trò |
| :---: | :--- | :---: | :--- |
| 1 | Võ Xuân Mai | 25521075 | Nhóm trưởng |
| 2 | Lê Thị Mỹ Duyên | 25520454 | Thành viên |
| 3 | Lưu Minh Hiếu | 25520547 | Thành viên |
| 4 | Nguyễn Văn Nhân | 25521294 | Thành viên |
| 5 | Trần Khôi Nguyên | 26521427 | Thành viên |


---

## 2. Giới thiệu tổng quan
Ra mắt năm 1984 bởi Alexey Pajitnov, **Tetris** là trò chơi giải đố kinh điển có tên ghép từ *Tetromino* (khối 4 ô vuông) và *Tennis*. Người chơi xoay và xếp 7 loại khối (`I, J, L, O, S, T, Z`) lấp đầy hàng ngang với nhịp độ tăng dần, giúp rèn luyện tư duy không gian, phản xạ và sự tập trung.

---

## 3. Cấu trúc thư mục
```text
Tetris_SS004_UIT/
├── docs/                           # Tài liệu báo cáo, slide, tài liệu tham khảo
├── src/                            # Mã nguồn C++ của chương trình
├── code_giang_vien_cung_cap.cpp    # Mã nguồn khung ban đầu
└── README.md                       # Tài liệu giới thiệu dự án
```

---

## 4. Hướng dẫn biên dịch, chạy & điều khiển

### Biên dịch và chạy
Mở terminal/PowerShell tại thư mục gốc dự án và chạy:
```powershell
g++ -std=c++17 src/*.cpp -o tetris.exe
.\tetris.exe
```

### Bảng phím điều khiển
| Phím | Chức năng |
| :---: | :--- |
| `A` / `D` | Di chuyển khối sang trái / sang phải |
| `W` | Xoay khối $90^\circ$ |
| `X` | Thả chậm (*Soft Drop*) |
| `Space` | Thả nhanh xuống đáy (*Hard Drop*) |
| `P` | Tạm dừng / Tiếp tục (chế độ thường) |
| `Q` | Thoát về menu / Đầu hàng (*Surrender*) |

### Luật chơi & Cách tính điểm
- **Chế độ chơi đơn:** Xếp các khối (`I`, `O`, `T`, `S`, `Z`, `J`, `L`) lấp đầy hàng ngang; xóa 1 / 2 / 3 / 4 hàng ("Tetris") nhận lần lượt `100` / `300` / `500` / `800` điểm (nhân theo **Level**, tăng sau mỗi 10 hàng xóa) kèm thưởng combo và số ô rơi khi thả chậm/nhanh; hỗ trợ `Pause/Resume`, `Surrender` và lưu điểm cao/bảng xếp hạng tuần.
- **Chế độ hai người:** Thi đấu trên cùng máy với hai bảng song song, cùng chuỗi khối, đồng hồ đếm ngược **5 phút**; không hỗ trợ tạm dừng, người đầy bảng hoặc đầu hàng trước thua, hết giờ tính điểm cao hơn thắng (bằng điểm thì hòa).

---

## 5. Hướng dẫn truy cập nhanh
- **Repository GitHub:** `https://github.com/maivx/Tetris_SS004_UIT`
- **Nhánh phát triển chính:** `dev` (lấy code mới nhất bằng `git checkout dev` và `git pull origin dev`)

---

## 6. Chỉ số dự án
- **Đóng góp:** 100% thành viên tham gia.
- **Quy mô:** > 50 Commits, > 6 Branches và xử lý > 3 Merge Conflicts.
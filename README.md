# Tetris — C++ Console Game

## 1. Thông tin môn học & Nhóm thực hiện
- **Đồ án:** Trò chơi Tetris trên Windows Console (C++)
- **Môn học:** Kỹ năng nghề nghiệp (SS004) — Học kỳ 1, Năm học 2026–2027
- **Trường:** Đại học Công nghệ Thông tin — ĐHQG-HCM (UIT)
- **Giảng viên hướng dẫn:** Nguyễn Văn Toàn

| STT | Họ và tên | MSSV | Vai trò / Phụ trách chính |
| :---: | :--- | :---: | :--- |
| 1 | Võ Xuân Mai | 25521075 | Trưởng nhóm, quản lý Git/Trello & tích hợp mã nguồn |
| 2 | Lê Thị Mỹ Duyên | 25520454 | Viết hàm removeLine() |
| 3 | Lưu Minh Hiếu | 25520547 | Nghiên cứu và viết code xoay block |
| 4 | Nguyễn Văn Nhân | 25521294 | Giao diện hiển thị Console (viền & block vuông), tài liệu README |
| 5 | Trần Khôi Nguyên | 26521427 | Viết code tăng tốc độ rơi của block sau removeLine |

---

## 2. Giới thiệu tổng quan
Tetris là một trong những trò chơi điện tử kinh điển và có sức ảnh hưởng mạnh mẽ nhất trong lịch
sử ngành công nghiệp game. Ra mắt lần đầu tiên vào năm 1984 bởi nhà lập trình người Nga Alexey
Pajitnov, cái tên “Tetris” được ghép từ Tetramino (tên gọi của các hình khối gồm đúng 4 ô vuông)
và Tennis (môn thể thao yêu thích của tác giả). Với lối chơi đơn giản nhưng đầy tính thử thách, trò
chơi đã chinh phục hàng triệu người chơi trên toàn thế giới và trở thành biểu tượng tiêu biểu cho
dòng game giải đố tư duy.
Điều kỳ diệu của Tetris nằm ở sự kết hợp hoàn hảo và tối giản giữa tính logic toán học và nhịp
điệu dồn dập. Trò chơi tạo ra một sức hút rất đặc trưng: các khối hình đủ hình thù (I, J, L, O, S, T,
Z) liên tục rơi xuống từ đỉnh màn hình, và người chơi chỉ có vài tích tắc để suy tính xem nên xoay
hay đặt chúng vào đâu để lấp đầy các khoảng trống. Cảm giác hồi hộp tăng dần theo từng giây khi
tốc độ rơi ngày một nhanh hơn, biến những phút giây giải trí thành một cuộc đấu trí thực sự giữa
sự hỗn loạn và trật tự.
Hơn cả một trò chơi giải trí thông thường, Tetris còn được biết đến với khả năng rèn luyện nhận
thức, giúp bộ não cải thiện tư duy không gian, phản xạ nhanh nhạy và sự tập trung trong thời gian
dài. Chính nhờ cơ chế chơi tinh gọn nhưng gây nghiện này mà Tetris đã tồn tại bền vững qua nhiều
thế hệ và được phát triển trên hầu hết các nền tảng công nghệ hiện đại.

### Các chức năng chính trong trò chơi
- **Xoay khối hình:** Xoay khối đang rơi từng góc $90^\circ$ để tận dụng khoảng trống trên bảng.
- **Xem trước khối tiếp theo (Next Piece):** Hiển thị khối sẽ xuất hiện kế tiếp để người chơi chủ động sắp xếp.
- **Tăng tốc độ rơi (Soft Drop):** Giữ phím điều khiển để khối rơi nhanh hơn và trở về tốc độ hiện tại khi thả phím.
- **Bóng mờ vị trí tiếp đất (Ghost Piece):** Hiển thị vị trí dự kiến rơi xuống của khối hiện tại để căn chỉnh chính xác.
- **Tính điểm và Combo:** Cộng điểm khi xóa hàng ngang; xóa nhiều hàng cùng lúc hoặc tạo chuỗi xóa liên tiếp sẽ có điểm thưởng.
- **Hệ thống cấp độ (Level):** Đạt mốc xóa hàng quy định sẽ tăng cấp độ và đẩy nhanh tốc độ rơi.
- **Theo dõi đối thủ (Chế độ 2 người):** Hiển thị song song 2 bảng chơi kèm điểm số từng người và đồng hồ đếm ngược **5 phút**.
- **Tạm dừng và tiếp tục (Pause/Resume):** Chỉ áp dụng ở chế độ thường (chế độ 2 người không hỗ trợ tạm dừng để đảm bảo công bằng).
- **Đầu hàng (Surrender):** Chủ động kết thúc lượt chơi ở cả hai chế độ; ở chế độ 2 người, người đầu hàng thua và đối thủ thắng.
- **Lưu điểm cao nhất (High Score):** Lưu kỷ lục điểm cao nhất của chế độ thường và cập nhật khi có kỷ lục mới.

---

## 3. Cấu trúc thư mục & Thành phần chính

### Cấu trúc thư mục
```text
Tetris_SS004_UIT/
├── docs/                           # Tài liệu báo cáo, slide thuyết trình (LaTeX/PDF)
├── src/                            # Mã nguồn chính của chương trình
│   ├── main.cpp                    # File chạy chính của trò chơi
│   └── ui_square_grid.cpp          # Module hiển thị khung viền & block vuông trên Console
├── code_giang_vien_cung_cap.cpp    # Mã nguồn khung ban đầu do giảng viên cung cấp
└── README.md                       # Tài liệu giới thiệu và hướng dẫn sử dụng dự án
```

### Các cấu trúc & hàm chính
- `Blocks` (và các khối con): Định nghĩa hình dạng và các trạng thái xoay của từng khối gạch.
- `board`: Mảng/cấu trúc lưu trạng thái sân chơi, khung viền và các khối đã cố định.
- `initBoard()`: Khởi tạo bảng chơi và trạng thái ban đầu cho ván đấu.
- `spawnBlock()`: Sinh khối mới tại vị trí bắt đầu trên bảng chơi.
- `tryRotate()`: Kiểm tra va chạm và thực hiện xoay khối theo góc $90^\circ$.
- `removeLine()`: Kiểm tra hàng đầy, xóa hàng, dồn các hàng phía trên xuống và tính điểm/combo.
- `draw()`: Vẽ bảng chơi, khối rơi, ghost piece, next piece, điểm số và giao diện console.
- `menu()` & `playGame()`: Điều khiển menu chọn chế độ/độ khó và vòng lặp vận hành chính của trò chơi.

---

## 4. Hướng dẫn biên dịch và chạy chương trình

### Môi trường hỗ trợ
- **Hệ điều hành:** Windows (sử dụng thư viện `<conio.h>` và các hàm điều khiển Windows Console).
- **Trình biên dịch / IDE C++:** MinGW (`g++`, hỗ trợ chuẩn C++17 trở lên) hoặc Visual Studio (MSVC).

### Biên dịch và chạy bằng `g++` (Terminal / PowerShell)
Mở terminal tại thư mục gốc của dự án (`Tetris_SS004_UIT`):

- **Trường hợp chạy file chính / đã gộp code vào `src/main.cpp`:**
  ```powershell
  g++ -std=c++17 -Wall -Wextra src/main.cpp -o tetris.exe
  .\tetris.exe

## 5. Hướng dẫn điều khiển & Luật chơi cơ bản

### Bảng phím điều khiển
| Phím | Chức năng |
| :---: | :--- |
| `A` / `D` | Di chuyển khối sang trái / sang phải |
| `W` | Xoay khối $90^\circ$ |
| `X` | Thả khối rơi nhanh hơn (Soft Drop) |
| `Space` | Thả khối rơi nhanh xuống đáy |
| `P` | Tạm dừng / Tiếp tục trò chơi (chế độ thường) |
| `Q` | Thoát / Đầu hàng / Quay về menu |

### Luật chơi & Tính điểm
- Xếp các khối rơi xuống để lấp đầy hàng ngang; các hàng đầy sẽ được xóa và quy đổi thành điểm (kèm thưởng combo/nhiều hàng).
- Cấp độ tăng dần theo tiến độ xóa hàng, làm tăng tốc độ rơi của khối; người chơi có thể chọn độ khó (**Dễ / Thường / Khó**) và chế độ (**Chơi đơn / Hai người 5 phút**).

---

## 6. Chỉ số dự án
- **Mức độ tham gia:** 100% thành viên nhóm đóng góp code.
- **Quy mô phát triển:** > 50 Commits, > 6 Branches và xử lý > 3 Merge Conflicts.
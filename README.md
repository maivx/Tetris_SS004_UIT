# Tetris — C++ Console Game

## 1. Thông tin môn học & Nhóm thực hiện
- **Đồ án:** Trò chơi Tetris trên Windows Console (C++)
- **Môn học:** Kỹ năng nghề nghiệp (SS004) — Học kỳ 1, Năm học 2026–2027
- **Trường:** Đại học Công nghệ Thông tin — ĐHQG-HCM (UIT)
- **Giảng viên hướng dẫn:** Nguyễn Văn Toàn

| STT | Họ và tên | Vai trò |
| :---: | :--- | :--- |
| 1 | Võ Xuân Mai | Nhóm trưởng |
| 2 | Lê Thị Mỹ Duyên | Thành viên |
| 3 | Lưu Minh Hiếu | Thành viên |
| 4 | Nguyễn Văn Nhân | Thành viên |
| 5 | Trần Khôi Nguyên | Thành viên |

---

## 2. Giới thiệu tổng quan
Ra mắt năm 1984 bởi Alexey Pajitnov, **Tetris** là trò chơi giải đố kinh điển có tên ghép từ *Tetromino* (khối 4 ô vuông) và *Tennis*. Người chơi xoay và xếp 7 loại khối (`I, J, L, O, S, T, Z`) lấp đầy hàng ngang với nhịp độ tăng dần, giúp rèn luyện tư duy không gian, phản xạ và sự tập trung.

---

## 3. Cấu trúc thư mục
```text
Tetris_SS004_UIT/
├── assets/                         # Tài nguyên âm thanh / nhạc nền
├── docs/                           # Tài liệu báo cáo, slide, tài liệu tham khảo
├── src/
│   ├── main.cpp                    # Vòng lặp game, logic Tetris & giao diện console
│   ├── SoundManager.h              # Khai báo lớp quản lý âm thanh / nhạc nền
│   └── SoundManager.cpp            # Cài đặt phát âm thanh (Windows winmm)
├── code_giang_vien_cung_cap.cpp    # Mã nguồn khung ban đầu
└── README.md                       # Tài liệu giới thiệu dự án
```
---

## 4. Hướng dẫn biên dịch, chạy & điều khiển

### Biên dịch 
Trong Terminal, đứng ở thư mục gốc của repo (thư mục chứa src và assets):

```bash
g++ -std=c++17 src/main.cpp src/SoundManager.cpp -o main.exe -lwinmm
```
- Không có dòng nào hiện ra nghĩa là thành công, sẽ có file main.exe ở thư mục gốc.
- Nếu có lỗi:
```
 filesystem: No such file or directory hoặc undefined reference liên quan std::filesystem: GCC cũ, thử thêm -lstdc++fs vào cuối lệnh.
 undefined reference to PlaySoundA: thiếu -lwinmm.
 cannot open output file main.exe: Permission denied: game đang chạy, hãy đóng cửa sổ game rồi biên dịch lại.
```
### Chạy
- Nên chạy trong cửa sổ cmd riêng, không chạy trong terminal của VS Code. Terminal của VS Code vẽ chậm hơn nên dễ bị khựng
- Có thể tuỳ chọn: Tạo nút biên dịch và chạy nhanh:
 Tạo file .vscode/tasks.json (trong thư mục gốc repo) với nội dung:
```
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "Build Tetris",
      "type": "shell",
      "command": "g++",
      "args": ["-std=c++17", "src/main.cpp", "src/SoundManager.cpp", "-o", "main.exe", "-lwinmm"],
      "options": { "cwd": "${workspaceFolder}" },
      "group": { "kind": "build", "isDefault": true },
      "problemMatcher": ["$gcc"]
    },
    {
      "label": "Run Tetris",
      "type": "process",
      "command": "cmd.exe",
      "args": ["/c", "start", "Tetris Game", "/D", "${workspaceFolder}", "cmd", "/k", "main.exe"],
      "problemMatcher": []
    }
  ]
}
```
- Ctrl+Shift+B biên dịch.
- Ctrl+Shift+P → Tasks: Run Task → Run Tetris mở game trong cửa sổ cmd riêng, đúng thư mục.
### Bảng phím điều khiển
| Chức năng | Classic | 2 người (P1) | 2 người (P2) |
| :--- | :---: | :---: | :---: |
| Di chuyển trái / phải | `A` / `D` | `A` / `D` | `←` / `→` |
| Xoay khối | `W` | `W` | `↑` |
| Thả chậm (*Soft Drop*) | `X` | `X` | `↓` |
| Thả nhanh (*Hard Drop*) | `Space` | `Space` | `Enter` |
| Tạm dừng | `P` | Không có | Không có |
| Về menu / Đầu hàng | `Q` | `Q` (đầu hàng) | `/` (đầu hàng) |

* **Màn hình kết quả (áp dụng cả Classic và 2 người):** Hiển thị điểm, số hàng, lý do kết thúc; nhấn `R` để chơi lại hoặc `M` để về menu.

### Luật chơi & Cách tính điểm
- **Chế độ chơi đơn (Classic):** Xếp các khối (`I`, `O`, `T`, `S`, `Z`, `J`, `L`) lấp đầy hàng ngang; xóa 1 / 2 / 3 / 4 hàng ("Tetris") nhận lần lượt `100` / `300` / `500` / `800` điểm (nhân theo **Level**, tăng sau mỗi 10 hàng xóa) kèm thưởng combo; hỗ trợ tạm dừng (`P`) và lưu điểm cao/bảng xếp hạng tuần.
- **Chế độ hai người:** Hai bảng chơi cạnh nhau, cùng một dãy khối theo cùng thứ tự nhưng mỗi người có tốc độ và điểm riêng; hiện điểm hai bên và đồng hồ đếm ngược ở giữa (tối đa **5 phút**). Không có tạm dừng; ai đầy bảng hoặc đầu hàng trước thì thua, hết giờ mà cả hai còn sống thì ai nhiều điểm hơn thắng, bằng điểm thì hòa.

---

## 5. Hướng dẫn truy cập nhanh
- **Repository GitHub:** `https://github.com/maivx/Tetris_SS004_UIT`
- **Nhánh phát triển chính:** `dev` (lấy code mới nhất bằng `git checkout dev` và `git pull origin dev`)
- **Nhánh hoàn thiện cuối cùng:** `main`

---

## 6. Chỉ số dự án
- **Đóng góp:** 100% thành viên tham gia.
- **Quy mô:** > 50 Commits, > 6 Branches và xử lý > 3 Merge Conflicts.

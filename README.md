# Ứng Dụng Quản Lý Danh Sách Phát Nhạc (C++ & Raylib 5.5)

Đồ án cuối kỳ môn **Cấu trúc dữ liệu & Giải thuật**: xây dựng trình phát nhạc có giao diện đồ họa Material Design 3 (Sáng/Tối), phát được âm thanh thật (`.wav` / `.mp3`) và cài đặt cấu trúc **Danh sách liên kết đôi vòng (Circular Doubly Linked List)** bằng con trỏ thuần C++.

---

## 1. Cấu trúc thư mục dự án

```text
Playlist_CPP/
├── CMakeLists.txt           # Tự động tải & biên dịch Raylib 5.5 bằng FetchContent
├── build_and_run.bat        # Script 1-click biên dịch, chạy test và mở ứng dụng trên Windows
├── README.md                # Tài liệu hướng dẫn & ôn tập bảo vệ đồ án
├── assets/
│   ├── fonts/               # Font Google Roboto hỗ trợ tiếng Việt (Roboto-Regular.ttf, Roboto-Medium.ttf, Roboto-Bold.ttf)
│   └── music/               # Chứa 3 file nhạc .wav mẫu tự động tạo khi chạy lần đầu
├── src/
│   ├── SongNode.h           # Định nghĩa cấu trúc Node (title, filePath, next, prev)
│   ├── Playlist.h           # Khai báo lớp Playlist quản lý vòng tròn con trỏ thuần
│   ├── Playlist.cpp         # Cài đặt toàn bộ thuật toán & xử lý mọi trường hợp biên
│   └── main.cpp             # Giao diện Raylib Material Design 3, Audio Engine và tạo nhạc mẫu
└── tests/
    └── test_playlist.cpp    # Bộ Unit Test kiểm tra tính toàn vẹn của danh sách liên kết đôi vòng
```

---

## 2. Yêu cầu môi trường & Cách biên dịch trên Windows

### Trên máy hiện tại của bạn
Qua kiểm tra tự động, máy của bạn **đã có sẵn**:
- **Visual Studio Build Tools 2022** (trình biên dịch C++ MSVC + Windows SDK).
- **CMake 3.31.6** đi kèm trong thư mục Visual Studio Build Tools.
- **Git** để hỗ trợ công cụ build.

> **Lưu ý:** CMake chưa được đưa vào biến môi trường `PATH` toàn hệ thống, vì vậy bạn chỉ cần chạy file `build_and_run.bat` (script sẽ tự tìm đúng `cmake.exe` trong Visual Studio 2022) hoặc dùng đường dẫn đầy đủ bên dưới.

### Cách 1: Chạy nhanh bằng 1 click / 1 lệnh (Khuyên dùng)
Mở PowerShell hoặc Command Prompt tại thư mục dự án và chạy:
```bat
.\build_and_run.bat
```
*(Lần đầu chạy, CMake sẽ tự động tải mã nguồn Raylib 5.5 từ GitHub và biên dịch. Các lần sau sẽ rất nhanh.)*

### Cách 2: Chạy thủ công từng bước bằng CMake
```powershell
# 1. Cấu hình dự án (tự tải Raylib 5.5)
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -B build -G "Visual Studio 17 2022" -A x64

# 2. Biên dịch ở chế độ Release
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build build --config Release

# 3. Chạy kiểm thử cấu trúc dữ liệu
.\build\Release\PlaylistTests.exe

# 4. Mở ứng dụng GUI
.\build\Release\PlaylistApp.exe
```

### Nếu bạn mang mã nguồn sang một máy Windows mới hoàn toàn
Nếu máy khác chưa có compiler hoặc CMake, mở PowerShell và cài nhanh bằng `winget`:
```powershell
winget install Kitware.CMake
winget install Microsoft.VisualStudio.2022.BuildTools --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```
*(Hoặc nếu muốn dùng MinGW-w64 `g++`: `winget install BrechtSanders.WinLibs.POSIX.UCRT`, sau đó cấu hình với `-G "MinGW Makefiles"`.)*

---

## 3. Hướng dẫn sử dụng ứng dụng

1. **Nghe thử ngay lập tức:** Khi mở app lần đầu, chương trình tự động tạo 3 giai điệu `.wav` trong `assets/music/` và nạp sẵn vào Playlist. Bạn chỉ cần bấm **Phát nhạc** (hoặc phím `Space`).
2. **Thêm nhạc từ máy tính (2 cách cực nhanh):**
   - **Cách 1 (Nút Thêm nhạc):** Bấm nút **Thêm nhạc** ngay trong khung *Danh sách phát* để chọn **Thêm bài hát** (mở cửa sổ chọn 1 hoặc nhiều file `.mp3` / `.wav`) hoặc **Thêm thư mục** (tự động nạp toàn bộ nhạc trong thư mục).
   - **Cách 2 (Kéo thả):** Kéo trực tiếp 1 hoặc nhiều file `.mp3` / `.wav` (hoặc cả thư mục nhạc) từ Windows Explorer thả vào cửa sổ ứng dụng.
3. **Điều khiển:**
   - Click trực tiếp bài hát ở cột bên trái để nhảy tới bài đó.
   - Kéo/click lên thanh tiến trình để tua nhạc, kéo thanh âm lượng để chỉnh to/nhỏ.
   - Bật/tắt chế độ **Ngẫu nhiên** (Shuffle — chuyển bài ngẫu nhiên theo chiều ngắn nhất), bật/tắt **Lặp tất cả**, hoặc bấm icon thùng rác trên từng dòng / phím `Delete` để xóa bài.

---

## 4. Tài liệu ôn tập bảo vệ đồ án (Cấu trúc dữ liệu & Giải thuật)

### 4.1. Sơ đồ Danh sách liên kết đôi vòng (Circular Doubly Linked List)
Mỗi bài hát là một `SongNode` cấp phát động trên Heap (`new SongNode(...)`) gồm 2 con trỏ:
- `next`: trỏ tới bài kế tiếp.
- `prev`: trỏ tới bài liền trước.

```text
          +---------------------------------------------------------+
          |                                                         v
    [ Bài 3 (tail) ] <---> [ Bài 1 (head) ] <---> [ Bài 2 ] <---> [ Bài 3 ]
          ^                                                         |
          +---------------------------------------------------------+
```
- **Đặc điểm nhận dạng vòng khép kín:**
  - `head->prev` luôn chính là bài cuối cùng (`tail`).
  - `tail->next` luôn chính là bài đầu tiên (`head`).
  - Khi danh sách chỉ có **1 bài**: `node->next == node` và `node->prev == node`.

### 4.2. Độ phức tạp thuật toán (Big-O)

| Thao tác | Độ phức tạp | Giải thích |
|---|---|---|
| `addSong` (Thêm cuối vòng) | **O(1)** | Không cần duyệt từ đầu đến cuối vì bài cuối là `tail = head->prev`. |
| `nextSong` / `prevSong` | **O(1)** | Chỉ dời con trỏ `current = current->next` hoặc `current->prev`. |
| `deleteSong(node)` (tháo nối) | **O(1)** (nếu bỏ qua bước kiểm tra `contains`) | Đã có sẵn con trỏ tới `prev` và `next` nên nối cầu trực tiếp. *(Trong code có thêm `contains` để chống truyền nhầm con trỏ lạ nên tổng là O(n)).* |
| `playRandom` | **O(n)** (tối đa `n/2` bước) | Sinh số bước `steps` trong `[1, size-1]`. Nếu `steps <= size/2` đi xuôi `next`, ngược lại đi lùi `prev` `size - steps` bước. |
| `~Playlist` / `clear` | **O(n)** | Cắt đứt vòng (`tail->next = nullptr`) rồi duyệt từng node để `delete`. |

### 4.3. Những câu hỏi giảng viên hay hỏi khi vấn đáp

1. **Tại sao trong `addSong` phải nối `newNode->next` và `newNode->prev` trước khi sửa `head->prev`?**
   - Vì nếu gán `head->prev = newNode` trước khi lưu `tail = head->prev`, ta sẽ mất địa chỉ của `tail` cũ và làm đứt danh sách. Gắn dây của `newNode` trước rồi mới cập nhật `tail->next` và `head->prev` đảm bảo không bao giờ mất dấu node nào.

2. **Tại sao xóa bài đang phát (`current`) lại dễ gây crash nếu viết ẩu?**
   - Có 2 lỗi hay gặp:
     1. *Dangling pointer (con trỏ treo):* Nếu `delete current` rồi mới viết `current = current->next` thì lúc đó vùng nhớ `current` đã bị thu hồi, đọc `->next` là lỗi Undefined Behavior. Phải lưu `nextNode = target->next` và chuyển `current = nextNode` **trước** khi `delete target`.
     2. *Lỗi Audio Stream:* Nếu xóa node trong khi Raylib vẫn đang stream nhạc từ đường dẫn của node đó, ta phải dùng callback `onBeforeDeleteCurrent` để `StopMusicStream` + `UnloadMusicStream` **trước** khi giải phóng node.

3. **Tại sao phải xóa vòng (`tail->next = nullptr`) trong hàm hủy `~Playlist()`?**
   - Nếu cứ viết `while (iter != nullptr) { ... delete iter; }` trên một vòng tròn khép kín mà không cắt đứt liên kết cuối, `iter` sẽ chạy hết vòng quay lại `head` (lúc này đã bị `delete`!) dẫn đến vòng lặp vô tận hoặc crash.

4. **Tại sao phải cấm copy constructor & toán tử `=` (`= delete`) trong `Playlist`?**
   - Theo *Rule of Three*, một lớp giữ con trỏ thô (`head`, `current`) nếu bị sao chép nông (shallow copy) sẽ khiến 2 đối tượng `Playlist` cùng trỏ vào chung một vùng nhớ. Khi hàm kết thúc, cả 2 cùng gọi `~Playlist()` -> xóa trùng một địa chỉ RAM (lỗi **Double Free**).

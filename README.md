# Playlist Studio — Ứng Dụng Quản Lý Danh Sách Phát Nhạc (C++17 & Raylib 5.5)

Đồ án cuối kỳ môn **Cấu trúc dữ liệu & Giải thuật**: xây dựng trình phát nhạc desktop hoàn chỉnh có giao diện **Material Design 3** (Sáng/Tối), thanh tiêu đề không viền Windows 11 DWM, bộ đọc metadata & ảnh bìa nhúng *zero-dependency*, sóng nhạc **FFT thời gian thực**, phát âm thanh thật (`.wav` / `.mp3`) và cài đặt cấu trúc **Danh sách liên kết đôi vòng (Circular Doubly Linked List)** bằng con trỏ thuần C++.

---

## 1. Cấu trúc thư mục dự án

```text
Playlist_CPP/
├── CMakeLists.txt           # Tự động tải & biên dịch tĩnh Raylib 5.5 (bật JPEG cover), đồng bộ assets
├── CMakePresets.json        # Cấu hình sẵn preset vs2022-x64 và ninja-debug (compile_commands.json)
├── build_and_run.bat        # Script 1-click biên dịch Release, chạy Unit Test và mở ứng dụng
├── package_exe.bat          # Script 1-click đóng gói thành 1 file dist/PlaylistStudio.exe duy nhất (nhúng font + 6 MP3)
├── README.md                # Tài liệu hướng dẫn sử dụng, build & ôn tập bảo vệ đồ án
├── SLIDE_AI_GUIDE.md        # Tài liệu đặc tả & Master Prompt cho AI tạo slide thuyết trình (14 slide)
├── assets/
│   ├── fonts/               # Font Google Roboto hỗ trợ tiếng Việt (Regular, Medium, Bold)
│   └── music/               # Nhạc mẫu (.mp3 có sẵn hoặc tự tạo 3 bài .wav PCM nếu thư mục trống)
├── src/
│   ├── SongNode.h           # Định nghĩa Node bài hát (title, filePath, metadata, bitrate, next, prev)
│   ├── Playlist.h           # Khai báo lớp Playlist quản lý vòng đôi, MoveResult & upcoming
│   ├── Playlist.cpp         # Cài đặt thuật toán danh sách liên kết đôi vòng con trỏ thuần
│   ├── AudioMetadata.h      # Khai báo bộ đọc metadata & tách ảnh bìa nhúng
│   ├── AudioMetadata.cpp    # Tự phân tích nhị phân ID3v1/v2.2/v2.3/v2.4, MPEG header, WAV RIFF, APIC/PIC
│   ├── FileDialog.h         # Khai báo hộp thoại chọn nhiều file & thư mục (tách khỏi raylib.h)
│   ├── FileDialog.cpp       # Triển khai Win32 GetOpenFileNameW & COM IFileOpenDialog (UTF-16 -> UTF-8)
│   ├── WindowChrome.h       # Khai báo thanh tiêu đề tùy biến Win32 DWM
│   ├── WindowChrome.cpp     # Custom frameless title bar (WM_NCCALCSIZE, WM_NCHITTEST, bo góc Win 11, Aero Snap)
│   ├── EmbeddedAssets.h     # Khai báo truy xuất font & nhạc nhúng cho bản standalone
│   ├── EmbeddedAssets.cpp   # Đọc Win32 RCDATA và giải nén 6 bài .mp3 vào %LOCALAPPDATA%\PlaylistStudio\music
│   └── main.cpp             # GUI Material Design 3, Audio Engine, Real-time FFT Visualizer, phím tắt & kéo thả
└── tests/
    └── test_playlist.cpp    # Bộ Unit Test độc lập (8 nhóm kiểm thử, 6.115 phép kiểm tra CHECK)
```

---

## 2. Tính năng nổi bật

- **Cấu trúc dữ liệu con trỏ thuần (`SongNode` & `Playlist`):** Không sử dụng `std::vector` hay `std::list` cho danh sách phát; hỗ trợ vòng tròn 2 chiều (`head`, `current`, `upcoming`), chế độ **Shuffle** thông minh chọn đường đi ngắn nhất ($\le n/2$ bước) và **Repeat All**, bảo vệ xóa node đang phát qua callback `onBeforeDeleteCurrent`.
- **Bộ đọc Metadata & Ảnh bìa Zero-Dependency (`AudioMetadata`):** Tự phân tích nhị phân ID3v1, ID3v2.2/v2.3/v2.4 (ISO-8859-1, UTF-16 BOM/BE, UTF-8), WAV `fmt `/`LIST-INFO`, thông số bitrate / sample rate / số kênh, tách ảnh bìa JPEG/PNG nhúng và bo góc mượt `512×512` bằng alpha mask.
- **Sóng nhạc FFT thời gian thực (Real-time Spectrum Visualizer):** Lấy mẫu PCM stereo trực tiếp từ luồng trộn của Raylib 5.5 qua `AttachAudioMixedProcessor`, áp dụng cửa sổ **Hann** và biến đổi **Cooley–Tukey Radix-2 FFT 1024 mẫu**, ánh xạ logarit 36 dải tần (Bass – Mid – Treble) với phản ứng *attack/decay* mượt mà.
- **Giao diện Material Design 3 & Tích hợp Windows 11:**
  - Chuyển đổi tức thì chế độ **Tối / Sáng** (`T`), hỗ trợ **HiDPI** (`1x–3x`), toàn bộ icon vẽ bằng vector Raylib, FAB Play/Pause biến hình tròn $\leftrightarrow$ squircle.
  - Khu vực thông tin bài hát dạng **Music Player Hero**: chip thể loại, tiêu đề cỡ lớn, nghệ sĩ màu nhấn Mint, album kèm icon đĩa mini, thanh thông số Hi-Fi 2 tông màu.
  - **Toast thông báo nổi** ở giữa cạnh trên kèm icon ngữ cảnh và thanh đếm ngược.
  - **Xác nhận xóa inline** trực tiếp trên dòng bài hát (`[Xóa?]` + `(×)` và xác nhận 2 bước bằng phím `Delete`/`Enter`).
  - Thanh tiêu đề không viền Win32 DWM giữ nguyên kéo giãn 4 cạnh/góc, nhấp đúp phóng to và Aero Snap.

---

## 3. Yêu cầu môi trường & Cách biên dịch trên Windows

### Trên máy phát triển
- **Visual Studio Build Tools 2022** (trình biên dịch C++17 MSVC + Windows SDK).
- **CMake 3.20+** (đi kèm Visual Studio Build Tools hoặc cài riêng) & **Git**.

### Cách 1: Chạy nhanh bằng 1 click / 1 lệnh (Khuyên dùng)
Mở PowerShell hoặc Command Prompt tại thư mục dự án và chạy:
```bat
.\build_and_run.bat
```
*(Lần đầu chạy, CMake sẽ tự động tải mã nguồn Raylib 5.5 từ GitHub và biên dịch tĩnh. Các lần sau sẽ rất nhanh.)*

### Cách 2: Chạy thủ công từng bước bằng CMake
```powershell
# 1. Cấu hình dự án (tự tải Raylib 5.5)
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -B build -G "Visual Studio 17 2022" -A x64

# 2. Biên dịch ở chế độ Release
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build build --config Release

# 3. Chạy kiểm thử cấu trúc dữ liệu & bộ đọc metadata
.\build\Release\PlaylistTests.exe

# 4. Mở ứng dụng GUI
.\build\Release\PlaylistApp.exe
```

### Cách 3: Đóng gói thành 1 file `.exe` duy nhất (Standalone — không cần thư mục `assets/`)
Chạy script đóng gói 1-click:
```bat
.\package_exe.bat
```
Script sẽ bật `-DPLAYLIST_STANDALONE_EXE=ON`, nhúng toàn bộ 3 font Roboto + 6 bài `.mp3` vào Win32 `RCDATA`, liên kết tĩnh MSVC Runtime (`/MT`), ẩn cửa sổ console và xuất ra **1 file duy nhất**: `dist\PlaylistStudio.exe`. File này có thể copy sang máy Windows 10/11 (64-bit) khác chạy trực tiếp mà không cần cài thêm thư viện nào.

### Nếu mang mã nguồn sang một máy Windows mới hoàn toàn
Nếu máy khác chưa có compiler hoặc CMake, mở PowerShell và cài nhanh bằng `winget`:
```powershell
winget install Kitware.CMake
winget install Microsoft.VisualStudio.2022.BuildTools --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```
*(Hoặc dùng MinGW-w64 `g++`: `winget install BrechtSanders.WinLibs.POSIX.UCRT`, sau đó cấu hình với `-G "MinGW Makefiles"`.)*

---

## 4. Hướng dẫn sử dụng ứng dụng

1. **Nghe thử ngay lập tức:** Khi mở app, chương trình tự nạp các file trong `assets/music/` (nếu thư mục trống sẽ tự tổng hợp 3 giai điệu `.wav` PCM 44.1 kHz). Bấm nút **Phát** hoặc nhấn `Space`.
2. **Thêm nhạc từ máy tính (2 cách):**
   - **Nút Thêm nhạc / Nhạc mẫu:** Bấm **Thêm nhạc** để chọn **Thêm bài hát** (chọn 1 hoặc nhiều file `.mp3` / `.wav`) hoặc **Thêm thư mục** (nạp toàn bộ nhạc trong thư mục), hoặc bấm **+ Nhạc mẫu**.
   - **Kéo thả:** Kéo trực tiếp file `.mp3` / `.wav` hoặc cả thư mục nhạc từ Windows Explorer thả vào cửa sổ ứng dụng.
3. **Xóa bài hát an toàn:**
   - Bấm icon thùng rác trên dòng bài hát để hiện nút **`[Xóa?]`** và **`(×)` Hủy** ngay kế bên; bấm **`[Xóa?]`** để xóa hoặc **`(×)`** / click ra ngoài để hủy.
   - Hoặc nhấn `Delete` lần 1 để bật xác nhận trên bài đang chọn, nhấn `Delete` lần 2 (hoặc `Enter`) để xóa, nhấn `Esc` để hủy.
4. **Phím tắt điều khiển (nhấn `F1` hoặc `?` trong app để xem bảng phím tắt):**
   - `Space`: Phát / Tạm dừng | `N` / `P`: Bài tiếp theo / Bài trước đó
   - `Left` / `Right`: Tua ±5 giây | `Up` / `Down`: Âm lượng ±5% | `M`: Tắt / Bật tiếng
   - `R`: Bật/tắt Ngẫu nhiên (Shuffle) | `L`: Bật/tắt Lặp tất cả | `T`: Đổi giao diện Sáng/Tối | `Delete`: Xóa bài đang chọn

---

## 5. Tài liệu ôn tập bảo vệ đồ án (Cấu trúc dữ liệu & Giải thuật)

### 5.1. Sơ đồ Danh sách liên kết đôi vòng (Circular Doubly Linked List)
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
  - Con trỏ `upcoming` chốt trước bài sẽ phát tiếp theo (đặc biệt quan trọng khi bật **Shuffle** để giao diện hiển thị chính xác thẻ `"Tiếp theo"`).

### 5.2. Độ phức tạp thuật toán (Big-O)

| Thao tác | Độ phức tạp | Giải thích |
|---|---|---|
| `addSong` (Thêm cuối vòng) | **O(1)** | Không cần duyệt từ đầu đến cuối vì bài cuối là `tail = head->prev`. |
| `nextSong` / `prevSong` (tuần tự) | **O(1)** | Chỉ dời con trỏ `current = current->next` hoặc `current->prev`. |
| `deleteSong(node)` | **O(1)** tháo nối / **O(n)** tổng | Tháo nối trực tiếp 2 đầu mất O(1); cộng O(n) do kiểm tra an toàn `contains(target)` chống con trỏ ngoại lai. |
| `getNodeAt(index)` | **O(n)** (tối đa `n/2` bước) | Chọn đi xuôi từ `head` hoặc đi lùi qua `prev` tùy nửa gần hơn. |
| `playRandom` / Shuffle | **O(n)** (tối đa `n/2` bước) | Sinh số bước `steps` trong `[1, size-1]`. Nếu `steps <= size/2` đi xuôi `next`, ngược lại đi lùi `prev` `size - steps` bước. |
| `~Playlist` / `clear` | **O(n)** | Cắt đứt vòng (`tail->next = nullptr`) rồi duyệt từng node để `delete`. |

### 5.3. Những câu hỏi giảng viên hay hỏi khi vấn đáp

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

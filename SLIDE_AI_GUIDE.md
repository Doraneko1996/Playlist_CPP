# Hướng Dẫn AI Tạo Slide Thuyết Trình Đồ Án: Playlist Studio (`Playlist_CPP`)

Tài liệu này là **bản đặc tả kỹ thuật và dàn ý chuẩn (Single Source of Truth)** dùng để cung cấp cho các công cụ AI tạo slide thuyết trình (Gamma, Canva Magic Design, PowerPoint Copilot, ChatGPT / Claude / Gemini xuất PPTX hoặc HTML, Slidev, Marp) nhằm tạo bộ slide bảo vệ đồ án môn **Cấu trúc dữ liệu & Giải thuật** chính xác 100% theo mã nguồn thực tế của dự án **Playlist Studio**.

---

## 1. Hướng dẫn sử dụng nhanh & Master Prompt

### Cách dùng với các công cụ AI
1. **ChatGPT / Claude / Gemini (tạo file `.pptx`, HTML, Slidev hoặc Marp):** Đính kèm hoặc dán toàn bộ nội dung file `SLIDE_AI_GUIDE.md` kèm **Master Prompt** bên dưới.
2. **Gamma / Canva AI / PowerPoint Copilot:** Copy **Master Prompt**, **Mục 2 (Design System)** và **Mục 4 (Dàn ý 14 slide)** dán vào ô nhập dàn ý/prompt của công cụ.
3. **Sau khi AI tạo xong slide:** Thay thế các chỗ trống `[Tên nhóm / Sinh viên]`, `[MSSV]`, `[Giảng viên hướng dẫn]`, `[Ngày thuyết trình]` và chèn ảnh chụp màn hình thật theo hướng dẫn ở **Mục 6**.

### Master Prompt (Copy-Paste nguyên khối cho AI)

```text
Hãy đóng vai chuyên gia thiết kế bài thuyết trình kỹ thuật cho đồ án đại học môn Cấu trúc dữ liệu & Giải thuật.
Dựa CHÍNH XÁC vào tài liệu đặc tả dưới đây, hãy tạo bộ slide thuyết trình tỷ lệ 16:9 gồm 14 slide chính (thời lượng trình bày 10–15 phút) và phần phụ lục Q&A (nếu hỗ trợ slide dự phòng).

YÊU CẦU BẮT BUỘC:
1. KHÔNG BỊA ĐẶT (Zero Hallucination): Chỉ sử dụng đúng số liệu, tên file, tên lớp/hàm, cấu trúc dữ liệu, độ phức tạp Big-O và tính năng được ghi trong tài liệu này. Không tự thêm tính năng như FLAC/OGG, cơ sở dữ liệu SQL, thư viện ngoài (TagLib/FFTW), hoặc STL vector/list cho playlist.
2. THIẾT KẾ MATERIAL DESIGN 3 DARK MODE (mặc định):
   - Nền chính: #111412 | Thẻ (Card/Surface Container): #1D201E / #272B29
   - Màu nhấn (Accent Mint-Emerald): #86D6B6 | Container nhấn: #164F3F
   - Chữ chính: #E1E3E0 | Chữ phụ: #BFC9C3 | Viền mảnh: #3F4944
   - Font chữ: Roboto (tiêu đề Bold, nội dung Regular/Medium); font code/sơ đồ: JetBrains Mono hoặc Consolas.
   - Bo góc mềm (16px–28px), thẻ badge dạng pill, bố cục thoáng, dễ đọc trên máy chiếu (cỡ chữ nội dung >= 18pt).
3. MẬT ĐỘ THÔNG TIN:
   - Mỗi slide tối đa 4–6 ý súc tích (không viết đoạn văn dài).
   - Ưu tiên sơ đồ con trỏ, bảng so sánh Big-O, biểu đồ luồng dữ liệu, trích đoạn code C++ ngắn (<= 10–12 dòng) và khung placeholder [Chèn ảnh chụp màn hình: ...].
4. ĐẦY ĐỦ THÔNG TIN ĐẦU RA CHO TỪNG SLIDE:
   - Tiêu đề + phụ đề ngắn
   - Bố cục trực quan (Layout / Visual)
   - Nội dung hiển thị trên slide
   - Ghi chú thuyết trình (Speaker Notes) ngắn gọn bằng tiếng Việt tự nhiên để sinh viên đọc theo khi bảo vệ.
5. GIỮ NGUYÊN PLACEHOLDER: [Tên nhóm / Sinh viên], [MSSV], [Lớp / Học phần], [Giảng viên hướng dẫn], [Ngày thuyết trình].
```

---

## 2. Quy định Thiết kế & Nhận diện Hình ảnh (Design System)

Toàn bộ bảng màu và phong cách thị giác được trích trực tiếp từ `kM3Dark` và `kM3Light` trong `src/main.cpp` để bộ slide đồng bộ tuyệt đối với giao diện thật của ứng dụng **Playlist Studio**.

### Bảng màu khuyên dùng: Material Design 3 — Dark Mode (`kM3Dark`)
| Vai trò trên Slide | Token trong Code | Mã Hex | Ghi chú sử dụng |
|---|---|---|---|
| Nền slide chính | `surface` | `#111412` | Nền tối sâu dịu mắt, làm nổi bật card và sơ đồ |
| Khung phụ / Panel | `surfaceLow` | `#191C1A` | Vùng nền cột phụ hoặc khung chứa danh sách |
| Thẻ nội dung (Card) | `surfaceContainer` | `#1D201E` | Thẻ thông tin bo góc lớn (`24px`–`28px`) |
| Thẻ nổi / Pill / Code box | `surfaceHigh` | `#272B29` | Khung code, badge thông số, pill phím tắt |
| Màu nhấn chính (Accent) | `primary` | `#86D6B6` | Tiêu đề điểm nhấn, mũi tên con trỏ, nút FAB, độ phức tạp O(1) |
| Chữ trên nền Accent | `onPrimary` | `#003828` | Dùng cho chữ/icon đặt trên pill hoặc nút màu `#86D6B6` |
| Nhấn phụ / Highlight | `primaryContainer` | `#164F3F` | Nền thẻ đang chọn, node `current` trong sơ đồ |
| Chữ trên Primary Container | `onPrimaryContainer` | `#A6F2D2` | Chữ sáng nổi bật trên nền `#164F3F` |
| Nhãn phụ / Tag | `secondaryContainer` | `#344B43` | Tag phụ (`Tiếp theo`, đếm bài), chữ dùng `#D0E8DE` |
| Chữ chính | `onSurface` | `#E1E3E0` | Tiêu đề lớn và nội dung chính |
| Chữ phụ / Chú thích | `onSurfaceVariant` | `#BFC9C3` | Subtitle, ghi chú sơ đồ, nhãn cột |
| Đường kẻ / Viền mảnh | `outlineVariant` | `#3F4944` | Đường phân cách, viền card/bảng |
| Cảnh báo / Lỗi / Biên | `error` / `errorContainer` | `#FFB4AB` / `#93000A` | Đánh dấu trường hợp biên nguy hiểm (Dangling Pointer, Double Free) |

### Bảng màu dự phòng: Material Design 3 — Light Mode (`kM3Light`)
*(Chỉ dùng nếu phòng chiếu quá sáng hoặc giảng viên yêu cầu nền sáng)*
- **Nền slide:** `#F5FBF7` (`surface`) | **Thẻ:** `#E9EFEB` (`surfaceContainer`) | **Thẻ nổi:** `#E3EAE6` (`surfaceHigh`)
- **Màu nhấn chính:** `#196B54` (`primary`) | **Primary Container:** `#A6F2D2` (`onPrimaryContainer`: `#002117`)
- **Chữ chính:** `#171D1A` (`onSurface`) | **Chữ phụ:** `#3F4944` (`onSurfaceVariant`) | **Viền:** `#BFC9C3` (`outlineVariant`)

### Typography & Quy chuẩn trình bày
- **Font hiển thị & nội dung:** `Roboto` (Regular, Medium, Bold) — trùng với `assets/fonts/Roboto-{Regular,Medium,Bold}.ttf` trong dự án.
- **Font mã nguồn & sơ đồ node:** `JetBrains Mono`, `Cascadia Code` hoặc `Consolas`.
- **Tỷ lệ khung hình:** `16:9` Widescreen (`1920x1080`).
- **Quy tắc hình khối:** Bo góc lớn phong cách Material Design 3 (`20px–28px` cho card, `50%` dạng pill cho tag/badge, hình tròn/squircle cho nút điều khiển).

---

## 3. Hồ sơ Kỹ thuật Chính xác (Single Source of Truth)

### Thông tin chung
- **Tên dự án / Ứng dụng:** Playlist Studio (`PlaylistApp` / `Playlist_CPP`)
- **Môn học:** Cấu trúc dữ liệu & Giải thuật
- **Ngôn ngữ & Chuẩn:** C++17 (`std::filesystem`, `<random>` với `std::mt19937`)
- **Thư viện đồ họa & âm thanh:** Raylib 5.5 (tải tự động và biên dịch tĩnh qua CMake `FetchContent`, bật `SUPPORT_FILEFORMAT_JPG=1` để giải mã ảnh bìa JPEG trong thẻ ID3)
- **Hệ thống Build:** CMake 3.20+ (`CMakeLists.txt`, `CMakePresets.json` với preset `vs2022-x64` và `ninja-debug`), MSVC `/utf-8 /W3`, tự động đồng bộ `assets/` sau khi build, kèm script 1-click `build_and_run.bat`
- **Thư viện hệ thống Windows liên kết:** `winmm`, `comdlg32`, `ole32`, `shell32`, `uuid`, `dwmapi`
- **Định dạng âm thanh hỗ trợ:** `.mp3` và `.wav`

### Quy mô mã nguồn thực tế (~5.489 dòng C++17 trên 11 tệp)
| Tệp nguồn | Số dòng | Vai trò kiến trúc |
|---|---:|---|
| `src/SongNode.h` | 32 | Định nghĩa `struct SongNode` (thông tin bài hát, metadata kỹ thuật, 2 con trỏ `next`, `prev`) |
| `src/Playlist.h` | 77 | Khai báo lớp `Playlist`, `enum class MoveResult`, vô hiệu hóa copy constructor/assignment (`= delete`) |
| `src/Playlist.cpp` | 363 | Cài đặt toàn bộ thuật toán Danh sách liên kết đôi vòng con trỏ thuần |
| `src/AudioMetadata.h` | 28 | Khai báo `struct AudioMetadata`, `readAudioMetadata()`, `extractCoverArt()` |
| `src/AudioMetadata.cpp` | 798 | Bộ phân tích nhị phân tự viết (ID3v1, ID3v2.2/v2.3/v2.4, MPEG header, WAV RIFF `fmt `/`LIST-INFO`, tách ảnh bìa `APIC`/`PIC`) |
| `src/FileDialog.h` | 12 | Giao diện mở hộp thoại chọn file và chọn thư mục độc lập khỏi `raylib.h` |
| `src/FileDialog.cpp` | 156 | Triển khai Win32 `GetOpenFileNameW` (chọn nhiều file) và COM `IFileOpenDialog` (`FOS_PICKFOLDERS`), chuyển UTF-16 sang UTF-8 |
| `src/WindowChrome.h` | 15 | Giao diện tùy biến thanh tiêu đề cửa sổ |
| `src/WindowChrome.cpp` | 242 | Custom frameless title bar Win32 DWM (`WM_NCCALCSIZE`, `WM_NCHITTEST`, `WM_NCACTIVATE`, bo góc Windows 11, Aero Snap) |
| `src/main.cpp` | 3.369 | Giao diện M3 Dark/Light, Audio Engine, **Real-time Radix-2 FFT Visualizer** (`AttachAudioMixedProcessor`), Hero thông tin bài hát, toast giữa cạnh trên, xác nhận xóa inline (`[Xóa?]`/`(×)`), phím tắt & kéo thả |
| `tests/test_playlist.cpp` | 397 | Bộ Unit Test độc lập `PlaylistTests` (8 nhóm kiểm thử, **6.115 phép kiểm tra `CHECK` đạt 100%**) |

### Quy tắc Chống Bịa Đặt (AI MUST NOT Claim)
Khi tạo nội dung slide, AI **tuyệt đối KHÔNG được viết sai các điểm sau**:
1. **KHÔNG** nói dự án dùng `std::vector`, `std::list` hay `std::deque` để lưu danh sách phát — toàn bộ danh sách bài hát dùng **con trỏ thuần `SongNode*`** tự cấp phát/giải phóng (`new` / `delete`). *(Thậm chí hàm quét thư mục `addFolderTracks` trong `main.cpp` cũng nạp thẳng từng file vào `Playlist`, không dùng `std::vector` trung gian).*
2. **KHÔNG** nói dự án dùng thư viện ngoài để đọc tag nhạc (như TagLib, FFmpeg, minimp3) — `AudioMetadata.cpp` là **zero-dependency**, tự đọc byte bằng `std::ifstream`.
3. **KHÔNG** nói sóng nhạc 36 cột dùng thư viện FFT ngoài (như FFTW, KissFFT) hay là hiệu ứng giả lập — sóng nhạc hiện tại là **phân tích phổ FFT thời gian thực tự viết (zero-dependency)** dùng thuật toán **Cooley–Tukey Radix-2 FFT 1024 mẫu** + cửa sổ Hann, lấy mẫu PCM trực tiếp từ luồng trộn của Raylib qua `AttachAudioMixedProcessor`.
4. **KHÔNG** bịa thêm định dạng nhạc như `.flac`, `.ogg`, `.aac`, `.m4a` — ứng dụng chỉ hỗ trợ `.mp3` và `.wav`.
5. **KHÔNG** khẳng định ứng dụng hỗ trợ đa nền tảng hoàn chỉnh cho File Dialog & Custom Window Chrome — hai module `FileDialog.cpp` và `WindowChrome.cpp` tối ưu cho Windows (`_WIN32`), có nhánh `#else` fallback stub trên hệ điều hành khác.

---

## 4. Dàn ý Chi tiết 14 Slide Thuyết Trình

### Slide 1: Trang bìa (Title Slide)
- **Mục tiêu:** Tạo ấn tượng chuyên nghiệp ngay từ đầu, gắn chủ đề học thuật (CTDL&GT) với sản phẩm đồ họa hiện đại.
- **Bố cục:** Nền `#111412` kèm điểm nhấn hình học vòng tròn liên kết mờ phía sau hoặc ảnh chụp nhỏ giao diện app bên phải.
- **Nội dung trên slide:**
  - Tag pill (`#164F3F` / `#A6F2D2`): `ĐỒ ÁN MÔN CẤU TRÚC DỮ LIỆU & GIẢI THUẬT`
  - Tiêu đề lớn: **Playlist Studio**
  - Phụ đề: *Ứng dụng Quản lý & Phát nhạc xây dựng trên Danh sách Liên kết Đôi Vòng (C++17 & Raylib 5.5)*
  - Thông tin nhóm/tác giả (placeholder):
    - Sinh viên thực hiện: `[Tên nhóm / Sinh viên]` — `[MSSV]`
    - Giảng viên hướng dẫn: `[Giảng viên hướng dẫn]`
    - Ngày bảo vệ: `[Ngày thuyết trình]`
- **Speaker Notes:** *"Kính chào thầy/cô và các bạn. Hôm nay nhóm/em xin trình bày đồ án môn Cấu trúc dữ liệu & Giải thuật với đề tài Playlist Studio — ứng dụng quản lý danh sách phát nhạc viết bằng C++17 và thư viện đồ họa Raylib 5.5, cài đặt cốt lõi bằng cấu trúc Danh sách liên kết đôi vòng dùng con trỏ thuần."*

---

### Slide 2: Đặt vấn đề & Mục tiêu Đề tài
- **Mục tiêu:** Giải thích lý do chọn bài toán trình phát nhạc và vì sao **Circular Doubly Linked List** là lựa chọn tự nhiên nhất.
- **Bố cục:** 2 cột đối xứng — Cột trái: *Bài toán thực tế & Hạn chế cách tiếp cận thông thường*; Cột phải: *Mục tiêu đồ án*.
- **Nội dung trên slide:**
  - **Cột trái — Bài toán đặt ra:**
    - Trình phát nhạc cần chuyển bài tiến/lùi tức thì (`Next` / `Prev`), phát lặp vòng (`Tail -> Head`) và chèn/xóa bài đang phát không gián đoạn.
    - Mảng động (`std::vector`) tốn chi phí dịch chuyển $O(n)$ khi xóa ở đầu/giữa; danh sách liên kết đơn không lùi trực tiếp $O(1)$ về bài trước.
  - **Cột phải — Mục tiêu thực hiện:**
    - **Học thuật:** Tự cài đặt **Danh sách liên kết đôi vòng** bằng con trỏ thuần C++ (`new`/`delete`), kiểm soát chặt chẽ con trỏ và trường hợp biên.
    - **Sản phẩm:** Xây dựng trình phát nhạc thực thụ phát `.mp3`/`.wav`, đọc metadata ID3 & ảnh bìa, giao diện Material Design 3 Dark/Light.
    - **Độ tin cậy:** Kèm bộ kiểm thử tự động kiểm chứng toàn vẹn liên kết vòng 2 chiều.
- **Speaker Notes:** *"Xuất phát từ nhu cầu thực tế của một trình phát nhạc — người dùng luôn muốn Next/Prev tức thì, lặp lại vòng tròn từ cuối về đầu và xóa bất kỳ bài nào kể cả bài đang phát — danh sách liên kết đôi vòng cho phép giải quyết các thao tác nối/rời node và di chuyển 2 chiều ở mức O(1). Nhóm/em đặt mục tiêu không chỉ dừng ở console mà xây dựng một ứng dụng desktop hoàn chỉnh bằng Raylib 5.5."*

---

### Slide 3: Tổng quan Sản phẩm & Điểm nhấn Nổi bật
- **Mục tiêu:** Cho giảng viên thấy ngay tầm vóc và độ hoàn thiện của sản phẩm trước khi đi sâu vào kỹ thuật.
- **Bố cục:** Hàng trên gồm 4 thẻ số liệu (KPI Cards), hàng dưới là 2 khung ảnh chụp màn hình Dark Mode & Light Mode cạnh nhau.
- **Nội dung trên slide:**
  - **4 thẻ số liệu nổi bật:**
    1. `0` STL Container cho Playlist — 100% con trỏ thuần `SongNode*`
    2. `11` Tệp / `5.489` dòng C++17 — Tách module rõ ràng
    3. `Zero-Dependency` Audio & Tag — Tự parse ID3v1/v2 + **Real-time FFT 1024 mẫu**
    4. `8` Nhóm Test / `6.115` Kiểm tra — Đạt 100% trên `PlaylistTests`
  - **Khung hình ảnh:**
    - `[Chèn ảnh chụp màn hình: Giao diện chính Dark Mode đang phát file MP3 có ảnh bìa & sóng FFT]`
    - `[Chèn ảnh chụp màn hình: Giao diện Light Mode]`
- **Speaker Notes:** *"Đây là tổng quan ứng dụng Playlist Studio. Toàn bộ 5.489 dòng C++17 được chia module sạch sẽ, không dùng vector hay list để chứa nhạc, tự phân tích nhị phân tag ID3 và ảnh bìa album, tích hợp sóng nhạc FFT thời gian thực theo âm thanh thật, hỗ trợ chuyển đổi Dark/Light Mode theo chuẩn Material Design 3 và vượt qua toàn bộ 6.115 phép kiểm tra đơn vị."*

---

### Slide 4: Kiến trúc Hệ thống & Phân tách Module
- **Mục tiêu:** Chứng minh tư duy thiết kế phần mềm tốt (tách biệt Cấu trúc dữ liệu, Xử lý nhị phân, Tích hợp OS và Giao diện).
- **Bố cục:** Sơ đồ khối 5 module + Box điểm nhấn kỹ thuật bên dưới.
- **Nội dung trên slide:**
  - **Sơ đồ 5 thành phần:**
    1. **Core Data Structure (`SongNode.h`, `Playlist.h/.cpp`):** Quản lý vòng con trỏ thuần, điều hướng, Shuffle, Repeat, callback trước khi xóa.
    2. **Binary Metadata (`AudioMetadata.h/.cpp`):** Đọc thẻ ID3v1/v2, thông số MP3/WAV, trích xuất byte ảnh bìa `APIC`/`PIC`.
    3. **GUI & Audio Engine (`main.cpp`):** Raylib 5.5, theme M3, bộ tổng hợp 3 bài WAV mẫu, phím tắt, kéo thả.
    4. **Win32 Native Integration (`FileDialog.h/.cpp`, `WindowChrome.h/.cpp`):** Hộp thoại chọn nhiều file/thư mục COM & thanh tiêu đề DWM Windows 11.
    5. **Unit Test Suite (`tests/test_playlist.cpp`):** Target `PlaylistTests` chạy độc lập khỏi GUI.
  - **Điểm nhấn kỹ thuật (Highlight Box):**
    - Cô lập `<windows.h>` khỏi `raylib.h` vào `FileDialog.cpp` và `WindowChrome.cpp` để tránh xung đột tên hàm toàn cục (`CloseWindow`, `ShowCursor`, `DrawText`).
- **Speaker Notes:** *"Về kiến trúc, phần lõi cấu trúc dữ liệu Playlist hoàn toàn độc lập với Raylib nên có thể chạy Unit Test tách biệt. Ngoài ra, do header windows.h của Win32 đụng độ tên hàm với raylib.h như CloseWindow hay DrawText, phần hộp thoại hệ thống và thanh tiêu đề DWM được tách riêng thành hai module thuần C++ để giữ mã nguồn sạch và biên dịch an toàn."*

---

### Slide 5: Cấu trúc Dữ liệu Cốt lõi — `SongNode` & Vòng Liên kết Đôi
- **Mục tiêu:** Trình bày chi tiết cấu tạo node và 3 con trỏ quản lý trạng thái trong lớp `Playlist`.
- **Bố cục:** Trên là sơ đồ vòng khép kín 3 node + trường hợp đặc biệt 1 node; Dưới chia 2 cột: Trái là struct `SongNode`, Phải là trạng thái lớp `Playlist`.
- **Nội dung trên slide:**
  - **Sơ đồ vòng liên kết đôi khép kín:**
    ```text
       +-----------------------------------------------------------+
       |                                                           v
    [ Bài 3 (tail) ] <---> [ Bài 1 (head) ] <---> [ Bài 2 ] <---> [ Bài 3 ]
       ^                                                           |
       +-----------------------------------------------------------+
    ```
    - Bất biến vòng: `head->prev == tail` và `tail->next == head`.
    - Vòng 1 phần tử: `node->next == node` và `node->prev == node`.
  - **Cấu trúc `SongNode` (`src/SongNode.h`):**
    - Dữ liệu: `title`, `filePath`, `artist`, `album`, `genre`, `year`, `bitrateKbps`, `sampleRateHz`, `channels`.
    - Liên kết: `SongNode* next`, `SongNode* prev`.
  - **Lớp `Playlist` (`src/Playlist.h`):**
    - 3 con trỏ theo dõi: `head` (gốc vòng), `current` (bài đang phát/chọn), `upcoming` (chốt trước bài kế tiếp cho UI).
    - Thuộc tính: `size`, `isRepeatAll`, `isShuffle`, `std::mt19937 rng`, `onBeforeDeleteCurrent`.
    - **An toàn bộ nhớ:** Vô hiệu hóa copy (`Playlist(const Playlist&) = delete;`, `operator= = delete`) theo *Rule of Three* để ngăn lỗi **Double Free**.
- **Speaker Notes:** *"Mỗi bài hát là một SongNode cấp phát động trên Heap mang cả thông tin hiển thị lẫn hai con trỏ next và prev. Lớp Playlist quản lý vòng qua 3 con trỏ: head làm mốc đầu danh sách, current trỏ bài hiện tại và upcoming chốt trước bài sắp phát. Đặc biệt, toán tử sao chép được xóa (= delete) để tránh hai đối tượng Playlist cùng trỏ một vùng nhớ gây lỗi Double Free khi hủy."*

---

### Slide 6: Thuật toán Thêm (`addSong`) & Điều hướng (`nextSong` / `prevSong`)
- **Mục tiêu:** Giải thích cách chèn cuối vòng trong $O(1)$ không cần duyệt danh sách và cách kết hợp điều hướng với chế độ phát.
- **Bố cục:** Trái: Sơ đồ 4 bước nối dây `addSong` + đoạn code cốt lõi; Phải: Sơ đồ trạng thái điều hướng `MoveResult`.
- **Nội dung trên slide:**
  - **Thêm cuối vòng $O(1)$ (`Playlist::addSong`):**
    - Nhờ bất biến `tail = head->prev`, không cần duyệt từ đầu đến cuối.
    - **Thứ tự nối dây an toàn:** Gắn `newNode->next = head` và `newNode->prev = tail` **trước** khi cập nhật `tail->next = newNode` và `head->prev = newNode` để không mất địa chỉ `tail` cũ.
    ```cpp
    SongNode* tail = head->prev;
    newNode->next = head;
    newNode->prev = tail;
    tail->next = newNode;
    head->prev = newNode;
    ```
  - **Điều hướng (`nextSong` / `prevSong`) & `enum class MoveResult`:**
    - Trả về 4 trạng thái rõ ràng cho UI: `Moved`, `ReachedEnd`, `ReachedStart`, `Empty`.
    - `RepeatAll = true`: `tail -> head` (`nextSong`) và `head -> tail` (`prevSong`) đều $O(1)$.
    - `RepeatAll = false`: Dừng tại `current->next == head` (`ReachedEnd`) hoặc `current == head` (`ReachedStart`).
- **Speaker Notes:** *"Vì danh sách khép vòng nên phần tử cuối luôn là head->prev, giúp thao tác addSong đạt độ phức tạp O(1). Điểm quan trọng là ta phải nối hai đầu của node mới trước khi bẻ con trỏ của tail và head cũ để không bị mất dấu node cuối. Khi điều hướng, hàm trả về enum MoveResult để tầng giao diện biết chính xác khi nào nạp bài mới hay thông báo đã chạm đầu/cuối danh sách."*

---

### Slide 7: Thuật toán Xóa An toàn (`deleteSong`) & Xử lý Trường hợp Biên
- **Mục tiêu:** Nhấn mạnh kỹ năng xử lý con trỏ và vòng đời tài nguyên Audio — điểm ăn điểm nhất khi bảo vệ đồ án CTDL&GT.
- **Bố cục:** Trái: 4 trường hợp biên khi xóa; Phải: Cơ chế Callback chống lỗi Audio & Dangling Pointer.
- **Nội dung trên slide:**
  - **4 bước & Trường hợp biên trong `Playlist::deleteSong(target)`:**
    1. Kiểm tra `isEmpty()`, `target == nullptr` và `!contains(target)` (chống truyền nhầm con trỏ ngoại lai).
    2. Nếu `size == 1`: đặt `head = current = upcoming = nullptr`, `size = 0`, rồi `delete target`.
    3. Tách node khỏi vòng: `prevNode->next = nextNode; nextNode->prev = prevNode;`.
    4. Cập nhật mốc nếu xóa trúng `head`, `current`, hoặc `upcoming` **trước** khi `delete target`.
  - **Giải quyết 2 lỗi chí mạng khi xóa bài đang phát (`current`):**
    - **Chống Dangling Pointer:** Dời `current = nextNode` trước khi thu hồi vùng nhớ `target`.
    - **Chống Audio Stream Crash:** Gọi callback `onBeforeDeleteCurrent(target)` để tầng Raylib thực hiện `StopMusicStream` + `UnloadMusicStream` + `UnloadTexture` **trước** khi `delete target`.
    - **An toàn khi render UI (`main.cpp`):** Không xóa ngay trong vòng lặp `do ... while (iter != headPtr)`, mà ghi nhận `pendingDelete` và thực thi sau khi kết thúc vòng duyệt.
- **Speaker Notes:** *"Xóa một node đang phát là thao tác dễ gây crash nhất nếu làm ẩu. Đầu tiên phải dùng contains để chặn con trỏ lạ. Thứ hai, nếu target chính là current, Playlist kích hoạt callback onBeforeDeleteCurrent để tầng audio kịp dừng và đóng file nhạc trước khi delete. Thứ ba, mọi con trỏ head/current/upcoming được dời sang nextNode trước khi giải phóng bộ nhớ, và giao diện cũng trì hoãn lệnh xóa ra ngoài vòng lặp duyệt danh sách để không làm hỏng biến lặp iter."*

---

### Slide 8: Shuffle Thông minh, Dự báo `upcoming` & Giải phóng Bộ nhớ (`clear`)
- **Mục tiêu:** Trình bày các thuật toán nâng cao trên vòng đôi: đi theo nửa ngắn hơn, dự báo bài kế tiếp đồng bộ với UI và phá vòng khi dọn dẹp.
- **Bố cục:** 3 card dọc hoặc lưới 2x2 gọn gàng kèm minh họa code ngắn.
- **Nội dung trên slide:**
  - **Chọn ngẫu nhiên theo hướng ngắn nhất (`pickRandomOther`):**
    - Dùng `std::mt19937` sinh `steps` trong `[1, size - 1]` (hoặc `[2, size - 1]` nếu vừa bật Shuffle từ tuần tự khi `size >= 3` để tránh trùng ngay `current->next`).
    - Nếu `steps <= size / 2` đi xuôi theo `next`; ngược lại đi lùi `size - steps` bước theo `prev` $\rightarrow$ **tối đa $n/2$ bước**.
  - **Con trỏ dự báo `upcoming` (`refreshUpcoming`):**
    - Chốt trước bài tiếp theo để thanh trạng thái `"Tiếp theo • ..."` trên UI luôn khớp 100% với bài sẽ phát khi hết nhạc hoặc bấm Next (kể cả khi đang bật Shuffle).
    - Tự làm mới an toàn khi thêm bài, đổi chế độ Repeat/Shuffle, hoặc xóa trúng node `upcoming`.
  - **Phá vòng trong `clear()` & `~Playlist()`:**
    - Cắt liên kết khép kín (`head->prev->next = nullptr`) biến vòng tròn thành đoạn thẳng trước khi duyệt `while (iter != nullptr)` để `delete`, tránh lặp vô tận và truy cập vùng nhớ đã giải phóng.
- **Speaker Notes:** *"Thay vì chỉ random khi bấm Next khiến giao diện không thể hiển thị trước bài kế tiếp, Playlist lưu thêm con trỏ upcoming để chốt trước lựa chọn của mt19937. Khi cần di chuyển steps bước trên vòng, thuật toán tận dụng cấu trúc liên kết đôi để chọn chiều đi ngắn hơn (xuôi next hoặc ngược prev), giúp số bước tối đa không vượt quá n/2. Cuối cùng, trong hàm hủy clear(), ta phải cắt đứt liên kết tail->next = nullptr để phá vòng tròn trước khi duyệt xóa từng node."*

---

### Slide 9: Phân tích Độ phức tạp Thuật toán (Big-O)
- **Mục tiêu:** Tổng hợp định lượng hiệu năng thời gian và không gian của toàn bộ cấu trúc dữ liệu.
- **Bố cục:** Bảng Big-O làm trung tâm chiếm 75% slide + 2 ghi chú phân tích bên dưới.
- **Nội dung trên slide:**

| Thao tác | Độ phức tạp Thời gian | Chi tiết triển khai thực tế |
|---|---|---|
| `addSong(title, path)` | **$O(1)$** | Truy cập trực tiếp cuối vòng qua `tail = head->prev` |
| `nextSong()` / `prevSong()` (Tuần tự) | **$O(1)$** | Chỉ dời 1 bước `current = current->next` hoặc `->prev` |
| `deleteSong(node)` | **$O(1)$** tháo nối / **$O(n)$** tổng | Tháo nối trực tiếp 2 đầu $O(1)$; cộng $O(n)$ do gọi `contains(target)` kiểm tra an toàn |
| `getNodeAt(index)` | **$O(n)$** (tối đa $n/2$) | Chọn đi xuôi từ `head` hoặc đi lùi qua `prev` tùy nửa gần hơn |
| `playRandom()` / `nextSong()` (Shuffle) | **$O(n)$** (tối đa $n/2$) | Hàm `pickRandomOther` đi theo chiều ngắn hơn trên vòng |
| `clear()` / `~Playlist()` | **$O(n)$** | Cắt vòng $O(1)$ rồi duyệt `delete` đúng $n$ node |
| **Không gian bộ nhớ** | **$O(n)$** | Mỗi `SongNode` cấp phát động độc lập trên Heap |

- **Ghi chú:** Việc đánh đổi kiểm tra `contains(target)` ($O(n)$) trong `deleteSong` và `setCurrent` là chủ đích thiết kế để đảm bảo **an toàn tuyệt đối** trước con trỏ ngoại lai.
- **Speaker Notes:** *"Bảng trên tổng hợp độ phức tạp của toàn bộ các phép toán. Thao tác thêm bài và chuyển bài tuần tự đều đạt O(1). Riêng getNodeAt và thuật toán chọn ngẫu nhiên tuy tiệm cận O(n) nhưng nhờ tính chất liên kết đôi, số bước duyệt thực tế bị chặn trên ở mức n/2. Đối với thao tác xóa, việc nối lại vòng chỉ mất O(1), tổng hàm đạt O(n) vì có bước contains kiểm tra node hợp lệ nhằm ưu tiên an toàn bộ nhớ."*

---

### Slide 10: Điểm nhấn Kỹ thuật 1 — Bộ đọc Metadata & Ảnh bìa Zero-Dependency
- **Mục tiêu:** Chứng minh chiều sâu lập trình hệ thống C++ (xử lý file nhị phân, bảng mã Unicode, xử lý lỗi dữ liệu hỏng).
- **Bố cục:** Trái: Sơ đồ pipeline phân tích MP3 & WAV (`src/AudioMetadata.cpp`); Phải: Danh sách kỹ thuật xử lý biên & trích xuất ảnh bìa.
- **Nội dung trên slide:**
  - **Không dùng thư viện đọc tag ngoài (~798 dòng C++ thuần trong `AudioMetadata.cpp`):**
    - **MP3 Pipeline:** Đọc **ID3v2** (`v2.2` 6B header, `v2.3`/`v2.4` 10B header) $\rightarrow$ Fallback **ID3v1** (128 byte cuối file `"TAG"`) $\rightarrow$ Quét tối đa 16 KB sau tag tìm sync word 11-bit (`0xFFE0`) lấy **Bitrate, Sample Rate, Channels**.
    - **WAV Pipeline:** Đọc chunk RIFF `fmt ` (thông số PCM) và `LIST/INFO` (`INAM`, `IART`, `IPRD`, `IGNR`, `ICRD`), tuân thủ padding chẵn 2 byte của chuẩn RIFF.
  - **Xử lý Unicode & Dữ liệu thực tế:**
    - Giải mã đủ 4 bảng mã ID3v2: ISO-8859-1, UTF-16 có BOM (kèm cặp surrogate), UTF-16BE, UTF-8.
    - Xử lý số nguyên **synchsafe 28-bit** và heuristic `chooseV24FrameSize` tự phát hiện phần mềm cũ ghi nhầm big-endian trong ID3v2.4.
  - **Ảnh bìa nhúng (`APIC`/`PIC`) & An toàn:**
    - Dò magic byte JPEG (`FF D8 FF`) / PNG (`89 50 4E 47`), giới hạn buffer (8 MB tag / 4 MB ảnh) chống file hỏng gây tràn RAM.
    - Cắt vuông, resize `512x512` và bo góc mượt bằng alpha mask anti-alias `1.5px` trong `loadRoundedCoverTexture`.
- **Speaker Notes:** *"Một điểm nhấn kỹ thuật lớn của đồ án là module AudioMetadata hoàn toàn tự viết bằng C++ thuần mà không phụ thuộc thư viện ngoài như TagLib. Code tự phân tích nhị phân cả ID3v2.2/2.3/2.4, fallback sang ID3v1, đọc header khung MPEG và chunk RIFF của WAV, giải mã tiếng Việt UTF-16/UTF-8, đồng thời trích xuất ảnh bìa JPEG/PNG nhúng kèm các ngưỡng bảo vệ bộ nhớ."*

---

### Slide 11: Điểm nhấn Kỹ thuật 2 — Giao diện M3, Real-time FFT & Win32 DWM Native
- **Mục tiêu:** Trình bày trải nghiệm người dùng hiện đại, kỹ thuật xử lý tín hiệu FFT thời gian thực và Win32 DWM trong `main.cpp` & `WindowChrome.cpp`.
- **Bố cục:** 3 nhóm tính năng (Visual UI & UX, Real-time FFT Visualizer, Tích hợp Windows) + Khung ảnh chụp Hero thông tin bài hát / Toast / Xác nhận xóa inline.
- **Nội dung trên slide:**
  - **Giao diện Material Design 3 & UX chăm chút (`main.cpp`):**
    - Chuyển đổi **Dark / Light Mode** (`T`), hỗ trợ **HiDPI** (`1x–3x`), font **Roboto** tiếng Việt, toàn bộ icon tự vẽ bằng vector Raylib, nút FAB biến hình tròn $\leftrightarrow$ squircle.
    - **Hero thông tin bài hát:** chip thể loại, tiêu đề cỡ lớn, nghệ sĩ màu Mint, album kèm icon đĩa mini, thanh thông số Hi-Fi 2 tông màu (`MP3` + `128 kbps • 44.1 kHz • Stereo`).
    - **Toast thông báo nổi** giữa cạnh trên (icon ngữ cảnh + thanh đếm ngược) & **xác nhận xóa inline** (`[Xóa?]` + `(×)` ngay trên dòng bài hát).
  - **Sóng nhạc Real-time FFT (Zero-Dependency):**
    - Bắt mẫu PCM stereo từ luồng trộn Raylib 5.5 (`AttachAudioMixedProcessor`), đồng bộ an toàn đa luồng bằng `std::mutex` + ring buffer `1024` mẫu.
    - Áp dụng **Hann Window** + **Cooley–Tukey Radix-2 FFT**, ánh xạ **logarit** 36 dải tần (Bass – Mid – Treble) với phản ứng *attack/decay* mượt mà.
  - **Tích hợp Windows Native & Tiện ích:**
    - Thanh tiêu đề không viền Win32 DWM (`WM_NCCALCSIZE`, `WM_NCHITTEST`), bo góc Win 11, Aero Snap; hộp thoại COM `IFileOpenDialog`, kéo thả, 11 nhóm phím tắt (`F1`/`?`), tự tạo 3 bài `.wav` mẫu nếu thư mục trống.
  - `[Chèn ảnh chụp màn hình: Khu vực Hero thông tin bài hát + sóng FFT, toast giữa cạnh trên hoặc nút xác nhận Xóa?]`
- **Speaker Notes:** *"Về phần giao diện và trải nghiệm, ứng dụng áp dụng hệ thống màu Material Design 3 với Hero thông tin bài hát trực quan, toast thông báo giữa cạnh trên và nút xác nhận xóa inline ngay trên từng dòng. Đặc biệt, thanh sóng nhạc không phải hiệu ứng giả lập mà lấy mẫu PCM thật từ Raylib qua AttachAudioMixedProcessor, chạy biến đổi Cooley–Tukey Radix-2 FFT 1024 mẫu chia dải tần logarit theo tai nghe. Phía dưới là lớp Win32 DWM giữ nguyên Aero Snap và bo góc Windows 11."*

---

### Slide 12: Kiểm thử Tự động & Quy trình Build (`PlaylistTests` & CMake)
- **Mục tiêu:** Chứng minh code chạy đúng, bền bỉ trước edge cases và dễ dàng tái lập build trên máy chấm bài.
- **Bố cục:** Trái: 8 nhóm kiểm thử trong `tests/test_playlist.cpp` + kết quả thực tế; Phải: Quy trình Build CMake & `build_and_run.bat` + khung terminal screenshot.
- **Nội dung trên slide:**
  - **Bộ Unit Test `PlaylistTests` (`tests/test_playlist.cpp`):**
    - Dùng macro `CHECK(...)` luôn hoạt động ở cả Debug & Release, kết hợp hàm bất biến `assertCircularIntegrity()` kiểm tra đối xứng `iter->next->prev == iter` và đếm khớp `size` theo **cả 2 chiều**.
    - **8 nhóm kiểm thử đã chạy thực tế:**
      1. `testEmptyBehavior` | 2. `testAddAndSingleNode`
      3. `testNextPrevAndRepeatModes` | 4. `testDeleteEdgeCasesAndCallback`
      5. `testRandomAlwaysChangesWhenMultiple` | 6. `testShuffleMode`
      7. `testUpcomingTracking` | 8. `testAudioMetadataReader`
    - **Kết quả chạy thực tế:** `[PASS] Tat ca 8 nhom kiem thu da dat 100% (6115 kiem tra)!`
  - **Quy trình Build & Triển khai:**
    - CMake `FetchContent` tự tải & build tĩnh Raylib 5.5 + tự copy `assets/` sang thư mục `.exe`.
    - Script 1-click `build_and_run.bat`: Cấu hình $\rightarrow$ Build Release $\rightarrow$ Chạy `PlaylistTests.exe` $\rightarrow$ Mở `PlaylistApp.exe`.
  - `[Chèn ảnh chụp màn hình: Terminal chạy .\build\Release\PlaylistTests.exe đạt 6115 kiểm tra]`
- **Speaker Notes:** *"Để đảm bảo cấu trúc danh sách liên kết đôi vòng không bị đứt liên kết ở bất kỳ tình huống nào, nhóm/em viết bộ kiểm thử PlaylistTests với hàm assertCircularIntegrity kiểm tra tính đối xứng next/prev ở cả hai chiều xuôi và ngược. Kết quả thực thi đạt 100% trên 8 nhóm với tổng cộng 6.115 phép kiểm tra. Quy trình build cũng được tự động hóa hoàn toàn bằng CMake và script build_and_run.bat."*

---

### Slide 13: Kịch bản Demo Trực tiếp (Live Demo — 2 đến 3 phút)
- **Mục tiêu:** Cung cấp lộ trình trình diễn mượt mà, không lúng túng trước hội đồng.
- **Bố cục:** Timeline 6 bước ngang hoặc dọc rõ ràng.
- **Nội dung trên slide:**
  1. **Chạy `PlaylistTests.exe` (15s):** Xác nhận 8/8 nhóm — 6.115 kiểm tra đạt 100%.
  2. **Khởi động `PlaylistApp.exe` (20s):** Bấm `Space` phát nhạc, quan sát ảnh bìa, thông tin Hero, toast thông báo giữa cạnh trên và sóng nhạc **FFT thời gian thực** nhảy theo nhịp bass/vocal (thử `M` Mute để thấy sóng hạ xuống).
  3. **Thêm nhạc & Đọc Metadata (30s):** Kéo thả file/thư mục `.mp3` từ Explorer (hoặc bấm `Thêm nhạc`) $\rightarrow$ trình diễn ảnh bìa bo góc, chip thể loại, Nghệ sĩ màu Mint và thanh thông số Hi-Fi 2 tông màu hiển thị tức thì.
  4. **Kiểm chứng Vòng Đôi & Shuffle (30s):** Bật/tắt `Lặp vòng` (`L`), bấm `Next`/`Prev` qua ranh giới đầu–cuối; bật `Ngẫu nhiên` (`R`) và quan sát pill `"Tiếp theo"` khớp với bài sẽ phát.
  5. **Xử lý trường hợp biên Xóa bài đang phát (25s):** Bấm icon thùng rác (hoặc `Del`) để hiện nút xác nhận inline **`[Xóa?]`** + **`(×)`**, xác nhận xóa ngay trên bài đang phát $\rightarrow$ audio dừng sạch không crash, tự chuyển sẵn sang bài kế tiếp.
  6. **UI & Phím tắt (15s):** Chuyển Sáng/Tối (`T`), kéo giãn cửa sổ Windows 11, nhấn `F1` mở bảng phím tắt.
- **Speaker Notes:** *"Sau đây nhóm/em xin phép demo trực tiếp các tính năng cốt lõi theo 6 bước trên màn hình..."* *(Thực hiện tuần tự từng bước, vừa thao tác vừa chỉ vào pill "Tiếp theo" và trạng thái bài đang phát).*

---

### Slide 14: Tổng kết, Hạn chế & Hướng Phát triển
- **Mục tiêu:** Đóng lại bài thuyết trình khách quan, trung thực về giới hạn hiện tại và mở ra tầm nhìn phát triển.
- **Bố cục:** 2 cột (Kết quả đạt được | Hạn chế & Hướng phát triển) + Banner cảm ơn ở chân slide.
- **Nội dung trên slide:**
  - **Kết quả đạt được:**
    - Làm chủ và cài đặt hoàn chỉnh **Circular Doubly Linked List** bằng con trỏ thuần C++17, không rò rỉ bộ nhớ, vượt qua 6.115 kiểm tra.
    - Hoàn thiện ứng dụng desktop có giá trị sử dụng thực tế (GUI Material Design 3, phát âm thanh thật, đọc ID3/ảnh bìa & **FFT thời gian thực zero-dependency**, Win32 DWM).
  - **Hạn chế hiện tại (Trung thực kỹ thuật):**
    - Chưa lưu/nạp danh sách phát ra tệp ngoài (`.m3u` / JSON) sau khi tắt app.
    - Mới hỗ trợ định dạng `.mp3`, `.wav` và tối ưu hộp thoại/khung cửa sổ cho Windows.
  - **Hướng phát triển:**
    - Lưu lịch sử/playlist ra tệp (`.m3u` / JSON), bổ sung tìm kiếm/sắp xếp bài hát, và thêm bộ giải mã `.flac` / `.ogg`.
  - **Kết thúc:** **Cảm ơn Thầy/Cô và các bạn đã lắng nghe — Xin mời đặt câu hỏi (Q&A)!**
- **Speaker Notes:** *"Tóm lại, đồ án đã hoàn thành trọn vẹn mục tiêu kết hợp giữa thuật toán danh sách liên kết đôi vòng bằng con trỏ thuần và một ứng dụng desktop hoàn chỉnh với bộ đọc metadata và sóng FFT thời gian thực tự viết. Nhóm/em cũng nhìn nhận thẳng thắn các điểm có thể mở rộng thêm như lưu file playlist, tìm kiếm bài hát và hỗ trợ thêm định dạng nhạc. Em xin cảm ơn thầy/cô và sẵn sàng trả lời các câu hỏi."*

---

## 5. Phụ lục: Ngân hàng Câu hỏi Vấn đáp (Slide dự phòng cho Q&A)

AI có thể tạo thêm 1–2 slide ẩn/dự phòng cuối bài hoặc giữ làm tài liệu cho người thuyết trình trả lời giảng viên:

1. **Tại sao trong `addSong()` phải nối `newNode->next` và `newNode->prev` trước khi sửa `head->prev`?**
   - Vì địa chỉ của node cuối (`tail`) đang được giữ thông qua `head->prev`. Nếu gán `head->prev = newNode` trước khi lưu `tail`, ta sẽ làm mất địa chỉ của `tail` cũ và đứt liên kết vòng.
2. **Tại sao xóa bài đang phát (`current`) dễ gây crash nếu viết thiếu cẩn thận?**
   - Có 2 nguyên nhân: (1) *Dangling pointer* nếu `delete current` rồi mới đọc `current->next`; phải lưu `nextNode` và dời `current = nextNode` trước khi `delete`. (2) *Audio stream lock/invalid read* nếu tầng Raylib vẫn đang stream file của node bị xóa; giải quyết bằng callback `onBeforeDeleteCurrent` dừng & giải phóng `Music` stream trước khi thu hồi node.
3. **Tại sao phải cắt vòng (`tail->next = nullptr`) trong `clear()` / `~Playlist()`?**
   - Nếu duyệt `while (iter != nullptr)` trên một vòng tròn khép kín mà không ngắt liên kết cuối, vòng lặp sẽ chạy quá `tail` quay về `head` (đã bị `delete`) gây vòng lặp vô tận hoặc lỗi truy cập bộ nhớ.
4. **Tại sao phải cấm copy constructor & toán tử `=` (`= delete`) trong lớp `Playlist`?**
   - Theo *Rule of Three*, một lớp quản lý con trỏ thô (`head`, `current`) nếu bị sao chép nông (shallow copy) sẽ khiến 2 đối tượng cùng trỏ chung 1 chuỗi node; khi hủy cả hai gọi `~Playlist()` sẽ giải phóng trùng địa chỉ RAM (lỗi **Double Free**).
5. **Tại sao lại cần thêm con trỏ `upcoming` thay vì chỉ lấy `current->next`?**
   - Ở chế độ `Shuffle`, bài tiếp theo không phải là `current->next`. Việc chốt trước con trỏ `upcoming` giúp UI hiển thị chính xác nhãn `"Tiếp theo"` và đảm bảo khi hết bài hoặc bấm `Next`, app phát đúng bài đã hứa với người dùng.
6. **Tại sao trong vòng lặp vẽ danh sách (`main.cpp`) không gọi `deleteSong(iter)` ngay khi người dùng bấm nút xóa?**
   - Vì vòng lặp `do ... while (iter != headPtr)` đang dùng `iter->next` để duyệt qua toàn bộ vòng. Nếu giải phóng `iter` (hoặc `headPtr`) ngay giữa vòng lặp sẽ gây lỗi truy cập con trỏ treo hoặc sai điều kiện dừng. Giải pháp là lưu vào `pendingDelete` và chỉ gọi `deleteSong` sau khi kết thúc vòng duyệt.
7. **Tại sao lại tách `FileDialog` và `WindowChrome` ra khỏi `main.cpp`?**
   - Để tránh xung đột macro/tên hàm toàn cục giữa `<windows.h>` và `raylib.h` (ví dụ `CloseWindow`, `ShowCursor`, `DrawText`, `Rectangle`). Việc tách module giúp hai hệ sinh thái header không bao giờ nằm chung một translation unit.

---

## 6. Checklist Ảnh chụp Màn hình Cần Chèn vào Slide

Trước khi thuyết trình, hãy chạy `.\build_and_run.bat` và chụp lại 5 ảnh thực tế sau để thay thế vào các khung placeholder trong slide:

1. **Giao diện chính — Dark Mode:** Đang phát một file `.mp3` có ảnh bìa bo góc, khu vực Hero thông tin bài hát + sóng nhạc FFT, toast nổi giữa cạnh trên và thẻ `ĐANG PHÁT` + `Tiếp theo`. *(Dùng cho Slide 1 & Slide 3)*
2. **Giao diện chính — Light Mode:** Nhấn phím `T` để chuyển sang nền sáng `#F5FBF7`. *(Dùng cho Slide 3)*
3. **Xác nhận xóa inline & Bảng phím tắt (`F1` / `?`):** Chụp lúc bấm icon thùng rác hiện nút `[Xóa?]` + `(×)` trên dòng bài hát hoặc lúc mở hộp thoại phím tắt 2 cột. *(Dùng cho Slide 11)*
4. **Menu `Thêm nhạc`:** Bấm nút `Thêm nhạc` để mở dropdown *Thêm bài hát* / *Thêm thư mục* (hoặc chụp toast thông báo khi thêm nhạc). *(Dùng cho Slide 11)*
5. **Terminal kết quả Unit Test:** Chạy `.\build\Release\PlaylistTests.exe` chụp dòng `[PASS] Tat ca 8 nhom kiem thu da dat 100% (6115 kiem tra)!`. *(Dùng cho Slide 12)*

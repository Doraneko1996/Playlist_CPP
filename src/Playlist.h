#pragma once
// ============================================================================
// FILE: Playlist.h
// MỤC ĐÍCH: Khai báo lớp `Playlist` quản lý toàn bộ Danh sách liên kết đôi vòng
//           bằng CON TRỎ THUẦN (`SongNode*`), tuyệt đối KHÔNG dùng `std::list`
//           hay `std::vector` để lưu trữ danh sách bài hát.
//
// SƠ ĐỒ CẤU TRÚC VÒNG TRÒN (khi có 3 bài A, B, C):
//        +---------------------------------------------+
//        |                                             v
//   [ tail (C) ] <---> [ head (A) ] <---> [ B ] <---> [ C ]
//        ^                                             |
//        +---------------------------------------------+
//   - `head->prev` luôn là bài cuối cùng (`tail`).
//   - `tail->next` luôn là bài đầu tiên (`head`).
//   - `current` là con trỏ đang đứng ở bài hát hiện tại (đang phát/được chọn).
// ============================================================================

#include "SongNode.h"

#include <functional>
#include <random>
#include <string>

// Kết quả trả về khi người dùng bấm "Tiếp >>" (`nextSong`) hoặc "<< Trước" (`prevSong`).
// Dùng `enum class` giúp tên giá trị rõ nghĩa và an toàn kiểu dữ liệu hơn `int`.
enum class MoveResult {
    Moved,        // Đã chuyển sang bài kế tiếp / bài trước đó thành công
    ReachedEnd,   // Đang ở bài cuối và `isRepeatAll == false` nên phải dừng lại
    ReachedStart, // Đang ở bài đầu và `isRepeatAll == false` nên không lùi được nữa
    Empty         // Danh sách đang rỗng (`head == nullptr`), không có bài nào
};

class Playlist {
private:
    // Con trỏ trỏ tới bài hát ĐẦU TIÊN trong danh sách vòng.
    // Khi danh sách rỗng, `head == nullptr`.
    SongNode* head;

    // Con trỏ trỏ tới bài hát ĐANG PHÁT (hoặc đang được chọn) hiện tại.
    // Khi danh sách rỗng, `current == nullptr`.
    SongNode* current;

    // Con trỏ trỏ tới bài hát SẼ ĐƯỢC PHÁT TIẾP THEO khi hết bài hoặc bấm "Tiếp >>".
    // - Khi tắt Ngẫu nhiên: là `current->next` (hoặc `nullptr` nếu ở cuối và tắt Lặp vòng).
    // - Khi bật Ngẫu nhiên: được chọn ngẫu nhiên trước để giao diện hiển thị chính xác.
    SongNode* upcoming;

    // Tổng số bài hát hiện có trong danh sách.
    int size;

    // Cờ bật/tắt chế độ lặp lại toàn bộ danh sách:
    // - true : Hết bài cuối sẽ vòng lại phát `head` (và lùi từ `head` sẽ sang `tail`).
    // - false: Đến bài cuối (hoặc đầu) sẽ dừng lại và báo cho giao diện biết.
    bool isRepeatAll;

    // Cờ bật/tắt chế độ phát ngẫu nhiên:
    // - true : Khi chuyển bài kế tiếp (`nextSong`) hoặc hết bài, chọn ngẫu nhiên bằng `playRandom()`.
    // - false: Chuyển bài tuần tự từng bước qua con trỏ `next`.
    bool isShuffle;

    // Bộ sinh số ngẫu nhiên Mersenne Twister dùng cho chức năng `playRandom()`.
    std::mt19937 rng;

    // Hàm callback tùy chọn (được `main.cpp` đăng ký):
    // Sẽ được gọi NGAY TRƯỚC KHI giải phóng (`delete`) node `current`.
    // Mục đích sống còn: Cho phép lớp Audio dừng phát nhạc và `UnloadMusicStream`
    // trước khi con trỏ `current` bị xóa khỏi bộ nhớ RAM.
    std::function<void(const SongNode*)> onBeforeDeleteCurrent;

    // Chọn ngẫu nhiên một node khác `current` theo chiều ngắn nhất (`next` hoặc `prev`).
    // Nếu `avoidExtra == current->next` và `size >= 3`, tránh trùng bài tuần tự kế tiếp.
    SongNode* pickRandomOther(const SongNode* avoidExtra);

    // Cập nhật lại con trỏ `upcoming` cho khớp với `current`, `isShuffle`, `isRepeatAll`.
    void refreshUpcoming(bool avoidSequential = false);

public:
    // Hàm tạo mặc định: khởi tạo danh sách rỗng, bật Repeat All.
    Playlist();

    // Hàm hủy (Destructor): Tự động chạy khi đối tượng `Playlist` kết thúc vòng đời
    // (ví dụ lúc đóng chương trình). Gọi `clear()` để `delete` toàn bộ node,
    // đảm bảo KHÔNG rò rỉ bộ nhớ (Memory Leak).
    ~Playlist();

    // ========================================================================
    // QUY TẮC BỘ BA (Rule of Three) TRONG C++:
    // Vì lớp này tự quản lý bộ nhớ động (`new` / `delete`) bằng con trỏ thuần,
    // ta CẤM sao chép đối tượng `Playlist` bằng `= delete`.
    // Nếu không cấm, 2 biến Playlist sẽ trỏ chung vào cùng các `SongNode*`,
    // dẫn đến lỗi "Double Free" (xóa cùng một vùng nhớ 2 lần -> crash) khi hủy.
    // ========================================================================
    Playlist(const Playlist&) = delete;
    Playlist& operator=(const Playlist&) = delete;

    // Đăng ký hàm xử lý dọn dẹp âm thanh trước khi xóa bài đang phát (`current`).
    void setOnBeforeDeleteCurrent(std::function<void(const SongNode*)> callback);

    // 1. Thêm một bài hát mới vào CUỐI danh sách vòng (tức ngay trước `head`).
    //    Trả về địa chỉ con trỏ của node mới tạo.
    SongNode* addSong(const std::string& title, const std::string& filePath);

    // 2a. Xóa một bài hát bất kỳ thông qua con trỏ `target` trỏ trực tiếp tới node đó.
    //     Trả về `true` nếu xóa thành công, `false` nếu danh sách rỗng hoặc không hợp lệ.
    bool deleteSong(SongNode* target);

    // 2b. Xóa bài hát theo vị trí chỉ số (index bắt đầu từ 0 tính từ `head`).
    bool deleteSongAt(int index);

    // 2c. Xóa đúng bài hát đang phát (`current`).
    bool deleteCurrentSong();

    // 3a. Chuyển sang bài kế tiếp (`current = current->next`), có xét `isRepeatAll`.
    MoveResult nextSong();

    // 3b. Quay lại bài trước đó (`current = current->prev`), có xét `isRepeatAll`.
    MoveResult prevSong();

    // 4. Chọn ngẫu nhiên một bài hát khác bài hiện tại (nếu `size > 1`),
    //    di chuyển con trỏ `current` theo chiều ngắn nhất (`next` hoặc `prev`).
    bool playRandom();

    // Đặt bài hát `target` làm bài đang phát (`current = target`) khi người dùng click chọn.
    bool setCurrent(SongNode* target);

    // 5. Giải phóng toàn bộ các node trong danh sách (được `~Playlist` gọi lại).
    void clear();

    // --- Các hàm đọc trạng thái (Getters - chỉ đọc nên có từ khóa `const`) ---
    SongNode* getHead() const;
    SongNode* getCurrent() const;
    SongNode* getUpcoming() const;
    int getSize() const;
    bool isEmpty() const;

    bool getRepeatAll() const;
    void setRepeatAll(bool repeat);
    void toggleRepeatAll();

    bool getShuffle() const;
    void setShuffle(bool shuffle);
    void toggleShuffle();

    // Trả về vị trí (0..size-1) của `current` tính từ `head`, hoặc -1 nếu rỗng.
    int getCurrentIndex() const;

    // Lấy con trỏ tới node ở vị trí `index` (0..size-1), trả về `nullptr` nếu ngoài phạm vi.
    SongNode* getNodeAt(int index) const;

    // Kiểm tra xem con trỏ `target` có thực sự nằm trong danh sách vòng này hay không.
    bool contains(const SongNode* target) const;
};

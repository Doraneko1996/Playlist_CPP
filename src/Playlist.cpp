// ============================================================================
// FILE: Playlist.cpp
// MỤC ĐÍCH: Cài đặt chi tiết toàn bộ thuật toán trên Danh sách liên kết đôi vòng
//           (Circular Doubly Linked List) bằng con trỏ thuần.
//
// GHI CHÚ KÝ HIỆU C++ CHO NGƯỜI MỚI HỌC:
// - Toán tử `->` (mũi tên): Dùng khi biến bên trái là CON TRỎ trỏ tới struct/class.
//   Ví dụ `current->next` nghĩa là "truy cập vào trường `next` của node mà
//   con trỏ `current` đang trỏ tới" (tương đương `(*current).next`).
// - Toán tử `new`: Xin cấp phát một vùng nhớ mới trên Heap (bộ nhớ động) để
//   giữ lại dữ liệu lâu dài ngay cả khi hàm hiện tại kết thúc.
// - Toán tử `delete`: Trả lại vùng nhớ đã xin bằng `new` về cho hệ điều hành.
//   Nếu quên `delete`, chương trình sẽ bị Rò rỉ bộ nhớ (Memory Leak).
// ============================================================================

#include "Playlist.h"

#include <utility>

Playlist::Playlist()
    : head(nullptr),
      current(nullptr),
      upcoming(nullptr),
      size(0),
      isRepeatAll(true),
      isShuffle(false),
      rng(std::random_device{}()) {
    // Khi mới tạo Playlist:
    // - Chưa có bài nào nên cả `head` và `current` đều là `nullptr`.
    // - `size = 0`, bật sẵn `isRepeatAll = true`, tắt `isShuffle = false`.
    // - `rng` được gieo hạt (seed) ngẫu nhiên từ phần cứng (`std::random_device`).
}

Playlist::~Playlist() {
    // Hàm hủy tự động giải phóng mọi SongNode còn tồn tại trong RAM
    // khi đối tượng Playlist bị hủy (ví dụ khi người dùng đóng cửa sổ).
    clear();
}

void Playlist::setOnBeforeDeleteCurrent(std::function<void(const SongNode*)> callback) {
    // Dùng `std::move` để chuyển quyền sở hữu hàm callback vào biến thành viên gọn nhẹ.
    onBeforeDeleteCurrent = std::move(callback);
}

// ============================================================================
// CHỨC NĂNG 1: THÊM BÀI HÁT VÀO CUỐI DANH SÁCH VÒNG (`addSong`)
// Độ phức tạp thời gian: O(1) — luôn thực hiện số bước cố định dù có 10 hay 10.000 bài!
// Lý do: Vì có liên kết vòng đôi, bài cuối cùng chính là `head->prev`, không cần duyệt.
// ============================================================================
SongNode* Playlist::addSong(const std::string& title, const std::string& filePath) {
    // Bước 1: Cấp phát động một Node mới trên vùng nhớ Heap bằng từ khóa `new`.
    // Biến `newNode` chỉ là một con trỏ giữ ĐỊA CHỈ của Node vừa tạo ra.
    SongNode* newNode = new SongNode(title, filePath);

    // TRƯỜNG HỢP BIÊN 1: Danh sách đang RỖNG (`head == nullptr`)
    if (head == nullptr) {
        // Vì chỉ có duy nhất 1 bài hát, vòng tròn khép kín bằng cách cho bài đó
        // tự trỏ `next` và `prev` về CHÍNH NÓ (`newNode`).
        newNode->next = newNode;
        newNode->prev = newNode;

        // Node đầu tiên này vừa là bài đầu (`head`), vừa là bài hiện tại (`current`).
        head = newNode;
        current = newNode;
        size = 1;
        refreshUpcoming();
        return newNode;
    }

    // TRƯỜNG HỢP 2: Danh sách ĐÃ CÓ ÍT NHẤT 1 BÀI (`head != nullptr`)
    // Trong danh sách liên kết đôi vòng, bài đứng ngay trước `head` chính là bài CUỐI (`tail`).
    SongNode* tail = head->prev;

    // QUY TẮC VÀNG KHI NỐI CON TRỎ:
    // Luôn nối các dây của `newNode` TRƯỚC, rồi mới sửa dây của `tail` và `head` SAU!
    // Tại sao? Vì nếu ta vội gán `head->prev = newNode` trước khi lấy `tail = head->prev`
    // (hoặc trước khi nối `newNode->prev = tail`), ta sẽ ĐÁNH MẤT địa chỉ của `tail` cũ!

    // Bước A: Gắn 2 đầu dây của `newNode` vào giữa `tail` (bên trái) và `head` (bên phải).
    newNode->next = head; // Sau bài mới thêm (cuối mới) phải vòng về `head`.
    newNode->prev = tail; // Trước bài mới thêm là `tail` cũ.

    // Bước B: Cập nhật lại 2 liên kết cũ của `tail` và `head` để khép kín vòng mới.
    tail->next = newNode; // Bài cuối cũ giờ trỏ `next` sang bài mới.
    head->prev = newNode; // Bài đầu giờ trỏ `prev` ngược về bài cuối mới (`newNode`).

    size++;
    if (!isShuffle || upcoming == nullptr || upcoming == current) {
        refreshUpcoming();
    }
    return newNode;
}

// ============================================================================
// CHỨC NĂNG 2: XÓA MỘT BÀI HÁT (`deleteSong`)
// Độ phức tạp thời gian: O(n) do kiểm tra `contains(target)` để đảm bảo an toàn,
// riêng thao tác tháo nối con trỏ chỉ tốn O(1).
// ============================================================================
bool Playlist::deleteSong(SongNode* target) {
    // TRƯỜNG HỢP BIÊN 1: Danh sách rỗng, con trỏ truyền vào bị rỗng (`nullptr`),
    // hoặc `target` không thuộc danh sách này -> không làm gì, tránh crash.
    if (isEmpty() || target == nullptr || !contains(target)) {
        return false;
    }

    // TRƯỜNG HỢP QUAN TRỌNG NHẤT: Bài sắp bị xóa chính là bài ĐANG PHÁT (`current`)!
    // Phải báo cho bộ phát nhạc dừng và giải phóng `Music` stream TRƯỚC khi
    // chúng ta thay đổi con trỏ và gọi `delete target` (nếu không âm thanh sẽ lỗi
    // hoặc truy cập vào vùng nhớ đã bị giải phóng).
    if (target == current && onBeforeDeleteCurrent) {
        onBeforeDeleteCurrent(target);
    }

    // TRƯỜNG HỢP BIÊN 2: Danh sách chỉ có ĐÚNG 1 BÀI HÁT (`size == 1`)
    // Dấu hiệu nhận biết tương đương: `target->next == target` (tự trỏ chính mình).
    if (size == 1) {
        // Đưa các con trỏ quản lý về `nullptr` trước khi giải phóng bộ nhớ.
        head = nullptr;
        current = nullptr;
        upcoming = nullptr;

        // Giải phóng vùng nhớ của node duy nhất này về cho hệ điều hành.
        delete target;
        size = 0;
        return true;
    }

    // TRƯỜNG HỢP 3: Danh sách có từ 2 bài hát trở lên (`size > 1`)
    // Lưu lại địa chỉ 2 hàng xóm bên trái (`prevNode`) và bên phải (`nextNode`)
    // của node sắp bị xóa. Phải lưu trước vì sau khi `delete target`, ta không được
    // phép đọc `target->prev` hay `target->next` nữa!
    const bool needRefresh = (target == current || target == upcoming || !isShuffle);
    SongNode* prevNode = target->prev;
    SongNode* nextNode = target->next;

    // Nối thẳng 2 hàng xóm lại với nhau để bắc cầu bỏ qua `target`:
    prevNode->next = nextNode;
    nextNode->prev = prevNode;

    // TRƯỜNG HỢP BIÊN 3a: Nếu bài bị xóa chính là bài ĐẦU TIÊN (`head`)
    // -> Phải dời `head` sang bài kế tiếp (`nextNode`).
    // Vì `prevNode` (là `tail`) đã nối `next` tới `nextNode` và `nextNode->prev`
    // đã nối về `prevNode` ở 2 dòng trên, vòng tròn vẫn khép kín hoàn hảo!
    if (target == head) {
        head = nextNode;
    }

    // TRƯỜNG HỢP BIÊN 3b: Nếu bài bị xóa chính là bài ĐANG PHÁT (`current`)
    // -> Phải chuyển `current` sang bài kế tiếp (`nextNode`) TRƯỚC khi `delete target`,
    // tuyệt đối không để `current` biến thành "con trỏ treo" (dangling pointer).
    if (target == current) {
        current = nextNode;
    }

    // Không giữ con trỏ `upcoming` trỏ tới node sắp bị giải phóng.
    if (target == upcoming) {
        upcoming = nullptr;
    }

    // Cuối cùng, khi mọi liên kết đã an toàn, mới thu hồi bộ nhớ của `target`.
    delete target;
    size--;
    if (needRefresh || size == 1) {
        refreshUpcoming();
    }
    return true;
}

bool Playlist::deleteSongAt(int index) {
    SongNode* target = getNodeAt(index);
    if (target == nullptr) {
        return false;
    }
    return deleteSong(target);
}

bool Playlist::deleteCurrentSong() {
    // Gọi lại `deleteSong(current)` để dùng chung toàn bộ logic xử lý biên.
    return deleteSong(current);
}

// ============================================================================
// CHỨC NĂNG 3: CHUYỂN BÀI TIẾP THEO (`nextSong`) & BÀI TRƯỚC ĐÓ (`prevSong`)
// Độ phức tạp thời gian: O(1)
// ============================================================================
MoveResult Playlist::nextSong() {
    if (isEmpty() || current == nullptr) {
        return MoveResult::Empty;
    }

    // Nếu đang BẬT chế độ phát ngẫu nhiên (`isShuffle == true`):
    // - Danh sách chỉ có 1 bài: lặp lại nếu `isRepeatAll == true`, ngược lại dừng ở cuối.
    // - Danh sách có >= 2 bài: chuyển thẳng sang bài `upcoming` đã chuẩn bị trước,
    //   sau đó tính ngẫu nhiên bài tiếp theo mới theo chiều ngắn nhất.
    if (isShuffle) {
        if (size == 1) {
            return isRepeatAll ? MoveResult::Moved : MoveResult::ReachedEnd;
        }
        if (upcoming == nullptr || upcoming == current || !contains(upcoming)) {
            refreshUpcoming();
        }
        current = upcoming;
        refreshUpcoming();
        return MoveResult::Moved;
    }

    // Chế độ tuần tự bình thường:
    // Kiểm tra xem `current` có đang đứng ở bài CUỐI CÙNG hay không.
    // Trong danh sách vòng, bài cuối cùng là bài mà `current->next` trỏ về `head`.
    if (current->next == head && !isRepeatAll) {
        // Nếu người dùng TẮT chế độ lặp tất cả (`isRepeatAll == false`),
        // ta không nhảy vòng lại `head` mà giữ nguyên vị trí và báo đã hết danh sách.
        upcoming = nullptr;
        return MoveResult::ReachedEnd;
    }

    // Ngược lại (chưa ở cuối, hoặc đang BẬT lặp tất cả):
    // Dịch chuyển con trỏ `current` tiến lên 1 bước theo liên kết `next`.
    current = current->next;
    refreshUpcoming();
    return MoveResult::Moved;
}

MoveResult Playlist::prevSong() {
    if (isEmpty() || current == nullptr) {
        return MoveResult::Empty;
    }

    // Kiểm tra xem `current` có đang đứng ở bài ĐẦU TIÊN (`head`) hay không.
    if (current == head && !isRepeatAll) {
        // Nếu TẮT lặp tất cả, đang ở bài đầu thì không lùi vòng về cuối được.
        return MoveResult::ReachedStart;
    }

    // Dịch chuyển con trỏ `current` lùi lại 1 bước theo liên kết `prev`.
    // Nếu đang ở `head` và `isRepeatAll == true`, `head->prev` sẽ tự động đưa về `tail`!
    current = current->prev;
    refreshUpcoming();
    return MoveResult::Moved;
}

// ============================================================================
// CHỨC NĂNG 4: PHÁT NGẪU NHIÊN (`playRandom`) & ĐỊNH TRƯỚC BÀI TIẾP THEO
// Thuật toán: Chọn ngẫu nhiên khoảng cách `steps` từ `minSteps` đến `size - 1`
//             để ĐẢM BẢO luôn chọn bài KHÁC `current`. Sau đó so sánh để đi
//             theo chiều ngắn hơn (`next` nếu `steps <= size/2`, ngược lại `prev`).
// Độ phức tạp thời gian: O(n) (tối đa chỉ đi qua n/2 bước nhờ liên kết đôi!).
// ============================================================================
SongNode* Playlist::pickRandomOther(const SongNode* avoidExtra) {
    if (isEmpty() || current == nullptr || size <= 1) {
        return current;
    }

    const int minSteps = (avoidExtra != nullptr && avoidExtra == current->next && size >= 3) ? 2 : 1;
    std::uniform_int_distribution<int> dist(minSteps, size - 1);
    const int steps = dist(rng);

    SongNode* target = current;
    if (steps <= size / 2) {
        // Nửa vòng đầu: đi xuôi theo chiều `next` sẽ nhanh hơn.
        for (int i = 0; i < steps; ++i) {
            target = target->next;
        }
    } else {
        // Nửa vòng sau: đi ngược theo chiều `prev` chỉ mất `size - steps` bước!
        const int backwardSteps = size - steps;
        for (int i = 0; i < backwardSteps; ++i) {
            target = target->prev;
        }
    }
    return target;
}

void Playlist::refreshUpcoming(bool avoidSequential) {
    if (isEmpty() || current == nullptr) {
        upcoming = nullptr;
        return;
    }
    if (size == 1) {
        upcoming = isRepeatAll ? current : nullptr;
        return;
    }
    if (isShuffle) {
        upcoming = pickRandomOther(avoidSequential ? current->next : nullptr);
        return;
    }
    upcoming = (current->next == head && !isRepeatAll) ? nullptr : current->next;
}

bool Playlist::playRandom() {
    if (isEmpty() || current == nullptr) {
        return false;
    }

    // Nếu danh sách chỉ có 1 bài duy nhất thì không có bài nào khác để chuyển.
    if (size == 1) {
        return true;
    }

    current = pickRandomOther(nullptr);
    refreshUpcoming();
    return true;
}

bool Playlist::setCurrent(SongNode* target) {
    if (target == nullptr || !contains(target)) {
        return false;
    }
    current = target;
    refreshUpcoming();
    return true;
}

// ============================================================================
// CHỨC NĂNG 5: GIẢI PHÓNG TOÀN BỘ BỘ NHỚ (`clear`, được gọi bởi `~Playlist`)
// Độ phức tạp thời gian: O(n)
// ============================================================================
void Playlist::clear() {
    if (head == nullptr) {
        return;
    }

    // Mẹo quan trọng với Danh sách vòng:
    // Trước khi duyệt để `delete`, ta CẮT ĐỨT liên kết vòng ở node cuối cùng
    // (`tail->next = nullptr`) để biến nó thành danh sách thẳng bình thường,
    // giúp vòng lặp `while (iter != nullptr)` dừng chính xác mà không bao giờ lặp vô tận.
    SongNode* tail = head->prev;
    if (tail != nullptr) {
        tail->next = nullptr;
    }

    SongNode* iter = head;
    while (iter != nullptr) {
        // Phải lưu lại địa chỉ node kế tiếp TRƯỚC khi xóa `iter`!
        SongNode* nextNode = iter->next;
        delete iter;
        iter = nextNode;
    }

    // Đặt toàn bộ trạng thái về rỗng ban đầu.
    head = nullptr;
    current = nullptr;
    upcoming = nullptr;
    size = 0;
}

// ============================================================================
// CÁC HÀM TRUY VẤN & TIỆN ÍCH (GETTERS / HELPERS)
// ============================================================================
SongNode* Playlist::getHead() const {
    return head;
}

SongNode* Playlist::getCurrent() const {
    return current;
}

SongNode* Playlist::getUpcoming() const {
    return upcoming;
}

int Playlist::getSize() const {
    return size;
}

bool Playlist::isEmpty() const {
    return size == 0 || head == nullptr;
}

bool Playlist::getRepeatAll() const {
    return isRepeatAll;
}

void Playlist::setRepeatAll(bool repeat) {
    isRepeatAll = repeat;
    refreshUpcoming();
}

void Playlist::toggleRepeatAll() {
    isRepeatAll = !isRepeatAll;
    refreshUpcoming();
}

bool Playlist::getShuffle() const {
    return isShuffle;
}

void Playlist::setShuffle(bool shuffle) {
    if (isShuffle == shuffle) {
        return;
    }
    isShuffle = shuffle;
    refreshUpcoming(isShuffle);
}

void Playlist::toggleShuffle() {
    setShuffle(!isShuffle);
}

int Playlist::getCurrentIndex() const {
    if (isEmpty() || current == nullptr) {
        return -1;
    }

    int index = 0;
    SongNode* iter = head;
    do {
        if (iter == current) {
            return index;
        }
        iter = iter->next;
        index++;
    } while (iter != head);

    return -1;
}

SongNode* Playlist::getNodeAt(int index) const {
    if (isEmpty() || index < 0 || index >= size) {
        return nullptr;
    }

    SongNode* iter = head;
    // Có thể tối ưu bằng cách đi ngược nếu `index > size / 2`
    if (index <= size / 2) {
        for (int i = 0; i < index; ++i) {
            iter = iter->next;
        }
    } else {
        int back = size - index;
        for (int i = 0; i < back; ++i) {
            iter = iter->prev;
        }
    }
    return iter;
}

bool Playlist::contains(const SongNode* target) const {
    if (isEmpty() || target == nullptr) {
        return false;
    }

    // Duyệt 1 vòng từ `head` cho tới khi quay lại đúng `head`.
    const SongNode* iter = head;
    do {
        if (iter == target) {
            return true;
        }
        iter = iter->next;
    } while (iter != head);

    return false;
}

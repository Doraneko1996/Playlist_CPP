#include "Playlist.h"

#include <utility>

// Khởi tạo danh sách rỗng; mặc định bật lặp vòng, tắt ngẫu nhiên và seed RNG từ phần cứng
Playlist::Playlist()
    : head(nullptr),
      current(nullptr),
      upcoming(nullptr),
      size(0),
      isRepeatAll(true),
      isShuffle(false),
      rng(std::random_device{}()) {}

// Giải phóng toàn bộ các node đã cấp phát khi hủy đối tượng Playlist
Playlist::~Playlist() {
    clear();
}

// Lưu callback để thông báo cho tầng audio trước khi xóa node current
void Playlist::setOnBeforeDeleteCurrent(std::function<void(const SongNode*)> callback) {
    onBeforeDeleteCurrent = std::move(callback);
}

// Thêm một bài mới vào cuối vòng (ngay trước head) để giữ đúng thứ tự thêm vào
SongNode* Playlist::addSong(const std::string& title, const std::string& filePath) {
    SongNode* newNode = new SongNode(title, filePath);

    // Trường hợp danh sách đang rỗng: node đầu tiên tự trỏ next/prev về chính nó để khép vòng
    if (head == nullptr) {
        newNode->next = newNode;
        newNode->prev = newNode;
        head = newNode;
        current = newNode;
        size = 1;
        refreshUpcoming();
        return newNode;
    }

    // Gắn hai đầu của newNode vào giữa tail cũ và head trước khi cập nhật tail->next và head->prev
    SongNode* tail = head->prev;
    newNode->next = head;
    newNode->prev = tail;
    tail->next = newNode;
    head->prev = newNode;

    size++;
    // Khi đang bật ngẫu nhiên và đã chốt sẵn upcoming hợp lệ thì giữ nguyên để không làm nhảy bài kế tiếp đang hiển thị
    if (!isShuffle || upcoming == nullptr || upcoming == current) {
        refreshUpcoming();
    }
    return newNode;
}

// Xóa một node bất kỳ khỏi danh sách vòng mà vẫn giữ liên kết khép kín và con trỏ current/head hợp lệ
bool Playlist::deleteSong(SongNode* target) {
    if (isEmpty() || target == nullptr || !contains(target)) {
        return false;
    }

    // Nếu xóa đúng bài đang phát thì gọi callback trước để lớp audio kịp dừng và giải phóng stream
    if (target == current && onBeforeDeleteCurrent) {
        onBeforeDeleteCurrent(target);
    }

    // Nếu danh sách chỉ còn 1 node thì xóa xong sẽ thành rỗng hoàn toàn
    if (size == 1) {
        head = nullptr;
        current = nullptr;
        upcoming = nullptr;
        delete target;
        size = 0;
        return true;
    }

    // Cần tính lại bài kế tiếp nếu xóa mất bài hiện tại, bài sắp phát, hoặc đang ở chế độ tuần tự
    const bool needRefresh = (target == current || target == upcoming || !isShuffle);

    // Tách target ra khỏi vòng bằng cách nối thẳng hai node liền kề với nhau
    SongNode* prevNode = target->prev;
    SongNode* nextNode = target->next;
    prevNode->next = nextNode;
    nextNode->prev = prevNode;

    // Dời các con trỏ theo dõi sang node kế tiếp trước khi giải phóng bộ nhớ của target
    if (target == head) {
        head = nextNode;
    }
    if (target == current) {
        current = nextNode;
    }
    if (target == upcoming) {
        upcoming = nullptr;
    }

    delete target;
    size--;
    if (needRefresh || size == 1) {
        refreshUpcoming();
    }
    return true;
}

// Tìm node tại vị trí index rồi ủy quyền cho deleteSong xử lý cập nhật vòng
bool Playlist::deleteSongAt(int index) {
    SongNode* target = getNodeAt(index);
    if (target == nullptr) {
        return false;
    }
    return deleteSong(target);
}

// Xóa bài hát đang được chọn/phát hiện tại
bool Playlist::deleteCurrentSong() {
    return deleteSong(current);
}

// Chuyển sang bài kế tiếp dựa theo chế độ phát ngẫu nhiên hoặc tuần tự + lặp vòng
MoveResult Playlist::nextSong() {
    if (isEmpty() || current == nullptr) {
        return MoveResult::Empty;
    }

    if (isShuffle) {
        // Chỉ có 1 bài thì tùy trạng thái lặp vòng mà phát lại chính nó hoặc báo hết danh sách
        if (size == 1) {
            return isRepeatAll ? MoveResult::Moved : MoveResult::ReachedEnd;
        }
        // Nhảy sang bài upcoming đã chốt sẵn (bốc lại nếu chưa có), rồi chuẩn bị luôn upcoming cho lượt sau
        if (upcoming == nullptr || upcoming == current || !contains(upcoming)) {
            refreshUpcoming();
        }
        current = upcoming;
        refreshUpcoming();
        return MoveResult::Moved;
    }

    // Chế độ tuần tự: chạm bài cuối mà tắt lặp vòng thì đứng yên và xóa gợi ý bài tiếp theo
    if (current->next == head && !isRepeatAll) {
        upcoming = nullptr;
        return MoveResult::ReachedEnd;
    }

    current = current->next;
    refreshUpcoming();
    return MoveResult::Moved;
}

// Lùi về bài liền trước; nếu đang ở đầu danh sách mà tắt lặp vòng thì đứng yên
MoveResult Playlist::prevSong() {
    if (isEmpty() || current == nullptr) {
        return MoveResult::Empty;
    }

    if (current == head && !isRepeatAll) {
        return MoveResult::ReachedStart;
    }

    current = current->prev;
    refreshUpcoming();
    return MoveResult::Moved;
}

// Chọn ngẫu nhiên một node khác current; nếu >= 3 bài có thể né thêm node avoidExtra (thường là current->next)
SongNode* Playlist::pickRandomOther(const SongNode* avoidExtra) {
    if (isEmpty() || current == nullptr || size <= 1) {
        return current;
    }

    // Khi vừa bật shuffle từ chế độ tuần tự, bước tối thiểu là 2 để tránh chọn trúng ngay bài kế bên
    const int minSteps = (avoidExtra != nullptr && avoidExtra == current->next && size >= 3) ? 2 : 1;
    std::uniform_int_distribution<int> dist(minSteps, size - 1);
    const int steps = dist(rng);

    // Chọn hướng duyệt ngắn hơn (xuôi next hoặc ngược prev) để số bước đi không vượt quá size / 2
    SongNode* target = current;
    if (steps <= size / 2) {
        for (int i = 0; i < steps; ++i) {
            target = target->next;
        }
    } else {
        const int backwardSteps = size - steps;
        for (int i = 0; i < backwardSteps; ++i) {
            target = target->prev;
        }
    }
    return target;
}

// Tính lại bài kế tiếp (upcoming) mỗi khi danh sách, bài hiện tại hoặc chế độ phát thay đổi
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
    // Ở chế độ tuần tự, bài cuối chỉ có bài kế tiếp nếu đang bật lặp vòng
    upcoming = (current->next == head && !isRepeatAll) ? nullptr : current->next;
}

// Chuyển ngay sang một bài ngẫu nhiên khác bài hiện tại và tính sẵn bài kế tiếp mới
bool Playlist::playRandom() {
    if (isEmpty() || current == nullptr) {
        return false;
    }
    if (size == 1) {
        return true;
    }

    current = pickRandomOther(nullptr);
    refreshUpcoming();
    return true;
}

// Chọn phát trực tiếp một node bất kỳ sau khi xác nhận node đó còn nằm trong vòng
bool Playlist::setCurrent(SongNode* target) {
    if (target == nullptr || !contains(target)) {
        return false;
    }
    current = target;
    refreshUpcoming();
    return true;
}

// Giải phóng toàn bộ các node và đưa danh sách về trạng thái rỗng ban đầu
void Playlist::clear() {
    if (head == nullptr) {
        return;
    }

    // Ngắt liên kết khép vòng ở tail để biến danh sách thành đoạn thẳng trước khi duyệt delete
    SongNode* tail = head->prev;
    if (tail != nullptr) {
        tail->next = nullptr;
    }

    SongNode* iter = head;
    while (iter != nullptr) {
        SongNode* nextNode = iter->next;
        delete iter;
        iter = nextNode;
    }

    head = nullptr;
    current = nullptr;
    upcoming = nullptr;
    size = 0;
}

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
    // Cập nhật ngay upcoming vì ở cuối/đầu danh sách trạng thái bài tiếp theo phụ thuộc cờ lặp vòng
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
    // Khi vừa bật shuffle, tránh chọn lại bài tuần tự ngay sau để người dùng thấy thứ tự đổi rõ rệt
    refreshUpcoming(isShuffle);
}

void Playlist::toggleShuffle() {
    setShuffle(!isShuffle);
}

// Duyệt vòng từ head để lấy chỉ số (0-based) của bài đang chọn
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

// Lấy node tại vị trí index; chọn đi xuôi từ head hoặc đi ngược qua prev tùy nửa gần hơn
SongNode* Playlist::getNodeAt(int index) const {
    if (isEmpty() || index < 0 || index >= size) {
        return nullptr;
    }

    SongNode* iter = head;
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

// Duyệt tối đa 1 vòng để kiểm tra con trỏ target có thực sự thuộc danh sách này hay không
bool Playlist::contains(const SongNode* target) const {
    if (isEmpty() || target == nullptr) {
        return false;
    }

    const SongNode* iter = head;
    do {
        if (iter == target) {
            return true;
        }
        iter = iter->next;
    } while (iter != head);

    return false;
}

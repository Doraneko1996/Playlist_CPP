#pragma once
// Danh sách phát dùng danh sách liên kết đôi vòng với con trỏ thuần (head->prev == tail và tail->next == head).

#include "SongNode.h"

#include <functional>
#include <random>
#include <string>

// Kết quả trả về khi điều hướng bài để UI biết cần nạp nhạc mới hay báo chạm đầu/cuối danh sách
enum class MoveResult {
    Moved,
    ReachedEnd,   // Đang ở cuối danh sách khi tắt lặp vòng
    ReachedStart, // Đang ở đầu danh sách khi tắt lặp vòng
    Empty
};

class Playlist {
private:
    SongNode* head;     // Bài đầu tiên (nút gốc của vòng)
    SongNode* current;  // Bài đang chọn / đang phát hiện tại
    // Chốt trước bài kế tiếp sẽ phát để giao diện hiển thị đúng kể cả khi đang bật chế độ ngẫu nhiên
    SongNode* upcoming;
    int size;

    bool isRepeatAll;
    bool isShuffle;
    std::mt19937 rng;

    // Gọi ngay trước khi xóa node current để tầng audio kịp dừng và giải phóng stream đang mở
    std::function<void(const SongNode*)> onBeforeDeleteCurrent;

    SongNode* pickRandomOther(const SongNode* avoidExtra);
    void refreshUpcoming(bool avoidSequential = false);

public:
    Playlist();
    ~Playlist();

    // Không cho phép sao chép Playlist để tránh hai đối tượng cùng quản lý và giải phóng trùng một con trỏ node
    Playlist(const Playlist&) = delete;
    Playlist& operator=(const Playlist&) = delete;

    void setOnBeforeDeleteCurrent(std::function<void(const SongNode*)> callback);

    // Thêm, xóa và dọn sạch bài hát
    SongNode* addSong(const std::string& title, const std::string& filePath);
    bool deleteSong(SongNode* target);
    bool deleteSongAt(int index);
    bool deleteCurrentSong();
    void clear();

    // Điều hướng phát nhạc
    MoveResult nextSong();
    MoveResult prevSong();
    bool playRandom();
    bool setCurrent(SongNode* target);

    // Truy vấn thông tin và kiểm tra node
    SongNode* getHead() const;
    SongNode* getCurrent() const;
    SongNode* getUpcoming() const;
    int getSize() const;
    bool isEmpty() const;
    int getCurrentIndex() const;
    SongNode* getNodeAt(int index) const;
    bool contains(const SongNode* target) const;

    // Chế độ lặp vòng và phát ngẫu nhiên
    bool getRepeatAll() const;
    void setRepeatAll(bool repeat);
    void toggleRepeatAll();

    bool getShuffle() const;
    void setShuffle(bool shuffle);
    void toggleShuffle();
};

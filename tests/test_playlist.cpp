// Unit tests cho danh sách liên kết đôi vòng (Playlist) và bộ đọc metadata

#include "AudioMetadata.h"
#include "Playlist.h"
#include "SongNode.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

static int gPassedChecks = 0;

// luôn chạy ở cả Debug lẫn Release, không bị NDEBUG tắt như assert()
#define CHECK(cond)                                                                           \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " << #cond << "\n"; \
            std::exit(1);                                                                     \
        }                                                                                     \
        ++gPassedChecks;                                                                      \
    } while (false)

// kiểm tra bất biến vòng đôi: đối xứng next/prev và khớp size theo cả 2 chiều
static void assertCircularIntegrity(const Playlist& pl) {
    const int n = pl.getSize();
    SongNode* head = pl.getHead();
    SongNode* cur = pl.getCurrent();

    if (n == 0) {
        CHECK(head == nullptr);
        CHECK(cur == nullptr);
        CHECK(pl.getUpcoming() == nullptr);
        CHECK(pl.isEmpty());
        return;
    }

    CHECK(head != nullptr);
    CHECK(cur != nullptr);
    CHECK(!pl.isEmpty());
    CHECK(pl.contains(cur));
    if (pl.getUpcoming() != nullptr) {
        CHECK(pl.contains(pl.getUpcoming()));
    }

    int forwardCount = 0;
    SongNode* iter = head;
    do {
        CHECK(iter->next != nullptr);
        CHECK(iter->prev != nullptr);
        CHECK(iter->next->prev == iter);
        CHECK(iter->prev->next == iter);
        iter = iter->next;
        forwardCount++;
        CHECK(forwardCount <= n);
    } while (iter != head);
    CHECK(forwardCount == n);

    int backwardCount = 0;
    iter = head;
    do {
        iter = iter->prev;
        backwardCount++;
        CHECK(backwardCount <= n);
    } while (iter != head);
    CHECK(backwardCount == n);
}

// Kiểm tra hành vi an toàn khi playlist rỗng (không crash, trả về Empty/false/-1 đúng quy ước)
static void testEmptyBehavior() {
    Playlist pl;
    assertCircularIntegrity(pl);
    CHECK(!pl.deleteCurrentSong());
    CHECK(!pl.deleteSong(nullptr));
    CHECK(!pl.deleteSongAt(0));
    CHECK(pl.nextSong() == MoveResult::Empty);
    CHECK(pl.prevSong() == MoveResult::Empty);
    CHECK(!pl.playRandom());
    CHECK(pl.getCurrentIndex() == -1);
    CHECK(pl.getNodeAt(0) == nullptr);
}

// Kiểm tra thêm bài đầu tiên tự khép vòng và nối nhiều bài vào đuôi danh sách
static void testAddAndSingleNode() {
    Playlist pl;
    SongNode* s1 = pl.addSong("Bai 1", "a.wav");
    CHECK(s1 != nullptr);
    CHECK(pl.getSize() == 1);
    CHECK(pl.getHead() == s1);
    CHECK(pl.getCurrent() == s1);
    CHECK(s1->next == s1);
    CHECK(s1->prev == s1);
    assertCircularIntegrity(pl);

    // Phát ngẫu nhiên khi có 1 bài không được crash
    CHECK(pl.playRandom());
    CHECK(pl.getCurrent() == s1);

    SongNode* s2 = pl.addSong("Bai 2", "b.wav");
    SongNode* s3 = pl.addSong("Bai 3", "c.wav");
    CHECK(pl.getSize() == 3);
    CHECK(pl.getHead() == s1);
    CHECK(s1->next == s2);
    CHECK(s2->next == s3);
    CHECK(s3->next == s1);
    CHECK(s1->prev == s3);
    assertCircularIntegrity(pl);
}

// Kiểm tra chuyển bài tiến/lùi ở cả hai trạng thái bật và tắt lặp vòng
static void testNextPrevAndRepeatModes() {
    Playlist pl;
    SongNode* s1 = pl.addSong("Bai 1", "1.wav");
    SongNode* s2 = pl.addSong("Bai 2", "2.wav");
    SongNode* s3 = pl.addSong("Bai 3", "3.wav");

    // Chế độ mặc định: RepeatAll = true
    CHECK(pl.getRepeatAll());
    CHECK(pl.getCurrent() == s1);
    CHECK(pl.prevSong() == MoveResult::Moved);
    CHECK(pl.getCurrent() == s3); // Vòng ngược từ head về tail
    CHECK(pl.nextSong() == MoveResult::Moved);
    CHECK(pl.getCurrent() == s1); // Vòng xuôi từ tail về head

    // Tắt RepeatAll
    pl.setRepeatAll(false);
    CHECK(pl.prevSong() == MoveResult::ReachedStart);
    CHECK(pl.getCurrent() == s1);

    CHECK(pl.nextSong() == MoveResult::Moved);
    CHECK(pl.getCurrent() == s2);
    CHECK(pl.nextSong() == MoveResult::Moved);
    CHECK(pl.getCurrent() == s3);
    CHECK(pl.nextSong() == MoveResult::ReachedEnd);
    CHECK(pl.getCurrent() == s3);
    assertCircularIntegrity(pl);
}

// Kiểm tra các trường hợp biên khi xóa node (1 bài, head, giữa, cuối, pointer ngoài) và callback giải phóng audio
static void testDeleteEdgeCasesAndCallback() {
    Playlist pl;
    int callbackCalls = 0;
    const SongNode* callbackTarget = nullptr;

    pl.setOnBeforeDeleteCurrent([&](const SongNode* target) {
        callbackCalls++;
        callbackTarget = target;
        // Khi callback chạy, node `target` vẫn còn hợp lệ trong bộ nhớ
        CHECK(!target->title.empty());
    });

    // 1. Xóa khi chỉ có 1 bài (và bài đó đang là current)
    SongNode* only = pl.addSong("Duy nhat", "only.wav");
    CHECK(pl.deleteCurrentSong());
    CHECK(callbackCalls == 1);
    CHECK(callbackTarget == only);
    assertCircularIntegrity(pl);

    // 2. Xóa head, xóa giữa, xóa đuôi, xóa current trong danh sách 4 bài
    SongNode* a = pl.addSong("A", "a.wav");
    SongNode* b = pl.addSong("B", "b.wav");
    SongNode* c = pl.addSong("C", "c.wav");
    SongNode* d = pl.addSong("D", "d.wav");
    assertCircularIntegrity(pl);

    // Xóa node không thuộc danh sách (foreign pointer)
    SongNode foreign("Foreign", "x.wav");
    CHECK(!pl.deleteSong(&foreign));
    CHECK(pl.getSize() == 4);

    // Đang ở `a` (vừa là head vừa là current) -> xóa `a`
    CHECK(pl.getHead() == a && pl.getCurrent() == a);
    CHECK(pl.deleteSong(a));
    CHECK(callbackCalls == 2);
    CHECK(pl.getHead() == b);
    CHECK(pl.getCurrent() == b);
    CHECK(pl.getSize() == 3);
    assertCircularIntegrity(pl);

    // Xóa node giữa `c` (không phải current) -> callback không tăng
    CHECK(pl.deleteSong(c));
    CHECK(callbackCalls == 2);
    CHECK(pl.getCurrent() == b);
    CHECK(b->next == d && d->prev == b);
    CHECK(d->next == b && b->prev == d);
    assertCircularIntegrity(pl);

    // Xóa node cuối `d` khi current vẫn là `b`
    CHECK(pl.deleteSong(d));
    CHECK(pl.getSize() == 1);
    CHECK(pl.getHead() == b && pl.getCurrent() == b);
    assertCircularIntegrity(pl);

    // Xóa node cuối cùng còn lại `b`
    CHECK(pl.deleteCurrentSong());
    CHECK(callbackCalls == 3);
    assertCircularIntegrity(pl);
}

// Kiểm tra playRandom() luôn nhảy sang bài khác current khi có từ 2 bài trở lên, kèm clear() tái sử dụng
static void testRandomAlwaysChangesWhenMultiple() {
    Playlist pl;
    pl.addSong("1", "1.wav");
    pl.addSong("2", "2.wav");
    pl.addSong("3", "3.wav");
    pl.addSong("4", "4.wav");
    pl.addSong("5", "5.wav");

    for (int i = 0; i < 50; ++i) {
        SongNode* before = pl.getCurrent();
        CHECK(pl.playRandom());
        CHECK(pl.getCurrent() != before);
        assertCircularIntegrity(pl);
    }

    pl.clear();
    assertCircularIntegrity(pl);
}

// Kiểm tra chế độ Shuffle với 1 bài và nhiều bài, cùng việc tắt Shuffle quay lại tuần tự
static void testShuffleMode() {
    Playlist pl;
    CHECK(!pl.getShuffle());

    // 1. Khi có 1 bài: RepeatAll=true vẫn trả Moved, RepeatAll=false trả ReachedEnd
    SongNode* only = pl.addSong("Duy nhat", "only.wav");
    pl.toggleShuffle();
    CHECK(pl.getShuffle());
    pl.setRepeatAll(true);
    CHECK(pl.nextSong() == MoveResult::Moved);
    CHECK(pl.getCurrent() == only);
    pl.setRepeatAll(false);
    CHECK(pl.nextSong() == MoveResult::ReachedEnd);

    // 2. Khi có nhiều bài và bật Shuffle: nextSong() luôn chọn bài khác current
    SongNode* s2 = pl.addSong("2", "2.wav");
    SongNode* s3 = pl.addSong("3", "3.wav");
    SongNode* s4 = pl.addSong("4", "4.wav");
    SongNode* s5 = pl.addSong("5", "5.wav");
    (void)s2;
    (void)s3;
    (void)s4;
    (void)s5;

    for (int i = 0; i < 50; ++i) {
        SongNode* before = pl.getCurrent();
        CHECK(pl.nextSong() == MoveResult::Moved);
        CHECK(pl.getCurrent() != before);
        assertCircularIntegrity(pl);
    }

    // 3. Tắt Shuffle -> quay lại chuyển bài tuần tự bình thường
    pl.setShuffle(false);
    CHECK(!pl.getShuffle());
    SongNode* cur = pl.getCurrent();
    SongNode* expectedNext = cur->next;
    pl.setRepeatAll(true);
    CHECK(pl.nextSong() == MoveResult::Moved);
    CHECK(pl.getCurrent() == expectedNext);
    assertCircularIntegrity(pl);
}

// Kiểm tra con trỏ upcoming luôn dự báo khớp với bài phát tiếp theo khi bật/tắt Shuffle, Repeat hoặc xóa bài
static void testUpcomingTracking() {
    Playlist pl;
    CHECK(pl.getUpcoming() == nullptr);

    SongNode* s1 = pl.addSong("1", "1.wav");
    CHECK(pl.getUpcoming() == s1); // 1 bài + RepeatAll=true -> tự lặp
    pl.setRepeatAll(false);
    CHECK(pl.getUpcoming() == nullptr);
    pl.setRepeatAll(true);
    CHECK(pl.getUpcoming() == s1);

    SongNode* s2 = pl.addSong("2", "2.wav");
    SongNode* s3 = pl.addSong("3", "3.wav");
    SongNode* s4 = pl.addSong("4", "4.wav");
    CHECK(pl.getCurrent() == s1);
    CHECK(pl.getUpcoming() == s2);

    // Ở cuối danh sách (s4): RepeatAll=true -> upcoming = s1; RepeatAll=false -> nullptr
    CHECK(pl.setCurrent(s4));
    CHECK(pl.getUpcoming() == s1);
    pl.setRepeatAll(false);
    CHECK(pl.getUpcoming() == nullptr);
    pl.setRepeatAll(true);
    CHECK(pl.getUpcoming() == s1);

    // Bật Shuffle khi size >= 3 -> upcoming đổi khác ngay so với bài tuần tự (s1)
    CHECK(pl.setCurrent(s4));
    pl.toggleShuffle();
    CHECK(pl.getShuffle());
    CHECK(pl.getUpcoming() != nullptr);
    CHECK(pl.getUpcoming() != s4);
    CHECK(pl.getUpcoming() != s1);

    // Phát 50 bước trong chế độ Shuffle: nextSong() luôn chuyển đúng tới `upcoming` đã hiển thị
    for (int i = 0; i < 50; ++i) {
        SongNode* promised = pl.getUpcoming();
        CHECK(promised != nullptr);
        CHECK(promised != pl.getCurrent());
        CHECK(pl.nextSong() == MoveResult::Moved);
        CHECK(pl.getCurrent() == promised);
        CHECK(pl.getUpcoming() != nullptr);
        CHECK(pl.getUpcoming() != pl.getCurrent());
        assertCircularIntegrity(pl);
    }

    // Tắt Shuffle -> quay lại chỉ đúng `current->next`
    pl.toggleShuffle();
    CHECK(!pl.getShuffle());
    CHECK(pl.getUpcoming() == pl.getCurrent()->next);

    // Xóa đúng bài `upcoming` và xóa đúng bài `current` -> `upcoming` tự làm mới an toàn
    CHECK(pl.setCurrent(s2));
    pl.toggleShuffle();
    SongNode* oldUp = pl.getUpcoming();
    CHECK(oldUp != nullptr && oldUp != s2);
    CHECK(pl.deleteSong(oldUp));
    assertCircularIntegrity(pl);
    CHECK(pl.getUpcoming() != oldUp);
    CHECK(pl.getUpcoming() != nullptr);
    CHECK(pl.getUpcoming() != pl.getCurrent());

    // Khi chỉ còn <= 2 bài, bật/tắt Shuffle vẫn an toàn tuyệt đối
    SongNode* remaining = pl.getCurrent();
    CHECK(pl.deleteCurrentSong());
    assertCircularIntegrity(pl);
    CHECK(pl.getCurrent() != remaining);
    if (pl.getSize() >= 2) {
        CHECK(pl.getUpcoming() != nullptr);
        CHECK(pl.getUpcoming() != pl.getCurrent());
    }
    (void)s3;
}

// Kiểm tra bộ đọc metadata ID3v2/MP3 và tách ảnh bìa nhúng trên file không tồn tại lẫn file mẫu thật
static void testAudioMetadataReader() {
    // 1. Đường dẫn không tồn tại -> trả rỗng an toàn, không crash
    const AudioMetadata missing = readAudioMetadata("khong_ton_tai_xyz_123.mp3");
    CHECK(missing.title.empty());
    CHECK(missing.artist.empty());
    CHECK(!missing.hasCoverArt);

    std::unique_ptr<unsigned char[]> coverBuf;
    int coverBytes = 0;
    std::string coverExt;
    CHECK(!extractCoverArt("khong_ton_tai_xyz_123.mp3", coverBuf, coverBytes, coverExt));

    // 2. Đọc ID3v2 + thông số MP3 + ảnh bìa JPEG từ file thật (nếu chạy tại thư mục gốc dự án)
    std::error_code ec;
    const std::filesystem::path p1 = std::filesystem::path("assets") / "music" / "All rise.mp3";
    if (std::filesystem::exists(p1, ec)) {
        const AudioMetadata m1 = readAudioMetadata("assets/music/All rise.mp3");
        CHECK(m1.title == "All Rise");
        CHECK(m1.artist == "Blue");
        CHECK(m1.album == "Blue");
        CHECK(m1.genre == "Nhạc US-UK");
        CHECK(m1.format == "MP3");
        CHECK(m1.bitrateKbps > 0);
        CHECK(m1.sampleRateHz > 0);
        CHECK(m1.channels > 0);
        CHECK(m1.hasCoverArt);

        CHECK(extractCoverArt("assets/music/All rise.mp3", coverBuf, coverBytes, coverExt));
        CHECK(coverExt == ".jpg");
        CHECK(coverBytes > 1000);
        CHECK(coverBuf != nullptr);
        CHECK(coverBuf[0] == 0xFF && coverBuf[1] == 0xD8);
    }

    // 3. Kiểm tra giải mã UTF-16 có BOM trong tiêu đề tiếng Anh có dấu nháy cong
    const std::filesystem::path p2 = std::filesystem::path("assets") / "music" / "Nothings gonna change my love for you.mp3";
    if (std::filesystem::exists(p2, ec)) {
        const AudioMetadata m2 = readAudioMetadata("assets/music/Nothings gonna change my love for you.mp3");
        CHECK(!m2.title.empty());
        CHECK(m2.title.find("Gonna Change My Love for You") != std::string::npos);
        CHECK(m2.artist == "Westlife");
        CHECK(m2.album == "Westlife");
        CHECK(m2.hasCoverArt);
    }
}

int main() {
    testEmptyBehavior();
    testAddAndSingleNode();
    testNextPrevAndRepeatModes();
    testDeleteEdgeCasesAndCallback();
    testRandomAlwaysChangesWhenMultiple();
    testShuffleMode();
    testUpcomingTracking();
    testAudioMetadataReader();

    std::cout << "[PASS] Tat ca 8 nhom kiem thu da dat 100% (" << gPassedChecks << " kiem tra)!" << std::endl;
    return 0;
}

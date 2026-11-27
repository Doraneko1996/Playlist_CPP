#pragma once
// ============================================================================
// FILE: SongNode.h
// MỤC ĐÍCH: Định nghĩa cấu trúc một "Nút" (Node) đại diện cho một bài hát
//           trong Danh sách liên kết đôi vòng (Circular Doubly Linked List).
//
// KIẾN THỨC C++ CƠ BẢN CHO NGƯỜI MỚI:
// - `struct` dùng để gom nhiều thông tin liên quan (tên bài, đường dẫn file,
//   và 2 con trỏ liên kết) thành một kiểu dữ liệu thống nhất.
// - Dấu `*` sau tên kiểu (ví dụ `SongNode* next`) khai báo một CON TRỎ
//   (pointer): biến này KHÔNG chứa toàn bộ dữ liệu bài hát mà chỉ chứa
//   ĐỊA CHỈ BỘ NHỚ (RAM) của một SongNode khác.
// - `nullptr` là hằng số đặc biệt trong C++ hiện đại, nghĩa là "con trỏ rỗng"
//   (chưa trỏ tới bất kỳ vùng nhớ hợp lệ nào).
// ============================================================================

#include <string>

struct SongNode {
    // Tên hiển thị của bài hát (ví dụ: "Giai Điệu Bình Minh (Mẫu 1)")
    std::string title;

    // Đường dẫn tới file âm thanh thật (.wav hoặc .mp3) trên ổ đĩa
    std::string filePath;

    // Thông tin Metadata đọc từ thẻ ID3 / WAV (nếu có)
    std::string artist;
    std::string album;
    std::string genre;
    std::string year;
    int bitrateKbps;
    int sampleRateHz;
    int channels;

    // Con trỏ trỏ tới bài hát KẾ TIẾP trong vòng tròn.
    // Nếu đây là bài cuối cùng (tail), `next` sẽ trỏ ngược lại về `head`.
    // Nếu danh sách chỉ có 1 bài, `next` trỏ về CHÍNH NÓ (`this`).
    SongNode* next;

    // Con trỏ trỏ tới bài hát TRƯỚC ĐÓ trong vòng tròn.
    // Nếu đây là bài đầu tiên (`head`), `prev` sẽ trỏ ngược lại về bài cuối (`tail`).
    // Nếu danh sách chỉ có 1 bài, `prev` cũng trỏ về CHÍNH NÓ (`this`).
    SongNode* prev;

    // Hàm khởi tạo (Constructor) chạy tự động mỗi khi ta dùng toán tử `new SongNode(...)`.
    // - `const std::string&`: Truyền tham chiếu hằng để KHÔNG phải sao chép chuỗi thừa,
    //   vừa tiết kiệm RAM vừa tránh người code vô tình sửa tham số đầu vào.
    // - Danh sách khởi tạo `: title(songTitle), ...` gán giá trị ngay lúc tạo biến,
    //   nhanh hơn việc gán bằng `=` bên trong thân hàm `{ ... }`.
    SongNode(const std::string& songTitle, const std::string& songFilePath)
        : title(songTitle),
          filePath(songFilePath),
          bitrateKbps(0),
          sampleRateHz(0),
          channels(0),
          next(nullptr),
          prev(nullptr) {}
};

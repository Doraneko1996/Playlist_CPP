#pragma once
// Mỗi node đại diện cho một bài hát trong danh sách liên kết đôi vòng (next/prev khép kín thành vòng tròn).

#include <string>

struct SongNode {
    // Thông tin cơ bản của bài hát
    std::string title;
    std::string filePath;

    // Metadata và thông số kỹ thuật đọc từ thẻ ID3 hoặc WAV header
    std::string artist;
    std::string album;
    std::string genre;
    std::string year;
    int bitrateKbps;
    int sampleRateHz;
    int channels;

    // Hai con trỏ liên kết sang bài kế tiếp và bài liền trước trong vòng
    SongNode* next;
    SongNode* prev;

    SongNode(const std::string& songTitle, const std::string& songFilePath)
        : title(songTitle),
          filePath(songFilePath),
          bitrateKbps(0),
          sampleRateHz(0),
          channels(0),
          next(nullptr),
          prev(nullptr) {}
};

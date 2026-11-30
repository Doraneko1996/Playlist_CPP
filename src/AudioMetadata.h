#pragma once
// Bộ đọc metadata (ID3v1/v2, MP3 audio header, WAV RIFF/INFO) và ảnh bìa nhúng

#include <memory>
#include <string>

// Thông tin bài hát và thông số kỹ thuật trích xuất từ file âm thanh
struct AudioMetadata {
    std::string title;
    std::string artist;
    std::string album;
    std::string genre;
    std::string year;
    std::string format; // Định dạng hiển thị: "MP3", "WAV", ...
    int bitrateKbps  = 0;
    int sampleRateHz = 0;
    int channels     = 0;
    bool hasCoverArt = false;
};

// Đọc metadata văn bản và thông số kỹ thuật từ file .mp3 hoặc .wav theo đường dẫn UTF-8
AudioMetadata readAudioMetadata(const std::string& utf8FilePath);

// Trích xuất dữ liệu ảnh bìa nhúng (APIC/PIC) ra heap; trả về true nếu tách được ảnh JPEG/PNG hợp lệ
bool extractCoverArt(const std::string& utf8FilePath,
                     std::unique_ptr<unsigned char[]>& outData,
                     int& outSize,
                     std::string& outExt);

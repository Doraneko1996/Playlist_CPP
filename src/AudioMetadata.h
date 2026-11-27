#pragma once
// ============================================================================
// FILE: AudioMetadata.h
// MỤC ĐÍCH: Đọc thông tin Metadata (ID3v2.2/2.3/2.4, ID3v1, MP3 Audio Frame,
//           WAV RIFF/INFO) và trích xuất ảnh bìa nhúng (JPEG/PNG từ APIC/PIC)
//           bằng C++17 thuần — KHÔNG dùng `std::vector` hay `std::list`.
// ============================================================================

#include <memory>
#include <string>

struct AudioMetadata {
    std::string title;
    std::string artist;
    std::string album;
    std::string genre;
    std::string year;
    std::string format; // "MP3", "WAV", ...
    int bitrateKbps  = 0;
    int sampleRateHz = 0;
    int channels     = 0;
    bool hasCoverArt = false;
};

// Đọc toàn bộ metadata văn bản & thông số âm thanh từ file `.mp3` hoặc `.wav`.
AudioMetadata readAudioMetadata(const std::string& utf8FilePath);

// Trích xuất dữ liệu ảnh bìa nhúng (APIC/PIC) ra vùng nhớ Heap (`std::unique_ptr`),
// trả về `true` nếu tìm thấy ảnh JPEG/PNG hợp lệ.
bool extractCoverArt(const std::string& utf8FilePath,
                     std::unique_ptr<unsigned char[]>& outData,
                     int& outSize,
                     std::string& outExt);

// Bộ phân tích metadata MP3 (ID3v1/v2, audio frame header) và WAV (RIFF fmt/LIST-INFO)

#include "AudioMetadata.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

namespace {

constexpr int kMaxCoverBytes = 4 * 1024 * 1024; // Giới hạn 4 MB cho ảnh bìa nhúng phòng file hỏng cấp phát quá lớn

// Chuyển đường dẫn UTF-8 sang fs::path, tương thích cả C++17 và C++20 (char8_t)
fs::path utf8ToPathMeta(const std::string& utf8) {
#if defined(__cpp_char8_t)
    const std::u8string u8(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size());
    return fs::path(u8);
#else
    return fs::u8path(utf8);
#endif
}

std::string toLowerAsciiMeta(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) {
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}

std::string toUpperAsciiMeta(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) {
        s[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[i])));
    }
    return s;
}

// Loại bỏ ký tự null và khoảng trắng padding ở hai đầu chuỗi đọc từ tag
std::string trimNullAndSpace(std::string s) {
    while (!s.empty() && (s.front() == '\0' || s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n')) {
        s.erase(s.begin());
    }
    while (!s.empty() && (s.back() == '\0' || s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n')) {
        s.pop_back();
    }
    return s;
}

// Mã hóa một codepoint Unicode sang chuỗi byte UTF-8
void appendUtf8Codepoint(std::string& out, uint32_t cp) {
    if (cp == 0) {
        return;
    }
    if (cp <= 0x7Fu) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FFu) {
        out.push_back(static_cast<char>(0xC0u | ((cp >> 6) & 0x1Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp <= 0xFFFFu) {
        out.push_back(static_cast<char>(0xE0u | ((cp >> 12) & 0x0Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp <= 0x10FFFFu) {
        out.push_back(static_cast<char>(0xF0u | ((cp >> 18) & 0x07u)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}

std::string decodeLatin1ToUtf8(const unsigned char* data, size_t len) {
    std::string out;
    out.reserve(len);
    for (size_t i = 0; i < len; ++i) {
        const unsigned char ch = data[i];
        if (ch == '\0') {
            break;
        }
        appendUtf8Codepoint(out, static_cast<uint32_t>(ch));
    }
    return trimNullAndSpace(out);
}

// Giải mã chuỗi UTF-16 (tự nhận diện BOM LE/BE hoặc ép Big-Endian) và ghép cặp surrogate nếu có
std::string decodeUtf16ToUtf8(const unsigned char* data, size_t len, bool forceBigEndian) {
    if (len < 2) {
        return "";
    }
    size_t offset = 0;
    bool littleEndian = !forceBigEndian;

    if (!forceBigEndian) {
        if (data[0] == 0xFF && data[1] == 0xFE) {
            littleEndian = true;
            offset = 2;
        } else if (data[0] == 0xFE && data[1] == 0xFF) {
            littleEndian = false;
            offset = 2;
        }
    }

    auto readUnit = [&](size_t pos) -> uint16_t {
        if (littleEndian) {
            return static_cast<uint16_t>(data[pos]) | (static_cast<uint16_t>(data[pos + 1]) << 8);
        }
        return (static_cast<uint16_t>(data[pos]) << 8) | static_cast<uint16_t>(data[pos + 1]);
    };

    std::string out;
    out.reserve(len);
    for (size_t i = offset; i + 1 < len; i += 2) {
        const uint16_t w1 = readUnit(i);
        if (w1 == 0) {
            break;
        }
        // Xử lý cặp surrogate UTF-16 để không làm hỏng ký tự ngoài BMP
        if (w1 >= 0xD800u && w1 <= 0xDBFFu && i + 3 < len) {
            const uint16_t w2 = readUnit(i + 2);
            if (w2 >= 0xDC00u && w2 <= 0xDFFFu) {
                const uint32_t cp = 0x10000u + ((static_cast<uint32_t>(w1 - 0xD800u) << 10) |
                                               static_cast<uint32_t>(w2 - 0xDC00u));
                appendUtf8Codepoint(out, cp);
                i += 2;
                continue;
            }
        }
        appendUtf8Codepoint(out, static_cast<uint32_t>(w1));
    }
    return trimNullAndSpace(out);
}

// Giải mã payload của frame text ID3v2: byte đầu tiên quy định bảng mã của phần chuỗi phía sau
std::string decodeId3TextPayload(const unsigned char* payload, size_t len) {
    if (payload == nullptr || len == 0) {
        return "";
    }
    if (len == 1) {
        return "";
    }

    const unsigned char enc = payload[0];
    const unsigned char* textPtr = payload + 1;
    const size_t textLen = len - 1;

    switch (enc) {
        case 0: // ISO-8859-1
            return decodeLatin1ToUtf8(textPtr, textLen);
        case 1: // UTF-16 có BOM
            return decodeUtf16ToUtf8(textPtr, textLen, false);
        case 2: // UTF-16BE không BOM
            return decodeUtf16ToUtf8(textPtr, textLen, true);
        case 3: // UTF-8
        default: {
            size_t actualLen = 0;
            while (actualLen < textLen && textPtr[actualLen] != '\0') {
                actualLen++;
            }
            return trimNullAndSpace(std::string(reinterpret_cast<const char*>(textPtr), actualLen));
        }
    }
}

// Đọc số nguyên synchsafe 28-bit của ID3v2 (bỏ bit MSB của mỗi byte để tránh nhầm với sync audio 0xFF)
uint32_t readSynchsafe32(const unsigned char* b) {
    return (static_cast<uint32_t>(b[0] & 0x7Fu) << 21) |
           (static_cast<uint32_t>(b[1] & 0x7Fu) << 14) |
           (static_cast<uint32_t>(b[2] & 0x7Fu) << 7) |
           static_cast<uint32_t>(b[3] & 0x7Fu);
}

uint32_t readBigEndian32(const unsigned char* b) {
    return (static_cast<uint32_t>(b[0]) << 24) |
           (static_cast<uint32_t>(b[1]) << 16) |
           (static_cast<uint32_t>(b[2]) << 8) |
           static_cast<uint32_t>(b[3]);
}

uint32_t readBigEndian24(const unsigned char* b) {
    return (static_cast<uint32_t>(b[0]) << 16) |
           (static_cast<uint32_t>(b[1]) << 8) |
           static_cast<uint32_t>(b[2]);
}

uint32_t readLittleEndian32(const unsigned char* b) {
    return static_cast<uint32_t>(b[0]) |
           (static_cast<uint32_t>(b[1]) << 8) |
           (static_cast<uint32_t>(b[2]) << 16) |
           (static_cast<uint32_t>(b[3]) << 24);
}

uint16_t readLittleEndian16(const unsigned char* b) {
    return static_cast<uint16_t>(b[0]) |
           (static_cast<uint16_t>(b[1]) << 8);
}

bool isValidFrameChar(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

bool isValidFrameId4(const unsigned char* b) {
    return isValidFrameChar(b[0]) && isValidFrameChar(b[1]) &&
           isValidFrameChar(b[2]) && isValidFrameChar(b[3]);
}

const char* lookupId3v1Genre(int idx) {
    static constexpr const char* kGenres[] = {
        "Blues", "Classic Rock", "Country", "Dance", "Disco", "Funk", "Grunge", "Hip-Hop",
        "Jazz", "Metal", "New Age", "Oldies", "Other", "Pop", "R&B", "Rap",
        "Reggae", "Rock", "Techno", "Industrial", "Alternative", "Ska", "Death Metal", "Pranks",
        "Soundtrack", "Euro-Techno", "Ambient", "Trip-Hop", "Vocal", "Jazz+Funk", "Fusion", "Trance",
        "Classical", "Instrumental", "Acid", "House", "Game", "Sound Clip", "Gospel", "Noise",
        "AlternRock", "Bass", "Soul", "Punk", "Space", "Meditative", "Instrumental Pop", "Instrumental Rock",
        "Ethnic", "Gothic", "Darkwave", "Techno-Industrial", "Electronic", "Pop-Folk", "Eurodance", "Dream",
        "Southern Rock", "Comedy", "Cult", "Gangsta", "Top 40", "Christian Rap", "Pop/Funk", "Jungle",
        "Native American", "Cabaret", "New Wave", "Psychedelic", "Rave", "Showtunes", "Trailer", "Lo-Fi",
        "Tribal", "Acid Punk", "Acid Jazz", "Polka", "Retro", "Musical", "Rock & Roll", "Hard Rock"
    };
    const int count = static_cast<int>(sizeof(kGenres) / sizeof(kGenres[0]));
    if (idx >= 0 && idx < count) {
        return kGenres[idx];
    }
    return "";
}

// Chuẩn hóa tên thể loại từ dạng mã số ID3v1/v2 như "(13)", "(13)Pop" hoặc "13"
std::string normalizeGenre(std::string raw) {
    raw = trimNullAndSpace(raw);
    if (raw.empty()) {
        return "";
    }

    // Dạng "(13)" hoặc "(13)Pop" trong ID3v2
    if (raw.size() >= 3 && raw.front() == '(') {
        const size_t closePos = raw.find(')');
        if (closePos != std::string::npos && closePos > 1) {
            bool allDigits = true;
            for (size_t i = 1; i < closePos; ++i) {
                if (!std::isdigit(static_cast<unsigned char>(raw[i]))) {
                    allDigits = false;
                    break;
                }
            }
            if (allDigits) {
                const std::string tail = trimNullAndSpace(raw.substr(closePos + 1));
                if (!tail.empty()) {
                    return tail;
                }
                const int code = std::atoi(raw.substr(1, closePos - 1).c_str());
                const char* mapped = lookupId3v1Genre(code);
                if (mapped[0] != '\0') {
                    return std::string(mapped);
                }
            }
        }
    }

    // Chuỗi toàn chữ số như "13"
    bool onlyDigits = true;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(raw[i]))) {
            onlyDigits = false;
            break;
        }
    }
    if (onlyDigits) {
        const int code = std::atoi(raw.c_str());
        const char* mapped = lookupId3v1Genre(code);
        if (mapped[0] != '\0') {
            return std::string(mapped);
        }
    }

    return raw;
}

// Lọc 4 chữ số năm đầu tiên từ các chuỗi ngày tháng dạng "2001-05-12" hoặc "2001"
std::string extractYear4(const std::string& raw) {
    if (raw.size() < 4) {
        return "";
    }
    for (size_t i = 0; i + 3 < raw.size(); ++i) {
        if (std::isdigit(static_cast<unsigned char>(raw[i])) &&
            std::isdigit(static_cast<unsigned char>(raw[i + 1])) &&
            std::isdigit(static_cast<unsigned char>(raw[i + 2])) &&
            std::isdigit(static_cast<unsigned char>(raw[i + 3]))) {
            return raw.substr(i, 4);
        }
    }
    return "";
}

// Tìm vị trí bắt đầu dữ liệu ảnh nhúng trong frame PIC (v2.2) hoặc APIC (v2.3/v2.4)
// Cấu trúc frame ảnh: [encoding] -> [format 3B hoặc MIME\0] -> [picture type 1B] -> [description\0] -> [bytes ảnh]
bool locateCoverImageSlice(const unsigned char* payload,
                           size_t len,
                           bool isV22Pic,
                           size_t& outImgOffset,
                           std::string& outExt) {
    if (payload == nullptr || len < 16) {
        return false;
    }

    const unsigned char enc = payload[0];
    size_t pos = 1;

    std::string hintExt;
    if (isV22Pic) {
        if (pos + 3 > len) return false;
        std::string fmt(reinterpret_cast<const char*>(payload + pos), 3);
        fmt = toUpperAsciiMeta(fmt);
        if (fmt == "PNG") hintExt = ".png";
        else if (fmt == "JPG" || fmt == "JPE") hintExt = ".jpg";
        pos += 3;
    } else {
        size_t mimeEnd = pos;
        while (mimeEnd < len && payload[mimeEnd] != '\0') {
            mimeEnd++;
        }
        if (mimeEnd >= len) return false;
        const std::string mime = toLowerAsciiMeta(std::string(reinterpret_cast<const char*>(payload + pos), mimeEnd - pos));
        if (mime.find("png") != std::string::npos) hintExt = ".png";
        else if (mime.find("jpeg") != std::string::npos || mime.find("jpg") != std::string::npos) hintExt = ".jpg";
        pos = mimeEnd + 1;
    }

    // Bỏ qua 1 byte loại ảnh (ví dụ 0x03 = Front Cover)
    if (pos >= len) return false;
    pos += 1;

    // Bỏ qua chuỗi mô tả kết thúc bằng null (riêng UTF-16 kết thúc bằng 2 byte 0x00)
    if (enc == 1 || enc == 2) {
        while (pos + 1 < len) {
            if (payload[pos] == 0x00 && payload[pos + 1] == 0x00) {
                pos += 2;
                break;
            }
            pos += 2;
        }
    } else {
        while (pos < len && payload[pos] != 0x00) {
            pos++;
        }
        if (pos < len) pos++;
    }

    // Dò thêm magic byte JPEG/PNG quanh offset tính được để phòng tool ghi thiếu/thừa BOM trong description
    const size_t scanStart = (pos > 8) ? (pos - 2) : 1;
    const size_t scanLimit = std::min(len, pos + 256);

    for (size_t i = scanStart; i + 4 < scanLimit; ++i) {
        if (payload[i] == 0xFF && payload[i + 1] == 0xD8 && payload[i + 2] == 0xFF) {
            outImgOffset = i;
            outExt = ".jpg";
            return true;
        }
        if (payload[i] == 0x89 && payload[i + 1] == 0x50 && payload[i + 2] == 0x4E && payload[i + 3] == 0x47) {
            outImgOffset = i;
            outExt = ".png";
            return true;
        }
    }

    if (pos + 8 < len && !hintExt.empty()) {
        outImgOffset = pos;
        outExt = hintExt;
        return true;
    }
    return false;
}

// Chuẩn ID3v2.4 dùng synchsafe cho frame size nhưng nhiều phần mềm cũ lại ghi big-endian thường;
// thử kiểm tra cả hai cách xem cách nào hạ cánh đúng vào frame ID hợp lệ tiếp theo hoặc vùng padding
uint32_t chooseV24FrameSize(const unsigned char* tagBuf, size_t tagLen, size_t framePos) {
    const uint32_t syncSize = readSynchsafe32(tagBuf + framePos + 4);
    const uint32_t rawSize  = readBigEndian32(tagBuf + framePos + 4);

    if (syncSize == rawSize) {
        return syncSize;
    }

    auto landsCleanly = [&](uint32_t sz) -> bool {
        if (sz == 0 || framePos + 10 + static_cast<size_t>(sz) > tagLen) {
            return false;
        }
        const size_t nextPos = framePos + 10 + static_cast<size_t>(sz);
        if (nextPos == tagLen || tagBuf[nextPos] == 0x00) {
            return true;
        }
        return (nextPos + 10 <= tagLen) && isValidFrameId4(tagBuf + nextPos);
    };

    if (landsCleanly(syncSize)) return syncSize;
    if (landsCleanly(rawSize)) return rawSize;
    return syncSize;
}

// Quét tối đa 16 KB sau phần tag để tìm frame header MPEG đầu tiên (sync 11 bit = 1) lấy bitrate, sample rate, kênh
void parseMp3AudioHeader(std::ifstream& in, uint64_t audioStartOffset, uint64_t fileSize, AudioMetadata& meta) {
    if (audioStartOffset >= fileSize) {
        return;
    }
    const size_t scanBytes = static_cast<size_t>(std::min<uint64_t>(16384, fileSize - audioStartOffset));
    if (scanBytes < 4) {
        return;
    }

    std::unique_ptr<unsigned char[]> buf(new unsigned char[scanBytes]);
    in.clear();
    in.seekg(static_cast<std::streamoff>(audioStartOffset), std::ios::beg);
    in.read(reinterpret_cast<char*>(buf.get()), static_cast<std::streamsize>(scanBytes));
    const size_t actuallyRead = static_cast<size_t>(in.gcount());
    if (actuallyRead < 4) {
        return;
    }

    // Bảng bitrate chuẩn MPEG-1 Layer III (vIdx = 3, layerIdx = 1)
    static constexpr int kBitratesMpeg1L3[16] = {
        0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0
    };
    // Bảng bitrate chuẩn MPEG-2/2.5 Layer III
    static constexpr int kBitratesMpeg2L3[16] = {
        0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0
    };
    static constexpr int kSampleRatesMpeg1[4]   = {44100, 48000, 32000, 0};
    static constexpr int kSampleRatesMpeg2[4]   = {22050, 24000, 16000, 0};
    static constexpr int kSampleRatesMpeg25[4]  = {11025, 12000, 8000, 0};

    for (size_t i = 0; i + 3 < actuallyRead; ++i) {
        const unsigned char b0 = buf[i];
        const unsigned char b1 = buf[i + 1];
        if (b0 != 0xFFu || (b1 & 0xE0u) != 0xE0u) {
            continue;
        }

        const unsigned char b2 = buf[i + 2];
        const unsigned char b3 = buf[i + 3];

        const int versionBits = (b1 >> 3) & 0x03;
        const int layerBits   = (b1 >> 1) & 0x03;
        const int bitrateIdx  = (b2 >> 4) & 0x0F;
        const int srIdx       = (b2 >> 2) & 0x03;
        const int chMode      = (b3 >> 6) & 0x03;

        if (versionBits == 1 || layerBits == 0 || bitrateIdx == 0 || bitrateIdx == 15 || srIdx == 3) {
            continue;
        }

        int sr = 0;
        if (versionBits == 3) sr = kSampleRatesMpeg1[srIdx];
        else if (versionBits == 2) sr = kSampleRatesMpeg2[srIdx];
        else sr = kSampleRatesMpeg25[srIdx];

        int br = 0;
        if (layerBits == 1) { // Layer III (MP3)
            br = (versionBits == 3) ? kBitratesMpeg1L3[bitrateIdx] : kBitratesMpeg2L3[bitrateIdx];
        } else {
            br = kBitratesMpeg1L3[bitrateIdx];
        }

        if (sr > 0 && br > 0) {
            meta.bitrateKbps  = br;
            meta.sampleRateHz = sr;
            meta.channels     = (chMode == 3) ? 1 : 2;
            return;
        }
    }
}

// Đọc cấu trúc RIFF/WAVE: chunk "fmt " chứa thông số âm thanh, còn "LIST"/"INFO" chứa metadata văn bản
void parseWavMetadata(std::ifstream& in, uint64_t fileSize, AudioMetadata& meta) {
    meta.format = "WAV";
    if (fileSize < 12) {
        return;
    }

    unsigned char hdr[12]{};
    in.clear();
    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(hdr), 12);
    if (in.gcount() != 12 || std::memcmp(hdr, "RIFF", 4) != 0 || std::memcmp(hdr + 8, "WAVE", 4) != 0) {
        return;
    }

    uint64_t pos = 12;
    while (pos + 8 <= fileSize) {
        unsigned char chunkHdr[8]{};
        in.seekg(static_cast<std::streamoff>(pos), std::ios::beg);
        in.read(reinterpret_cast<char*>(chunkHdr), 8);
        if (in.gcount() != 8) {
            break;
        }

        const uint32_t chunkSize = readLittleEndian32(chunkHdr + 4);
        const uint64_t payloadPos = pos + 8;
        if (payloadPos + chunkSize > fileSize) {
            break;
        }

        if (std::memcmp(chunkHdr, "fmt ", 4) == 0 && chunkSize >= 16) {
            unsigned char fmtBuf[16]{};
            in.read(reinterpret_cast<char*>(fmtBuf), 16);
            if (in.gcount() == 16) {
                meta.channels     = static_cast<int>(readLittleEndian16(fmtBuf + 2));
                meta.sampleRateHz = static_cast<int>(readLittleEndian32(fmtBuf + 4));
                const uint32_t byteRate = readLittleEndian32(fmtBuf + 8);
                meta.bitrateKbps  = static_cast<int>((byteRate * 8u) / 1000u);
            }
        } else if (std::memcmp(chunkHdr, "LIST", 4) == 0 && chunkSize >= 4 && chunkSize <= 65536) {
            std::unique_ptr<unsigned char[]> listBuf(new unsigned char[chunkSize]);
            in.read(reinterpret_cast<char*>(listBuf.get()), static_cast<std::streamsize>(chunkSize));
            if (static_cast<uint32_t>(in.gcount()) == chunkSize && std::memcmp(listBuf.get(), "INFO", 4) == 0) {
                uint32_t p = 4;
                while (p + 8 <= chunkSize) {
                    const uint32_t subSize = readLittleEndian32(listBuf.get() + p + 4);
                    if (p + 8 + subSize > chunkSize) {
                        break;
                    }
                    const std::string val = trimNullAndSpace(std::string(
                        reinterpret_cast<const char*>(listBuf.get() + p + 8), subSize));
                    if (!val.empty()) {
                        if (std::memcmp(listBuf.get() + p, "INAM", 4) == 0 && meta.title.empty()) meta.title = val;
                        else if (std::memcmp(listBuf.get() + p, "IART", 4) == 0 && meta.artist.empty()) meta.artist = val;
                        else if (std::memcmp(listBuf.get() + p, "IPRD", 4) == 0 && meta.album.empty()) meta.album = val;
                        else if (std::memcmp(listBuf.get() + p, "IGNR", 4) == 0 && meta.genre.empty()) meta.genre = val;
                        else if (std::memcmp(listBuf.get() + p, "ICRD", 4) == 0 && meta.year.empty()) meta.year = extractYear4(val);
                    }
                    // RIFF quy định mọi subchunk có kích thước lẻ phải đệm thêm 1 byte cho chẵn 2 byte
                    p += 8 + subSize + (subSize & 1u);
                }
            }
        }

        pos = payloadPos + chunkSize + (chunkSize & 1u);
    }
}

// Đọc gộp metadata MP3 và ảnh bìa trong 1 lượt: ID3v2 ở đầu file -> fallback ID3v1 128B cuối -> MP3 audio header
bool parseMp3All(std::ifstream& in,
                 uint64_t fileSize,
                 AudioMetadata* outMeta,
                 std::unique_ptr<unsigned char[]>* outCoverData,
                 int* outCoverSize,
                 std::string* outCoverExt) {
    if (outMeta != nullptr) {
        outMeta->format = "MP3";
    }
    if (fileSize < 10) {
        return false;
    }

    unsigned char hdr[10]{};
    in.clear();
    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(hdr), 10);
    if (in.gcount() != 10) {
        return false;
    }

    uint64_t audioStartOffset = 0;
    bool foundCover = false;
    std::string fallbackBand;

    if (std::memcmp(hdr, "ID3", 3) == 0 && hdr[3] >= 2 && hdr[3] <= 4) {
        const uint8_t majorVer = hdr[3];
        const uint8_t flags = hdr[5];
        const uint32_t tagSize = readSynchsafe32(hdr + 6);
        const uint64_t cappedTagBytes = std::min<uint64_t>(tagSize, fileSize > 10 ? (fileSize - 10) : 0);
        audioStartOffset = 10 + cappedTagBytes;

        // Giới hạn buffer tối đa 8 MB tag phòng trường hợp file hỏng khai báo kích thước khổng lồ
        const size_t bufLen = static_cast<size_t>(std::min<uint64_t>(cappedTagBytes, 8u * 1024u * 1024u));
        if (bufLen > 10) {
            std::unique_ptr<unsigned char[]> tagBuf(new unsigned char[bufLen]);
            in.read(reinterpret_cast<char*>(tagBuf.get()), static_cast<std::streamsize>(bufLen));
            const size_t actuallyRead = static_cast<size_t>(in.gcount());

            size_t pos = 0;
            // Bỏ qua Extended Header nếu bật cờ bit 6
            if ((flags & 0x40u) != 0 && actuallyRead >= 4) {
                const uint32_t extSize = (majorVer == 4)
                    ? readSynchsafe32(tagBuf.get())
                    : (4u + readBigEndian32(tagBuf.get()));
                if (extSize > 0 && extSize < actuallyRead) {
                    pos = extSize;
                }
            }

            if (majorVer == 2) {
                // ID3v2.2: header mỗi frame dài 6 byte (3 byte ID + 3 byte size)
                while (pos + 6 <= actuallyRead) {
                    if (tagBuf[pos] == 0x00) {
                        break;
                    }
                    const uint32_t fsize = readBigEndian24(tagBuf.get() + pos + 3);
                    if (fsize == 0 || pos + 6 + fsize > actuallyRead) {
                        break;
                    }
                    const unsigned char* fid = tagBuf.get() + pos;
                    const unsigned char* fdata = tagBuf.get() + pos + 6;

                    if (outMeta != nullptr) {
                        if (std::memcmp(fid, "TT2", 3) == 0 && outMeta->title.empty()) {
                            outMeta->title = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TP1", 3) == 0 && outMeta->artist.empty()) {
                            outMeta->artist = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TP2", 3) == 0 && fallbackBand.empty()) {
                            fallbackBand = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TAL", 3) == 0 && outMeta->album.empty()) {
                            outMeta->album = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TCO", 3) == 0 && outMeta->genre.empty()) {
                            outMeta->genre = normalizeGenre(decodeId3TextPayload(fdata, fsize));
                        } else if (std::memcmp(fid, "TYE", 3) == 0 && outMeta->year.empty()) {
                            outMeta->year = extractYear4(decodeId3TextPayload(fdata, fsize));
                        }
                    }

                    if (std::memcmp(fid, "PIC", 3) == 0 && !foundCover) {
                        size_t imgOff = 0;
                        std::string ext;
                        if (locateCoverImageSlice(fdata, fsize, true, imgOff, ext) && imgOff < fsize) {
                            const size_t imgBytes = fsize - imgOff;
                            if (imgBytes > 16 && imgBytes <= static_cast<size_t>(kMaxCoverBytes)) {
                                foundCover = true;
                                if (outMeta != nullptr) outMeta->hasCoverArt = true;
                                if (outCoverData != nullptr && outCoverSize != nullptr && outCoverExt != nullptr) {
                                    outCoverData->reset(new unsigned char[imgBytes]);
                                    std::memcpy(outCoverData->get(), fdata + imgOff, imgBytes);
                                    *outCoverSize = static_cast<int>(imgBytes);
                                    *outCoverExt = ext;
                                }
                            }
                        }
                    }

                    pos += 6 + fsize;
                }
            } else {
                // ID3v2.3 / ID3v2.4: header mỗi frame dài 10 byte
                while (pos + 10 <= actuallyRead) {
                    if (tagBuf[pos] == 0x00) {
                        break;
                    }
                    const uint32_t fsize = (majorVer == 4)
                        ? chooseV24FrameSize(tagBuf.get(), actuallyRead, pos)
                        : readBigEndian32(tagBuf.get() + pos + 4);
                    if (fsize == 0 || pos + 10 + fsize > actuallyRead) {
                        break;
                    }

                    const unsigned char* fid = tagBuf.get() + pos;
                    const unsigned char* fdata = tagBuf.get() + pos + 10;

                    if (outMeta != nullptr) {
                        if (std::memcmp(fid, "TIT2", 4) == 0 && outMeta->title.empty()) {
                            outMeta->title = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TPE1", 4) == 0 && outMeta->artist.empty()) {
                            outMeta->artist = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TPE2", 4) == 0 && fallbackBand.empty()) {
                            fallbackBand = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TALB", 4) == 0 && outMeta->album.empty()) {
                            outMeta->album = decodeId3TextPayload(fdata, fsize);
                        } else if (std::memcmp(fid, "TCON", 4) == 0 && outMeta->genre.empty()) {
                            outMeta->genre = normalizeGenre(decodeId3TextPayload(fdata, fsize));
                        } else if ((std::memcmp(fid, "TDRC", 4) == 0 || std::memcmp(fid, "TYER", 4) == 0) &&
                                   outMeta->year.empty()) {
                            outMeta->year = extractYear4(decodeId3TextPayload(fdata, fsize));
                        }
                    }

                    if (std::memcmp(fid, "APIC", 4) == 0 && !foundCover) {
                        size_t imgOff = 0;
                        std::string ext;
                        if (locateCoverImageSlice(fdata, fsize, false, imgOff, ext) && imgOff < fsize) {
                            const size_t imgBytes = fsize - imgOff;
                            if (imgBytes > 16 && imgBytes <= static_cast<size_t>(kMaxCoverBytes)) {
                                foundCover = true;
                                if (outMeta != nullptr) outMeta->hasCoverArt = true;
                                if (outCoverData != nullptr && outCoverSize != nullptr && outCoverExt != nullptr) {
                                    outCoverData->reset(new unsigned char[imgBytes]);
                                    std::memcpy(outCoverData->get(), fdata + imgOff, imgBytes);
                                    *outCoverSize = static_cast<int>(imgBytes);
                                    *outCoverExt = ext;
                                }
                            }
                        }
                    }

                    pos += 10 + fsize;
                }
            }
        }
    }

    if (outMeta != nullptr) {
        // Nếu thiếu TPE1/TP1 (ca sĩ chính) thì dùng tạm TPE2/TP2 (album artist / band)
        if (outMeta->artist.empty() && !fallbackBand.empty()) {
            outMeta->artist = fallbackBand;
        }

        // Nếu ID3v2 chưa có hoặc thiếu trường nào thì đọc bổ sung từ khối ID3v1 ở 128 byte cuối file
        if (fileSize >= 128) {
            unsigned char tail[128]{};
            in.clear();
            in.seekg(static_cast<std::streamoff>(fileSize - 128), std::ios::beg);
            in.read(reinterpret_cast<char*>(tail), 128);
            if (in.gcount() == 128 && std::memcmp(tail, "TAG", 3) == 0) {
                if (outMeta->title.empty())  outMeta->title  = decodeLatin1ToUtf8(tail + 3, 30);
                if (outMeta->artist.empty()) outMeta->artist = decodeLatin1ToUtf8(tail + 33, 30);
                if (outMeta->album.empty())  outMeta->album  = decodeLatin1ToUtf8(tail + 63, 30);
                if (outMeta->year.empty())   outMeta->year   = extractYear4(decodeLatin1ToUtf8(tail + 93, 4));
                if (outMeta->genre.empty()) {
                    const char* g = lookupId3v1Genre(static_cast<int>(tail[127]));
                    if (g[0] != '\0') outMeta->genre = g;
                }
            }
        }

        parseMp3AudioHeader(in, audioStartOffset, fileSize, *outMeta);
    }

    return foundCover;
}

} // namespace

// Điểm vào đọc metadata văn bản và thông số audio dựa theo phần mở rộng .wav / .mp3
AudioMetadata readAudioMetadata(const std::string& utf8FilePath) {
    AudioMetadata meta;
    if (utf8FilePath.empty()) {
        return meta;
    }

    const fs::path p = utf8ToPathMeta(utf8FilePath);
    std::error_code ec;
    if (!fs::exists(p, ec) || !fs::is_regular_file(p, ec)) {
        return meta;
    }

    const uint64_t fileSize = fs::file_size(p, ec);
    if (ec || fileSize == 0) {
        return meta;
    }

    std::ifstream in(p, std::ios::binary);
    if (!in.is_open()) {
        return meta;
    }

    const std::string ext = toLowerAsciiMeta(p.extension().string());
    if (ext == ".wav") {
        parseWavMetadata(in, fileSize, meta);
    } else if (ext == ".mp3") {
        parseMp3All(in, fileSize, &meta, nullptr, nullptr, nullptr);
    }
    return meta;
}

// Điểm vào tách riêng dữ liệu ảnh bìa nhúng cho UI (hiện chỉ hỗ trợ tag ID3 của file .mp3)
bool extractCoverArt(const std::string& utf8FilePath,
                     std::unique_ptr<unsigned char[]>& outData,
                     int& outSize,
                     std::string& outExt) {
    outData.reset();
    outSize = 0;
    outExt.clear();

    if (utf8FilePath.empty()) {
        return false;
    }

    const fs::path p = utf8ToPathMeta(utf8FilePath);
    std::error_code ec;
    if (!fs::exists(p, ec) || !fs::is_regular_file(p, ec)) {
        return false;
    }

    const uint64_t fileSize = fs::file_size(p, ec);
    if (ec || fileSize < 16) {
        return false;
    }

    const std::string ext = toLowerAsciiMeta(p.extension().string());
    if (ext != ".mp3") {
        return false;
    }

    std::ifstream in(p, std::ios::binary);
    if (!in.is_open()) {
        return false;
    }

    return parseMp3All(in, fileSize, nullptr, &outData, &outSize, &outExt);
}

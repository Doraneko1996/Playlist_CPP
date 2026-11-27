// ============================================================================
// FILE: main.cpp
// MỤC ĐÍCH: Giao diện đồ họa Raylib theo ngôn ngữ thiết kế Material Design 3
//           (Material You): phân tầng bề mặt theo sắc độ (Tonal Elevation),
//           chuyển đổi mượt Dark/Light Theme, State Layers (hover 8% / press 12%),
//           nút Play/Pause FAB biến hình, thanh trượt M3 có bóng giá trị nổi,
//           Filter Chips tương tác, Snackbar M3 và phát nhạc thật (.mp3 / .wav).
//
// GHI CHÚ DÀNH CHO NGƯỜI MỚI HỌC C++:
// - Toàn bộ dữ liệu bài hát trong chương trình ĐỀU đi qua lớp `Playlist`
//   (sử dụng con trỏ thuần `SongNode*`), KHÔNG dùng `std::vector` hay `std::list`.
// ============================================================================

#include "AudioMetadata.h"
#include "FileDialog.h"
#include "Playlist.h"
#include "SongNode.h"

#include "raylib.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

namespace {

constexpr int kInitWinWidth  = 1180;
constexpr int kInitWinHeight = 720;

// ============================================================================
// HỆ THỐNG MÀU CHUẨN MATERIAL DESIGN 3 (HCT-DERIVED SAGE/TEAL DARK & LIGHT)
// ============================================================================
struct M3Theme {
    Color surface;
    Color surfaceLow;
    Color surfaceContainer;
    Color surfaceHigh;
    Color surfaceHighest;

    Color primary;
    Color onPrimary;
    Color primaryContainer;
    Color onPrimaryContainer;

    Color secondaryContainer;
    Color onSecondaryContainer;

    Color tertiaryContainer;
    Color onTertiaryContainer;

    Color onSurface;
    Color onSurfaceVariant;
    Color outline;
    Color outlineVariant;

    Color error;
    Color errorContainer;
    Color onErrorContainer;

    Color inverseSurface;
    Color inverseOnSurface;
    Color shadow;
};

constexpr M3Theme kM3Dark = {
    {17, 20, 18, 255},     // surface            #111412
    {25, 28, 26, 255},     // surfaceLow         #191C1A
    {29, 32, 30, 255},     // surfaceContainer   #1D201E
    {39, 43, 41, 255},     // surfaceHigh        #272B29
    {50, 54, 51, 255},     // surfaceHighest     #323633

    {134, 214, 182, 255},  // primary            #86D6B6
    {0, 56, 40, 255},      // onPrimary          #003828
    {22, 79, 63, 255},     // primaryContainer   #164F3F
    {166, 242, 210, 255},  // onPrimaryContainer #A6F2D2

    {52, 75, 67, 255},     // secondaryContainer   #344B43
    {208, 232, 222, 255},  // onSecondaryContainer #D0E8DE

    {59, 72, 91, 255},     // tertiaryContainer   #3B485B
    {214, 227, 247, 255},  // onTertiaryContainer #D6E3F7

    {225, 227, 224, 255},  // onSurface          #E1E3E0
    {191, 201, 195, 255},  // onSurfaceVariant   #BFC9C3
    {137, 147, 141, 255},  // outline            #89938D
    {63, 73, 68, 255},     // outlineVariant     #3F4944

    {255, 180, 171, 255},  // error              #FFB4AB
    {147, 0, 10, 255},     // errorContainer     #93000A
    {255, 218, 214, 255},  // onErrorContainer   #FFDAD6

    {225, 227, 224, 255},  // inverseSurface     #E1E3E0
    {45, 49, 47, 255},     // inverseOnSurface   #2D312F
    {0, 0, 0, 68}          // shadow
};

constexpr M3Theme kM3Light = {
    {245, 251, 247, 255},  // surface            #F5FBF7
    {239, 245, 241, 255},  // surfaceLow         #EFF5F1
    {233, 239, 235, 255},  // surfaceContainer   #E9EFEB
    {227, 234, 230, 255},  // surfaceHigh        #E3EAE6
    {221, 228, 224, 255},  // surfaceHighest     #DDE4E0

    {25, 107, 84, 255},    // primary            #196B54
    {255, 255, 255, 255},  // onPrimary          #FFFFFF
    {166, 242, 210, 255},  // primaryContainer   #A6F2D2
    {0, 33, 23, 255},      // onPrimaryContainer #002117

    {208, 232, 222, 255},  // secondaryContainer   #D0E8DE
    {12, 31, 25, 255},     // onSecondaryContainer #0C1F19

    {214, 227, 247, 255},  // tertiaryContainer   #D6E3F7
    {17, 28, 43, 255},     // onTertiaryContainer #111C2B

    {23, 29, 26, 255},     // onSurface          #171D1A
    {63, 73, 68, 255},     // onSurfaceVariant   #3F4944
    {111, 121, 116, 255},  // outline            #6F7974
    {191, 201, 195, 255},  // outlineVariant     #BFC9C3

    {186, 26, 26, 255},    // error              #BA1A1A
    {255, 218, 214, 255},  // errorContainer     #FFDAD6
    {65, 0, 2, 255},       // onErrorContainer   #410002

    {45, 49, 47, 255},     // inverseSurface     #2D312F
    {239, 241, 238, 255},  // inverseOnSurface   #EFF1EE
    {0, 0, 0, 28}          // shadow
};

Color colorWithAlpha(Color c, unsigned char alpha) {
    c.a = alpha;
    return c;
}

float cornerRoundness(Rectangle r, float radiusPx) {
    const float minSide = std::max(1.0f, std::min(r.width, r.height));
    return std::min(1.0f, (2.0f * radiusPx) / minSide);
}

// Vẽ lớp trạng thái chuẩn Material Design 3 (8% hover / 12% pressed)
void drawM3StateLayer(Rectangle r, float radiusPx, Color ink, bool hovered, bool pressed) {
    if (!hovered && !pressed) return;
    const unsigned char alpha = pressed ? 31 : 20; // 12% vs 8%
    DrawRectangleRounded(r, cornerRoundness(r, radiusPx), 12, colorWithAlpha(ink, alpha));
}

void drawM3CircleStateLayer(Vector2 center, float radius, Color ink, bool hovered, bool pressed) {
    if (!hovered && !pressed) return;
    const unsigned char alpha = pressed ? 31 : 20;
    DrawCircleV(center, radius, colorWithAlpha(ink, alpha));
}

// ============================================================================
// PHẦN 1: TẠO ÂM THANH .WAV MẪU BẰNG CODE C++ (KHÔNG CẦN TẢI NHẠC NGOÀI)
// ============================================================================
struct NoteEvent {
    double freqHz;
    double durationS;
};

void writeLe32(std::ofstream& out, uint32_t value) {
    uint8_t bytes[4] = {
        static_cast<uint8_t>(value & 0xFFu),
        static_cast<uint8_t>((value >> 8) & 0xFFu),
        static_cast<uint8_t>((value >> 16) & 0xFFu),
        static_cast<uint8_t>((value >> 24) & 0xFFu)
    };
    out.write(reinterpret_cast<const char*>(bytes), 4);
}

void writeLe16(std::ofstream& out, uint16_t value) {
    uint8_t bytes[2] = {
        static_cast<uint8_t>(value & 0xFFu),
        static_cast<uint8_t>((value >> 8) & 0xFFu)
    };
    out.write(reinterpret_cast<const char*>(bytes), 2);
}

bool generateWavMelody(const fs::path& outputPath, const NoteEvent* notes, int noteCount) {
    if (notes == nullptr || noteCount <= 0) {
        return false;
    }

    constexpr uint32_t kSampleRate = 44100;
    constexpr uint16_t kChannels = 1;
    constexpr uint16_t kBitsPerSample = 16;
    constexpr double kPi = 3.14159265358979323846;

    uint32_t totalSamples = 0;
    for (int i = 0; i < noteCount; ++i) {
        totalSamples += static_cast<uint32_t>(notes[i].durationS * kSampleRate);
    }

    const uint32_t dataSize = totalSamples * kChannels * (kBitsPerSample / 8);
    const uint32_t riffSize = 36 + dataSize;

    std::ofstream out(outputPath, std::ios::binary);
    if (!out.is_open()) {
        return false;
    }

    out.write("RIFF", 4);
    writeLe32(out, riffSize);
    out.write("WAVE", 4);

    out.write("fmt ", 4);
    writeLe32(out, 16);
    writeLe16(out, 1);
    writeLe16(out, kChannels);
    writeLe32(out, kSampleRate);
    writeLe32(out, kSampleRate * kChannels * (kBitsPerSample / 8));
    writeLe16(out, kChannels * (kBitsPerSample / 8));
    writeLe16(out, kBitsPerSample);

    out.write("data", 4);
    writeLe32(out, dataSize);

    for (int i = 0; i < noteCount; ++i) {
        const uint32_t noteSamples = static_cast<uint32_t>(notes[i].durationS * kSampleRate);
        const double freq = notes[i].freqHz;

        for (uint32_t s = 0; s < noteSamples; ++s) {
            double sampleVal = 0.0;
            if (freq > 0.0) {
                const double t = static_cast<double>(s) / static_cast<double>(kSampleRate);
                const double progress = static_cast<double>(s) / static_cast<double>(noteSamples);

                double envelope = 1.0;
                if (t < 0.025) {
                    envelope = t / 0.025;
                } else {
                    envelope = std::exp(-2.6 * progress);
                }

                const double fundamental = std::sin(2.0 * kPi * freq * t);
                const double harmonic2 = 0.30 * std::sin(2.0 * kPi * (freq * 2.0) * t);
                const double harmonic3 = 0.10 * std::sin(2.0 * kPi * (freq * 3.0) * t);
                sampleVal = 0.42 * envelope * (fundamental + harmonic2 + harmonic3);
            }

            if (sampleVal > 1.0) sampleVal = 1.0;
            if (sampleVal < -1.0) sampleVal = -1.0;
            const int16_t pcm = static_cast<int16_t>(sampleVal * 32767.0);
            writeLe16(out, static_cast<uint16_t>(pcm));
        }
    }

    return out.good();
}

bool isSupportedAudioFile(const fs::path& p);

void ensureSampleMusicFiles(const fs::path& musicDir) {
    std::error_code ec;
    fs::create_directories(musicDir, ec);

    for (fs::directory_iterator it(musicDir, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        std::error_code fileEc;
        if (it->is_regular_file(fileEc) && isSupportedAudioFile(it->path())) {
            // Đã có sẵn ít nhất 1 file nhạc (.mp3/.wav) trong thư mục mẫu -> không tự sinh 3 file .wav cũ nữa
            return;
        }
    }

    const fs::path song1 = musicDir / "01_Giai_Dieu_Binh_Minh.wav";
    if (!fs::exists(song1, ec)) {
        const NoteEvent melody1[] = {
            {261.63, 0.45}, {329.63, 0.45}, {392.00, 0.45}, {523.25, 0.70},
            {440.00, 0.45}, {392.00, 0.45}, {329.63, 0.70}, {0.0,    0.20},
            {293.66, 0.45}, {349.23, 0.45}, {440.00, 0.45}, {587.33, 0.70},
            {523.25, 0.45}, {440.00, 0.45}, {392.00, 0.85}, {0.0,    0.20},
            {329.63, 0.45}, {392.00, 0.45}, {523.25, 0.55}, {659.25, 0.75},
            {587.33, 0.45}, {523.25, 0.90}
        };
        generateWavMelody(song1, melody1, static_cast<int>(sizeof(melody1) / sizeof(melody1[0])));
    }

    const fs::path song2 = musicDir / "02_Dem_Mua_LoFi.wav";
    if (!fs::exists(song2, ec)) {
        const NoteEvent melody2[] = {
            {220.00, 0.60}, {261.63, 0.60}, {329.63, 0.60}, {392.00, 0.90},
            {329.63, 0.55}, {293.66, 0.55}, {261.63, 0.85}, {0.0,    0.25},
            {196.00, 0.60}, {261.63, 0.60}, {329.63, 0.60}, {440.00, 0.90},
            {392.00, 0.55}, {329.63, 0.55}, {220.00, 1.00}, {0.0,    0.25},
            {261.63, 0.60}, {293.66, 0.60}, {220.00, 1.10}
        };
        generateWavMelody(song2, melody2, static_cast<int>(sizeof(melody2) / sizeof(melody2[0])));
    }

    const fs::path song3 = musicDir / "03_Nhip_Dieu_Vui_Tuoi.wav";
    if (!fs::exists(song3, ec)) {
        const NoteEvent melody3[] = {
            {392.00, 0.35}, {493.88, 0.35}, {587.33, 0.35}, {783.99, 0.55},
            {659.25, 0.35}, {587.33, 0.35}, {493.88, 0.55}, {0.0,    0.15},
            {329.63, 0.35}, {392.00, 0.35}, {493.88, 0.35}, {659.25, 0.55},
            {587.33, 0.35}, {493.88, 0.35}, {392.00, 0.60}, {0.0,    0.15},
            {440.00, 0.35}, {523.25, 0.35}, {659.25, 0.45}, {587.33, 0.45},
            {493.88, 0.45}, {392.00, 0.85}
        };
        generateWavMelody(song3, melody3, static_cast<int>(sizeof(melody3) / sizeof(melody3[0])));
    }
}

// ============================================================================
// PHẦN 2: TIỆN ÍCH CHUỖI, ĐƯỜNG DẪN UTF-8 & HỆ THỐNG FONT SẮC NÉT 1:1 HiDPI
// ============================================================================
struct SampleMeta {
    const char* fileName;
    const char* displayTitle;
};

constexpr SampleMeta kSampleList[] = {
    {"01_Giai_Dieu_Binh_Minh.wav", "Giai Điệu Bình Minh (Mẫu 1)"},
    {"02_Dem_Mua_LoFi.wav",        "Đêm Mưa Lo-Fi (Mẫu 2)"},
    {"03_Nhip_Dieu_Vui_Tuoi.wav",  "Nhịp Điệu Vui Tươi (Mẫu 3)"}
};

constexpr int   kFontSmPx    = 15; // trước là 13px
constexpr int   kFontBodyPx  = 17; // trước là 15px
constexpr int   kFontTitlePx = 27; // trước là 24px
constexpr float kFontSm      = static_cast<float>(kFontSmPx);
constexpr float kFontBody    = static_cast<float>(kFontBodyPx);
constexpr float kFontTitle   = static_cast<float>(kFontTitlePx);

struct UiFonts {
    Font smReg{};     // 15px Roboto Regular
    Font smBold{};    // 15px Roboto Medium
    Font bodyReg{};   // 17px Roboto Regular
    Font bodyBold{};  // 17px Roboto Medium
    Font titleBold{}; // 27px Roboto Bold
};

std::string toLowerAscii(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) {
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}

std::string toUpperAscii(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) {
        s[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[i])));
    }
    return s;
}

bool isSupportedAudioFile(const fs::path& p) {
    const std::string ext = toLowerAscii(p.extension().string());
    return ext == ".wav" || ext == ".mp3";
}

std::string cleanPathInput(std::string raw) {
    while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t' || raw.front() == '"' || raw.front() == '\'')) {
        raw.erase(raw.begin());
    }
    while (!raw.empty() && (raw.back() == ' ' || raw.back() == '\t' || raw.back() == '"' || raw.back() == '\'' || raw.back() == '\r' || raw.back() == '\n')) {
        raw.pop_back();
    }
    return raw;
}

std::string formatDuration(float seconds) {
    if (seconds < 0.0f) seconds = 0.0f;
    const int totalSec = static_cast<int>(seconds + 0.001f);
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
    return std::string(buf);
}

std::string pathToUtf8(const fs::path& p) {
#if defined(__cpp_char8_t)
    const std::u8string u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
#else
    return p.u8string();
#endif
}

fs::path utf8ToPath(const std::string& utf8) {
#if defined(__cpp_char8_t)
    const std::u8string u8(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size());
    return fs::path(u8);
#else
    return fs::u8path(utf8);
#endif
}

std::string extractDisplayTitle(const fs::path& filePath) {
    std::string stem = pathToUtf8(filePath.stem());
    for (size_t i = 0; i < stem.size(); ++i) {
        if (stem[i] == '_') {
            stem[i] = ' ';
        }
    }
    return stem.empty() ? pathToUtf8(filePath.filename()) : stem;
}

fs::path resolveAssetsDir() {
    std::error_code ec;
    const fs::path cwdAssets = fs::current_path(ec) / "assets";
    if (fs::exists(cwdAssets / "fonts", ec)) {
        return cwdAssets;
    }
    const fs::path exeDir = fs::path(GetApplicationDirectory());
    const fs::path nearExe = exeDir / "assets";
    if (fs::exists(nearExe / "fonts", ec)) {
        return nearExe;
    }
    return nearExe;
}

Font loadExactVietnameseFont(const fs::path& primaryPath, const fs::path& fallbackPath, int logicalPx, float dpiScale) {
    int codepoints[800];
    int count = 0;

    for (int cp = 0x0020; cp <= 0x007E && count < 800; ++cp) codepoints[count++] = cp;
    for (int cp = 0x00A0; cp <= 0x024F && count < 800; ++cp) codepoints[count++] = cp;
    for (int cp = 0x1E00; cp <= 0x1EFF && count < 800; ++cp) codepoints[count++] = cp;

    const int extra[] = {0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026};
    for (int cp : extra) {
        if (count < 800) codepoints[count++] = cp;
    }

    std::error_code ec;
    fs::path chosen = primaryPath;
    if (!fs::exists(chosen, ec)) {
        chosen = fallbackPath;
    }

    const int rasterPx = std::max(10, static_cast<int>(std::round(static_cast<float>(logicalPx) * dpiScale)));
    Font font{};
    if (fs::exists(chosen, ec)) {
        font = LoadFontEx(pathToUtf8(chosen).c_str(), rasterPx, codepoints, count);
    }

    if (font.texture.id == 0) {
        font = GetFontDefault();
    } else {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
    return font;
}

void unloadFontSafe(const Font& f) {
    if (f.texture.id != 0 && f.texture.id != GetFontDefault().texture.id) {
        UnloadFont(f);
    }
}

float measureVN(const Font& font, const std::string& text, float fontSize) {
    return MeasureTextEx(font, text.c_str(), fontSize, 0.0f).x;
}

std::string fitTextUTF8(const Font& font, const std::string& text, float fontSize, float maxWidth) {
    if (maxWidth <= 12.0f) return "...";
    if (measureVN(font, text, fontSize) <= maxWidth) {
        return text;
    }

    std::string trimmed = text;
    while (!trimmed.empty()) {
        trimmed.pop_back();
        while (!trimmed.empty() && ((static_cast<unsigned char>(trimmed.back()) & 0xC0u) == 0x80u)) {
            trimmed.pop_back();
        }
        std::string candidate = trimmed + "...";
        if (measureVN(font, candidate, fontSize) <= maxWidth) {
            return candidate;
        }
    }
    return "...";
}

void drawTextVN(const Font& font, const std::string& text, Vector2 pos, float fontSize, Color color) {
    const Vector2 snapped = {std::floor(pos.x + 0.5f), std::floor(pos.y + 0.5f)};
    DrawTextEx(font, text.c_str(), snapped, fontSize, 0.0f, color);
}

// Tạo texture ảnh bìa vuông 320x320 bo góc mượt từ ảnh nhúng (APIC/PIC)
Texture2D loadRoundedCoverTexture(const std::string& utf8FilePath) {
    std::unique_ptr<unsigned char[]> imgData;
    int imgSize = 0;
    std::string ext;
    if (!extractCoverArt(utf8FilePath, imgData, imgSize, ext) || imgSize <= 0 || !imgData) {
        return Texture2D{};
    }

    Image img = LoadImageFromMemory(ext.c_str(), imgData.get(), imgSize);
    if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
        if (img.data != nullptr) UnloadImage(img);
        return Texture2D{};
    }

    const int side = std::min(img.width, img.height);
    const Rectangle cropRect = {
        static_cast<float>((img.width - side) / 2),
        static_cast<float>((img.height - side) / 2),
        static_cast<float>(side),
        static_cast<float>(side)
    };
    ImageCrop(&img, cropRect);
    ImageResize(&img, 320, 320);
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);

    // Áp mặt nạ bo góc 38px có khử răng cưa mượt ở 4 góc ảnh 320x320
    Color* pixels = static_cast<Color*>(img.data);
    constexpr int kSize = 320;
    constexpr float kRad = 38.0f;
    for (int y = 0; y < kSize; ++y) {
        for (int x = 0; x < kSize; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            float cx = px;
            float cy = py;
            if (px < kRad) cx = kRad;
            else if (px > static_cast<float>(kSize) - kRad) cx = static_cast<float>(kSize) - kRad;
            if (py < kRad) cy = kRad;
            else if (py > static_cast<float>(kSize) - kRad) cy = static_cast<float>(kSize) - kRad;

            if (cx != px && cy != py) {
                const float dx = px - cx;
                const float dy = py - cy;
                const float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > kRad + 0.75f) {
                    pixels[y * kSize + x].a = 0;
                } else if (dist > kRad - 0.75f) {
                    const float t = (kRad + 0.75f - dist) / 1.5f;
                    const unsigned char oldA = pixels[y * kSize + x].a;
                    pixels[y * kSize + x].a = static_cast<unsigned char>(static_cast<float>(oldA) * std::clamp(t, 0.0f, 1.0f));
                }
            }
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    if (tex.id != 0) {
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    }
    return tex;
}

std::string buildSongRowSubtitle(const SongNode* song) {
    if (song == nullptr) {
        return "";
    }
    if (!song->artist.empty()) {
        if (!song->album.empty() && song->album != song->artist) {
            return song->artist + "  •  " + song->album;
        }
        return song->artist;
    }
    if (!song->album.empty()) {
        return song->album;
    }
    return pathToUtf8(utf8ToPath(song->filePath).filename());
}

std::string formatSampleRateKhz(int hz) {
    if (hz <= 0) return "";
    const int tenths = (hz + 50) / 100;
    if (tenths % 10 == 0) {
        return std::to_string(tenths / 10) + " kHz";
    }
    return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + " kHz";
}

// ============================================================================
// PHẦN 3: ICON VECTOR & THÀNH PHẦN MATERIAL DESIGN 3 (COMPONENTS)
// ============================================================================
void drawM3Card(Rectangle rect, float radiusPx, Color surfaceColor, Color shadowColor) {
    const float rnd = cornerRoundness(rect, radiusPx);
    DrawRectangleRounded({rect.x, rect.y + 3.0f, rect.width, rect.height}, rnd, 16, shadowColor);
    DrawRectangleRounded(rect, rnd, 16, surfaceColor);
}

void drawIconMusicNote(Vector2 c, float s, Color col) {
    const float yOff = 1.5f * s;
    DrawCircleV({c.x - 4.0f * s, c.y + 5.0f * s + yOff}, 3.2f * s, col);
    DrawCircleV({c.x + 5.0f * s, c.y + 3.5f * s + yOff}, 3.2f * s, col);
    DrawLineEx({c.x - 1.2f * s, c.y + 5.0f * s + yOff}, {c.x - 1.2f * s, c.y - 6.5f * s + yOff}, 2.0f * s, col);
    DrawLineEx({c.x + 7.8f * s, c.y + 3.5f * s + yOff}, {c.x + 7.8f * s, c.y - 8.0f * s + yOff}, 2.0f * s, col);
    DrawLineEx({c.x - 1.8f * s, c.y - 6.5f * s + yOff}, {c.x + 8.4f * s, c.y - 8.2f * s + yOff}, 2.8f * s, col);
}

void drawIconPlay(Vector2 c, float s, Color col) {
    DrawTriangle(
        {c.x - 4.2f * s, c.y - 6.8f * s},
        {c.x - 4.2f * s, c.y + 6.8f * s},
        {c.x + 6.6f * s, c.y},
        col
    );
}

void drawIconPause(Vector2 c, float s, Color col) {
    const float barW = 3.6f * s;
    const float barH = 13.6f * s;
    const float gap = 3.2f * s;
    const float topY = c.y - barH * 0.5f;
    DrawRectangleRounded({c.x - gap * 0.5f - barW, topY, barW, barH}, 0.4f, 4, col);
    DrawRectangleRounded({c.x + gap * 0.5f,        topY, barW, barH}, 0.4f, 4, col);
}

void drawIconSkipPrev(Vector2 c, float s, Color col) {
    DrawRectangleRounded({c.x - 7.0f * s, c.y - 6.0f * s, 2.3f * s, 12.0f * s}, 0.4f, 4, col);
    DrawTriangle(
        {c.x + 6.6f * s, c.y - 6.3f * s},
        {c.x - 3.4f * s, c.y},
        {c.x + 6.6f * s, c.y + 6.3f * s},
        col
    );
}

void drawIconSkipNext(Vector2 c, float s, Color col) {
    DrawRectangleRounded({c.x + 4.7f * s, c.y - 6.0f * s, 2.3f * s, 12.0f * s}, 0.4f, 4, col);
    DrawTriangle(
        {c.x - 6.6f * s, c.y - 6.3f * s},
        {c.x - 6.6f * s, c.y + 6.3f * s},
        {c.x + 3.4f * s, c.y},
        col
    );
}

void drawIconShuffle(Vector2 c, float s, Color col) {
    DrawLineEx({c.x - 7.5f * s, c.y + 4.2f * s}, {c.x - 2.0f * s, c.y + 4.2f * s}, 1.8f * s, col);
    DrawLineEx({c.x - 2.0f * s, c.y + 4.2f * s}, {c.x + 2.5f * s, c.y - 4.2f * s}, 1.8f * s, col);
    DrawLineEx({c.x + 2.5f * s, c.y - 4.2f * s}, {c.x + 7.2f * s, c.y - 4.2f * s}, 1.8f * s, col);

    DrawLineEx({c.x - 7.5f * s, c.y - 4.2f * s}, {c.x - 2.0f * s, c.y - 4.2f * s}, 1.8f * s, col);
    DrawLineEx({c.x - 2.0f * s, c.y - 4.2f * s}, {c.x + 2.5f * s, c.y + 4.2f * s}, 1.8f * s, col);
    DrawLineEx({c.x + 2.5f * s, c.y + 4.2f * s}, {c.x + 7.2f * s, c.y + 4.2f * s}, 1.8f * s, col);

    DrawTriangle({c.x + 8.4f * s, c.y - 4.2f * s}, {c.x + 4.6f * s, c.y - 7.0f * s}, {c.x + 4.6f * s, c.y - 1.4f * s}, col);
    DrawTriangle({c.x + 8.4f * s, c.y + 4.2f * s}, {c.x + 4.6f * s, c.y + 1.4f * s}, {c.x + 4.6f * s, c.y + 7.0f * s}, col);
}

void drawIconRepeat(Vector2 c, float s, Color col) {
    DrawLineEx({c.x - 6.0f * s, c.y - 4.5f * s}, {c.x + 5.5f * s, c.y - 4.5f * s}, 1.8f * s, col);
    DrawLineEx({c.x - 6.0f * s, c.y - 4.5f * s}, {c.x - 6.0f * s, c.y + 1.0f * s}, 1.8f * s, col);
    DrawTriangle({c.x + 8.2f * s, c.y - 4.5f * s}, {c.x + 4.2f * s, c.y - 7.3f * s}, {c.x + 4.2f * s, c.y - 1.7f * s}, col);

    DrawLineEx({c.x + 6.0f * s, c.y + 4.5f * s}, {c.x - 5.5f * s, c.y + 4.5f * s}, 1.8f * s, col);
    DrawLineEx({c.x + 6.0f * s, c.y + 4.5f * s}, {c.x + 6.0f * s, c.y - 1.0f * s}, 1.8f * s, col);
    DrawTriangle({c.x - 8.2f * s, c.y + 4.5f * s}, {c.x - 4.2f * s, c.y + 1.7f * s}, {c.x - 4.2f * s, c.y + 7.3f * s}, col);
}

void drawIconSpeaker(Vector2 c, float s, float vol, bool muted, Color col, Color errCol) {
    DrawRectangle(static_cast<int>(c.x - 7.5f * s), static_cast<int>(c.y - 3.0f * s),
                  static_cast<int>(3.6f * s), static_cast<int>(6.0f * s), col);
    DrawTriangle(
        {c.x - 4.2f * s, c.y - 3.0f * s},
        {c.x - 4.2f * s, c.y + 3.0f * s},
        {c.x + 1.5f * s, c.y - 6.5f * s},
        col
    );
    DrawTriangle(
        {c.x - 4.2f * s, c.y + 3.0f * s},
        {c.x + 1.5f * s, c.y + 6.5f * s},
        {c.x + 1.5f * s, c.y - 6.5f * s},
        col
    );

    if (muted || vol <= 0.01f) {
        DrawLineEx({c.x + 3.8f * s, c.y - 3.5f * s}, {c.x + 8.5f * s, c.y + 3.5f * s}, 1.8f * s, errCol);
        DrawLineEx({c.x + 8.5f * s, c.y - 3.5f * s}, {c.x + 3.8f * s, c.y + 3.5f * s}, 1.8f * s, errCol);
    } else {
        DrawRing({c.x + 2.0f * s, c.y}, 3.2f * s, 4.6f * s, -50.0f, 50.0f, 12, col);
        if (vol > 0.45f) {
            DrawRing({c.x + 2.0f * s, c.y}, 6.0f * s, 7.4f * s, -55.0f, 55.0f, 12, col);
        }
    }
}

void drawIconTrash(Vector2 c, float s, Color col) {
    DrawLineEx({c.x - 5.5f * s, c.y - 4.5f * s}, {c.x + 5.5f * s, c.y - 4.5f * s}, 1.8f * s, col);
    DrawLineEx({c.x - 2.2f * s, c.y - 6.8f * s}, {c.x + 2.2f * s, c.y - 6.8f * s}, 1.8f * s, col);
    DrawRectangleLinesEx({c.x - 4.2f * s, c.y - 3.2f * s, 8.4f * s, 9.6f * s}, 1.6f * s, col);
    DrawLineEx({c.x - 1.5f * s, c.y - 1.0f * s}, {c.x - 1.5f * s, c.y + 4.2f * s}, 1.3f * s, col);
    DrawLineEx({c.x + 1.5f * s, c.y - 1.0f * s}, {c.x + 1.5f * s, c.y + 4.2f * s}, 1.3f * s, col);
}

void drawIconFolder(Vector2 c, float s, Color col) {
    DrawRectangleRounded({c.x - 7.5f * s, c.y - 4.0f * s, 15.0f * s, 10.0f * s}, 0.2f, 4, col);
    DrawRectangleRounded({c.x - 7.5f * s, c.y - 6.2f * s, 7.0f * s, 3.5f * s}, 0.3f, 4, col);
}

void drawIconPlus(Vector2 c, float s, Color col) {
    DrawLineEx({c.x - 5.2f * s, c.y}, {c.x + 5.2f * s, c.y}, 1.9f * s, col);
    DrawLineEx({c.x, c.y - 5.2f * s}, {c.x, c.y + 5.2f * s}, 1.9f * s, col);
}

void drawIconCheck(Vector2 c, float s, Color col) {
    DrawLineEx({c.x - 5.0f * s, c.y + 0.4f * s}, {c.x - 1.4f * s, c.y + 4.0f * s}, 1.9f * s, col);
    DrawLineEx({c.x - 1.4f * s, c.y + 4.0f * s}, {c.x + 5.4f * s, c.y - 3.6f * s}, 1.9f * s, col);
}

void drawIconSun(Vector2 c, float s, Color col) {
    DrawCircleV(c, 3.8f * s, col);
    constexpr float kDeg2Rad = 3.14159265f / 180.0f;
    for (int i = 0; i < 8; ++i) {
        const float a = static_cast<float>(i) * 45.0f * kDeg2Rad;
        DrawLineEx({c.x + std::cos(a) * 6.0f * s, c.y + std::sin(a) * 6.0f * s},
                   {c.x + std::cos(a) * 8.4f * s, c.y + std::sin(a) * 8.4f * s}, 1.7f * s, col);
    }
}

void drawIconMoon(Vector2 c, float s, Color col, Color cutout) {
    DrawCircleV(c, 6.8f * s, col);
    DrawCircleV({c.x + 3.2f * s, c.y - 2.4f * s}, 5.4f * s, cutout);
}

void drawIconChevron(Vector2 c, float s, bool pointUp, Color col) {
    const float dy = pointUp ? -2.2f * s : 2.2f * s;
    DrawLineEx({c.x - 4.0f * s, c.y - dy}, {c.x, c.y + dy}, 1.8f * s, col);
    DrawLineEx({c.x, c.y + dy}, {c.x + 4.0f * s, c.y - dy}, 1.8f * s, col);
}

enum class M3Icon { None, Plus, Folder };

// Nút M3 Full-Pill (Filled hoặc Filled Tonal)
bool drawM3PillButton(const Font& font,
                      Rectangle rect,
                      const std::string& label,
                      float fontSize,
                      Color containerCol,
                      Color contentCol,
                      M3Icon icon,
                      int& desiredCursor,
                      bool interactive = true) {
    const Vector2 mouse = GetMousePosition();
    const bool hovered = interactive && CheckCollisionPointRec(mouse, rect);
    const bool pressed = hovered && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    const bool clicked = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    if (hovered) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

    const float radius = rect.height * 0.5f; // Full-pill M3
    const float rnd = cornerRoundness(rect, radius);
    DrawRectangleRounded(rect, rnd, 16, containerCol);
    drawM3StateLayer(rect, radius, contentCol, hovered, pressed);

    const Vector2 textSz = MeasureTextEx(font, label.c_str(), fontSize, 0.0f);
    const float iconSpan = (icon == M3Icon::None) ? 0.0f : 20.0f;
    const float totalW = iconSpan + textSz.x;
    const float startX = rect.x + (rect.width - totalW) * 0.5f;
    const float centerY = rect.y + rect.height * 0.5f;

    if (icon != M3Icon::None) {
        const Vector2 iconCenter = {startX + 6.0f, centerY};
        if (icon == M3Icon::Plus)   drawIconPlus(iconCenter, 0.9f, contentCol);
        if (icon == M3Icon::Folder) drawIconFolder(iconCenter, 0.88f, contentCol);
    }

    // Bù trừ -0.5px cho font Roboto tiếng Việt để thân chữ ngang hàng tuyệt đối với icon
    drawTextVN(font, label, {startX + iconSpan, centerY - textSz.y * 0.5f - 0.5f}, fontSize, contentCol);
    return clicked;
}

// M3 Filter Chip (cao 34px, bo 8px, có dấu tick ✓ khi được chọn)
bool drawM3FilterChip(const Font& font,
                      float rightEdgeX,
                      float y,
                      const std::string& label,
                      bool selected,
                      const M3Theme& th,
                      int& desiredCursor,
                      float& outNextRightX,
                      bool interactive = true) {
    const Vector2 txtSz = MeasureTextEx(font, label.c_str(), kFontSm, 0.0f);
    const float leftPad = selected ? 30.0f : 14.0f;
    const float rightPad = 14.0f;
    const float w = leftPad + txtSz.x + rightPad;
    const Rectangle r = {rightEdgeX - w, y, w, 34.0f};
    outNextRightX = r.x - 8.0f;

    const Vector2 mouse = GetMousePosition();
    const bool hovered = interactive && CheckCollisionPointRec(mouse, r);
    const bool pressed = hovered && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    const bool clicked = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    if (hovered) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

    const float rnd = cornerRoundness(r, 8.0f);
    const Color fg = selected ? th.onSecondaryContainer : th.onSurfaceVariant;
    if (selected) {
        DrawRectangleRounded(r, rnd, 10, th.secondaryContainer);
    } else {
        DrawRectangleRoundedLinesEx(r, rnd, 10, 1.0f, th.outlineVariant);
    }
    drawM3StateLayer(r, 8.0f, fg, hovered, pressed);

    if (selected) {
        drawIconCheck({r.x + 15.0f, r.y + r.height * 0.5f}, 0.85f, fg);
    }
    drawTextVN(font, label, {r.x + leftPad, r.y + (r.height - txtSz.y) * 0.5f}, kFontSm, fg);
    return clicked;
}

} // namespace

// ============================================================================
// HÀM MAIN — ĐIỂM KHỞI CHẠY CHƯƠNG TRÌNH
// ============================================================================
int main(int argc, char* argv[]) {
    if (argc > 1 && std::strcmp(argv[1], "--generate-samples-only") == 0) {
        const fs::path musicDir = fs::current_path() / "assets" / "music";
        ensureSampleMusicFiles(musicDir);
        return 0;
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT);
    InitWindow(kInitWinWidth, kInitWinHeight, "Playlist Studio — Material Design 3 (C++ & Raylib 5.5)");
    const float dpiScale = std::max(1.0f, std::min(3.0f, GetWindowScaleDPI().x));
    SetWindowMinSize(static_cast<int>(980.0f * dpiScale), static_cast<int>(640.0f * dpiScale));
    SetTargetFPS(60);
    InitAudioDevice();

    const fs::path assetsDir = resolveAssetsDir();
    const fs::path fontsDir = assetsDir / "fonts";
    const fs::path musicDir = assetsDir / "music";
    ensureSampleMusicFiles(musicDir);

    const fs::path fontRegPath  = fontsDir / "Roboto-Regular.ttf";
    const fs::path fontMedPath  = fontsDir / "Roboto-Medium.ttf";
    const fs::path fontBoldPath = fontsDir / "Roboto-Bold.ttf";

    UiFonts fonts;
    fonts.smReg     = loadExactVietnameseFont(fontRegPath,  "C:/Windows/Fonts/segoeui.ttf",  kFontSmPx,    dpiScale);
    fonts.smBold    = loadExactVietnameseFont(fontMedPath,  "C:/Windows/Fonts/segoeuib.ttf", kFontSmPx,    dpiScale);
    fonts.bodyReg   = loadExactVietnameseFont(fontRegPath,  "C:/Windows/Fonts/segoeui.ttf",  kFontBodyPx,  dpiScale);
    fonts.bodyBold  = loadExactVietnameseFont(fontMedPath,  "C:/Windows/Fonts/segoeuib.ttf", kFontBodyPx,  dpiScale);
    fonts.titleBold = loadExactVietnameseFont(fontBoldPath, "C:/Windows/Fonts/segoeuib.ttf", kFontTitlePx, dpiScale);

    Playlist playlist;

    Music currentMusic{};
    bool isMusicLoaded = false;
    bool isPlaying = false;
    bool isPaused = false;
    Texture2D currentCoverTex{};
    bool hasCurrentCover = false;
    bool isDarkTheme = true;
    float volume = 0.85f;
    float volumeBeforeMute = 0.85f;
    bool isMuted = false;

    float listScrollY = 0.0f;
    float targetScrollY = 0.0f;
    float currentViewportH = 420.0f;
    bool isDraggingScrollbar = false;
    float scrollbarDragOffset = 0.0f;
    float discAngle = 0.0f;
    float fabMorph = 0.0f; // 0.0 = hình tròn (Tạm dừng), 1.0 = squircle M3 (Đang phát)
    float spectrumHeights[36] = {};
    int activeCursor = MOUSE_CURSOR_DEFAULT;

    std::string statusMessage = "Sẵn sàng! Bấm Phát, kéo thả file hoặc nhấn T để đổi giao diện Sáng/Tối.";
    bool statusIsError = false;
    float snackbarTimer = 0.0f;

    auto setStatus = [&](const std::string& msg, bool isErr = false, bool showSnackbar = true) {
        statusMessage = msg;
        statusIsError = isErr;
        if (showSnackbar) {
            snackbarTimer = 3.5f;
        }
    };

    auto unloadCurrentAudio = [&]() {
        if (isMusicLoaded) {
            StopMusicStream(currentMusic);
            UnloadMusicStream(currentMusic);
            currentMusic = Music{};
            isMusicLoaded = false;
        }
        if (hasCurrentCover && currentCoverTex.id != 0) {
            UnloadTexture(currentCoverTex);
            currentCoverTex = Texture2D{};
        }
        hasCurrentCover = false;
        isPlaying = false;
        isPaused = false;
    };

    playlist.setOnBeforeDeleteCurrent([&](const SongNode* nodeAboutToDelete) {
        (void)nodeAboutToDelete;
        unloadCurrentAudio();
    });

    auto scrollToCurrent = [&]() {
        const int idx = playlist.getCurrentIndex();
        if (idx < 0) return;
        const float listPadY = 6.0f;
        const float rowStep = 80.0f; // 72px height + 8px gap
        const float itemTop = listPadY + idx * rowStep;
        const float itemBot = itemTop + 72.0f + listPadY;

        if (itemTop < targetScrollY) {
            targetScrollY = std::max(0.0f, itemTop - listPadY);
        } else if (itemBot > targetScrollY + currentViewportH) {
            targetScrollY = itemBot - currentViewportH;
        }
    };

    auto loadAndPlayCurrent = [&](bool autoPlay) {
        unloadCurrentAudio();

        SongNode* cur = playlist.getCurrent();
        if (cur == nullptr) {
            return;
        }

        std::error_code ec;
        if (!fs::exists(utf8ToPath(cur->filePath), ec)) {
            setStatus("Không tìm thấy file: " + cur->filePath, true);
            return;
        }

        currentMusic = LoadMusicStream(cur->filePath.c_str());
        if (!IsMusicValid(currentMusic)) {
            setStatus("Lỗi giải mã file âm thanh: " + cur->title, true);
            return;
        }

        currentCoverTex = loadRoundedCoverTexture(cur->filePath);
        hasCurrentCover = (currentCoverTex.id != 0);

        currentMusic.looping = false;
        isMusicLoaded = true;
        SetMusicVolume(currentMusic, isMuted ? 0.0f : volume);
        scrollToCurrent();

        if (autoPlay) {
            PlayMusicStream(currentMusic);
            isPlaying = true;
            isPaused = false;
            setStatus(std::string(playlist.getShuffle() ? "Đang phát (Ngẫu nhiên): " : "Đang phát: ") + cur->title);
        } else {
            isPlaying = false;
            isPaused = false;
            setStatus("Đã nạp sẵn sàng: " + cur->title, false, false);
        }
    };

    auto togglePlayPause = [&]() {
        if (playlist.isEmpty()) {
            setStatus("Danh sách đang rỗng, hãy thêm bài hát trước!", true);
            return;
        }
        if (!isMusicLoaded) {
            loadAndPlayCurrent(true);
        } else if (isPlaying) {
            PauseMusicStream(currentMusic);
            isPlaying = false;
            isPaused = true;
            setStatus("Đã tạm dừng phát nhạc.");
        } else if (isPaused) {
            ResumeMusicStream(currentMusic);
            isPlaying = true;
            isPaused = false;
            setStatus("Tiếp tục phát: " + playlist.getCurrent()->title);
        } else {
            PlayMusicStream(currentMusic);
            isPlaying = true;
            setStatus("Đang phát: " + playlist.getCurrent()->title);
        }
    };

    auto addTrackWithMetadata = [&](const fs::path& p, const std::string& fallbackTitle) {
        const std::string utf8Path = pathToUtf8(p);
        const AudioMetadata meta = readAudioMetadata(utf8Path);
        const std::string displayTitle = meta.title.empty() ? fallbackTitle : meta.title;
        SongNode* node = playlist.addSong(displayTitle, utf8Path);
        if (node != nullptr) {
            node->artist       = meta.artist;
            node->album        = meta.album;
            node->genre        = meta.genre;
            node->year         = meta.year;
            node->bitrateKbps  = meta.bitrateKbps;
            node->sampleRateHz = meta.sampleRateHz;
            node->channels     = meta.channels;
        }
        return node;
    };

    auto addSampleTracks = [&](bool playFirstIfEmpty) {
        ensureSampleMusicFiles(musicDir);
        const bool wasEmpty = playlist.isEmpty();
        int addedCount = 0;

        std::error_code ec;
        for (fs::directory_iterator it(musicDir, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
            std::error_code fileEc;
            if (!it->is_regular_file(fileEc) || !isSupportedAudioFile(it->path())) {
                continue;
            }
            const fs::path p = it->path();
            const std::string fileName = pathToUtf8(p.filename());
            std::string displayTitle = extractDisplayTitle(p);
            for (int i = 0; i < 3; ++i) {
                if (fileName == kSampleList[i].fileName) {
                    displayTitle = kSampleList[i].displayTitle;
                    break;
                }
            }
            addTrackWithMetadata(p, displayTitle);
            addedCount++;
        }

        if (addedCount > 0) {
            if (wasEmpty) {
                loadAndPlayCurrent(playFirstIfEmpty);
            }
            setStatus("Đã nạp " + std::to_string(addedCount) + " bài nhạc mẫu vào danh sách phát.", false, playFirstIfEmpty);
        }
    };

    addSampleTracks(false);

    bool isDraggingSeek = false;
    bool addMenuOpen = false;

    auto tryAddFromPath = [&](const std::string& rawInput, bool autoPlayIfFirst) -> bool {
        const std::string cleaned = cleanPathInput(rawInput);
        if (cleaned.empty()) {
            setStatus("Hãy bấm [Thêm nhạc] hoặc kéo thả file .mp3/.wav vào cửa sổ.", true);
            return false;
        }

        const fs::path p = utf8ToPath(cleaned);
        std::error_code ec;
        if (!fs::exists(p, ec) || !fs::is_regular_file(p, ec)) {
            setStatus("File không tồn tại: " + cleaned, true);
            return false;
        }

        if (!isSupportedAudioFile(p)) {
            setStatus("Chỉ hỗ trợ định dạng .mp3 hoặc .wav!", true);
            return false;
        }

        const bool wasEmpty = playlist.isEmpty();
        const std::string title = extractDisplayTitle(p);
        SongNode* added = addTrackWithMetadata(p, title);

        if (wasEmpty) {
            loadAndPlayCurrent(autoPlayIfFirst);
        }
        setStatus("Đã thêm \"" + (added ? added->title : title) + "\" vào danh sách phát.");
        return true;
    };

    // Quét và thêm tất cả file .mp3 / .wav nằm trong thư mục được chọn (không dùng std::vector)
    auto addFolderTracks = [&](const fs::path& folderPath, bool autoPlayIfEmpty) -> int {
        std::error_code ec;
        if (!fs::exists(folderPath, ec) || !fs::is_directory(folderPath, ec)) {
            setStatus("Thư mục không hợp lệ!", true);
            return 0;
        }

        int added = 0;
        for (fs::directory_iterator it(folderPath, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
            std::error_code fileEc;
            if (it->is_regular_file(fileEc) && isSupportedAudioFile(it->path())) {
                if (tryAddFromPath(pathToUtf8(it->path()), autoPlayIfEmpty && added == 0)) {
                    added++;
                }
            }
        }

        const std::string folderName = pathToUtf8(folderPath.filename());
        if (added == 0) {
            setStatus("Không tìm thấy file .mp3 hoặc .wav nào trong thư mục \"" + folderName + "\".", true);
        } else {
            setStatus("Đã thêm " + std::to_string(added) + " bài hát từ thư mục \"" + folderName + "\".");
        }
        return added;
    };

    // ========================================================================
    // VÒNG LẶP CHÍNH CỦA ỨNG DỤNG (60 FPS)
    // ========================================================================
    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        const float nowSec = static_cast<float>(GetTime());

        const Vector2 dpi = GetWindowScaleDPI();
        const float scaleX = std::clamp(dpi.x, 1.0f, 3.0f);
        const float scaleY = std::clamp(dpi.y, 1.0f, 3.0f);
        SetMouseScale(1.0f / scaleX, 1.0f / scaleY);
        const float winW = static_cast<float>(GetRenderWidth()) / scaleX;
        const float winH = static_cast<float>(GetRenderHeight()) / scaleY;
        int desiredCursor = MOUSE_CURSOR_DEFAULT;

        const M3Theme& th = isDarkTheme ? kM3Dark : kM3Light;

        if (snackbarTimer > 0.0f) {
            snackbarTimer = std::max(0.0f, snackbarTimer - dt);
        }

        fabMorph += ((isPlaying ? 1.0f : 0.0f) - fabMorph) * std::min(1.0f, dt * 11.0f);

        if (isPlaying) {
            discAngle += dt * 42.0f;
            if (discAngle >= 360.0f) discAngle -= 360.0f;
        }
        for (int i = 0; i < 36; ++i) {
            float targetH = 4.0f;
            if (isPlaying) {
                const float wave1 = std::sin(nowSec * (4.5f + i * 0.45f) + i * 0.65f);
                const float wave2 = std::cos(nowSec * (2.8f + i * 0.30f) - i * 0.35f);
                targetH = 6.0f + 22.0f * (0.5f + 0.25f * wave1 + 0.25f * wave2);
            }
            spectrumHeights[i] += (targetH - spectrumHeights[i]) * std::min(1.0f, dt * 14.0f);
        }

        // --- A. CẬP NHẬT ÂM THANH & CHUYỂN BÀI TỰ ĐỘNG ---
        if (isMusicLoaded && isPlaying) {
            UpdateMusicStream(currentMusic);

            const float lengthSec = GetMusicTimeLength(currentMusic);
            const float playedSec = GetMusicTimePlayed(currentMusic);
            const bool streamStopped = !IsMusicStreamPlaying(currentMusic);
            const bool reachedTimeEnd = (lengthSec > 0.1f && playedSec >= lengthSec - 0.06f);

            if (streamStopped || reachedTimeEnd) {
                const MoveResult res = playlist.nextSong();
                if (res == MoveResult::Moved) {
                    loadAndPlayCurrent(true);
                } else if (res == MoveResult::ReachedEnd) {
                    StopMusicStream(currentMusic);
                    SeekMusicStream(currentMusic, 0.0f);
                    isPlaying = false;
                    isPaused = false;
                    setStatus("Đã phát hết danh sách (Lặp tất cả đang TẮT).");
                }
            }
        }

        // --- B. KÉO THẢ FILE HOẶC THƯ MỤC TỪ WINDOWS EXPLORER ---
        if (IsFileDropped()) {
            FilePathList dropped = LoadDroppedFiles();
            int added = 0;
            for (unsigned int i = 0; i < dropped.count; ++i) {
                const fs::path droppedPath = utf8ToPath(dropped.paths[i]);
                std::error_code ec;
                if (fs::is_directory(droppedPath, ec)) {
                    added += addFolderTracks(droppedPath, true);
                } else if (tryAddFromPath(dropped.paths[i], true)) {
                    added++;
                }
            }
            if (added > 1) {
                setStatus("Đã kéo thả thêm " + std::to_string(added) + " bài hát vào Playlist!");
            }
            UnloadDroppedFiles(dropped);
        }

        if (addMenuOpen && IsKeyPressed(KEY_ESCAPE)) {
            addMenuOpen = false;
        }

        // --- C. PHÍM TẮT ĐIỀU KHIỂN ---
        if (IsKeyPressed(KEY_SPACE)) {
            togglePlayPause();
        } else if (IsKeyPressed(KEY_N)) {
            const MoveResult res = playlist.nextSong();
            if (res == MoveResult::Moved) loadAndPlayCurrent(true);
            else if (res == MoveResult::ReachedEnd) setStatus("Đang ở bài cuối và Lặp vòng đang TẮT!", true);
        } else if (IsKeyPressed(KEY_P)) {
            const MoveResult res = playlist.prevSong();
            if (res == MoveResult::Moved) loadAndPlayCurrent(true);
            else if (res == MoveResult::ReachedStart) setStatus("Đang ở bài đầu tiên và Lặp vòng đang TẮT!", true);
        } else if (IsKeyPressed(KEY_R)) {
            playlist.toggleShuffle();
            setStatus(playlist.getShuffle()
                          ? "Đã BẬT chế độ Ngẫu nhiên."
                          : "Đã TẮT chế độ Ngẫu nhiên (chuyển bài tuần tự).");
        } else if (IsKeyPressed(KEY_L)) {
            playlist.toggleRepeatAll();
            setStatus(playlist.getRepeatAll() ? "Đã BẬT Lặp toàn bộ danh sách." : "Đã TẮT Lặp toàn bộ danh sách.");
        } else if (IsKeyPressed(KEY_T)) {
            isDarkTheme = !isDarkTheme;
            setStatus(isDarkTheme ? "Chuyển sang giao diện tối" : "Chuyển sang giao diện sáng");
        } else if (IsKeyPressed(KEY_M)) {
            isMuted = !isMuted;
            if (isMuted) {
                volumeBeforeMute = volume;
                if (isMusicLoaded) SetMusicVolume(currentMusic, 0.0f);
                setStatus("Đã tắt tiếng (Mute).");
            } else {
                volume = volumeBeforeMute > 0.01f ? volumeBeforeMute : 0.6f;
                if (isMusicLoaded) SetMusicVolume(currentMusic, volume);
                setStatus("Đã bật lại âm thanh.");
            }
        } else if (IsKeyPressed(KEY_RIGHT) && isMusicLoaded) {
            const float len = GetMusicTimeLength(currentMusic);
            const float pos = std::min(len - 0.1f, GetMusicTimePlayed(currentMusic) + 5.0f);
            SeekMusicStream(currentMusic, std::max(0.0f, pos));
        } else if (IsKeyPressed(KEY_LEFT) && isMusicLoaded) {
            const float pos = std::max(0.0f, GetMusicTimePlayed(currentMusic) - 5.0f);
            SeekMusicStream(currentMusic, pos);
        } else if (IsKeyPressed(KEY_UP)) {
            isMuted = false;
            volume = std::min(1.0f, volume + 0.05f);
            if (isMusicLoaded) SetMusicVolume(currentMusic, volume);
        } else if (IsKeyPressed(KEY_DOWN)) {
            volume = std::max(0.0f, volume - 0.05f);
            isMuted = (volume <= 0.001f);
            if (isMusicLoaded) SetMusicVolume(currentMusic, volume);
        } else if (IsKeyPressed(KEY_DELETE) && !playlist.isEmpty()) {
            const std::string removed = playlist.getCurrent()->title;
            if (playlist.deleteCurrentSong()) {
                if (playlist.isEmpty()) {
                    setStatus("Đã xóa \"" + removed + "\". Danh sách hiện rỗng.");
                } else {
                    // Không tự động phát bài kế tiếp sau khi xóa; chỉ nạp sẵn sàng
                    loadAndPlayCurrent(false);
                    setStatus("Đã xóa \"" + removed + "\". Sẵn sàng: " + playlist.getCurrent()->title);
                }
            }
        }

        // ====================================================================
        // D. TÍNH TOÁN BỐ CỤC MATERIAL DESIGN 3 (RESPONSIVE)
        // ====================================================================
        const float pad = 24.0f;
        const float gap = 16.0f;
        const float topBarH = 72.0f;
        const float footerH = 38.0f;
        const float bodyTop = topBarH + 8.0f;
        const float bodyH = std::max(360.0f, winH - bodyTop - footerH - 12.0f);

        const float leftW = std::clamp(winW * 0.37f, 360.0f, 520.0f);
        const float rightX = pad + leftW + gap;
        const float rightW = std::max(500.0f, winW - rightX - pad);
        const float playerH = bodyH;

        const Vector2 mousePos = GetMousePosition();

        // Tính trước vùng thẻ bên trái & menu [Thêm nhạc] để chặn toàn bộ hover/scroll/click nền khi menu mở
        const Rectangle leftPanel = {pad, bodyTop, leftW, bodyH};
        const float actionInnerW = leftPanel.width - 40.0f;
        const float actionGap = 10.0f;
        const float addBtnW = std::floor((actionInnerW - actionGap) * 0.58f);
        const float sampleBtnW = actionInnerW - actionGap - addBtnW;
        const Rectangle btnAddMusicRect = {leftPanel.x + 20.0f, leftPanel.y + 64.0f, addBtnW, 40.0f};
        const Rectangle btnSampleRect   = {btnAddMusicRect.x + addBtnW + actionGap, leftPanel.y + 64.0f, sampleBtnW, 40.0f};
        const float menuW = std::max(btnAddMusicRect.width, 224.0f);
        const Rectangle addMenuRect = {btnAddMusicRect.x, btnAddMusicRect.y + btnAddMusicRect.height + 6.0f, menuW, 108.0f};

        // Khi menu thả xuống [Thêm nhạc] đang mở, chặn toàn bộ hover/scroll/click vào lớp giao diện bên dưới
        const bool allowBgInput = !addMenuOpen;
        const bool anyMouseDismiss = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON);
        if (addMenuOpen && anyMouseDismiss &&
            !CheckCollisionPointRec(mousePos, addMenuRect) &&
            !CheckCollisionPointRec(mousePos, btnAddMusicRect)) {
            addMenuOpen = false;
        }

        BeginDrawing();
        ClearBackground(th.surface);

        // --- 1. TOP APP BAR (M3) ---
        const Rectangle brandBox = {pad, 15.0f, 40.0f, 40.0f};
        DrawRectangleRounded(brandBox, cornerRoundness(brandBox, 12.0f), 12, th.primaryContainer);
        drawIconMusicNote({brandBox.x + 19.0f, brandBox.y + 20.0f}, 1.0f, th.onPrimaryContainer);

        drawTextVN(fonts.titleBold, "Playlist Studio", {pad + 52.0f, brandBox.y + (brandBox.height - kFontTitle) * 0.5f}, kFontTitle, th.onSurface);

        // Nút chuyển Dark / Light Theme (góc phải Top App Bar)
        const Vector2 themeCenter = {winW - pad - 20.0f, 35.0f};
        const bool themeHover = allowBgInput && CheckCollisionPointCircle(mousePos, themeCenter, 20.0f);
        const bool themePress = themeHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (themeHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;
        DrawCircleV(themeCenter, 20.0f, th.surfaceHigh);
        drawM3CircleStateLayer(themeCenter, 20.0f, th.onSurface, themeHover, themePress);
        if (isDarkTheme) {
            drawIconSun(themeCenter, 0.95f, th.onSurface);
        } else {
            drawIconMoon(themeCenter, 0.95f, th.onSurface, th.surfaceHigh);
        }
        if (themeHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            isDarkTheme = !isDarkTheme;
            setStatus(isDarkTheme ? "Chuyển sang giao diện tối" : "Chuyển sang giao diện sáng");
        }

        // Các Filter Chips tương tác trực tiếp + Assist Chip đếm bài
        float chipCursorX = themeCenter.x - 20.0f - 10.0f;
        const bool repOn = playlist.getRepeatAll();
        const bool shufOn = playlist.getShuffle();

        if (drawM3FilterChip(fonts.smBold, chipCursorX, 18.0f, "Lặp vòng", repOn, th, desiredCursor, chipCursorX, allowBgInput)) {
            playlist.toggleRepeatAll();
            setStatus(playlist.getRepeatAll() ? "Đã BẬT chế độ Lặp vòng." : "Đã TẮT chế độ Lặp vòng.");
        }
        if (drawM3FilterChip(fonts.smBold, chipCursorX, 18.0f, "Ngẫu nhiên", shufOn, th, desiredCursor, chipCursorX, allowBgInput)) {
            playlist.toggleShuffle();
            setStatus(playlist.getShuffle()
                          ? "Đã BẬT chế độ Ngẫu nhiên."
                          : "Đã TẮT chế độ Ngẫu nhiên (tuần tự).");
        }

        const int curIdx = playlist.getCurrentIndex();
        const std::string statsChip = (curIdx >= 0 ? std::to_string(curIdx + 1) + "/" + std::to_string(playlist.getSize()) : "0/0") +
                                      "  •  " + std::to_string(playlist.getSize()) + " bài";
        const Vector2 statsSz = MeasureTextEx(fonts.smBold, statsChip.c_str(), kFontSm, 0.0f);
        const float statsW = statsSz.x + 26.0f;
        const Rectangle statsRect = {chipCursorX - statsW, 18.0f, statsW, 34.0f};
        DrawRectangleRounded(statsRect, cornerRoundness(statsRect, 8.0f), 10, th.surfaceContainer);
        drawTextVN(fonts.smBold, statsChip,
                   {statsRect.x + 13.0f, statsRect.y + (statsRect.height - statsSz.y) * 0.5f},
                   kFontSm, th.onSurfaceVariant);

        // --- 2. KHU VỰC BÊN TRÁI: M3 TONAL SURFACE LIST (BO 28PX) ---
        drawM3Card(leftPanel, 28.0f, th.surfaceLow, th.shadow);

        drawTextVN(fonts.bodyBold, "Danh sách phát", {leftPanel.x + 22.0f, leftPanel.y + 16.0f}, kFontBody, th.onSurface);
        drawTextVN(fonts.smReg,
                   fitTextUTF8(fonts.smReg, "Kéo thả .mp3/.wav vào cửa sổ hoặc chọn bài từ máy", kFontSm, leftPanel.width - 44.0f),
                   {leftPanel.x + 22.0f, leftPanel.y + 39.0f}, kFontSm, th.onSurfaceVariant);

        // Vẽ nút [Thêm nhạc] (căn chữ và icon thẳng hàng theo trục ngang quang học)
        {
            const bool addHover = CheckCollisionPointRec(mousePos, btnAddMusicRect);
            const bool addPress = addHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
            if (addHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

            const float addRnd = cornerRoundness(btnAddMusicRect, btnAddMusicRect.height * 0.5f);
            DrawRectangleRounded(btnAddMusicRect, addRnd, 16, th.primary);
            drawM3StateLayer(btnAddMusicRect, btnAddMusicRect.height * 0.5f, th.onPrimary, addHover, addPress);

            const std::string addLabel = "Thêm nhạc";
            const Vector2 lblSz = MeasureTextEx(fonts.bodyBold, addLabel.c_str(), kFontBody, 0.0f);
            const float totalW = 18.0f + lblSz.x + 18.0f;
            const float startX = btnAddMusicRect.x + (btnAddMusicRect.width - totalW) * 0.5f;
            const float cy = btnAddMusicRect.y + btnAddMusicRect.height * 0.5f;

            drawIconPlus({startX + 6.0f, cy}, 0.9f, th.onPrimary);
            drawTextVN(fonts.bodyBold, addLabel, {startX + 18.0f, cy - lblSz.y * 0.5f - 0.5f}, kFontBody, th.onPrimary);
            drawIconChevron({startX + 18.0f + lblSz.x + 11.0f, cy}, 0.95f, addMenuOpen, th.onPrimary);

            if (addHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                addMenuOpen = !addMenuOpen;
            }
        }

        if (drawM3PillButton(fonts.bodyBold, btnSampleRect, "Nhạc mẫu", kFontBody, th.secondaryContainer, th.onSecondaryContainer, M3Icon::Plus, desiredCursor, allowBgInput)) {
            addMenuOpen = false;
            addSampleTracks(false);
        }

        DrawLine(static_cast<int>(leftPanel.x + 20), static_cast<int>(leftPanel.y + 116),
                 static_cast<int>(leftPanel.x + leftPanel.width - 20), static_cast<int>(leftPanel.y + 116), th.outlineVariant);

        SongNode* pendingDelete = nullptr;
        SongNode* pendingSelect = nullptr;

        SongNode* curPtrForPanel = playlist.getCurrent();
        SongNode* nextUpPtr = playlist.getUpcoming();
        const bool hasNextUpBanner = (nextUpPtr != nullptr && nextUpPtr != curPtrForPanel);

        // Banner "Tiếp theo" nhỏ gọn ngay đầu danh sách (click để phát ngay, cập nhật tức thì khi bật/tắt Ngẫu nhiên)
        if (hasNextUpBanner) {
            const Rectangle nextBanner = {leftPanel.x + 14.0f, leftPanel.y + 122.0f, leftPanel.width - 28.0f, 34.0f};
            const bool nextHover = allowBgInput && CheckCollisionPointRec(mousePos, nextBanner);
            const bool nextPress = nextHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
            if (nextHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

            const float bnRnd = cornerRoundness(nextBanner, 12.0f);
            const Color bnBg  = shufOn ? th.tertiaryContainer : th.surfaceHigh;
            const Color bnFg  = shufOn ? th.onTertiaryContainer : th.onSurface;
            const Color bnSub = shufOn ? th.onTertiaryContainer : th.primary;
            DrawRectangleRounded(nextBanner, bnRnd, 10, bnBg);
            drawM3StateLayer(nextBanner, 12.0f, bnFg, nextHover, nextPress);
            DrawRectangleRoundedLinesEx(nextBanner, bnRnd, 10, 1.0f,
                                        shufOn ? th.tertiaryContainer : th.outlineVariant);

            const Vector2 bnIconPos = {nextBanner.x + 18.0f, nextBanner.y + nextBanner.height * 0.5f};
            if (shufOn) {
                drawIconShuffle(bnIconPos, 0.80f, bnSub);
            } else {
                drawIconSkipNext(bnIconPos, 0.80f, bnSub);
            }

            const std::string bnPrefix = "Tiếp theo: ";
            const float bnPrefixW = measureVN(fonts.smBold, bnPrefix, kFontSm);
            const float bnTextY = nextBanner.y + (nextBanner.height - kFontSm) * 0.5f;
            drawTextVN(fonts.smBold, bnPrefix, {nextBanner.x + 34.0f, bnTextY}, kFontSm, bnSub);

            const float titleAvailW = (nextBanner.x + nextBanner.width - 12.0f) - (nextBanner.x + 34.0f + bnPrefixW);
            if (titleAvailW > 20.0f) {
                drawTextVN(fonts.smReg,
                           fitTextUTF8(fonts.smReg, nextUpPtr->title, kFontSm, titleAvailW),
                           {nextBanner.x + 34.0f + bnPrefixW, bnTextY}, kFontSm, bnFg);
            }

            if (nextHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                pendingSelect = nextUpPtr;
            }
        }

        const float listTopY = hasNextUpBanner ? (leftPanel.y + 162.0f) : (leftPanel.y + 122.0f);
        const Rectangle listViewport = {leftPanel.x + 12.0f, listTopY, leftPanel.width - 28.0f, (leftPanel.y + leftPanel.height - 12.0f) - listTopY};
        currentViewportH = listViewport.height;
        const float rowHeight = 72.0f;
        const float rowGap = 8.0f;
        const float listPadY = 6.0f;
        const float contentHeight = playlist.getSize() * (rowHeight + rowGap) + listPadY * 2.0f;
        const float maxScroll = std::max(0.0f, contentHeight - listViewport.height);

        if (allowBgInput && CheckCollisionPointRec(mousePos, listViewport)) {
            targetScrollY -= GetMouseWheelMove() * 44.0f;
        }
        if (targetScrollY < 0.0f) targetScrollY = 0.0f;
        if (targetScrollY > maxScroll) targetScrollY = maxScroll;

        const Rectangle scrollTrack = {leftPanel.x + leftPanel.width - 12.0f, listViewport.y + 4.0f, 4.0f, listViewport.height - 8.0f};
        if (maxScroll > 1.0f) {
            const float thumbRatio = listViewport.height / contentHeight;
            const float thumbH = std::max(36.0f, scrollTrack.height * thumbRatio);
            const float thumbTravel = scrollTrack.height - thumbH;
            const float thumbY = scrollTrack.y + (targetScrollY / maxScroll) * thumbTravel;
            const Rectangle thumbRect = {scrollTrack.x - 4.0f, thumbY, 12.0f, thumbH};

            const bool thumbHover = allowBgInput && CheckCollisionPointRec(mousePos, thumbRect);
            if (thumbHover || isDraggingScrollbar) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && thumbHover) {
                isDraggingScrollbar = true;
                scrollbarDragOffset = mousePos.y - thumbY;
            }
            if (isDraggingScrollbar) {
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                    float newThumbY = mousePos.y - scrollbarDragOffset;
                    newThumbY = std::max(scrollTrack.y, std::min(scrollTrack.y + thumbTravel, newThumbY));
                    targetScrollY = (thumbTravel > 0.0f) ? ((newThumbY - scrollTrack.y) / thumbTravel) * maxScroll : 0.0f;
                    listScrollY = targetScrollY;
                } else {
                    isDraggingScrollbar = false;
                }
            }

            DrawRectangleRounded(scrollTrack, 0.5f, 4, th.surfaceHighest);
            DrawRectangleRounded({scrollTrack.x, thumbY, scrollTrack.width, thumbH}, 0.5f, 4,
                                 (thumbHover || isDraggingScrollbar) ? th.primary : th.outline);
        } else {
            isDraggingScrollbar = false;
        }

        listScrollY += (targetScrollY - listScrollY) * std::min(1.0f, dt * 14.0f);

        BeginScissorMode(static_cast<int>(listViewport.x), static_cast<int>(listViewport.y),
                         static_cast<int>(listViewport.width), static_cast<int>(listViewport.height));

        if (playlist.isEmpty()) {
            const float emptyCx = listViewport.x + listViewport.width * 0.5f;
            const float emptyCy = listViewport.y + listViewport.height * 0.42f;
            DrawCircleV({emptyCx, emptyCy}, 34.0f, th.surfaceHigh);
            drawIconMusicNote({emptyCx, emptyCy}, 1.35f, th.onSurfaceVariant);

            const std::string eTitle = "Danh sách phát đang trống";
            const float eTitleW = measureVN(fonts.bodyBold, eTitle, kFontBody);
            drawTextVN(fonts.bodyBold, eTitle, {emptyCx - eTitleW * 0.5f, emptyCy + 46.0f}, kFontBody, th.onSurface);

            const std::string eSub = fitTextUTF8(fonts.smReg,
                                                 "Kéo thả file/thư mục hoặc bấm [Thêm nhạc] / [Nhạc mẫu]",
                                                 kFontSm,
                                                 listViewport.width - 24.0f);
            const float eSubW = measureVN(fonts.smReg, eSub, kFontSm);
            drawTextVN(fonts.smReg, eSub, {emptyCx - eSubW * 0.5f, emptyCy + 72.0f}, kFontSm, th.onSurfaceVariant);
        } else {
            SongNode* headPtr = playlist.getHead();
            SongNode* curPtr = playlist.getCurrent();
            SongNode* iter = headPtr;
            int idx = 0;

            do {
                const float rowY = listViewport.y + listPadY + idx * (rowHeight + rowGap) - listScrollY;
                const Rectangle rowRect = {listViewport.x + 2.0f, rowY, listViewport.width - 6.0f, rowHeight};
                const Vector2 delCenter = {rowRect.x + rowRect.width - 26.0f, rowRect.y + rowRect.height * 0.5f};

                if (rowY + rowHeight >= listViewport.y && rowY <= listViewport.y + listViewport.height) {
                    const bool isCur = (iter == curPtr);
                    const bool isNextUp = (nextUpPtr != nullptr && iter == nextUpPtr && !isCur);
                    const bool inViewport = allowBgInput && CheckCollisionPointRec(mousePos, listViewport);
                    const bool delHover = inViewport && CheckCollisionPointCircle(mousePos, delCenter, 18.0f);
                    const bool rowHover = inViewport && !delHover && CheckCollisionPointRec(mousePos, rowRect);
                    const bool rowPress = rowHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);

                    if (rowHover || delHover) {
                        desiredCursor = MOUSE_CURSOR_POINTING_HAND;
                    }

                    const float rowRnd = cornerRoundness(rowRect, 20.0f);
                    const Color rowBg = isCur ? th.primaryContainer : (isNextUp ? th.surfaceHigh : th.surfaceContainer);
                    const Color rowInk = isCur ? th.onPrimaryContainer : th.onSurface;
                    const Color rowSub = isCur ? th.onPrimaryContainer : th.onSurfaceVariant;

                    DrawRectangleRounded(rowRect, rowRnd, 14, rowBg);
                    drawM3StateLayer(rowRect, 20.0f, rowInk, rowHover, rowPress);
                    if (isNextUp) {
                        DrawRectangleRoundedLinesEx(rowRect, rowRnd, 14, 1.5f,
                                                    shufOn ? th.tertiaryContainer : th.outlineVariant);
                    }

                    if (isCur) {
                        for (int eq = 0; eq < 3; ++eq) {
                            float eqH = 6.0f + eq * 3.0f;
                            if (isPlaying) {
                                eqH = 5.0f + 12.0f * (0.5f + 0.5f * std::sin(nowSec * (6.0f + eq * 1.7f) + eq));
                            }
                            DrawRectangleRounded({rowRect.x + 17.0f + eq * 5.0f, rowRect.y + 44.0f - eqH, 3.4f, eqH},
                                                 0.5f, 3, th.onPrimaryContainer);
                        }
                    } else {
                        const std::string idxText = std::to_string(idx + 1);
                        const float idxW = measureVN(fonts.bodyBold, idxText, kFontBody);
                        drawTextVN(fonts.bodyBold, idxText,
                                   {rowRect.x + 24.0f - idxW * 0.5f, rowRect.y + (rowHeight - kFontBody) * 0.5f},
                                   kFontBody, isNextUp ? th.primary : th.onSurfaceVariant);
                    }

                    const std::string titleFitted = fitTextUTF8(fonts.bodyBold, iter->title, kFontBody, rowRect.width - 102.0f);
                    drawTextVN(fonts.bodyBold, titleFitted, {rowRect.x + 46.0f, rowRect.y + 12.0f}, kFontBody, rowInk);

                    float metaX = rowRect.x + 46.0f;
                    const std::string subMetaStr = buildSongRowSubtitle(iter);
                    if (isCur) {
                        const char* curTagText = isPlaying ? "ĐANG PHÁT" : (isPaused ? "TẠM DỪNG" : "ĐANG CHỌN");
                        const Vector2 sz = MeasureTextEx(fonts.smBold, curTagText, kFontSm, 0.0f);
                        const Rectangle tag = {metaX, rowRect.y + 38.0f, sz.x + 14.0f, 22.0f};
                        DrawRectangleRounded(tag, cornerRoundness(tag, 8.0f), 8, th.primary);
                        drawTextVN(fonts.smBold, curTagText,
                                   {tag.x + (tag.width - sz.x) * 0.5f, tag.y + (tag.height - sz.y) * 0.5f},
                                   kFontSm, th.onPrimary);
                        metaX += tag.width + 8.0f;
                        const float remW = (rowRect.x + rowRect.width - 52.0f) - metaX;
                        if (remW >= 40.0f) {
                            drawTextVN(fonts.smReg, fitTextUTF8(fonts.smReg, subMetaStr, kFontSm, remW),
                                       {metaX, rowRect.y + 41.0f}, kFontSm, rowSub);
                        }
                    } else if (isNextUp) {
                        const char* nextTagText = "TIẾP THEO";
                        const Color tagBg = shufOn ? th.tertiaryContainer : th.secondaryContainer;
                        const Color tagFg = shufOn ? th.onTertiaryContainer : th.onSecondaryContainer;
                        const Vector2 sz = MeasureTextEx(fonts.smBold, nextTagText, kFontSm, 0.0f);
                        const Rectangle tag = {metaX, rowRect.y + 38.0f, sz.x + 14.0f, 22.0f};
                        DrawRectangleRounded(tag, cornerRoundness(tag, 8.0f), 8, tagBg);
                        drawTextVN(fonts.smBold, nextTagText,
                                   {tag.x + (tag.width - sz.x) * 0.5f, tag.y + (tag.height - sz.y) * 0.5f},
                                   kFontSm, tagFg);
                        metaX += tag.width + 8.0f;
                        const float remW = (rowRect.x + rowRect.width - 52.0f) - metaX;
                        if (remW >= 40.0f) {
                            drawTextVN(fonts.smReg, fitTextUTF8(fonts.smReg, subMetaStr, kFontSm, remW),
                                       {metaX, rowRect.y + 41.0f}, kFontSm, rowSub);
                        }
                    } else {
                        drawTextVN(fonts.smReg, fitTextUTF8(fonts.smReg, subMetaStr, kFontSm, rowRect.width - 102.0f),
                                   {metaX, rowRect.y + 41.0f}, kFontSm, rowSub);
                    }

                    // Nút icon xóa kiểu Material 3
                    if (delHover) {
                        DrawCircleV(delCenter, 18.0f, th.errorContainer);
                    }
                    drawIconTrash(delCenter, 0.88f, delHover ? th.onErrorContainer : rowSub);

                    if (inViewport && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        if (delHover) {
                            pendingDelete = iter;
                        } else if (rowHover) {
                            pendingSelect = iter;
                        }
                    }
                }

                iter = iter->next;
                idx++;
            } while (iter != headPtr);
        }

        EndScissorMode();

        if (pendingSelect != nullptr) {
            // Chỉ chuyển và phát khi click vào một bài KHÁC bài hiện tại
            if (pendingSelect != playlist.getCurrent() && playlist.setCurrent(pendingSelect)) {
                loadAndPlayCurrent(true);
            }
        } else if (pendingDelete != nullptr) {
            const bool deletedWasCurrent = (pendingDelete == playlist.getCurrent());
            const std::string removedTitle = pendingDelete->title;

            if (playlist.deleteSong(pendingDelete)) {
                if (playlist.isEmpty()) {
                    setStatus("Đã xóa \"" + removedTitle + "\". Danh sách hiện đang rỗng.");
                } else if (deletedWasCurrent) {
                    // Xóa đúng bài đang phát -> dừng phát, chỉ chuyển `current` sang bài tiếp theo ở trạng thái sẵn sàng
                    loadAndPlayCurrent(false);
                    setStatus("Đã xóa \"" + removedTitle + "\". Sẵn sàng: " + playlist.getCurrent()->title);
                } else {
                    setStatus("Đã xóa \"" + removedTitle + "\" khỏi danh sách phát.");
                }
            }
        }

        // LƯU Ý AN TOÀN CON TRỎ (Tránh lỗi Use-After-Free / Dangling Pointer):
        // Luôn lấy lại `playlist.getCurrent()` SAU KHI xử lý `deleteSong(pendingDelete)`.
        // Nếu lấy trước đó, khi xóa bài cuối cùng hoặc bài đang phát, con trỏ cũ đã bị `delete`
        // thu hồi RAM và sẽ làm crash ứng dụng khi vẽ `playerPanel` bên dưới.
        SongNode* curSong = playlist.getCurrent();

        // --- 4. KHU VỰC BÊN PHẢI: TRÌNH PHÁT M3 EXPRESSIVE TOÀN CHIỀU CAO (BO 28PX) ---
        const Rectangle playerPanel = {rightX, bodyTop, rightW, playerH};
        drawM3Card(playerPanel, 28.0f, th.surfaceContainer, th.shadow);

        const float centerX = std::floor(playerPanel.x + playerPanel.width * 0.5f + 0.5f);
        const float contentW = std::min(playerPanel.width - 64.0f, 540.0f);
        const float contentLeft = centerX - contentW * 0.5f;
        const float usableH = playerPanel.height - 34.0f;
        const float artSize = std::clamp(usableH - 358.0f, 108.0f, 208.0f);
        const float stackH = 342.0f + artSize;
        float curY = playerPanel.y + std::max(14.0f, (usableH - stackH) * 0.5f);

        // Hàng 1: Pill trạng thái phát + định dạng file + thể loại + năm phát hành (căn giữa)
        if (curSong != nullptr) {
            const std::string stateStr = isPlaying ? "ĐANG PHÁT" : (isPaused ? "TẠM DỪNG" : "SẴN SÀNG");
            const Color statePillBg = isPlaying ? th.primaryContainer : th.surfaceHigh;
            const Color stateTextCol = isPlaying ? th.onPrimaryContainer : th.onSurfaceVariant;
            const Vector2 stateSz = MeasureTextEx(fonts.smBold, stateStr.c_str(), kFontSm, 0.0f);
            const float stateW = stateSz.x + 20.0f;

            std::string extBadge = toUpperAscii(utf8ToPath(curSong->filePath).extension().string());
            if (!extBadge.empty() && extBadge.front() == '.') extBadge.erase(extBadge.begin());
            const Vector2 extSz = extBadge.empty() ? Vector2{0.0f, 0.0f} : MeasureTextEx(fonts.smBold, extBadge.c_str(), kFontSm, 0.0f);
            const float extW = extBadge.empty() ? 0.0f : (extSz.x + 18.0f);

            const std::string genreBadge = curSong->genre.empty() ? "" : fitTextUTF8(fonts.smBold, curSong->genre, kFontSm, 150.0f);
            const Vector2 genreSz = genreBadge.empty() ? Vector2{0.0f, 0.0f} : MeasureTextEx(fonts.smBold, genreBadge.c_str(), kFontSm, 0.0f);
            const float genreW = genreBadge.empty() ? 0.0f : (genreSz.x + 18.0f);

            const std::string yearBadge = curSong->year;
            const Vector2 yearSz = yearBadge.empty() ? Vector2{0.0f, 0.0f} : MeasureTextEx(fonts.smBold, yearBadge.c_str(), kFontSm, 0.0f);
            const float yearW = yearBadge.empty() ? 0.0f : (yearSz.x + 18.0f);

            float badgesTotalW = stateW;
            if (extW > 0.0f) badgesTotalW += 8.0f + extW;
            const bool showGenre = (genreW > 0.0f) && (badgesTotalW + 8.0f + genreW <= contentW);
            if (showGenre) badgesTotalW += 8.0f + genreW;
            const bool showYear = (yearW > 0.0f) && (badgesTotalW + 8.0f + yearW <= contentW);
            if (showYear) badgesTotalW += 8.0f + yearW;

            float bx = centerX - badgesTotalW * 0.5f;
            auto drawTopPill = [&](const std::string& lbl, Vector2 sz, float pillW, Color bg, Color fg) {
                const Rectangle r = {bx, curY, pillW, 26.0f};
                DrawRectangleRounded(r, cornerRoundness(r, 8.0f), 8, bg);
                drawTextVN(fonts.smBold, lbl,
                           {r.x + (r.width - sz.x) * 0.5f, r.y + (r.height - sz.y) * 0.5f},
                           kFontSm, fg);
                bx += pillW + 8.0f;
            };

            drawTopPill(stateStr, stateSz, stateW, statePillBg, stateTextCol);
            if (extW > 0.0f) drawTopPill(extBadge, extSz, extW, th.surfaceHigh, th.onSurfaceVariant);
            if (showGenre)   drawTopPill(genreBadge, genreSz, genreW, th.tertiaryContainer, th.onTertiaryContainer);
            if (showYear)    drawTopPill(yearBadge, yearSz, yearW, th.surfaceHigh, th.onSurfaceVariant);
        } else {
            const Vector2 emptyTagSz = MeasureTextEx(fonts.smBold, "TRỐNG", kFontSm, 0.0f);
            const float tagW = emptyTagSz.x + 22.0f;
            const Rectangle emptyTag = {centerX - tagW * 0.5f, curY, tagW, 26.0f};
            DrawRectangleRounded(emptyTag, cornerRoundness(emptyTag, 8.0f), 8, th.surfaceHigh);
            drawTextVN(fonts.smBold, "TRỐNG",
                       {emptyTag.x + (emptyTag.width - emptyTagSz.x) * 0.5f, emptyTag.y + (emptyTag.height - emptyTagSz.y) * 0.5f},
                       kFontSm, th.onSurfaceVariant);
        }
        curY += 40.0f;

        // Hàng 2: Ảnh bìa album nhúng (nếu có) hoặc đĩa vinyl trung tâm
        const Rectangle artBox = {centerX - artSize * 0.5f, curY, artSize, artSize};
        const float artRnd = cornerRoundness(artBox, 28.0f);
        DrawRectangleRounded({artBox.x, artBox.y + 4.0f, artBox.width, artBox.height}, artRnd, 16, th.shadow);

        if (curSong != nullptr && hasCurrentCover && currentCoverTex.id != 0) {
            const Rectangle srcRect = {
                0.0f, 0.0f,
                static_cast<float>(currentCoverTex.width),
                static_cast<float>(currentCoverTex.height)
            };
            DrawTexturePro(currentCoverTex, srcRect, artBox, {0.0f, 0.0f}, 0.0f, WHITE);
            DrawRectangleRoundedLinesEx(artBox, artRnd, 16, 1.5f, colorWithAlpha(th.outlineVariant, 150));
        } else {
            DrawRectangleRounded(artBox, artRnd, 16, curSong ? th.primaryContainer : th.surfaceHigh);

            const Vector2 discCenter = {artBox.x + artBox.width * 0.5f, artBox.y + artBox.height * 0.5f};
            const float discR = artSize * 0.37f;
            DrawCircleV(discCenter, discR, th.surface);
            DrawCircleLines(static_cast<int>(discCenter.x), static_cast<int>(discCenter.y), discR * 0.76f,
                            colorWithAlpha(th.onSurface, 35));
            DrawCircleLines(static_cast<int>(discCenter.x), static_cast<int>(discCenter.y), discR * 0.52f,
                            colorWithAlpha(th.onSurface, 22));

            const float rad = discAngle * (3.14159265f / 180.0f);
            const Vector2 shinePos = {discCenter.x + std::cos(rad) * (discR * 0.62f), discCenter.y + std::sin(rad) * (discR * 0.62f)};
            DrawCircleV(shinePos, std::max(3.6f, artSize * 0.024f),
                        colorWithAlpha(th.primary, static_cast<unsigned char>(isPlaying ? 210 : 90)));
            DrawCircleV(discCenter, discR * 0.30f, th.primary);
            DrawCircleV(discCenter, std::max(4.5f, artSize * 0.032f), th.surface);
        }
        curY += artSize + 18.0f;

        // Hàng 3: Tên bài hát, Ca sĩ & Dòng thông số Metadata (căn giữa)
        if (curSong != nullptr) {
            const std::string mainTitle = fitTextUTF8(fonts.titleBold, curSong->title, kFontTitle, contentW);
            const float mainTitleW = measureVN(fonts.titleBold, mainTitle, kFontTitle);
            drawTextVN(fonts.titleBold, mainTitle, {centerX - mainTitleW * 0.5f, curY}, kFontTitle, th.onSurface);

            const std::string primarySubRaw = !curSong->artist.empty()
                ? curSong->artist
                : (!curSong->album.empty() ? curSong->album : pathToUtf8(utf8ToPath(curSong->filePath).filename()));
            const std::string primarySub = fitTextUTF8(fonts.bodyReg, primarySubRaw, kFontBody, contentW);
            const float primarySubW = measureVN(fonts.bodyReg, primarySub, kFontBody);
            drawTextVN(fonts.bodyReg, primarySub, {centerX - primarySubW * 0.5f, curY + 34.0f}, kFontBody, th.onSurfaceVariant);

            std::string techMeta;
            auto appendMetaPart = [&](const std::string& part) {
                if (part.empty()) return;
                if (!techMeta.empty()) techMeta += "  •  ";
                techMeta += part;
            };
            if (!curSong->album.empty() && curSong->album != curSong->artist) {
                appendMetaPart("Album: " + curSong->album);
            } else if (!curSong->album.empty() && curSong->artist.empty()) {
                // Đã hiển thị album ở dòng trên
            } else if (!curSong->album.empty()) {
                appendMetaPart("Album: " + curSong->album);
            }
            if (curSong->bitrateKbps > 0) {
                appendMetaPart(std::to_string(curSong->bitrateKbps) + " kbps");
            }
            if (curSong->sampleRateHz > 0) {
                appendMetaPart(formatSampleRateKhz(curSong->sampleRateHz));
            }
            if (curSong->channels == 1) appendMetaPart("Mono");
            else if (curSong->channels == 2) appendMetaPart("Stereo");
            else if (curSong->channels > 2) appendMetaPart(std::to_string(curSong->channels) + " kênh");

            if (techMeta.empty()) {
                techMeta = pathToUtf8(utf8ToPath(curSong->filePath).filename());
            }
            const std::string techFitted = fitTextUTF8(fonts.smReg, techMeta, kFontSm, contentW);
            const float techW = measureVN(fonts.smReg, techFitted, kFontSm);
            drawTextVN(fonts.smReg, techFitted, {centerX - techW * 0.5f, curY + 60.0f}, kFontSm, th.onSurfaceVariant);
        } else {
            const std::string emptyTitle = fitTextUTF8(fonts.titleBold, "Chưa có bài hát được chọn", kFontTitle, contentW);
            const float emptyTitleW = measureVN(fonts.titleBold, emptyTitle, kFontTitle);
            drawTextVN(fonts.titleBold, emptyTitle, {centerX - emptyTitleW * 0.5f, curY}, kFontTitle, th.onSurfaceVariant);

            const std::string emptySub = fitTextUTF8(fonts.bodyReg,
                                                     "Hãy bấm [Thêm nhạc], kéo thả file/thư mục hoặc [Nhạc mẫu].",
                                                     kFontBody, contentW);
            const float emptySubW = measureVN(fonts.bodyReg, emptySub, kFontBody);
            drawTextVN(fonts.bodyReg, emptySub, {centerX - emptySubW * 0.5f, curY + 34.0f}, kFontBody, th.onSurfaceVariant);
        }
        curY += 92.0f;

        // Hàng 4: Thanh sóng nhạc căn giữa
        const int numBars = std::clamp(static_cast<int>(contentW / 12.0f), 16, 36);
        const float barsTotalW = static_cast<float>(numBars - 1) * 12.0f + 6.5f;
        const float barsStartX = centerX - barsTotalW * 0.5f;
        const float specBaseY = curY + 28.0f;
        for (int s = 0; s < numBars; ++s) {
            const float h = spectrumHeights[s];
            const float bx = barsStartX + s * 12.0f;
            const float by = specBaseY - h;
            DrawRectangleRounded({bx, by, 6.5f, h}, 0.5f, 4, (curSong != nullptr && isPlaying) ? th.primary : th.surfaceHighest);
        }
        curY += 46.0f;

        // Hàng 5: Thanh tua M3 Expressive + bóng giá trị nổi
        float playedSec = 0.0f;
        float lengthSec = 0.0f;
        if (isMusicLoaded) {
            playedSec = GetMusicTimePlayed(currentMusic);
            lengthSec = GetMusicTimeLength(currentMusic);
            if (lengthSec > 0.0f && playedSec > lengthSec) playedSec = lengthSec;
        }
        const float progressRatio = (lengthSec > 0.01f) ? (playedSec / lengthSec) : 0.0f;

        const Rectangle seekBarBase = {contentLeft, curY + 4.0f, contentW, 6.0f};
        const Rectangle seekHit = {seekBarBase.x, seekBarBase.y - 11.0f, seekBarBase.width, 28.0f};
        const bool seekHover = allowBgInput && isMusicLoaded && lengthSec > 0.05f && CheckCollisionPointRec(mousePos, seekHit);
        if (seekHover || isDraggingSeek) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

        if (isMusicLoaded && lengthSec > 0.05f) {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && seekHover) {
                isDraggingSeek = true;
            }
            if (isDraggingSeek) {
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                    float ratio = (mousePos.x - seekBarBase.x) / seekBarBase.width;
                    ratio = std::max(0.0f, std::min(0.995f, ratio));
                    SeekMusicStream(currentMusic, ratio * lengthSec);
                    playedSec = ratio * lengthSec;
                } else {
                    isDraggingSeek = false;
                }
            }
        } else {
            isDraggingSeek = false;
        }

        const float thumbX = seekBarBase.x + seekBarBase.width * progressRatio;
        const float thumbGap = 5.0f;
        const float activeW = std::max(0.0f, (thumbX - thumbGap) - seekBarBase.x);
        const float inactiveX = std::min(seekBarBase.x + seekBarBase.width, thumbX + thumbGap);
        const float inactiveW = std::max(0.0f, (seekBarBase.x + seekBarBase.width) - inactiveX);

        if (activeW > 1.0f) {
            DrawRectangleRounded({seekBarBase.x, seekBarBase.y, activeW, seekBarBase.height}, 0.5f, 6, th.primary);
        }
        if (inactiveW > 1.0f) {
            DrawRectangleRounded({inactiveX, seekBarBase.y, inactiveW, seekBarBase.height}, 0.5f, 6, th.surfaceHighest);
        }

        const float thumbW = (seekHover || isDraggingSeek) ? 5.0f : 4.0f;
        const float thumbH = (seekHover || isDraggingSeek) ? 22.0f : 18.0f;
        const Rectangle thumbPill = {thumbX - thumbW * 0.5f, seekBarBase.y + 3.0f - thumbH * 0.5f, thumbW, thumbH};
        DrawRectangleRounded(thumbPill, 0.5f, 4, th.primary);

        if ((seekHover || isDraggingSeek) && lengthSec > 0.05f) {
            float hoverRatio = (mousePos.x - seekBarBase.x) / seekBarBase.width;
            hoverRatio = std::max(0.0f, std::min(1.0f, hoverRatio));
            const std::string tipText = formatDuration(hoverRatio * lengthSec);
            const Vector2 tipSz = MeasureTextEx(fonts.smBold, tipText.c_str(), kFontSm, 0.0f);
            const float tipW = tipSz.x + 20.0f;
            const float tipX = std::max(seekBarBase.x, std::min(seekBarBase.x + seekBarBase.width - tipW, mousePos.x - tipW * 0.5f));
            const Rectangle tipRect = {tipX, seekBarBase.y - 38.0f, tipW, 26.0f};
            DrawRectangleRounded(tipRect, cornerRoundness(tipRect, 13.0f), 8, th.primary);
            drawTextVN(fonts.smBold, tipText, {tipRect.x + 10.0f, tipRect.y + (tipRect.height - tipSz.y) * 0.5f}, kFontSm, th.onPrimary);
        }

        drawTextVN(fonts.smBold, formatDuration(playedSec), {seekBarBase.x, seekBarBase.y + 14.0f}, kFontSm, th.onSurfaceVariant);
        const std::string totalStr = formatDuration(lengthSec);
        const float totalW = measureVN(fonts.smBold, totalStr, kFontSm);
        drawTextVN(fonts.smBold, totalStr, {seekBarBase.x + seekBarBase.width - totalW, seekBarBase.y + 14.0f}, kFontSm, th.onSurfaceVariant);
        curY += 52.0f;

        // Hàng 6: Cụm nút điều khiển phát M3 Expressive căn giữa
        const float ctrlCenterY = std::floor(curY + 28.0f + 0.5f);
        const float fabSize = 56.0f;
        const Rectangle fabRect = {centerX - fabSize * 0.5f, ctrlCenterY - fabSize * 0.5f, fabSize, fabSize};
        const Vector2 playCenter = {centerX, ctrlCenterY};
        const bool playHover = allowBgInput && CheckCollisionPointRec(mousePos, fabRect);
        const bool playPress = playHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (playHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

        const float fabRadius = 28.0f - 10.0f * fabMorph; // 28px (tròn) -> 18px (squircle)
        const float fabRnd = cornerRoundness(fabRect, fabRadius);
        DrawRectangleRounded({fabRect.x, fabRect.y + 2.0f, fabRect.width, fabRect.height}, fabRnd, 16, th.shadow);
        DrawRectangleRounded(fabRect, fabRnd, 16, th.primary);
        drawM3StateLayer(fabRect, fabRadius, th.onPrimary, playHover, playPress);

        if (isPlaying) {
            drawIconPause(playCenter, 1.08f, th.onPrimary);
        } else {
            drawIconPlay(playCenter, 1.08f, th.onPrimary);
        }
        if (playHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            togglePlayPause();
        }

        const Vector2 prevCenter = {centerX - 64.0f, ctrlCenterY};
        const bool prevBtnHover = allowBgInput && CheckCollisionPointCircle(mousePos, prevCenter, 21.0f);
        const bool prevBtnPress = prevBtnHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (prevBtnHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;
        DrawCircleV(prevCenter, 21.0f, th.surfaceHigh);
        drawM3CircleStateLayer(prevCenter, 21.0f, th.onSurface, prevBtnHover, prevBtnPress);
        drawIconSkipPrev(prevCenter, 0.98f, th.onSurface);
        if (prevBtnHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            const MoveResult res = playlist.prevSong();
            if (res == MoveResult::Moved) loadAndPlayCurrent(true);
            else if (res == MoveResult::ReachedStart) setStatus("Đang ở bài đầu tiên và Lặp vòng đang TẮT!", true);
            else setStatus("Danh sách đang rỗng!", true);
        }

        const Vector2 nextCenter = {centerX + 64.0f, ctrlCenterY};
        const bool nextBtnHover = allowBgInput && CheckCollisionPointCircle(mousePos, nextCenter, 21.0f);
        const bool nextBtnPress = nextBtnHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (nextBtnHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;
        DrawCircleV(nextCenter, 21.0f, th.surfaceHigh);
        drawM3CircleStateLayer(nextCenter, 21.0f, th.onSurface, nextBtnHover, nextBtnPress);
        drawIconSkipNext(nextCenter, 0.98f, th.onSurface);
        if (nextBtnHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            const MoveResult res = playlist.nextSong();
            if (res == MoveResult::Moved) loadAndPlayCurrent(true);
            else if (res == MoveResult::ReachedEnd) setStatus("Đang ở bài cuối cùng và Lặp vòng đang TẮT!", true);
            else setStatus("Danh sách đang rỗng!", true);
        }

        const Vector2 randCenter = {centerX - 116.0f, ctrlCenterY};
        const bool randHover = allowBgInput && CheckCollisionPointCircle(mousePos, randCenter, 19.0f);
        const bool randPress = randHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (randHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;
        if (shufOn) DrawCircleV(randCenter, 19.0f, th.secondaryContainer);
        drawM3CircleStateLayer(randCenter, 19.0f, shufOn ? th.onSecondaryContainer : th.onSurface, randHover, randPress);
        drawIconShuffle(randCenter, 1.0f, shufOn ? th.onSecondaryContainer : th.onSurfaceVariant);
        if (randHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            playlist.toggleShuffle();
            setStatus(playlist.getShuffle()
                          ? "Đã BẬT chế độ Ngẫu nhiên."
                          : "Đã TẮT chế độ Ngẫu nhiên (tuần tự).");
        }

        const Vector2 repCenter = {centerX + 116.0f, ctrlCenterY};
        const bool repHover = allowBgInput && CheckCollisionPointCircle(mousePos, repCenter, 19.0f);
        const bool repPress = repHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (repHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;
        if (repOn) DrawCircleV(repCenter, 19.0f, th.secondaryContainer);
        drawM3CircleStateLayer(repCenter, 19.0f, repOn ? th.onSecondaryContainer : th.onSurface, repHover, repPress);
        drawIconRepeat(repCenter, 1.0f, repOn ? th.onSecondaryContainer : th.onSurfaceVariant);
        if (repHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            playlist.toggleRepeatAll();
            setStatus(playlist.getRepeatAll() ? "Đã BẬT chế độ Lặp vòng." : "Đã TẮT chế độ Lặp vòng.");
        }
        curY += 70.0f;

        // Hàng 7: Thanh âm lượng căn giữa
        const float volCenterY = curY + 12.0f;
        const float volW = std::clamp(contentW * 0.42f, 140.0f, 220.0f);
        const float shownVol = isMuted ? 0.0f : volume;
        const std::string volPctText = std::to_string(static_cast<int>(std::round(shownVol * 100.0f))) + "%";
        const float pctReservedW = 46.0f;
        const float volGroupW = 32.0f + volW + 12.0f + pctReservedW;
        const float volGroupX = centerX - volGroupW * 0.5f;

        const Vector2 spkCenter = {volGroupX + 14.0f, volCenterY};
        const bool spkHover = allowBgInput && CheckCollisionPointCircle(mousePos, spkCenter, 16.0f);
        const bool spkPress = spkHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (spkHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;
        drawM3CircleStateLayer(spkCenter, 16.0f, th.onSurface, spkHover, spkPress);
        drawIconSpeaker(spkCenter, 0.95f, volume, isMuted, th.onSurfaceVariant, th.error);
        if (spkHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            isMuted = !isMuted;
            if (isMuted) {
                volumeBeforeMute = volume;
                if (isMusicLoaded) SetMusicVolume(currentMusic, 0.0f);
            } else {
                volume = volumeBeforeMute > 0.01f ? volumeBeforeMute : 0.6f;
                if (isMusicLoaded) SetMusicVolume(currentMusic, volume);
            }
        }

        const Rectangle volBar = {volGroupX + 34.0f, volCenterY - 2.5f, volW, 5.0f};
        const Rectangle volHit = {volBar.x, volBar.y - 10.0f, volBar.width, 24.0f};
        const bool volHover = allowBgInput && CheckCollisionPointRec(mousePos, volHit);
        if (volHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;
        if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && volHover) {
            volume = std::max(0.0f, std::min(1.0f, (mousePos.x - volBar.x) / volBar.width));
            isMuted = (volume <= 0.001f);
            if (isMusicLoaded) SetMusicVolume(currentMusic, volume);
        }

        const float volThumbX = volBar.x + volBar.width * shownVol;
        const float volActW = std::max(0.0f, (volThumbX - 4.0f) - volBar.x);
        const float volInactX = std::min(volBar.x + volBar.width, volThumbX + 4.0f);
        const float volInactW = std::max(0.0f, (volBar.x + volBar.width) - volInactX);
        if (volActW > 1.0f) {
            DrawRectangleRounded({volBar.x, volBar.y, volActW, volBar.height}, 0.5f, 4, th.primary);
        }
        if (volInactW > 1.0f) {
            DrawRectangleRounded({volInactX, volBar.y, volInactW, volBar.height}, 0.5f, 4, th.surfaceHighest);
        }
        const float volThumbH = volHover ? 16.0f : 13.0f;
        DrawRectangleRounded({volThumbX - 2.0f, volCenterY - volThumbH * 0.5f, 4.0f, volThumbH}, 0.5f, 4, th.primary);

        drawTextVN(fonts.smBold, volPctText,
                   {volBar.x + volBar.width + 12.0f, volCenterY - kFontSm * 0.5f},
                   kFontSm, th.onSurfaceVariant);

        const std::string shortcutTxt = fitTextUTF8(fonts.smReg,
                                                    "Phím tắt: Space (Phát) • N/P (Tiếp/Trước) • R (Ngẫu nhiên) • L (Lặp) • T (Sáng/Tối)",
                                                    kFontSm, playerPanel.width - 48.0f);
        const float shortcutW = measureVN(fonts.smReg, shortcutTxt, kFontSm);
        drawTextVN(fonts.smReg, shortcutTxt,
                   {centerX - shortcutW * 0.5f, playerPanel.y + playerPanel.height - 26.0f},
                   kFontSm, th.onSurfaceVariant);

        // --- 6. M3 MENU THẢ XUỐNG CHO NÚT [THÊM NHẠC] (2 TÙY CHỌN GỌN GÀNG) ---
        if (addMenuOpen) {
            const float menuRnd = cornerRoundness(addMenuRect, 12.0f);
            DrawRectangleRounded({addMenuRect.x, addMenuRect.y + 5.0f, addMenuRect.width, addMenuRect.height},
                                 menuRnd, 12, th.shadow);
            DrawRectangleRounded(addMenuRect, menuRnd, 12, th.surfaceHigh);
            DrawRectangleRoundedLinesEx(addMenuRect, menuRnd, 12, 1.0f, th.outlineVariant);

            const char* itemLabels[2] = {
                "Thêm bài hát",
                "Thêm thư mục"
            };

            for (int m = 0; m < 2; ++m) {
                const Rectangle itemRect = {
                    addMenuRect.x + 6.0f,
                    addMenuRect.y + 8.0f + static_cast<float>(m) * 46.0f,
                    addMenuRect.width - 12.0f,
                    46.0f
                };
                const bool mHover = CheckCollisionPointRec(mousePos, itemRect);
                const bool mPress = mHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
                if (mHover) desiredCursor = MOUSE_CURSOR_POINTING_HAND;

                drawM3StateLayer(itemRect, 8.0f, th.onSurface, mHover, mPress);
                const float itemCenterY = itemRect.y + itemRect.height * 0.5f;
                const Vector2 icCenter = {itemRect.x + 20.0f, itemCenterY};
                if (m == 0) {
                    drawIconMusicNote(icCenter, 0.85f, th.primary);
                } else {
                    drawIconFolder(icCenter, 0.90f, th.primary);
                }

                const Vector2 mSz = MeasureTextEx(fonts.bodyReg, itemLabels[m], kFontBody, 0.0f);
                drawTextVN(fonts.bodyReg, itemLabels[m],
                           {itemRect.x + 40.0f, itemCenterY - mSz.y * 0.5f - 0.5f},
                           kFontBody, th.onSurface);

                if (mHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    addMenuOpen = false;
                    if (m == 0) {
                        int pickedCount = 0;
                        openAudioFilesDialog([&](const std::string& selectedUtf8) {
                            if (tryAddFromPath(selectedUtf8, true)) {
                                pickedCount++;
                            }
                        });
                        if (pickedCount > 1) {
                            setStatus("Đã chọn và thêm " + std::to_string(pickedCount) + " bài hát vào Playlist!");
                        }
                    } else {
                        std::string folderUtf8;
                        if (openAudioFolderDialog(folderUtf8)) {
                            addFolderTracks(utf8ToPath(folderUtf8), true);
                        }
                    }
                    break;
                }
            }
        }

        // --- 7. M3 SNACKBAR & CHÂN TRANG TỐI GIẢN ---
        const float footerY = winH - footerH;
        if (snackbarTimer > 0.0f) {
            const float alphaFactor = std::min(1.0f, snackbarTimer * 1.6f);
            const std::string snackTxt = fitTextUTF8(fonts.bodyReg, statusMessage, kFontBody, std::min(660.0f, winW - 80.0f));
            const Vector2 snackSz = MeasureTextEx(fonts.bodyReg, snackTxt.c_str(), kFontBody, 0.0f);
            const float snackW = snackSz.x + 36.0f;
            const Rectangle snackRect = {winW - pad - snackW, footerY - 48.0f, snackW, 40.0f};

            Color sBg = statusIsError ? th.errorContainer : th.inverseSurface;
            Color sFg = statusIsError ? th.onErrorContainer : th.inverseOnSurface;
            sBg.a = static_cast<unsigned char>(static_cast<float>(sBg.a) * alphaFactor);
            sFg.a = static_cast<unsigned char>(static_cast<float>(sFg.a) * alphaFactor);
            Color sShadow = th.shadow;
            sShadow.a = static_cast<unsigned char>(static_cast<float>(sShadow.a) * alphaFactor);

            DrawRectangleRounded({snackRect.x, snackRect.y + 3.0f, snackRect.width, snackRect.height},
                                 cornerRoundness(snackRect, 8.0f), 8, sShadow);
            DrawRectangleRounded(snackRect, cornerRoundness(snackRect, 8.0f), 8, sBg);
            drawTextVN(fonts.bodyReg, snackTxt,
                       {snackRect.x + 18.0f, snackRect.y + (snackRect.height - snackSz.y) * 0.5f},
                       kFontBody, sFg);
        }

        const std::string hint = "Left/Right Tua ±5s  •  M Tắt tiếng  •  Del Xóa bài  •  T Đổi Sáng/Tối";
        const float hintW = measureVN(fonts.smReg, hint, kFontSm);
        const bool showHint = (winW >= 1140.0f);
        const float statusMaxW = showHint ? std::max(260.0f, winW - hintW - 88.0f) : (winW - 60.0f);
        const float footerTextY = footerY + (footerH - kFontSm) * 0.5f;

        DrawCircleV({pad + 6.0f, footerY + footerH * 0.5f}, 4.0f, statusIsError ? th.error : th.primary);
        drawTextVN(fonts.smReg, fitTextUTF8(fonts.smReg, statusMessage, kFontSm, statusMaxW),
                   {pad + 18.0f, footerTextY}, kFontSm, th.onSurfaceVariant);
        if (showHint) {
            drawTextVN(fonts.smReg, hint, {winW - pad - hintW, footerTextY}, kFontSm, th.onSurfaceVariant);
        }

        EndDrawing();

        if (desiredCursor != activeCursor) {
            SetMouseCursor(desiredCursor);
            activeCursor = desiredCursor;
        }
    }

    unloadCurrentAudio();
    unloadFontSafe(fonts.smReg);
    unloadFontSafe(fonts.smBold);
    unloadFontSafe(fonts.bodyReg);
    unloadFontSafe(fonts.bodyBold);
    unloadFontSafe(fonts.titleBold);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}

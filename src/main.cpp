// Giao diện Playlist Studio (Raylib + Material Design 3).
// Toàn bộ danh sách bài hát được quản lý tập trung qua lớp Playlist (danh sách
// liên kết đôi vòng dùng con trỏ SongNode*).

#include "AudioMetadata.h"
#include "EmbeddedAssets.h"
#include "FileDialog.h"
#include "Playlist.h"
#include "SongNode.h"
#include "WindowChrome.h"

#include "raylib.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>

namespace fs = std::filesystem;

namespace {

constexpr int kInitWinWidth = 1180;
constexpr int kInitWinHeight = 720;

// --- Bảng màu M3 (Dark & Light) ---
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
    {17, 20, 18, 255}, // surface            #111412
    {25, 28, 26, 255}, // surfaceLow         #191C1A
    {29, 32, 30, 255}, // surfaceContainer   #1D201E
    {39, 43, 41, 255}, // surfaceHigh        #272B29
    {50, 54, 51, 255}, // surfaceHighest     #323633

    {134, 214, 182, 255}, // primary            #86D6B6
    {0, 56, 40, 255},     // onPrimary          #003828
    {22, 79, 63, 255},    // primaryContainer   #164F3F
    {166, 242, 210, 255}, // onPrimaryContainer #A6F2D2

    {52, 75, 67, 255},    // secondaryContainer   #344B43
    {208, 232, 222, 255}, // onSecondaryContainer #D0E8DE

    {59, 72, 91, 255},    // tertiaryContainer   #3B485B
    {214, 227, 247, 255}, // onTertiaryContainer #D6E3F7

    {225, 227, 224, 255}, // onSurface          #E1E3E0
    {191, 201, 195, 255}, // onSurfaceVariant   #BFC9C3
    {137, 147, 141, 255}, // outline            #89938D
    {63, 73, 68, 255},    // outlineVariant     #3F4944

    {255, 180, 171, 255}, // error              #FFB4AB
    {147, 0, 10, 255},    // errorContainer     #93000A
    {255, 218, 214, 255}, // onErrorContainer   #FFDAD6

    {225, 227, 224, 255}, // inverseSurface     #E1E3E0
    {45, 49, 47, 255},    // inverseOnSurface   #2D312F
    {0, 0, 0, 68}         // shadow
};

constexpr M3Theme kM3Light = {
    {245, 251, 247, 255}, // surface            #F5FBF7
    {239, 245, 241, 255}, // surfaceLow         #EFF5F1
    {233, 239, 235, 255}, // surfaceContainer   #E9EFEB
    {227, 234, 230, 255}, // surfaceHigh        #E3EAE6
    {221, 228, 224, 255}, // surfaceHighest     #DDE4E0

    {25, 107, 84, 255},   // primary            #196B54
    {255, 255, 255, 255}, // onPrimary          #FFFFFF
    {166, 242, 210, 255}, // primaryContainer   #A6F2D2
    {0, 33, 23, 255},     // onPrimaryContainer #002117

    {208, 232, 222, 255}, // secondaryContainer   #D0E8DE
    {12, 31, 25, 255},    // onSecondaryContainer #0C1F19

    {214, 227, 247, 255}, // tertiaryContainer   #D6E3F7
    {17, 28, 43, 255},    // onTertiaryContainer #111C2B

    {23, 29, 26, 255},    // onSurface          #171D1A
    {63, 73, 68, 255},    // onSurfaceVariant   #3F4944
    {111, 121, 116, 255}, // outline            #6F7974
    {191, 201, 195, 255}, // outlineVariant     #BFC9C3

    {186, 26, 26, 255},   // error              #BA1A1A
    {255, 218, 214, 255}, // errorContainer     #FFDAD6
    {65, 0, 2, 255},      // onErrorContainer   #410002

    {45, 49, 47, 255},    // inverseSurface     #2D312F
    {239, 241, 238, 255}, // inverseOnSurface   #EFF1EE
    {0, 0, 0, 28}         // shadow
};

Color colorWithAlpha(Color c, unsigned char alpha) {
  c.a = alpha;
  return c;
}

Color scaleColorAlpha(Color c, float factor) {
  c.a = static_cast<unsigned char>(
      std::clamp(static_cast<float>(c.a) * factor, 0.0f, 255.0f));
  return c;
}

// Quy đổi bán kính bo góc theo pixel sang tỷ lệ roundness (0..1) của Raylib dựa
// trên cạnh ngắn hơn
float cornerRoundness(Rectangle r, float radiusPx) {
  const float minSide = std::max(1.0f, std::min(r.width, r.height));
  return std::min(1.0f, (2.0f * radiusPx) / minSide);
}

// Lớp phủ trạng thái theo chuẩn M3: hover 8% alpha (20), nhấn giữ 12% alpha
// (31)
void drawM3StateLayer(Rectangle r, float radiusPx, Color ink, bool hovered,
                      bool pressed) {
  if (!hovered && !pressed)
    return;
  const unsigned char alpha = pressed ? 31 : 20;
  DrawRectangleRounded(r, cornerRoundness(r, radiusPx), 12,
                       colorWithAlpha(ink, alpha));
}

void drawM3CircleStateLayer(Vector2 center, float radius, Color ink,
                            bool hovered, bool pressed) {
  if (!hovered && !pressed)
    return;
  const unsigned char alpha = pressed ? 31 : 20;
  DrawCircleV(center, radius, colorWithAlpha(ink, alpha));
}

// --- Tạo file WAV mẫu ---
struct NoteEvent {
  double freqHz;
  double durationS;
};

void writeLe32(std::ofstream &out, uint32_t value) {
  uint8_t bytes[4] = {static_cast<uint8_t>(value & 0xFFu),
                      static_cast<uint8_t>((value >> 8) & 0xFFu),
                      static_cast<uint8_t>((value >> 16) & 0xFFu),
                      static_cast<uint8_t>((value >> 24) & 0xFFu)};
  out.write(reinterpret_cast<const char *>(bytes), 4);
}

void writeLe16(std::ofstream &out, uint16_t value) {
  uint8_t bytes[2] = {static_cast<uint8_t>(value & 0xFFu),
                      static_cast<uint8_t>((value >> 8) & 0xFFu)};
  out.write(reinterpret_cast<const char *>(bytes), 2);
}

// Tạo file WAV chuẩn PCM 16-bit mono 44.1 kHz từ chuỗi nốt nhạc (gồm header
// RIFF/fmt/data và sóng sin + hòa âm)
bool generateWavMelody(const fs::path &outputPath, const NoteEvent *notes,
                       int noteCount) {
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
    const uint32_t noteSamples =
        static_cast<uint32_t>(notes[i].durationS * kSampleRate);
    const double freq = notes[i].freqHz;

    for (uint32_t s = 0; s < noteSamples; ++s) {
      double sampleVal = 0.0;
      // Tạo phong bì attack nhanh (25ms) rồi ngân giảm dần theo hàm mũ để không
      // bị tiếng tách khi chuyển nốt
      if (freq > 0.0) {
        const double t =
            static_cast<double>(s) / static_cast<double>(kSampleRate);
        const double progress =
            static_cast<double>(s) / static_cast<double>(noteSamples);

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

      if (sampleVal > 1.0)
        sampleVal = 1.0;
      if (sampleVal < -1.0)
        sampleVal = -1.0;
      const int16_t pcm = static_cast<int16_t>(sampleVal * 32767.0);
      writeLe16(out, static_cast<uint16_t>(pcm));
    }
  }

  return out.good();
}

bool isSupportedAudioFile(const fs::path &p);

// Chỉ tự sinh 3 bài WAV mẫu khi thư mục assets/music chưa có sẵn file nhạc nào
void ensureSampleMusicFiles(const fs::path &musicDir) {
  std::error_code ec;
  fs::create_directories(musicDir, ec);

  if (hasEmbeddedAssets()) {
    if (extractEmbeddedMusicFiles(musicDir) > 0) {
      return;
    }
  }

  for (fs::directory_iterator it(musicDir, ec);
       !ec && it != fs::directory_iterator(); it.increment(ec)) {
    std::error_code fileEc;
    if (it->is_regular_file(fileEc) && isSupportedAudioFile(it->path())) {
      // Đã có sẵn ít nhất 1 file .mp3/.wav thì bỏ qua bước sinh file mẫu
      return;
    }
  }

  const fs::path song1 = musicDir / "01_Giai_Dieu_Binh_Minh.wav";
  if (!fs::exists(song1, ec)) {
    const NoteEvent melody1[] = {
        {261.63, 0.45}, {329.63, 0.45}, {392.00, 0.45}, {523.25, 0.70},
        {440.00, 0.45}, {392.00, 0.45}, {329.63, 0.70}, {0.0, 0.20},
        {293.66, 0.45}, {349.23, 0.45}, {440.00, 0.45}, {587.33, 0.70},
        {523.25, 0.45}, {440.00, 0.45}, {392.00, 0.85}, {0.0, 0.20},
        {329.63, 0.45}, {392.00, 0.45}, {523.25, 0.55}, {659.25, 0.75},
        {587.33, 0.45}, {523.25, 0.90}};
    generateWavMelody(song1, melody1,
                      static_cast<int>(sizeof(melody1) / sizeof(melody1[0])));
  }

  const fs::path song2 = musicDir / "02_Dem_Mua_LoFi.wav";
  if (!fs::exists(song2, ec)) {
    const NoteEvent melody2[] = {
        {220.00, 0.60}, {261.63, 0.60}, {329.63, 0.60}, {392.00, 0.90},
        {329.63, 0.55}, {293.66, 0.55}, {261.63, 0.85}, {0.0, 0.25},
        {196.00, 0.60}, {261.63, 0.60}, {329.63, 0.60}, {440.00, 0.90},
        {392.00, 0.55}, {329.63, 0.55}, {220.00, 1.00}, {0.0, 0.25},
        {261.63, 0.60}, {293.66, 0.60}, {220.00, 1.10}};
    generateWavMelody(song2, melody2,
                      static_cast<int>(sizeof(melody2) / sizeof(melody2[0])));
  }

  const fs::path song3 = musicDir / "03_Nhip_Dieu_Vui_Tuoi.wav";
  if (!fs::exists(song3, ec)) {
    const NoteEvent melody3[] = {
        {392.00, 0.35}, {493.88, 0.35}, {587.33, 0.35}, {783.99, 0.55},
        {659.25, 0.35}, {587.33, 0.35}, {493.88, 0.55}, {0.0, 0.15},
        {329.63, 0.35}, {392.00, 0.35}, {493.88, 0.35}, {659.25, 0.55},
        {587.33, 0.35}, {493.88, 0.35}, {392.00, 0.60}, {0.0, 0.15},
        {440.00, 0.35}, {523.25, 0.35}, {659.25, 0.45}, {587.33, 0.45},
        {493.88, 0.45}, {392.00, 0.85}};
    generateWavMelody(song3, melody3,
                      static_cast<int>(sizeof(melody3) / sizeof(melody3[0])));
  }
}

// --- Chuỗi, đường dẫn & font ---
struct SampleMeta {
  const char *fileName;
  const char *displayTitle;
};

constexpr SampleMeta kSampleList[] = {
    {"01_Giai_Dieu_Binh_Minh.wav", "Giai Điệu Bình Minh (Mẫu 1)"},
    {"02_Dem_Mua_LoFi.wav", "Đêm Mưa Lo-Fi (Mẫu 2)"},
    {"03_Nhip_Dieu_Vui_Tuoi.wav", "Nhịp Điệu Vui Tươi (Mẫu 3)"}};

constexpr int kFontSmPx = 15;
constexpr int kFontBodyPx = 17;
constexpr int kFontTitlePx = 27;
constexpr float kFontSm = static_cast<float>(kFontSmPx);
constexpr float kFontBody = static_cast<float>(kFontBodyPx);
constexpr float kFontTitle = static_cast<float>(kFontTitlePx);

struct UiFonts {
  Font smReg{};     // 15px Roboto Regular
  Font smBold{};    // 15px Roboto Medium
  Font bodyReg{};   // 17px Roboto Regular
  Font bodyBold{};  // 17px Roboto Medium
  Font titleBold{}; // 27px Roboto Bold
  Font heroReg{};   // 24px Roboto Regular (cho cửa sổ phóng to)
  Font heroMed{};   // 24px Roboto Medium  (cho cửa sổ phóng to)
  Font heroBold{};  // 42px Roboto Bold    (cho cửa sổ phóng to)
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

bool isSupportedAudioFile(const fs::path &p) {
  const std::string ext = toLowerAscii(p.extension().string());
  return ext == ".wav" || ext == ".mp3";
}

std::string cleanPathInput(std::string raw) {
  while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t' ||
                          raw.front() == '"' || raw.front() == '\'')) {
    raw.erase(raw.begin());
  }
  while (!raw.empty() &&
         (raw.back() == ' ' || raw.back() == '\t' || raw.back() == '"' ||
          raw.back() == '\'' || raw.back() == '\r' || raw.back() == '\n')) {
    raw.pop_back();
  }
  return raw;
}

std::string formatDuration(float seconds) {
  if (seconds < 0.0f)
    seconds = 0.0f;
  const int totalSec = static_cast<int>(seconds + 0.001f);
  const int mins = totalSec / 60;
  const int secs = totalSec % 60;
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
  return std::string(buf);
}

std::string pathToUtf8(const fs::path &p) {
#if defined(__cpp_char8_t)
  const std::u8string u8 = p.u8string();
  return std::string(reinterpret_cast<const char *>(u8.data()), u8.size());
#else
  return p.u8string();
#endif
}

fs::path utf8ToPath(const std::string &utf8) {
#if defined(__cpp_char8_t)
  const std::u8string u8(reinterpret_cast<const char8_t *>(utf8.data()),
                         utf8.size());
  return fs::path(u8);
#else
  return fs::u8path(utf8);
#endif
}

std::string extractDisplayTitle(const fs::path &filePath) {
  std::string stem = pathToUtf8(filePath.stem());
  for (size_t i = 0; i < stem.size(); ++i) {
    if (stem[i] == '_') {
      stem[i] = ' ';
    }
  }
  return stem.empty() ? pathToUtf8(filePath.filename()) : stem;
}

// Tìm thư mục assets theo thứ tự ưu tiên: thư mục làm việc hiện tại trước, rồi
// đến cạnh file thực thi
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

// Nạp font tiếng Việt theo đúng kích thước điểm ảnh thực (nhân dpiScale) để chữ
// sắc nét trên màn hình HiDPI
Font loadExactVietnameseFont(EmbeddedFontId embeddedId,
                             const fs::path &primaryPath,
                             const fs::path &fallbackPath, int logicalPx,
                             float dpiScale) {
  int codepoints[800];
  int count = 0;

  // Nạp dải ASCII, Latin mở rộng và khối tiếng Việt dựng sẵn (0x1E00..0x1EFF)
  for (int cp = 0x0020; cp <= 0x007E && count < 800; ++cp)
    codepoints[count++] = cp;
  for (int cp = 0x00A0; cp <= 0x024F && count < 800; ++cp)
    codepoints[count++] = cp;
  for (int cp = 0x1E00; cp <= 0x1EFF && count < 800; ++cp)
    codepoints[count++] = cp;

  const int extra[] = {0x2013, 0x2014, 0x2018, 0x2019,
                       0x201C, 0x201D, 0x2022, 0x2026};
  for (int cp : extra) {
    if (count < 800)
      codepoints[count++] = cp;
  }

  const int rasterPx = std::max(
      10,
      static_cast<int>(std::round(static_cast<float>(logicalPx) * dpiScale)));
  Font font{};

  const EmbeddedBlob embedded = getEmbeddedFontData(embeddedId);
  if (embedded.data != nullptr && embedded.size > 0) {
    font = LoadFontFromMemory(".ttf", embedded.data, embedded.size, rasterPx,
                              codepoints, count);
  }

  if (font.texture.id == 0) {
    std::error_code ec;
    fs::path chosen = primaryPath;
    if (!fs::exists(chosen, ec)) {
      chosen = fallbackPath;
    }
    if (fs::exists(chosen, ec)) {
      font = LoadFontEx(pathToUtf8(chosen).c_str(), rasterPx, codepoints, count);
    }
  }

  if (font.texture.id == 0) {
    font = GetFontDefault();
  } else {
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
  }
  return font;
}

void unloadFontSafe(const Font &f) {
  if (f.texture.id != 0 && f.texture.id != GetFontDefault().texture.id) {
    UnloadFont(f);
  }
}

float measureVN(const Font &font, const std::string &text, float fontSize) {
  return MeasureTextEx(font, text.c_str(), fontSize, 0.0f).x;
}

// Cắt gọn chuỗi UTF-8 theo chiều rộng tối đa và thêm "..." mà không làm gãy
// giữa ký tự nhiều byte
std::string fitTextUTF8(const Font &font, const std::string &text,
                        float fontSize, float maxWidth) {
  if (maxWidth <= 12.0f)
    return "...";
  if (measureVN(font, text, fontSize) <= maxWidth) {
    return text;
  }

  std::string trimmed = text;
  while (!trimmed.empty()) {
    trimmed.pop_back();
    // Lùi hết các byte tiếp nối UTF-8 (10xxxxxx) để đảm bảo xóa trọn vẹn 1 ký
    // tự
    while (!trimmed.empty() &&
           ((static_cast<unsigned char>(trimmed.back()) & 0xC0u) == 0x80u)) {
      trimmed.pop_back();
    }
    std::string candidate = trimmed + "...";
    if (measureVN(font, candidate, fontSize) <= maxWidth) {
      return candidate;
    }
  }
  return "...";
}

// Làm tròn tọa độ về pixel nguyên khi vẽ chữ để tránh bị nhòe do nội suy
// sub-pixel
void drawTextVN(const Font &font, const std::string &text, Vector2 pos,
                float fontSize, Color color) {
  const Vector2 snapped = {std::floor(pos.x + 0.5f), std::floor(pos.y + 0.5f)};
  DrawTextEx(font, text.c_str(), snapped, fontSize, 0.0f, color);
}

constexpr int kCoverTexSize = 512;
constexpr float kCoverTexCornerRad = 56.0f;
constexpr float kCoverArtRoundness =
    (2.0f * kCoverTexCornerRad) / static_cast<float>(kCoverTexSize);

// Tách ảnh bìa nhúng từ thẻ ID3, cắt vuông ở giữa rồi resize 512x512 và bo góc
// mượt bằng alpha mask
Texture2D loadRoundedCoverTexture(const std::string &utf8FilePath) {
  std::unique_ptr<unsigned char[]> imgData;
  int imgSize = 0;
  std::string ext;
  if (!extractCoverArt(utf8FilePath, imgData, imgSize, ext) || imgSize <= 0 ||
      !imgData) {
    return Texture2D{};
  }

  Image img = LoadImageFromMemory(ext.c_str(), imgData.get(), imgSize);
  if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
    if (img.data != nullptr)
      UnloadImage(img);
    return Texture2D{};
  }

  const int side = std::min(img.width, img.height);
  const int cropX = (img.width - side) / 2;
  const int cropY = (img.height - side) / 2;
  const Rectangle cropRect = {
      static_cast<float>(cropX), static_cast<float>(cropY),
      static_cast<float>(side), static_cast<float>(side)};
  ImageCrop(&img, cropRect);
  ImageResize(&img, kCoverTexSize, kCoverTexSize);
  ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);

  // Tính khoảng cách từ tâm bo tròn ở 4 góc ảnh 512x512 để làm mượt viền alpha
  // trong dải 1.5px
  Color *pixels = static_cast<Color *>(img.data);
  constexpr int kSize = kCoverTexSize;
  constexpr float kRad = kCoverTexCornerRad;
  for (int y = 0; y < kSize; ++y) {
    for (int x = 0; x < kSize; ++x) {
      const float px = static_cast<float>(x) + 0.5f;
      const float py = static_cast<float>(y) + 0.5f;
      float cx = px;
      float cy = py;
      if (px < kRad)
        cx = kRad;
      else if (px > static_cast<float>(kSize) - kRad)
        cx = static_cast<float>(kSize) - kRad;
      if (py < kRad)
        cy = kRad;
      else if (py > static_cast<float>(kSize) - kRad)
        cy = static_cast<float>(kSize) - kRad;

      if (cx != px && cy != py) {
        const float dx = px - cx;
        const float dy = py - cy;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist > kRad + 0.75f) {
          pixels[y * kSize + x].a = 0;
        } else if (dist > kRad - 0.75f) {
          const float t = (kRad + 0.75f - dist) / 1.5f;
          const unsigned char oldA = pixels[y * kSize + x].a;
          pixels[y * kSize + x].a = static_cast<unsigned char>(
              static_cast<float>(oldA) * std::clamp(t, 0.0f, 1.0f));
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

// Tạo chuỗi phụ hiển thị dưới tên bài trong danh sách (ưu tiên Nghệ sĩ • Album,
// thiếu thì lấy tên file)
std::string buildSongRowSubtitle(const SongNode *song) {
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
  if (hz <= 0)
    return "";
  const int tenths = (hz + 50) / 100;
  if (tenths % 10 == 0) {
    return std::to_string(tenths / 10) + " kHz";
  }
  return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) +
         " kHz";
}

// --- Icon vector & thành phần giao diện ---
// Vẽ icon bằng hình học Raylib quanh tâm c với hệ số s để giữ nét rõ ở mọi kích
// thước mà không cần icon font ngoài
void drawM3Card(Rectangle rect, float radiusPx, Color surfaceColor,
                Color shadowColor) {
  const float rnd = cornerRoundness(rect, radiusPx);
  DrawRectangleRounded({rect.x, rect.y + 3.0f, rect.width, rect.height}, rnd,
                       16, shadowColor);
  DrawRectangleRounded(rect, rnd, 16, surfaceColor);
}

void drawIconMusicNote(Vector2 c, float s, Color col) {
  const float yOff = 1.5f * s;
  DrawCircleV({c.x - 4.0f * s, c.y + 5.0f * s + yOff}, 3.2f * s, col);
  DrawCircleV({c.x + 5.0f * s, c.y + 3.5f * s + yOff}, 3.2f * s, col);
  DrawLineEx({c.x - 1.2f * s, c.y + 5.0f * s + yOff},
             {c.x - 1.2f * s, c.y - 6.5f * s + yOff}, 2.0f * s, col);
  DrawLineEx({c.x + 7.8f * s, c.y + 3.5f * s + yOff},
             {c.x + 7.8f * s, c.y - 8.0f * s + yOff}, 2.0f * s, col);
  DrawLineEx({c.x - 1.8f * s, c.y - 6.5f * s + yOff},
             {c.x + 8.4f * s, c.y - 8.2f * s + yOff}, 2.8f * s, col);
}

void drawIconPlay(Vector2 c, float s, Color col) {
  DrawTriangle({c.x - 4.5f * s, c.y - 7.3f * s},
               {c.x - 4.5f * s, c.y + 7.3f * s}, {c.x + 7.0f * s, c.y}, col);
}

void drawIconPause(Vector2 c, float s, Color col) {
  const float barW = 3.8f * s;
  const float barH = 14.6f * s;
  const float gap = 3.6f * s;
  const float topY = c.y - barH * 0.5f;
  DrawRectangleRounded({c.x - gap * 0.5f - barW, topY, barW, barH}, 0.4f, 4,
                       col);
  DrawRectangleRounded({c.x + gap * 0.5f, topY, barW, barH}, 0.4f, 4, col);
}

void drawIconSkipPrev(Vector2 c, float s, Color col) {
  DrawRectangleRounded({c.x - 7.5f * s, c.y - 6.6f * s, 2.5f * s, 13.2f * s},
                       0.4f, 4, col);
  DrawTriangle({c.x + 7.5f * s, c.y - 6.8f * s}, {c.x - 3.6f * s, c.y},
               {c.x + 7.5f * s, c.y + 6.8f * s}, col);
}

void drawIconSkipNext(Vector2 c, float s, Color col) {
  DrawRectangleRounded({c.x + 5.0f * s, c.y - 6.6f * s, 2.5f * s, 13.2f * s},
                       0.4f, 4, col);
  DrawTriangle({c.x - 7.5f * s, c.y - 6.8f * s},
               {c.x - 7.5f * s, c.y + 6.8f * s}, {c.x + 3.6f * s, c.y}, col);
}

void drawIconShuffle(Vector2 c, float s, Color col) {
  DrawLineEx({c.x - 7.2f * s, c.y + 4.0f * s}, {c.x - 1.8f * s, c.y + 4.0f * s},
             1.8f * s, col);
  DrawLineEx({c.x - 1.8f * s, c.y + 4.0f * s}, {c.x + 2.2f * s, c.y - 4.0f * s},
             1.8f * s, col);
  DrawLineEx({c.x + 2.2f * s, c.y - 4.0f * s}, {c.x + 6.2f * s, c.y - 4.0f * s},
             1.8f * s, col);

  DrawLineEx({c.x - 7.2f * s, c.y - 4.0f * s}, {c.x - 1.8f * s, c.y - 4.0f * s},
             1.8f * s, col);
  DrawLineEx({c.x - 1.8f * s, c.y - 4.0f * s}, {c.x + 2.2f * s, c.y + 4.0f * s},
             1.8f * s, col);
  DrawLineEx({c.x + 2.2f * s, c.y + 4.0f * s}, {c.x + 6.2f * s, c.y + 4.0f * s},
             1.8f * s, col);

  DrawTriangle({c.x + 7.5f * s, c.y - 4.0f * s},
               {c.x + 4.0f * s, c.y - 6.6f * s},
               {c.x + 4.0f * s, c.y - 1.4f * s}, col);
  DrawTriangle({c.x + 7.5f * s, c.y + 4.0f * s},
               {c.x + 4.0f * s, c.y + 1.4f * s},
               {c.x + 4.0f * s, c.y + 6.6f * s}, col);
}

void drawIconRepeat(Vector2 c, float s, Color col) {
  DrawLineEx({c.x - 5.6f * s, c.y - 4.2f * s}, {c.x + 5.0f * s, c.y - 4.2f * s},
             1.8f * s, col);
  DrawLineEx({c.x - 5.6f * s, c.y - 4.2f * s}, {c.x - 5.6f * s, c.y + 0.8f * s},
             1.8f * s, col);
  DrawTriangle({c.x + 7.5f * s, c.y - 4.2f * s},
               {c.x + 3.8f * s, c.y - 6.8f * s},
               {c.x + 3.8f * s, c.y - 1.6f * s}, col);

  DrawLineEx({c.x + 5.6f * s, c.y + 4.2f * s}, {c.x - 5.0f * s, c.y + 4.2f * s},
             1.8f * s, col);
  DrawLineEx({c.x + 5.6f * s, c.y + 4.2f * s}, {c.x + 5.6f * s, c.y - 0.8f * s},
             1.8f * s, col);
  DrawTriangle({c.x - 7.5f * s, c.y + 4.2f * s},
               {c.x - 3.8f * s, c.y + 1.6f * s},
               {c.x - 3.8f * s, c.y + 6.8f * s}, col);
}

void drawIconSpeaker(Vector2 c, float s, float vol, bool muted, Color col,
                     Color errCol) {
  DrawRectangle(static_cast<int>(c.x - 7.5f * s),
                static_cast<int>(c.y - 3.0f * s), static_cast<int>(3.6f * s),
                static_cast<int>(6.0f * s), col);
  DrawTriangle({c.x - 4.2f * s, c.y - 3.0f * s},
               {c.x - 4.2f * s, c.y + 3.0f * s},
               {c.x + 1.5f * s, c.y - 6.5f * s}, col);
  DrawTriangle({c.x - 4.2f * s, c.y + 3.0f * s},
               {c.x + 1.5f * s, c.y + 6.5f * s},
               {c.x + 1.5f * s, c.y - 6.5f * s}, col);

  if (muted || vol <= 0.01f) {
    DrawLineEx({c.x + 3.8f * s, c.y - 3.5f * s},
               {c.x + 8.5f * s, c.y + 3.5f * s}, 1.8f * s, errCol);
    DrawLineEx({c.x + 8.5f * s, c.y - 3.5f * s},
               {c.x + 3.8f * s, c.y + 3.5f * s}, 1.8f * s, errCol);
  } else {
    DrawRing({c.x + 2.0f * s, c.y}, 3.2f * s, 4.6f * s, -50.0f, 50.0f, 12, col);
    if (vol > 0.45f) {
      DrawRing({c.x + 2.0f * s, c.y}, 6.0f * s, 7.4f * s, -55.0f, 55.0f, 12,
               col);
    }
  }
}

void drawIconTrash(Vector2 c, float s, Color col) {
  DrawLineEx({c.x - 5.5f * s, c.y - 4.5f * s}, {c.x + 5.5f * s, c.y - 4.5f * s},
             1.8f * s, col);
  DrawLineEx({c.x - 2.2f * s, c.y - 6.8f * s}, {c.x + 2.2f * s, c.y - 6.8f * s},
             1.8f * s, col);
  DrawRectangleLinesEx({c.x - 4.2f * s, c.y - 3.2f * s, 8.4f * s, 9.6f * s},
                       1.6f * s, col);
  DrawLineEx({c.x - 1.5f * s, c.y - 1.0f * s}, {c.x - 1.5f * s, c.y + 4.2f * s},
             1.3f * s, col);
  DrawLineEx({c.x + 1.5f * s, c.y - 1.0f * s}, {c.x + 1.5f * s, c.y + 4.2f * s},
             1.3f * s, col);
}

void drawIconFolder(Vector2 c, float s, Color col) {
  DrawRectangleRounded({c.x - 7.5f * s, c.y - 4.0f * s, 15.0f * s, 10.0f * s},
                       0.2f, 4, col);
  DrawRectangleRounded({c.x - 7.5f * s, c.y - 6.2f * s, 7.0f * s, 3.5f * s},
                       0.3f, 4, col);
}

void drawIconPlus(Vector2 c, float s, Color col) {
  DrawLineEx({c.x - 6.0f * s, c.y}, {c.x + 6.0f * s, c.y}, 1.9f * s, col);
  DrawLineEx({c.x, c.y - 6.0f * s}, {c.x, c.y + 6.0f * s}, 1.9f * s, col);
}

void drawIconSun(Vector2 c, float s, Color col) {
  DrawCircleV(c, 3.5f * s, col);
  constexpr float kDeg2Rad = 3.14159265f / 180.0f;
  for (int i = 0; i < 8; ++i) {
    const float a = static_cast<float>(i) * 45.0f * kDeg2Rad;
    DrawLineEx({c.x + std::cos(a) * 5.4f * s, c.y + std::sin(a) * 5.4f * s},
               {c.x + std::cos(a) * 7.8f * s, c.y + std::sin(a) * 7.8f * s},
               1.7f * s, col);
  }
}

void drawIconMoon(Vector2 c, float s, Color col, Color cutout) {
  DrawCircleV(c, 7.4f * s, col);
  DrawCircleV({c.x + 3.4f * s, c.y - 2.4f * s}, 5.9f * s, cutout);
}

void drawIconChevron(Vector2 c, float s, bool pointUp, Color col) {
  const float dy = pointUp ? -2.2f * s : 2.2f * s;
  DrawLineEx({c.x - 4.0f * s, c.y - dy}, {c.x, c.y + dy}, 1.8f * s, col);
  DrawLineEx({c.x, c.y + dy}, {c.x + 4.0f * s, c.y - dy}, 1.8f * s, col);
}

void drawIconCheck(Vector2 c, float s, Color col) {
  DrawLineEx({c.x - 5.2f * s, c.y + 0.4f * s}, {c.x - 1.4f * s, c.y + 4.4f * s},
             2.1f * s, col);
  DrawLineEx({c.x - 1.7f * s, c.y + 4.2f * s}, {c.x + 5.6f * s, c.y - 4.2f * s},
             2.1f * s, col);
}

void drawIconAlert(Vector2 c, float s, Color col) {
  DrawLineEx({c.x, c.y - 5.2f * s}, {c.x, c.y + 1.2f * s}, 2.2f * s, col);
  DrawCircleV({c.x, c.y + 4.8f * s}, 1.45f * s, col);
}

void drawIconAlbumMini(Vector2 c, float s, Color col) {
  DrawRing(c, 4.2f * s, 6.2f * s, 0.0f, 360.0f, 20, col);
  DrawCircleV(c, 1.8f * s, col);
}

enum class ToastIcon {
  Check,
  Alert,
  Music,
  Pause,
  Shuffle,
  Repeat,
  VolumeOn,
  VolumeMuted,
  ThemeLight,
  ThemeDark,
  Trash,
  Plus
};

ToastIcon inferToastIcon(const std::string &msg, bool isErr) {
  if (isErr)
    return ToastIcon::Alert;
  if (msg.find("tạm dừng") != std::string::npos)
    return ToastIcon::Pause;
  if (msg.find("Đang phát") != std::string::npos ||
      msg.find("Tiếp tục phát") != std::string::npos ||
      msg.find("Đã nạp") != std::string::npos ||
      msg.find("phát hết") != std::string::npos) {
    return ToastIcon::Music;
  }
  if (msg.find("Ngẫu nhiên") != std::string::npos)
    return ToastIcon::Shuffle;
  if (msg.find("Lặp") != std::string::npos)
    return ToastIcon::Repeat;
  if (msg.find("tắt tiếng") != std::string::npos ||
      msg.find("Mute") != std::string::npos)
    return ToastIcon::VolumeMuted;
  if (msg.find("bật lại âm thanh") != std::string::npos)
    return ToastIcon::VolumeOn;
  if (msg.find("giao diện sáng") != std::string::npos)
    return ToastIcon::ThemeLight;
  if (msg.find("giao diện tối") != std::string::npos)
    return ToastIcon::ThemeDark;
  if (msg.find("Đã xóa") != std::string::npos ||
      msg.find("xác nhận xóa") != std::string::npos) {
    return ToastIcon::Trash;
  }
  if (msg.find("Đã thêm") != std::string::npos ||
      msg.find("kéo thả thêm") != std::string::npos ||
      msg.find("chọn và thêm") != std::string::npos) {
    return ToastIcon::Plus;
  }
  return ToastIcon::Check;
}

enum class M3Icon { None, Plus, Folder };

// Vẽ nút dạng pill có icon tùy chọn, state layer hover/press và căn giữa nội
// dung
bool drawM3PillButton(const Font &font, Rectangle rect,
                      const std::string &label, float fontSize,
                      Color containerCol, Color contentCol, M3Icon icon,
                      int &desiredCursor, bool interactive = true) {
  const Vector2 mouse = GetMousePosition();
  const bool hovered = interactive && CheckCollisionPointRec(mouse, rect);
  const bool pressed = hovered && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
  const bool clicked = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

  if (hovered)
    desiredCursor = MOUSE_CURSOR_POINTING_HAND;

  const float radius = rect.height * 0.5f;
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
    if (icon == M3Icon::Plus)
      drawIconPlus(iconCenter, 0.9f, contentCol);
    if (icon == M3Icon::Folder)
      drawIconFolder(iconCenter, 0.88f, contentCol);
  }

  // bù -0.5px cho font Roboto tiếng Việt cân giữa
  drawTextVN(font, label, {startX + iconSpan, centerY - textSz.y * 0.5f - 0.5f},
             fontSize, contentCol);
  return clicked;
}

void drawIconWinMin(Vector2 c, Color col) {
  DrawLineEx({c.x - 5.5f, c.y}, {c.x + 5.5f, c.y}, 1.5f, col);
}

void drawIconWinMax(Vector2 c, bool maximized, Color col) {
  if (!maximized) {
    DrawRectangleLinesEx({c.x - 5.0f, c.y - 5.0f, 10.0f, 10.0f}, 1.4f, col);
    return;
  }
  // Biểu tượng khôi phục cửa sổ gồm 2 ô vuông chồng lệch nhau
  DrawRectangleLinesEx({c.x - 5.0f, c.y - 3.0f, 8.0f, 8.0f}, 1.4f, col);
  DrawLineEx({c.x - 2.5f, c.y - 5.0f}, {c.x + 5.0f, c.y - 5.0f}, 1.4f, col);
  DrawLineEx({c.x + 5.0f, c.y - 5.0f}, {c.x + 5.0f, c.y + 2.5f}, 1.4f, col);
}

void drawIconWinClose(Vector2 c, Color col) {
  DrawLineEx({c.x - 4.8f, c.y - 4.8f}, {c.x + 4.8f, c.y + 4.8f}, 1.6f, col);
  DrawLineEx({c.x + 4.8f, c.y - 4.8f}, {c.x - 4.8f, c.y + 4.8f}, 1.6f, col);
}

// --- Bộ phân tích phổ âm thanh thời gian thực (Cooley-Tukey Radix-2 FFT) ---
constexpr int kFftSize = 1024;
constexpr int kSpectrumBars = 36;

std::mutex gAudioVisMutex;
float gAudioRing[kFftSize] = {};
int gAudioWritePos = 0;

void clearAudioVisBuffer() {
  std::lock_guard<std::mutex> lock(gAudioVisMutex);
  std::memset(gAudioRing, 0, sizeof(gAudioRing));
  gAudioWritePos = 0;
}

// Callback chạy trên audio thread của Raylib 5.5, nhận PCM float stereo đã trộn
void audioSpectrumProcessor(void *bufferData, unsigned int frames) {
  if (bufferData == nullptr || frames == 0) {
    return;
  }
  const float *samples = static_cast<const float *>(bufferData);
  std::lock_guard<std::mutex> lock(gAudioVisMutex);
  for (unsigned int i = 0; i < frames; ++i) {
    const float mono = 0.5f * (samples[i * 2] + samples[i * 2 + 1]);
    gAudioRing[gAudioWritePos] = mono;
    gAudioWritePos = (gAudioWritePos + 1) & (kFftSize - 1);
  }
}

void computeRadix2Fft(std::complex<float> *data, int n) {
  constexpr float kPi = 3.14159265358979323846f;
  for (int i = 1, j = 0; i < n; ++i) {
    int bit = n >> 1;
    for (; (j & bit) != 0; bit >>= 1) {
      j ^= bit;
    }
    j ^= bit;
    if (i < j) {
      std::swap(data[i], data[j]);
    }
  }

  for (int len = 2; len <= n; len <<= 1) {
    const float ang = -2.0f * kPi / static_cast<float>(len);
    const std::complex<float> wlen(std::cos(ang), std::sin(ang));
    const int half = len >> 1;
    for (int i = 0; i < n; i += len) {
      std::complex<float> w(1.0f, 0.0f);
      for (int j = 0; j < half; ++j) {
        const std::complex<float> u = data[i + j];
        const std::complex<float> v = data[i + j + half] * w;
        data[i + j] = u + v;
        data[i + j + half] = u - v;
        w *= wlen;
      }
    }
  }
}

void updateRealSpectrumHeights(float (&heights)[kSpectrumBars], bool active,
                               float volume, float dt) {
  if (!active) {
    const float decayStep = std::min(1.0f, dt * 9.0f);
    for (int i = 0; i < kSpectrumBars; ++i) {
      heights[i] += (4.0f - heights[i]) * decayStep;
    }
    return;
  }

  float localSamples[kFftSize] = {};
  {
    std::lock_guard<std::mutex> lock(gAudioVisMutex);
    int readPos = gAudioWritePos;
    for (int i = 0; i < kFftSize; ++i) {
      localSamples[i] = gAudioRing[readPos];
      readPos = (readPos + 1) & (kFftSize - 1);
    }
  }

  constexpr float kPi = 3.14159265358979323846f;
  const float invVol = 1.0f / std::max(0.15f, volume);
  std::complex<float> fftBuf[kFftSize];
  for (int i = 0; i < kFftSize; ++i) {
    const float hann =
        0.5f * (1.0f - std::cos((2.0f * kPi * static_cast<float>(i)) /
                                static_cast<float>(kFftSize - 1)));
    fftBuf[i] = std::complex<float>(localSamples[i] * hann * invVol, 0.0f);
  }

  computeRadix2Fft(fftBuf, kFftSize);

  constexpr int kHalfBins = kFftSize / 2;
  float mags[kHalfBins] = {};
  const float normScale = 2.0f / static_cast<float>(kFftSize);
  for (int k = 0; k < kHalfBins; ++k) {
    mags[k] = std::abs(fftBuf[k]) * normScale;
  }

  // Ánh xạ logarit từ bin 1 (~45 Hz) tới bin 340 (~16 kHz) để dải Bass-Mid-Treble cân đối theo tai nghe
  constexpr float kMaxBin = 340.0f;
  for (int b = 0; b < kSpectrumBars; ++b) {
    const float t0 = static_cast<float>(b) / static_cast<float>(kSpectrumBars);
    const float t1 =
        static_cast<float>(b + 1) / static_cast<float>(kSpectrumBars);
    const float tMid =
        (static_cast<float>(b) + 0.5f) / static_cast<float>(kSpectrumBars);

    const int binStart = std::max(1, static_cast<int>(std::floor(std::pow(kMaxBin, t0))));
    const int binEnd = std::clamp(static_cast<int>(std::floor(std::pow(kMaxBin, t1))),
                                  binStart, kHalfBins - 1);

    float peak = 0.0f;
    if (binEnd > binStart) {
      for (int k = binStart; k <= binEnd; ++k) {
        peak = std::max(peak, mags[k]);
      }
    } else {
      const float fBin = std::clamp(std::pow(kMaxBin, tMid), 1.0f,
                                    static_cast<float>(kHalfBins - 2));
      const int k0 = static_cast<int>(std::floor(fBin));
      const float frac = fBin - static_cast<float>(k0);
      peak = mags[k0] * (1.0f - frac) + mags[k0 + 1] * frac;
    }

    const float db = 20.0f * std::log10(peak + 1e-6f) + 8.0f * t0;
    const float level = std::clamp((db + 54.0f) / 44.0f, 0.0f, 1.0f);
    const float targetH = 4.0f + 24.0f * std::pow(level, 1.15f);

    const float rate = (targetH > heights[b]) ? 24.0f : 9.0f;
    heights[b] += (targetH - heights[b]) * std::min(1.0f, dt * rate);
  }
}

} // namespace

// --- Main ---
int main(int argc, char *argv[]) {
  if (argc > 1 && std::strcmp(argv[1], "--generate-samples-only") == 0) {
    const fs::path musicDir = fs::current_path() / "assets" / "music";
    ensureSampleMusicFiles(musicDir);
    return 0;
  }

  SetConfigFlags(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_RESIZABLE |
                 FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT);
  InitWindow(kInitWinWidth, kInitWinHeight, "Playlist Studio");
  installCustomWindowChrome(GetWindowHandle(), true);
  // Tắt phím Esc thoát ứng dụng mặc định để dành Esc cho việc đóng menu và
  // dialog phím tắt
  SetExitKey(KEY_NULL);
  const float dpiScale = std::max(1.0f, std::min(3.0f, GetWindowScaleDPI().x));
  SetWindowMinSize(static_cast<int>(980.0f * dpiScale),
                   static_cast<int>(640.0f * dpiScale));
  SetTargetFPS(60);
  InitAudioDevice();
  AttachAudioMixedProcessor(audioSpectrumProcessor);

  const fs::path assetsDir = resolveAssetsDir();
  const fs::path fontsDir = assetsDir / "fonts";
  const fs::path musicDir = hasEmbeddedAssets()
                                ? getStandaloneMusicCacheDir()
                                : (assetsDir / "music");
  ensureSampleMusicFiles(musicDir);

  const fs::path fontRegPath = fontsDir / "Roboto-Regular.ttf";
  const fs::path fontMedPath = fontsDir / "Roboto-Medium.ttf";
  const fs::path fontBoldPath = fontsDir / "Roboto-Bold.ttf";

  UiFonts fonts;
  fonts.smReg = loadExactVietnameseFont(
      EmbeddedFontId::Regular, fontRegPath, "C:/Windows/Fonts/segoeui.ttf",
      kFontSmPx, dpiScale);
  fonts.smBold = loadExactVietnameseFont(
      EmbeddedFontId::Medium, fontMedPath, "C:/Windows/Fonts/segoeuib.ttf",
      kFontSmPx, dpiScale);
  fonts.bodyReg = loadExactVietnameseFont(
      EmbeddedFontId::Regular, fontRegPath, "C:/Windows/Fonts/segoeui.ttf",
      kFontBodyPx, dpiScale);
  fonts.bodyBold = loadExactVietnameseFont(
      EmbeddedFontId::Medium, fontMedPath, "C:/Windows/Fonts/segoeuib.ttf",
      kFontBodyPx, dpiScale);
  fonts.titleBold = loadExactVietnameseFont(
      EmbeddedFontId::Bold, fontBoldPath, "C:/Windows/Fonts/segoeuib.ttf",
      kFontTitlePx, dpiScale);
  fonts.heroReg = loadExactVietnameseFont(
      EmbeddedFontId::Regular, fontRegPath, "C:/Windows/Fonts/segoeui.ttf", 24,
      dpiScale);
  fonts.heroMed = loadExactVietnameseFont(
      EmbeddedFontId::Medium, fontMedPath, "C:/Windows/Fonts/segoeuib.ttf", 24,
      dpiScale);
  fonts.heroBold = loadExactVietnameseFont(
      EmbeddedFontId::Bold, fontBoldPath, "C:/Windows/Fonts/segoeuib.ttf", 42,
      dpiScale);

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
  // Hệ số biến hình nút Play/Pause (0: tròn khi tạm dừng, 1: bo góc vuông khi
  // đang phát)
  float fabMorph = 0.0f;
  float spectrumHeights[kSpectrumBars] = {};
  for (float &h : spectrumHeights) {
    h = 4.0f;
  }
  int activeCursor = MOUSE_CURSOR_DEFAULT;

  constexpr float kSnackbarDuration = 3.2f;
  std::string statusMessage =
      "Sẵn sàng! Bấm Phát, kéo thả file hoặc nhấn F1 / ? để xem phím tắt.";
  bool statusIsError = false;
  ToastIcon statusIcon = ToastIcon::Check;
  float snackbarTimer = 0.0f;
  float snackbarElapsed = 0.0f;

  // Cập nhật thông báo trạng thái và bật bộ đếm hiển thị toast ở giữa cạnh trên
  // (3.2 giây)
  auto setStatus = [&](const std::string &msg, bool isErr = false,
                       bool showSnackbar = true) {
    const bool wasVisible = (snackbarTimer > 0.0f);
    statusMessage = msg;
    statusIsError = isErr;
    statusIcon = inferToastIcon(msg, isErr);
    if (showSnackbar) {
      snackbarTimer = kSnackbarDuration;
      // Nếu thông báo cũ đang hiện thì tạo nhịp nảy nhẹ mượt mà thay vì trượt
      // lại từ ngoài cửa sổ
      snackbarElapsed = wasVisible ? 0.09f : 0.0f;
    }
  };

  // Dừng và giải phóng hoàn toàn stream âm thanh cùng texture ảnh bìa của bài
  // hiện tại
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
    clearAudioVisBuffer();
  };

  // Đăng ký callback để Playlist tự giải phóng stream audio trước khi delete
  // node bài đang phát
  playlist.setOnBeforeDeleteCurrent([&](const SongNode *nodeAboutToDelete) {
    (void)nodeAboutToDelete;
    unloadCurrentAudio();
  });

  // Tự động điều chỉnh targetScrollY để giữ bài hát đang phát luôn nằm gọn
  // trong khung nhìn danh sách
  auto scrollToCurrent = [&]() {
    const int idx = playlist.getCurrentIndex();
    if (idx < 0)
      return;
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

  // Nạp stream nhạc và ảnh bìa cho bài hát đang trỏ bởi current; chỉ tự phát
  // khi autoPlay = true
  auto loadAndPlayCurrent = [&](bool autoPlay) {
    unloadCurrentAudio();

    SongNode *cur = playlist.getCurrent();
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
      setStatus(std::string(playlist.getShuffle() ? "Đang phát (Ngẫu nhiên): "
                                                  : "Đang phát: ") +
                cur->title);
    } else {
      isPlaying = false;
      isPaused = false;
      setStatus("Đã nạp sẵn sàng: " + cur->title, false, false);
    }
  };

  // Chuyển đổi qua lại giữa Phát / Tạm dừng / Tiếp tục (nạp bài đầu tiên nếu
  // chưa nạp stream)
  auto togglePlayPause = [&]() {
    if (playlist.isEmpty()) {
      setStatus("Danh sách đang rỗng, hãy thêm bài hát nhé", true);
      return;
    }
    if (!isMusicLoaded) {
      loadAndPlayCurrent(true);
    } else if (isPlaying) {
      PauseMusicStream(currentMusic);
      isPlaying = false;
      isPaused = true;
      setStatus("Đã tạm dừng phát nhạc");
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

  // Đọc metadata từ file rồi tạo node mới gắn vào cuối danh sách phát
  auto addTrackWithMetadata = [&](const fs::path &p,
                                  const std::string &fallbackTitle) {
    const std::string utf8Path = pathToUtf8(p);
    const AudioMetadata meta = readAudioMetadata(utf8Path);
    const std::string displayTitle =
        meta.title.empty() ? fallbackTitle : meta.title;
    SongNode *node = playlist.addSong(displayTitle, utf8Path);
    if (node != nullptr) {
      node->artist = meta.artist;
      node->album = meta.album;
      node->genre = meta.genre;
      node->year = meta.year;
      node->bitrateKbps = meta.bitrateKbps;
      node->sampleRateHz = meta.sampleRateHz;
      node->channels = meta.channels;
    }
    return node;
  };

  auto addSampleTracks = [&](bool playFirstIfEmpty, bool showToast = true) {
    ensureSampleMusicFiles(musicDir);
    const bool wasEmpty = playlist.isEmpty();
    int addedCount = 0;

    std::error_code ec;
    for (fs::directory_iterator it(musicDir, ec);
         !ec && it != fs::directory_iterator(); it.increment(ec)) {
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
      setStatus("Đã nạp " + std::to_string(addedCount) +
                    " bài nhạc mẫu vào danh sách phát",
                false, showToast);
    }
  };

  addSampleTracks(false, false);

  bool isDraggingSeek = false;
  bool addMenuOpen = false;
  bool shortcutsDialogOpen = false;
  SongNode *confirmDeleteTarget = nullptr;
  float confirmDeleteAnim = 0.0f;

  // Thực thi xóa một bài hát sau khi người dùng đã xác nhận (dùng chung cho nút
  // [Xóa] và phím Delete/Enter)
  auto executeDeleteSong = [&](SongNode *target) {
    if (target == nullptr)
      return;
    const bool deletedWasCurrent = (target == playlist.getCurrent());
    const std::string removedTitle = target->title;
    confirmDeleteTarget = nullptr;
    confirmDeleteAnim = 0.0f;

    if (playlist.deleteSong(target)) {
      if (playlist.isEmpty()) {
        setStatus("Đã xóa \"" + removedTitle + "\". Danh sách hiện đang rỗng");
      } else if (deletedWasCurrent) {
        // Xóa bài đang phát -> dừng và nạp sẵn bài kế tiếp, không tự phát
        loadAndPlayCurrent(false);
        setStatus("Đã xóa \"" + removedTitle +
                  "\". Sẵn sàng: " + playlist.getCurrent()->title);
      } else {
        setStatus("Đã xóa \"" + removedTitle + "\" khỏi danh sách phát");
      }
    }
  };

  // Kiểm tra hợp lệ, thêm một file nhạc vào playlist và nạp phát ngay nếu trước
  // đó danh sách rỗng
  auto tryAddFromPath = [&](const std::string &rawInput,
                            bool autoPlayIfFirst) -> bool {
    const std::string cleaned = cleanPathInput(rawInput);
    if (cleaned.empty()) {
      setStatus("Hãy bấm [Thêm nhạc] hoặc kéo thả file .mp3/.wav vào cửa sổ",
                true);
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
    SongNode *added = addTrackWithMetadata(p, title);

    if (wasEmpty) {
      loadAndPlayCurrent(autoPlayIfFirst);
    }
    setStatus("Đã thêm \"" + (added ? added->title : title) +
              "\" vào danh sách phát");
    return true;
  };

  // Quét trực tiếp các file .mp3 / .wav trong thư mục và thêm từng bài vào
  // playlist (không dùng std::vector)
  auto addFolderTracks = [&](const fs::path &folderPath,
                             bool autoPlayIfEmpty) -> int {
    std::error_code ec;
    if (!fs::exists(folderPath, ec) || !fs::is_directory(folderPath, ec)) {
      setStatus("Thư mục không hợp lệ!", true);
      return 0;
    }

    int added = 0;
    for (fs::directory_iterator it(folderPath, ec);
         !ec && it != fs::directory_iterator(); it.increment(ec)) {
      std::error_code fileEc;
      if (it->is_regular_file(fileEc) && isSupportedAudioFile(it->path())) {
        if (tryAddFromPath(pathToUtf8(it->path()),
                           autoPlayIfEmpty && added == 0)) {
          added++;
        }
      }
    }

    const std::string folderName = pathToUtf8(folderPath.filename());
    if (added == 0) {
      setStatus("Không tìm thấy file .mp3 hoặc .wav nào trong thư mục \"" +
                    folderName + "\".",
                true);
    } else {
      setStatus("Đã thêm " + std::to_string(added) + " bài hát từ thư mục \"" +
                folderName + "\".");
    }
    return added;
  };

  // --- Vòng lặp chính ---
  while (!WindowShouldClose()) {
    // Giới hạn dt tối đa 50ms để khi đóng hộp thoại Windows hoặc kéo cửa sổ
    // không làm nhảy animation và tắt mất toast
    const float dt = std::min(GetFrameTime(), 0.05f);
    const float nowSec = static_cast<float>(GetTime());

    // Đồng bộ tọa độ chuột với tỷ lệ HiDPI của cửa sổ để vùng bấm khớp chính
    // xác vị trí vẽ
    const Vector2 dpi = GetWindowScaleDPI();
    const float scaleX = std::clamp(dpi.x, 1.0f, 3.0f);
    const float scaleY = std::clamp(dpi.y, 1.0f, 3.0f);
    SetMouseScale(1.0f / scaleX, 1.0f / scaleY);
    const float winW = static_cast<float>(GetRenderWidth()) / scaleX;
    const float winH = static_cast<float>(GetRenderHeight()) / scaleY;
    int desiredCursor = MOUSE_CURSOR_DEFAULT;

    const M3Theme &th = isDarkTheme ? kM3Dark : kM3Light;

    if (snackbarTimer > 0.0f) {
      snackbarTimer = std::max(0.0f, snackbarTimer - dt);
      snackbarElapsed += dt;
    }

    if (confirmDeleteTarget != nullptr &&
        !playlist.contains(confirmDeleteTarget)) {
      confirmDeleteTarget = nullptr;
      confirmDeleteAnim = 0.0f;
    }
    if (confirmDeleteTarget != nullptr) {
      confirmDeleteAnim = std::min(1.0f, confirmDeleteAnim + dt * 7.0f);
    } else {
      confirmDeleteAnim = 0.0f;
    }

    // Cập nhật mượt hiệu ứng biến hình FAB, đĩa quay và phổ sóng FFT thời gian thực
    fabMorph +=
        ((isPlaying ? 1.0f : 0.0f) - fabMorph) * std::min(1.0f, dt * 11.0f);

    if (isPlaying) {
      discAngle += dt * 42.0f;
      if (discAngle >= 360.0f)
        discAngle -= 360.0f;
    }
    updateRealSpectrumHeights(
        spectrumHeights, isPlaying && !isMuted && volume > 0.001f, volume, dt);

    // Bơm buffer cho stream âm thanh và tự động chuyển bài khi phát chạm cuối
    // file
    if (isMusicLoaded && isPlaying) {
      UpdateMusicStream(currentMusic);

      const float lengthSec = GetMusicTimeLength(currentMusic);
      const float playedSec = GetMusicTimePlayed(currentMusic);
      const bool streamStopped = !IsMusicStreamPlaying(currentMusic);
      const bool reachedTimeEnd =
          (lengthSec > 0.1f && playedSec >= lengthSec - 0.06f);

      if (streamStopped || reachedTimeEnd) {
        const MoveResult res = playlist.nextSong();
        if (res == MoveResult::Moved) {
          loadAndPlayCurrent(true);
        } else if (res == MoveResult::ReachedEnd) {
          StopMusicStream(currentMusic);
          SeekMusicStream(currentMusic, 0.0f);
          isPlaying = false;
          isPaused = false;
          setStatus("Đã phát hết danh sách (Lặp tất cả đang TẮT)");
        }
      }
    }

    // Nhận file hoặc thư mục người dùng kéo thả thẳng từ Explorer vào cửa sổ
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
        setStatus("Đã thêm " + std::to_string(added) +
                  " bài hát vào danh sách phát");
      }
      UnloadDroppedFiles(dropped);
    }

    // Xử lý phím mở bảng hướng dẫn (F1 hoặc Shift+/) và phím Esc để đóng
    // overlay đang mở
    const bool helpKeyPressed =
        IsKeyPressed(KEY_F1) ||
        ((IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) &&
         IsKeyPressed(KEY_SLASH));
    if (helpKeyPressed) {
      shortcutsDialogOpen = !shortcutsDialogOpen;
      if (shortcutsDialogOpen) {
        addMenuOpen = false;
        confirmDeleteTarget = nullptr;
        confirmDeleteAnim = 0.0f;
      }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
      if (shortcutsDialogOpen) {
        shortcutsDialogOpen = false;
      } else if (addMenuOpen) {
        addMenuOpen = false;
      } else if (confirmDeleteTarget != nullptr) {
        confirmDeleteTarget = nullptr;
        confirmDeleteAnim = 0.0f;
      }
    }

    // Chỉ xử lý các phím tắt điều khiển phát khi hộp thoại phím tắt đang đóng
    if (!shortcutsDialogOpen) {
      if (IsKeyPressed(KEY_SPACE)) {
        togglePlayPause();
      } else if (IsKeyPressed(KEY_N)) {
        const MoveResult res = playlist.nextSong();
        if (res == MoveResult::Moved)
          loadAndPlayCurrent(true);
        else if (res == MoveResult::ReachedEnd)
          setStatus("Đang ở bài cuối và Lặp vòng đang TẮT", true);
      } else if (IsKeyPressed(KEY_P)) {
        const MoveResult res = playlist.prevSong();
        if (res == MoveResult::Moved)
          loadAndPlayCurrent(true);
        else if (res == MoveResult::ReachedStart)
          setStatus("Đang ở bài đầu tiên và Lặp vòng đang TẮT", true);
      } else if (IsKeyPressed(KEY_R)) {
        playlist.toggleShuffle();
        setStatus(playlist.getShuffle()
                      ? "Đã BẬT chế độ Ngẫu nhiên"
                      : "Đã TẮT chế độ Ngẫu nhiên (chuyển bài tuần tự)");
      } else if (IsKeyPressed(KEY_L)) {
        playlist.toggleRepeatAll();
        setStatus(playlist.getRepeatAll() ? "Đã BẬT Lặp toàn bộ danh sách"
                                          : "Đã TẮT Lặp toàn bộ danh sách");
      } else if (IsKeyPressed(KEY_T)) {
        isDarkTheme = !isDarkTheme;
        updateWindowChromeTheme(GetWindowHandle(), isDarkTheme);
        setStatus(isDarkTheme ? "Chuyển sang giao diện tối"
                              : "Chuyển sang giao diện sáng");
      } else if (IsKeyPressed(KEY_M)) {
        isMuted = !isMuted;
        if (isMuted) {
          volumeBeforeMute = volume;
          if (isMusicLoaded)
            SetMusicVolume(currentMusic, 0.0f);
          setStatus("Đã tắt tiếng (Mute)");
        } else {
          volume = volumeBeforeMute > 0.01f ? volumeBeforeMute : 0.6f;
          if (isMusicLoaded)
            SetMusicVolume(currentMusic, volume);
          setStatus("Đã bật lại âm thanh");
        }
      } else if (IsKeyPressed(KEY_RIGHT) && isMusicLoaded) {
        const float len = GetMusicTimeLength(currentMusic);
        const float pos =
            std::min(len - 0.1f, GetMusicTimePlayed(currentMusic) + 5.0f);
        SeekMusicStream(currentMusic, std::max(0.0f, pos));
      } else if (IsKeyPressed(KEY_LEFT) && isMusicLoaded) {
        const float pos =
            std::max(0.0f, GetMusicTimePlayed(currentMusic) - 5.0f);
        SeekMusicStream(currentMusic, pos);
      } else if (IsKeyPressed(KEY_UP)) {
        isMuted = false;
        volume = std::min(1.0f, volume + 0.05f);
        if (isMusicLoaded)
          SetMusicVolume(currentMusic, volume);
      } else if (IsKeyPressed(KEY_DOWN)) {
        volume = std::max(0.0f, volume - 0.05f);
        isMuted = (volume <= 0.001f);
        if (isMusicLoaded)
          SetMusicVolume(currentMusic, volume);
      } else if (IsKeyPressed(KEY_DELETE) && !playlist.isEmpty()) {
        SongNode *cur = playlist.getCurrent();
        if (confirmDeleteTarget == cur && cur != nullptr) {
          executeDeleteSong(cur);
        } else if (cur != nullptr) {
          confirmDeleteTarget = cur;
          confirmDeleteAnim = 0.0f;
          scrollToCurrent();
          setStatus("Nhấn Delete lần nữa hoặc bấm [Xóa] để xác nhận xóa \"" +
                    cur->title + "\"");
        }
      } else if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) &&
                 confirmDeleteTarget != nullptr) {
        executeDeleteSong(confirmDeleteTarget);
      }
    }

    // Bố cục 2 cột co giãn theo kích thước cửa sổ
    const float pad = 24.0f;
    const float gap = 16.0f;
    const float topBarH = 64.0f;
    const float bodyTop = topBarH + 6.0f;
    const float bodyH = std::max(360.0f, winH - bodyTop - pad);

    const float leftW = std::clamp(winW * 0.34f, 360.0f, 600.0f);
    const float rightX = pad + leftW + gap;
    const float rightW = std::max(500.0f, winW - rightX - pad);
    const float playerH = bodyH;

    const Vector2 mousePos = GetMousePosition();

    // Tính trước tọa độ nút [Thêm nhạc] và menu thả xuống để chặn bấm xuyên
    // xuống nền và hỗ trợ click ra ngoài để đóng
    const Rectangle leftPanel = {pad, bodyTop, leftW, bodyH};
    const float actionInnerW = leftPanel.width - 40.0f;
    const float actionGap = 10.0f;
    const float addBtnW = std::floor((actionInnerW - actionGap) * 0.58f);
    const float sampleBtnW = actionInnerW - actionGap - addBtnW;
    const Rectangle btnAddMusicRect = {leftPanel.x + 20.0f, leftPanel.y + 64.0f,
                                       addBtnW, 40.0f};
    const Rectangle btnSampleRect = {btnAddMusicRect.x + addBtnW + actionGap,
                                     leftPanel.y + 64.0f, sampleBtnW, 40.0f};
    const float menuW = std::max(btnAddMusicRect.width, 224.0f);
    const Rectangle addMenuRect = {
        btnAddMusicRect.x, btnAddMusicRect.y + btnAddMusicRect.height + 6.0f,
        menuW, 108.0f};

    // Khóa tương tác với các control bên dưới khi menu thả xuống hoặc dialog
    // phím tắt đang mở
    const bool allowBgInput = !addMenuOpen && !shortcutsDialogOpen;
    const bool anyMouseDismiss = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) ||
                                 IsMouseButtonPressed(MOUSE_RIGHT_BUTTON);
    if (addMenuOpen && anyMouseDismiss &&
        !CheckCollisionPointRec(mousePos, addMenuRect) &&
        !CheckCollisionPointRec(mousePos, btnAddMusicRect)) {
      addMenuOpen = false;
    }

    BeginDrawing();
    ClearBackground(th.surface);

    // Thanh tiêu đề tích hợp: logo, tên ứng dụng, nút (?), Sáng/Tối và cụm Thu
    // nhỏ / Phóng to / Đóng
    const float barCenterY = topBarH * 0.5f;
    const Rectangle brandBox = {pad, 13.0f, 38.0f, 38.0f};
    DrawRectangleRounded(brandBox, cornerRoundness(brandBox, 12.0f), 12,
                         th.primaryContainer);
    drawIconMusicNote({brandBox.x + 18.0f, brandBox.y + 19.0f}, 0.96f,
                      th.onPrimaryContainer);

    drawTextVN(
        fonts.titleBold, "Playlist Studio",
        {pad + 50.0f, brandBox.y + (brandBox.height - kFontTitle) * 0.5f},
        kFontTitle, th.onSurface);
    const float brandTitleRight =
        pad + 50.0f + measureVN(fonts.titleBold, "Playlist Studio", kFontTitle);

    // Cụm nút cửa sổ góc phải (Đóng / Phóng to / Thu nhỏ)
    const Rectangle closeRect = {winW - 10.0f - 44.0f, barCenterY - 18.0f,
                                 44.0f, 36.0f};
    const Rectangle maxRect = {closeRect.x - 4.0f - 42.0f, barCenterY - 18.0f,
                               42.0f, 36.0f};
    const Rectangle minRect = {maxRect.x - 4.0f - 42.0f, barCenterY - 18.0f,
                               42.0f, 36.0f};

    DrawLineEx({minRect.x - 10.0f, barCenterY - 10.0f},
               {minRect.x - 10.0f, barCenterY + 10.0f}, 1.0f,
               colorWithAlpha(th.outlineVariant, 160));

    const Vector2 themeCenter = {minRect.x - 41.0f, barCenterY};
    const Vector2 helpCenter = {themeCenter.x - 46.0f, barCenterY};

    // Cập nhật ranh giới vùng kéo thanh tiêu đề cho Win32 WM_NCHITTEST
    updateWindowChromeLayout(topBarH, helpCenter.x - 24.0f, allowBgInput);

    // Nút (?) mở bảng phím tắt
    const bool helpHover =
        !addMenuOpen && CheckCollisionPointCircle(mousePos, helpCenter, 19.0f);
    const bool helpPress = helpHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (helpHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    DrawCircleV(helpCenter, 19.0f,
                shortcutsDialogOpen ? th.primaryContainer : th.surfaceHigh);
    drawM3CircleStateLayer(helpCenter, 19.0f,
                           shortcutsDialogOpen ? th.onPrimaryContainer
                                               : th.onSurface,
                           helpHover, helpPress);
    {
      constexpr float kHelpQPx = 20.0f;
      const Vector2 qSz = MeasureTextEx(fonts.titleBold, "?", kHelpQPx, 0.0f);
      drawTextVN(
          fonts.titleBold, "?",
          {helpCenter.x - qSz.x * 0.5f, helpCenter.y - qSz.y * 0.5f - 0.5f},
          kHelpQPx, shortcutsDialogOpen ? th.onPrimaryContainer : th.onSurface);
    }
    if (helpHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      shortcutsDialogOpen = !shortcutsDialogOpen;
      if (shortcutsDialogOpen) {
        addMenuOpen = false;
        confirmDeleteTarget = nullptr;
        confirmDeleteAnim = 0.0f;
      }
    }

    // Nút chuyển giao diện Sáng / Tối
    const bool themeHover =
        allowBgInput && CheckCollisionPointCircle(mousePos, themeCenter, 19.0f);
    const bool themePress = themeHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (themeHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    DrawCircleV(themeCenter, 19.0f, th.surfaceHigh);
    drawM3CircleStateLayer(themeCenter, 19.0f, th.onSurface, themeHover,
                           themePress);
    if (isDarkTheme) {
      drawIconSun(themeCenter, 0.96f, th.onSurface);
    } else {
      drawIconMoon(themeCenter, 0.96f, th.onSurface, th.surfaceHigh);
    }
    if (themeHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      isDarkTheme = !isDarkTheme;
      updateWindowChromeTheme(GetWindowHandle(), isDarkTheme);
      setStatus(isDarkTheme ? "Chuyển sang giao diện tối"
                            : "Chuyển sang giao diện sáng");
    }

    // 3 nút điều khiển cửa sổ: Thu nhỏ, Phóng to / Khôi phục, Đóng
    {
      const bool minHover = CheckCollisionPointRec(mousePos, minRect);
      const bool minPress = minHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
      if (minHover)
        desiredCursor = MOUSE_CURSOR_POINTING_HAND;
      drawM3StateLayer(minRect, 10.0f, th.onSurface, minHover, minPress);
      drawIconWinMin(
          {minRect.x + minRect.width * 0.5f, minRect.y + minRect.height * 0.5f},
          th.onSurface);
      if (minHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        minimizeCustomWindow(GetWindowHandle());
      }

      const bool maxHover = CheckCollisionPointRec(mousePos, maxRect);
      const bool maxPress = maxHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
      if (maxHover)
        desiredCursor = MOUSE_CURSOR_POINTING_HAND;
      drawM3StateLayer(maxRect, 10.0f, th.onSurface, maxHover, maxPress);
      drawIconWinMax(
          {maxRect.x + maxRect.width * 0.5f, maxRect.y + maxRect.height * 0.5f},
          isCustomWindowMaximized(GetWindowHandle()), th.onSurface);
      if (maxHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        toggleMaximizeCustomWindow(GetWindowHandle());
      }

      const bool closeHover = CheckCollisionPointRec(mousePos, closeRect);
      const bool closePress =
          closeHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
      if (closeHover)
        desiredCursor = MOUSE_CURSOR_POINTING_HAND;
      if (closeHover) {
        const Color closeBg =
            closePress ? Color{185, 36, 42, 255} : Color{212, 46, 52, 255};
        DrawRectangleRounded(closeRect, cornerRoundness(closeRect, 10.0f), 8,
                             closeBg);
      }
      drawIconWinClose({closeRect.x + closeRect.width * 0.5f,
                        closeRect.y + closeRect.height * 0.5f},
                       closeHover ? WHITE : th.onSurface);
      if (closeHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        closeCustomWindow(GetWindowHandle());
      }
    }

    const bool repOn = playlist.getRepeatAll();
    const bool shufOn = playlist.getShuffle();

    // Cột trái: danh sách phát, pill đếm bài, nút hành động và vùng cuộn cắt
    // khung
    drawM3Card(leftPanel, 28.0f, th.surfaceLow, th.shadow);

    drawTextVN(fonts.bodyBold, "Danh sách phát",
               {leftPanel.x + 22.0f, leftPanel.y + 16.0f}, kFontBody,
               th.onSurface);
    {
      const int totalSongs = playlist.getSize();
      const int curIdx = playlist.getCurrentIndex();
      const std::string countLabel =
          (totalSongs <= 0)
              ? "0 bài"
              : (curIdx >= 0 ? ("Bài " + std::to_string(curIdx + 1) + " / " +
                                std::to_string(totalSongs))
                             : (std::to_string(totalSongs) + " bài"));
      const Vector2 countSz =
          MeasureTextEx(fonts.smBold, countLabel.c_str(), kFontSm, 0.0f);
      const float countW = countSz.x + 24.0f;
      const float countH = 24.0f;
      const Rectangle countPill = {leftPanel.x + leftPanel.width - 20.0f -
                                       countW,
                                   leftPanel.y + 12.5f, countW, countH};
      const Color countBg =
          (totalSongs > 0) ? th.secondaryContainer : th.surfaceHigh;
      const Color countFg =
          (totalSongs > 0) ? th.onSecondaryContainer : th.onSurfaceVariant;
      DrawRectangleRounded(countPill, cornerRoundness(countPill, 12.0f), 10,
                           countBg);
      drawTextVN(fonts.smBold, countLabel,
                 {countPill.x + (countPill.width - countSz.x) * 0.5f,
                  countPill.y + (countPill.height - countSz.y) * 0.5f - 0.5f},
                 kFontSm, countFg);
    }
    drawTextVN(fonts.smReg,
               fitTextUTF8(fonts.smReg,
                           "Kéo thả .mp3/.wav vào cửa sổ hoặc chọn bài từ máy",
                           kFontSm, leftPanel.width - 44.0f),
               {leftPanel.x + 22.0f, leftPanel.y + 39.0f}, kFontSm,
               th.onSurfaceVariant);

    // Nút [Thêm nhạc]
    {
      const bool addHover = CheckCollisionPointRec(mousePos, btnAddMusicRect);
      const bool addPress = addHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
      if (addHover)
        desiredCursor = MOUSE_CURSOR_POINTING_HAND;

      const float addRnd =
          cornerRoundness(btnAddMusicRect, btnAddMusicRect.height * 0.5f);
      DrawRectangleRounded(btnAddMusicRect, addRnd, 16, th.primary);
      drawM3StateLayer(btnAddMusicRect, btnAddMusicRect.height * 0.5f,
                       th.onPrimary, addHover, addPress);

      const std::string addLabel = "Thêm nhạc";
      const Vector2 lblSz =
          MeasureTextEx(fonts.bodyBold, addLabel.c_str(), kFontBody, 0.0f);
      const float totalW = 18.0f + lblSz.x + 18.0f;
      const float startX =
          btnAddMusicRect.x + (btnAddMusicRect.width - totalW) * 0.5f;
      const float cy = btnAddMusicRect.y + btnAddMusicRect.height * 0.5f;

      drawIconPlus({startX + 6.0f, cy}, 0.9f, th.onPrimary);
      drawTextVN(fonts.bodyBold, addLabel,
                 {startX + 18.0f, cy - lblSz.y * 0.5f - 0.5f}, kFontBody,
                 th.onPrimary);
      drawIconChevron({startX + 18.0f + lblSz.x + 11.0f, cy}, 0.95f,
                      addMenuOpen, th.onPrimary);

      if (addHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        addMenuOpen = !addMenuOpen;
      }
    }

    if (drawM3PillButton(fonts.bodyBold, btnSampleRect, "Nhạc mẫu", kFontBody,
                         th.secondaryContainer, th.onSecondaryContainer,
                         M3Icon::Plus, desiredCursor, allowBgInput)) {
      addMenuOpen = false;
      addSampleTracks(false, true);
    }

    DrawLine(static_cast<int>(leftPanel.x + 20),
             static_cast<int>(leftPanel.y + 116),
             static_cast<int>(leftPanel.x + leftPanel.width - 20),
             static_cast<int>(leftPanel.y + 116), th.outlineVariant);

    // Chỉ ghi nhận hành động chọn/xác nhận/xóa trong khi duyệt vòng rồi xử lý
    // sau vòng lặp để tránh hỏng iterator
    SongNode *pendingDelete = nullptr;
    SongNode *pendingConfirm = nullptr;
    SongNode *pendingSelect = nullptr;
    bool pendingCancelConfirm = false;
    bool clickedConfirmArea = false;

    SongNode *nextUpPtr = playlist.getUpcoming();

    const float listTopY = leftPanel.y + 122.0f;
    const Rectangle listViewport = {
        leftPanel.x + 12.0f, listTopY, leftPanel.width - 28.0f,
        (leftPanel.y + leftPanel.height - 12.0f) - listTopY};
    currentViewportH = listViewport.height;
    const float rowHeight = 72.0f;
    const float rowGap = 8.0f;
    const float listPadY = 6.0f;
    const float contentHeight =
        playlist.getSize() * (rowHeight + rowGap) + listPadY * 2.0f;
    const float maxScroll = std::max(0.0f, contentHeight - listViewport.height);

    if (allowBgInput && CheckCollisionPointRec(mousePos, listViewport)) {
      targetScrollY -= GetMouseWheelMove() * 44.0f;
    }
    if (targetScrollY < 0.0f)
      targetScrollY = 0.0f;
    if (targetScrollY > maxScroll)
      targetScrollY = maxScroll;

    const Rectangle scrollTrack = {leftPanel.x + leftPanel.width - 12.0f,
                                   listViewport.y + 4.0f, 4.0f,
                                   listViewport.height - 8.0f};
    if (maxScroll > 1.0f) {
      const float thumbRatio = listViewport.height / contentHeight;
      const float thumbH = std::max(36.0f, scrollTrack.height * thumbRatio);
      const float thumbTravel = scrollTrack.height - thumbH;
      const float thumbY =
          scrollTrack.y + (targetScrollY / maxScroll) * thumbTravel;
      const Rectangle thumbRect = {scrollTrack.x - 4.0f, thumbY, 12.0f, thumbH};

      const bool thumbHover =
          allowBgInput && CheckCollisionPointRec(mousePos, thumbRect);
      if (thumbHover || isDraggingScrollbar)
        desiredCursor = MOUSE_CURSOR_POINTING_HAND;

      if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && thumbHover) {
        isDraggingScrollbar = true;
        scrollbarDragOffset = mousePos.y - thumbY;
      }
      if (isDraggingScrollbar) {
        if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
          float newThumbY = mousePos.y - scrollbarDragOffset;
          newThumbY = std::max(
              scrollTrack.y, std::min(scrollTrack.y + thumbTravel, newThumbY));
          targetScrollY =
              (thumbTravel > 0.0f)
                  ? ((newThumbY - scrollTrack.y) / thumbTravel) * maxScroll
                  : 0.0f;
          listScrollY = targetScrollY;
        } else {
          isDraggingScrollbar = false;
        }
      }

      DrawRectangleRounded(scrollTrack, 0.5f, 4, th.surfaceHighest);
      DrawRectangleRounded(
          {scrollTrack.x, thumbY, scrollTrack.width, thumbH}, 0.5f, 4,
          (thumbHover || isDraggingScrollbar) ? th.primary : th.outline);
    } else {
      isDraggingScrollbar = false;
    }

    listScrollY += (targetScrollY - listScrollY) * std::min(1.0f, dt * 14.0f);

    BeginScissorMode(static_cast<int>(listViewport.x),
                     static_cast<int>(listViewport.y),
                     static_cast<int>(listViewport.width),
                     static_cast<int>(listViewport.height));

    if (playlist.isEmpty()) {
      const float emptyCx = listViewport.x + listViewport.width * 0.5f;
      const float emptyCy = listViewport.y + listViewport.height * 0.42f;
      DrawCircleV({emptyCx, emptyCy}, 34.0f, th.surfaceHigh);
      drawIconMusicNote({emptyCx, emptyCy}, 1.35f, th.onSurfaceVariant);

      const std::string eTitle = "Danh sách phát đang trống";
      const float eTitleW = measureVN(fonts.bodyBold, eTitle, kFontBody);
      drawTextVN(fonts.bodyBold, eTitle,
                 {emptyCx - eTitleW * 0.5f, emptyCy + 46.0f}, kFontBody,
                 th.onSurface);

      const std::string eSub = fitTextUTF8(
          fonts.smReg, "Kéo thả file/thư mục hoặc bấm [Thêm nhạc] / [Nhạc mẫu]",
          kFontSm, listViewport.width - 24.0f);
      const float eSubW = measureVN(fonts.smReg, eSub, kFontSm);
      drawTextVN(fonts.smReg, eSub, {emptyCx - eSubW * 0.5f, emptyCy + 72.0f},
                 kFontSm, th.onSurfaceVariant);
    } else {
      SongNode *headPtr = playlist.getHead();
      SongNode *curPtr = playlist.getCurrent();
      SongNode *iter = headPtr;
      int idx = 0;

      do {
        const float rowY = listViewport.y + listPadY +
                           idx * (rowHeight + rowGap) - listScrollY;
        const Rectangle rowRect = {listViewport.x + 2.0f, rowY,
                                   listViewport.width - 6.0f, rowHeight};
        const Vector2 delCenter = {rowRect.x + rowRect.width - 26.0f,
                                   rowRect.y + rowRect.height * 0.5f};

        if (rowY + rowHeight >= listViewport.y &&
            rowY <= listViewport.y + listViewport.height) {
          const bool isCur = (iter == curPtr);
          const bool isNextUp =
              (nextUpPtr != nullptr && iter == nextUpPtr && !isCur);
          const bool isConfirming = (iter == confirmDeleteTarget);
          const float confirmEase =
              isConfirming ? (1.0f - (1.0f - confirmDeleteAnim) *
                                         (1.0f - confirmDeleteAnim) *
                                         (1.0f - confirmDeleteAnim))
                           : 0.0f;
          const bool inViewport =
              allowBgInput && CheckCollisionPointRec(mousePos, listViewport);

          const Vector2 cancelCenter = delCenter;
          constexpr float cancelR = 14.0f;
          constexpr float confirmW = 56.0f;
          constexpr float confirmH = 28.0f;
          const float finalConfirmX =
              cancelCenter.x - cancelR - 6.0f - confirmW;
          const Rectangle confirmRect = {
              std::floor(finalConfirmX + (1.0f - confirmEase) * 18.0f + 0.5f),
              rowRect.y + (rowRect.height - confirmH) * 0.5f, confirmW,
              confirmH};

          bool confirmHover = false;
          bool confirmPress = false;
          bool cancelHover = false;
          bool cancelPress = false;
          bool delHover = false;
          bool rowHover = false;

          if (isConfirming) {
            confirmHover =
                inViewport && CheckCollisionPointRec(mousePos, confirmRect);
            confirmPress = confirmHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
            cancelHover = inViewport && !confirmHover &&
                          CheckCollisionPointCircle(mousePos, cancelCenter,
                                                    cancelR + 1.5f);
            cancelPress = cancelHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
            rowHover = inViewport && !confirmHover && !cancelHover &&
                       CheckCollisionPointRec(mousePos, rowRect);
          } else {
            delHover = inViewport &&
                       CheckCollisionPointCircle(mousePos, delCenter, 18.0f);
            rowHover = inViewport && !delHover &&
                       CheckCollisionPointRec(mousePos, rowRect);
          }
          const bool rowPress =
              rowHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);

          if (rowHover || delHover || confirmHover || cancelHover) {
            desiredCursor = MOUSE_CURSOR_POINTING_HAND;
          }

          const float rowRnd = cornerRoundness(rowRect, 20.0f);
          const Color rowBg =
              isCur ? th.primaryContainer
                    : (isNextUp ? th.surfaceHigh : th.surfaceContainer);
          const Color rowInk = isCur ? th.onPrimaryContainer : th.onSurface;
          const Color rowSub =
              isCur ? th.onPrimaryContainer : th.onSurfaceVariant;

          const Color delBtnBg =
              isDarkTheme ? Color{242, 139, 130, 255} : Color{217, 74, 70, 255};
          const Color delBtnHoverBg =
              isDarkTheme ? Color{246, 162, 155, 255} : Color{199, 60, 56, 255};
          const Color delBtnPressBg =
              isDarkTheme ? Color{229, 118, 108, 255} : Color{178, 49, 46, 255};
          const Color delBtnFg = isDarkTheme ? Color{58, 12, 14, 255} : WHITE;
          const Color delTrashGlow =
              isDarkTheme ? Color{242, 139, 130, 40} : Color{217, 74, 70, 28};
          const Color delTrashHover =
              isDarkTheme ? Color{242, 139, 130, 255} : Color{199, 60, 56, 255};

          DrawRectangleRounded(rowRect, rowRnd, 14, rowBg);
          drawM3StateLayer(rowRect, 20.0f, rowInk, rowHover, rowPress);
          if (isNextUp) {
            DrawRectangleRoundedLinesEx(rowRect, rowRnd, 14, 1.0f,
                                        colorWithAlpha(th.primary, 85));
          }

          if (isCur) {
            for (int eq = 0; eq < 3; ++eq) {
              float eqH = 6.0f + eq * 3.0f;
              if (isPlaying) {
                eqH =
                    5.0f +
                    12.0f * (0.5f +
                             0.5f * std::sin(nowSec * (6.0f + eq * 1.7f) + eq));
              }
              DrawRectangleRounded({rowRect.x + 17.0f + eq * 5.0f,
                                    rowRect.y + 44.0f - eqH, 3.4f, eqH},
                                   0.5f, 3, th.onPrimaryContainer);
            }
          } else {
            const std::string idxText = std::to_string(idx + 1);
            const float idxW = measureVN(fonts.bodyBold, idxText, kFontBody);
            drawTextVN(fonts.bodyBold, idxText,
                       {rowRect.x + 24.0f - idxW * 0.5f,
                        rowRect.y + (rowHeight - kFontBody) * 0.5f},
                       kFontBody, isNextUp ? th.primary : th.onSurfaceVariant);
          }

          const float rowRightEdge =
              rowRect.x + rowRect.width - (isConfirming ? 112.0f : 52.0f);
          const std::string titleFitted =
              fitTextUTF8(fonts.bodyBold, iter->title, kFontBody,
                          std::max(56.0f, rowRightEdge - (rowRect.x + 46.0f)));
          drawTextVN(fonts.bodyBold, titleFitted,
                     {rowRect.x + 46.0f, rowRect.y + 12.0f}, kFontBody, rowInk);

          float metaX = rowRect.x + 46.0f;
          const std::string subMetaStr = buildSongRowSubtitle(iter);
          if (isCur) {
            const char *curTagText =
                isPlaying ? "ĐANG PHÁT" : (isPaused ? "TẠM DỪNG" : "ĐANG CHỌN");
            const Vector2 sz =
                MeasureTextEx(fonts.smBold, curTagText, kFontSm, 0.0f);
            const Rectangle tag = {metaX, rowRect.y + 38.0f, sz.x + 14.0f,
                                   22.0f};
            DrawRectangleRounded(tag, cornerRoundness(tag, 8.0f), 8,
                                 th.primary);
            drawTextVN(fonts.smBold, curTagText,
                       {tag.x + (tag.width - sz.x) * 0.5f,
                        tag.y + (tag.height - sz.y) * 0.5f},
                       kFontSm, th.onPrimary);
            metaX += tag.width + 8.0f;
            const float remW = rowRightEdge - metaX;
            if (remW >= 40.0f) {
              drawTextVN(fonts.smReg,
                         fitTextUTF8(fonts.smReg, subMetaStr, kFontSm, remW),
                         {metaX, rowRect.y + 41.0f}, kFontSm, rowSub);
            }
          } else if (isNextUp) {
            const char *nextTagText = "Tiếp theo";
            const Vector2 sz =
                MeasureTextEx(fonts.smBold, nextTagText, kFontSm, 0.0f);
            const float iconSpan = 16.0f;
            const Rectangle tag = {metaX, rowRect.y + 39.0f,
                                   iconSpan + sz.x + 16.0f, 20.0f};
            const float tagRnd = cornerRoundness(tag, 10.0f);
            DrawRectangleRounded(tag, tagRnd, 8, th.secondaryContainer);
            const Vector2 tagIcPos = {tag.x + 12.0f, tag.y + tag.height * 0.5f};
            if (shufOn) {
              drawIconShuffle(tagIcPos, 0.68f, th.primary);
            } else {
              drawIconSkipNext(tagIcPos, 0.68f, th.primary);
            }
            drawTextVN(fonts.smBold, nextTagText,
                       {tag.x + 6.0f + iconSpan,
                        tag.y + (tag.height - sz.y) * 0.5f - 0.5f},
                       kFontSm, th.onSecondaryContainer);
            metaX += tag.width + 8.0f;
            const float remW = rowRightEdge - metaX;
            if (remW >= 40.0f) {
              drawTextVN(fonts.smReg,
                         fitTextUTF8(fonts.smReg, subMetaStr, kFontSm, remW),
                         {metaX, rowRect.y + 41.0f}, kFontSm, rowSub);
            }
          } else {
            drawTextVN(fonts.smReg,
                       fitTextUTF8(fonts.smReg, subMetaStr, kFontSm,
                                   std::max(56.0f, rowRightEdge - metaX)),
                       {metaX, rowRect.y + 41.0f}, kFontSm, rowSub);
          }

          if (isConfirming) {
            const float confirmRnd =
                cornerRoundness(confirmRect, confirmH * 0.5f);
            const Color confirmBaseBg =
                confirmPress ? delBtnPressBg
                             : (confirmHover ? delBtnHoverBg : delBtnBg);
            const Color confirmBg = scaleColorAlpha(confirmBaseBg, confirmEase);
            const Color confirmFg = scaleColorAlpha(delBtnFg, confirmEase);
            DrawRectangleRounded(confirmRect, confirmRnd, 14, confirmBg);
            constexpr const char *kConfirmLabel = "Xóa?";
            const Vector2 delLblSz =
                MeasureTextEx(fonts.smBold, kConfirmLabel, kFontSm, 0.0f);
            drawTextVN(fonts.smBold, kConfirmLabel,
                       {confirmRect.x + (confirmRect.width - delLblSz.x) * 0.5f,
                        confirmRect.y +
                            (confirmRect.height - delLblSz.y) * 0.5f - 1.0f},
                       kFontSm, confirmFg);

            const Color cancelBg = scaleColorAlpha(
                isCur ? (isDarkTheme ? Color{14, 46, 37, 220}
                                     : Color{255, 255, 255, 200})
                      : th.surfaceHighest,
                confirmEase);
            const Color cancelFg = scaleColorAlpha(
                isCur ? rowInk : (cancelHover ? th.onSurface : rowSub),
                confirmEase);
            DrawCircleV(cancelCenter, cancelR, cancelBg);
            drawM3CircleStateLayer(cancelCenter, cancelR, th.onSurface,
                                   cancelHover, cancelPress);
            DrawLineEx({cancelCenter.x - 3.8f, cancelCenter.y - 3.8f},
                       {cancelCenter.x + 3.8f, cancelCenter.y + 3.8f}, 1.6f,
                       cancelFg);
            DrawLineEx({cancelCenter.x + 3.8f, cancelCenter.y - 3.8f},
                       {cancelCenter.x - 3.8f, cancelCenter.y + 3.8f}, 1.6f,
                       cancelFg);
          } else {
            if (delHover) {
              DrawCircleV(delCenter, 18.0f, delTrashGlow);
            }
            drawIconTrash(delCenter, 0.94f, delHover ? delTrashHover : rowSub);
          }

          if (inViewport && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (confirmHover) {
              pendingDelete = iter;
              clickedConfirmArea = true;
            } else if (cancelHover) {
              pendingCancelConfirm = true;
              clickedConfirmArea = true;
            } else if (delHover) {
              pendingConfirm = iter;
              clickedConfirmArea = true;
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

    if (pendingDelete != nullptr) {
      executeDeleteSong(pendingDelete);
    } else if (pendingConfirm != nullptr) {
      confirmDeleteTarget = pendingConfirm;
      confirmDeleteAnim = 0.0f;
    } else if (pendingCancelConfirm) {
      confirmDeleteTarget = nullptr;
      confirmDeleteAnim = 0.0f;
    } else if (confirmDeleteTarget != nullptr && anyMouseDismiss &&
               !clickedConfirmArea) {
      confirmDeleteTarget = nullptr;
      confirmDeleteAnim = 0.0f;
    }

    if (pendingSelect != nullptr) {
      if (pendingSelect != playlist.getCurrent() &&
          playlist.setCurrent(pendingSelect)) {
        loadAndPlayCurrent(true);
      }
    }

    // Phải lấy lại current và upcoming sau khi deleteSong để không trỏ nhầm vào
    // node vừa bị thu hồi bộ nhớ
    SongNode *curSong = playlist.getCurrent();
    SongNode *playerNextUp = playlist.getUpcoming();
    const bool hasPlayerNextUp =
        (curSong != nullptr && playerNextUp != nullptr &&
         playerNextUp != curSong);

    // Cột phải: khung trình phát và hệ số phóng đại theo diện tích vùng phát
    // khi phóng to cửa sổ
    const Rectangle playerPanel = {rightX, bodyTop, rightW, playerH};
    drawM3Card(playerPanel, 28.0f, th.surfaceContainer, th.shadow);

    const float uiScale = std::clamp(
        std::min(playerPanel.width / 680.0f, playerPanel.height / 616.0f), 1.0f,
        1.42f);
    const float ctrlScale = 1.0f + (uiScale - 1.0f) * 0.68f;
    const float textScale = 1.0f + (uiScale - 1.0f) * 0.72f;
    const float pillScale = 1.0f + (uiScale - 1.0f) * 0.62f;

    // Tính chiều cao các thành phần từ dưới lên để định cỡ ảnh bìa (tối đa
    // 480px) và chia đều khoảng hở dư
    const float centerX =
        std::floor(playerPanel.x + playerPanel.width * 0.5f + 0.5f);
    const float padX = std::clamp(playerPanel.width * 0.055f, 26.0f, 64.0f);
    const float padY = std::clamp(playerPanel.height * 0.05f, 22.0f, 48.0f);
    const float contentW = std::min(playerPanel.width - padX * 2.0f, 1140.0f);
    const float contentLeft = std::floor(centerX - contentW * 0.5f + 0.5f);
    const float innerH = playerPanel.height - padY * 2.0f;

    const float seekBodyH = std::round(44.0f * uiScale);
    const float ctrlBodyH = std::round(58.0f * ctrlScale);
    const float dockBodyH = std::round(36.0f * pillScale);
    const float baseHeroDiv = std::round(24.0f * uiScale);
    const float baseDivSeek = std::round(20.0f * uiScale);
    const float baseSeekCtrl = std::round(16.0f * uiScale);
    const float baseCtrlDock = std::round(18.0f * uiScale);
    const float baseDeckH = baseHeroDiv + baseDivSeek + seekBodyH +
                            baseSeekCtrl + ctrlBodyH + baseCtrlDock + dockBodyH;

    const float artSize = std::clamp(
        std::min(innerH - baseDeckH, contentW * 0.45f), 196.0f, 480.0f);
    const float extraH = std::max(0.0f, innerH - (artSize + baseDeckH));
    const float slack = std::min(extraH, 160.0f * uiScale);

    const float heroToDivGap = baseHeroDiv + slack * 0.24f;
    const float divToSeekGap = baseDivSeek + slack * 0.22f;
    const float seekToCtrlGap = baseSeekCtrl + slack * 0.27f;
    const float ctrlToDockGap = baseCtrlDock + slack * 0.27f;

    const float usedH = artSize + heroToDivGap + divToSeekGap + seekBodyH +
                        seekToCtrlGap + ctrlBodyH + ctrlToDockGap + dockBodyH;
    float curY = playerPanel.y + padY + std::max(0.0f, (innerH - usedH) * 0.5f);

    // Hero 2 cột: ảnh bìa + metadata & sóng nhạc
    const float heroGapX = std::clamp(contentW * 0.045f, 24.0f, 48.0f);
    const Rectangle artBox = {contentLeft, curY, artSize, artSize};
    // Dùng đúng tỷ lệ roundness của alpha mask trong loadRoundedCoverTexture để
    // viền và bóng luôn khớp 100% ở mọi kích thước cửa sổ
    const float artRnd = kCoverArtRoundness;
    DrawRectangleRounded(
        {artBox.x, artBox.y + 4.0f, artBox.width, artBox.height}, artRnd, 24,
        th.shadow);

    if (curSong != nullptr && hasCurrentCover && currentCoverTex.id != 0) {
      const Rectangle srcRect = {0.0f, 0.0f,
                                 static_cast<float>(currentCoverTex.width),
                                 static_cast<float>(currentCoverTex.height)};
      DrawTexturePro(currentCoverTex, srcRect, artBox, {0.0f, 0.0f}, 0.0f,
                     WHITE);
      DrawRectangleRoundedLinesEx(artBox, artRnd, 24, 1.5f,
                                  colorWithAlpha(th.outlineVariant, 150));
    } else {
      DrawRectangleRounded(artBox, artRnd, 24,
                           curSong ? th.primaryContainer : th.surfaceHigh);

      const Vector2 discCenter = {artBox.x + artBox.width * 0.5f,
                                  artBox.y + artBox.height * 0.5f};
      const float discR = artSize * 0.37f;
      DrawCircleV(discCenter, discR, th.surface);
      DrawCircleLines(static_cast<int>(discCenter.x),
                      static_cast<int>(discCenter.y), discR * 0.76f,
                      colorWithAlpha(th.onSurface, 35));
      DrawCircleLines(static_cast<int>(discCenter.x),
                      static_cast<int>(discCenter.y), discR * 0.52f,
                      colorWithAlpha(th.onSurface, 22));

      const float rad = discAngle * (3.14159265f / 180.0f);
      const Vector2 shinePos = {discCenter.x + std::cos(rad) * (discR * 0.62f),
                                discCenter.y + std::sin(rad) * (discR * 0.62f)};
      DrawCircleV(shinePos, std::max(3.6f, artSize * 0.024f),
                  colorWithAlpha(th.primary, static_cast<unsigned char>(
                                                 isPlaying ? 210 : 90)));
      DrawCircleV(discCenter, discR * 0.30f, th.primary);
      DrawCircleV(discCenter, std::max(4.5f, artSize * 0.032f), th.surface);
    }

    const float infoX = artBox.x + artBox.width + heroGapX;
    const float infoW = std::max(160.0f, (contentLeft + contentW) - infoX);

    const bool useLargeFonts = (uiScale > 1.05f);
    const Font &titleFont = useLargeFonts ? fonts.heroBold : fonts.titleBold;
    const Font &metaLblFont = useLargeFonts ? fonts.heroReg : fonts.bodyReg;
    const Font &metaValFont = useLargeFonts ? fonts.heroMed : fonts.bodyBold;
    const Font &pillBoldFont = useLargeFonts ? fonts.heroMed : fonts.smBold;
    const Font &pillRegFont = useLargeFonts ? fonts.heroReg : fonts.smReg;

    const float titlePx = std::round(kFontTitle * uiScale);
    const float metaPx = std::round(kFontBody * textScale);
    const float pillPx = std::round(kFontSm * pillScale);
    const float eyebrowH = std::round(24.0f * pillScale);
    const float techPillH = std::round(28.0f * pillScale);
    const float specMaxH = std::round(28.0f * uiScale);

    if (curSong != nullptr) {
      auto appendSep = [](std::string &target, const std::string &part) {
        if (part.empty())
          return;
        if (!target.empty())
          target += "  •  ";
        target += part;
      };

      const float heroTitlePx = std::round(32.0f * uiScale);
      const float artistPx = std::round(19.0f * textScale);
      const float albumPx = std::round(kFontSm * textScale);
      const Font &albumFont = useLargeFonts ? fonts.heroReg : fonts.smReg;

      const std::string artistText =
          !curSong->artist.empty()
              ? curSong->artist
              : pathToUtf8(utf8ToPath(curSong->filePath).filename());

      std::string albumLine;
      if (!curSong->album.empty() && !curSong->year.empty()) {
        albumLine = curSong->album + "  •  " + curSong->year;
      } else if (!curSong->album.empty()) {
        albumLine = curSong->album;
      } else if (!curSong->year.empty()) {
        albumLine = "Năm " + curSong->year;
      }

      // Tách riêng định dạng (MP3/WAV) và chuỗi thông số để dựng pill 2 tông
      // màu
      std::string extBadge =
          toUpperAscii(utf8ToPath(curSong->filePath).extension().string());
      if (!extBadge.empty() && extBadge.front() == '.')
        extBadge.erase(extBadge.begin());

      std::string techDetails;
      if (curSong->bitrateKbps > 0) {
        appendSep(techDetails, std::to_string(curSong->bitrateKbps) + " kbps");
      }
      if (curSong->sampleRateHz > 0) {
        appendSep(techDetails, formatSampleRateKhz(curSong->sampleRateHz));
      }
      if (curSong->channels == 1)
        appendSep(techDetails, "Mono");
      else if (curSong->channels == 2)
        appendSep(techDetails, "Stereo");
      else if (curSong->channels > 2)
        appendSep(techDetails, std::to_string(curSong->channels) + " kênh");

      const bool hasGenreChip = !curSong->genre.empty();
      const bool hasTechPill = (!extBadge.empty() || !techDetails.empty());

      const float eyebrowToTitleGap = std::round(10.0f * textScale);
      const float titleToArtistGap = std::round(5.0f * textScale);
      const float artistToAlbumGap = std::round(7.0f * textScale);
      const float metaToPillGap = std::round(14.0f * pillScale);
      const float specGapY = std::round(18.0f * uiScale);

      float rightColH = heroTitlePx + titleToArtistGap + artistPx;
      if (hasGenreChip) {
        rightColH += eyebrowH + eyebrowToTitleGap;
      }
      if (!albumLine.empty()) {
        rightColH += artistToAlbumGap + albumPx;
      }
      if (hasTechPill) {
        rightColH += metaToPillGap + techPillH;
      }
      rightColH += specGapY + specMaxH;

      const float infoY = curY + std::max(4.0f, (artSize - rightColH) * 0.5f);
      float iy = infoY;

      // Hàng 1: Chip thể loại (nếu có)
      if (hasGenreChip) {
        const float padHorizontal = std::round(22.0f * pillScale);
        const std::string genreFitted =
            fitTextUTF8(pillBoldFont, curSong->genre, pillPx,
                        std::max(24.0f, infoW - padHorizontal));
        const Vector2 gSz =
            MeasureTextEx(pillBoldFont, genreFitted.c_str(), pillPx, 0.0f);
        const Rectangle gPill = {infoX, iy, gSz.x + padHorizontal, eyebrowH};
        DrawRectangleRounded(gPill, cornerRoundness(gPill, eyebrowH * 0.5f), 12,
                             th.secondaryContainer);
        drawTextVN(pillBoldFont, genreFitted,
                   {gPill.x + (gPill.width - gSz.x) * 0.5f,
                    gPill.y + (gPill.height - gSz.y) * 0.5f - 0.5f},
                   pillPx, th.onSecondaryContainer);
        iy += eyebrowH + eyebrowToTitleGap;
      }

      // Hàng 2: Tên bài hát cỡ lớn nổi bật
      const std::string mainTitle =
          fitTextUTF8(fonts.heroBold, curSong->title, heroTitlePx, infoW);
      drawTextVN(fonts.heroBold, mainTitle, {infoX, iy}, heroTitlePx,
                 th.onSurface);
      iy += heroTitlePx + titleToArtistGap;

      // Hàng 3: Tên nghệ sĩ màu nhấn Mint
      const std::string artistFitted =
          fitTextUTF8(fonts.heroMed, artistText, artistPx, infoW);
      drawTextVN(fonts.heroMed, artistFitted, {infoX, iy}, artistPx,
                 curSong->artist.empty() ? th.onSurfaceVariant : th.primary);
      iy += artistPx;

      // Hàng 4: Album & Năm phát hành kèm icon đĩa mini
      if (!albumLine.empty()) {
        iy += artistToAlbumGap;
        const float iconSpan = std::round(20.0f * textScale);
        drawIconAlbumMini(
            {infoX + 7.0f * textScale, iy + albumPx * 0.5f + 0.5f},
            0.85f * textScale, th.onSurfaceVariant);
        const std::string albumFitted = fitTextUTF8(
            albumFont, albumLine, albumPx, std::max(40.0f, infoW - iconSpan));
        drawTextVN(albumFont, albumFitted, {infoX + iconSpan, iy}, albumPx,
                   th.onSurfaceVariant);
        iy += albumPx;
      }

      // Hàng 5: Thanh thông số kỹ thuật 2 tông màu (Badge định dạng + thông số
      // Hi-Fi)
      if (hasTechPill) {
        iy += metaToPillGap;
        const float innerPad = 3.0f;
        const float extPillH = techPillH - innerPad * 2.0f;
        const float extPadX = std::round(10.0f * pillScale);
        float extPillW = 0.0f;
        Vector2 extSz{};
        if (!extBadge.empty()) {
          extSz = MeasureTextEx(pillBoldFont, extBadge.c_str(), pillPx, 0.0f);
          extPillW = extSz.x + extPadX * 2.0f;
        }

        const float gapAfterExt = (!extBadge.empty() && !techDetails.empty())
                                      ? std::round(10.0f * pillScale)
                                      : 0.0f;
        const float rightPad = std::round(14.0f * pillScale);
        const float leftMargin =
            !extBadge.empty() ? (innerPad + extPillW) : rightPad;

        std::string detailsFitted;
        Vector2 detSz{};
        if (!techDetails.empty()) {
          const float maxDetW =
              std::max(32.0f, infoW - leftMargin - gapAfterExt - rightPad);
          detailsFitted =
              fitTextUTF8(pillRegFont, techDetails, pillPx, maxDetW);
          detSz =
              MeasureTextEx(pillRegFont, detailsFitted.c_str(), pillPx, 0.0f);
        }

        const float totalTechW =
            std::min(infoW, leftMargin + gapAfterExt + detSz.x +
                                (!techDetails.empty() ? rightPad : innerPad));
        const Rectangle techPill = {infoX, iy, totalTechW, techPillH};
        const float techRnd = cornerRoundness(techPill, techPillH * 0.5f);
        const Color techBg =
            isDarkTheme ? Color{35, 40, 38, 255} : th.surfaceHigh;
        DrawRectangleRounded(techPill, techRnd, 12, techBg);
        DrawRectangleRoundedLinesEx(techPill, techRnd, 12, 1.0f,
                                    colorWithAlpha(th.outlineVariant, 95));

        if (!extBadge.empty()) {
          const Rectangle extPill = {techPill.x + innerPad,
                                     techPill.y + innerPad, extPillW, extPillH};
          DrawRectangleRounded(extPill,
                               cornerRoundness(extPill, extPillH * 0.5f), 10,
                               th.primaryContainer);
          drawTextVN(pillBoldFont, extBadge,
                     {extPill.x + (extPill.width - extSz.x) * 0.5f,
                      extPill.y + (extPill.height - extSz.y) * 0.5f - 0.5f},
                     pillPx, th.onPrimaryContainer);
        }

        if (!detailsFitted.empty()) {
          const float detX = techPill.x + leftMargin + gapAfterExt;
          drawTextVN(
              pillRegFont, detailsFitted,
              {detX, techPill.y + (techPill.height - detSz.y) * 0.5f - 0.5f},
              pillPx, th.onSurfaceVariant);
        }
        iy += techPillH;
      }

      // Hàng 6: Sóng nhạc FFT thời gian thực chuyển sắc độ theo biên độ cột
      const int numBars = std::clamp(static_cast<int>(infoW / 14.0f), 20, 36);
      const float barStep = infoW / static_cast<float>(numBars);
      const float barW = std::clamp(barStep * 0.56f, 5.0f, 10.0f);
      const float specBaseY = iy + specGapY + specMaxH;
      const bool spectrumActive = isPlaying && !isMuted && volume > 0.001f;
      for (int s = 0; s < numBars; ++s) {
        const int bandIdx =
            (numBars > 1) ? ((s * (kSpectrumBars - 1)) / (numBars - 1)) : 0;
        const float h = std::min(specMaxH, spectrumHeights[bandIdx] * uiScale);
        const float bx =
            infoX + static_cast<float>(s) * barStep + (barStep - barW) * 0.5f;
        const float by = specBaseY - h;
        Color barCol = th.surfaceHighest;
        if (spectrumActive) {
          const float amp =
              std::clamp(h / std::max(1.0f, specMaxH), 0.0f, 1.0f);
          barCol = colorWithAlpha(
              th.primary, static_cast<unsigned char>(135.0f + 120.0f * amp));
        }
        DrawRectangleRounded({bx, by, barW, h}, 0.5f, 4, barCol);
      }
    } else {
      const float emptyBlockH = titlePx + std::round(34.0f * textScale);
      const float specGapY = std::round(22.0f * uiScale);
      const float rightColH = emptyBlockH + specGapY + specMaxH;
      const float infoY = curY + std::max(4.0f, (artSize - rightColH) * 0.5f);

      const std::string emptyTitle =
          fitTextUTF8(titleFont, "Chưa có bài hát được chọn", titlePx, infoW);
      drawTextVN(titleFont, emptyTitle, {infoX, infoY}, titlePx,
                 th.onSurfaceVariant);

      const std::string emptySub = fitTextUTF8(
          metaLblFont, "Hãy bấm [Thêm nhạc], kéo thả file hoặc [Nhạc mẫu].",
          metaPx, infoW);
      drawTextVN(metaLblFont, emptySub,
                 {infoX, infoY + titlePx + std::round(8.0f * textScale)},
                 metaPx, th.onSurfaceVariant);

      const int numBars = std::clamp(static_cast<int>(infoW / 14.0f), 20, 36);
      const float barStep = infoW / static_cast<float>(numBars);
      const float barW = std::clamp(barStep * 0.56f, 5.0f, 10.0f);
      const float specBaseY = infoY + emptyBlockH + specGapY + specMaxH;
      for (int s = 0; s < numBars; ++s) {
        const int bandIdx =
            (numBars > 1) ? ((s * (kSpectrumBars - 1)) / (numBars - 1)) : 0;
        const float h = std::min(specMaxH, spectrumHeights[bandIdx] * uiScale);
        const float bx =
            infoX + static_cast<float>(s) * barStep + (barStep - barW) * 0.5f;
        const float by = specBaseY - h;
        DrawRectangleRounded({bx, by, barW, h}, 0.5f, 4, th.surfaceHighest);
      }
    }
    curY += artSize + heroToDivGap;

    DrawLine(static_cast<int>(contentLeft), static_cast<int>(curY),
             static_cast<int>(contentLeft + contentW), static_cast<int>(curY),
             colorWithAlpha(th.outlineVariant, 90));
    curY += divToSeekGap;

    // Thanh tua & thời gian
    float playedSec = 0.0f;
    float lengthSec = 0.0f;
    if (isMusicLoaded) {
      playedSec = GetMusicTimePlayed(currentMusic);
      lengthSec = GetMusicTimeLength(currentMusic);
      if (lengthSec > 0.0f && playedSec > lengthSec)
        playedSec = lengthSec;
    }
    const float progressRatio =
        (lengthSec > 0.01f) ? (playedSec / lengthSec) : 0.0f;

    const float seekBarH = std::round(6.0f * pillScale);
    const Rectangle seekBarBase = {
        contentLeft, curY + std::round(4.0f * pillScale), contentW, seekBarH};
    const Rectangle seekHit = {seekBarBase.x, seekBarBase.y - 11.0f,
                               seekBarBase.width, seekBarH + 22.0f};
    const bool seekHover = allowBgInput && isMusicLoaded && lengthSec > 0.05f &&
                           CheckCollisionPointRec(mousePos, seekHit);
    if (seekHover || isDraggingSeek)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;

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
    const float thumbGap = 5.0f * pillScale;
    const float activeW = std::max(0.0f, (thumbX - thumbGap) - seekBarBase.x);
    const float inactiveX =
        std::min(seekBarBase.x + seekBarBase.width, thumbX + thumbGap);
    const float inactiveW =
        std::max(0.0f, (seekBarBase.x + seekBarBase.width) - inactiveX);

    if (activeW > 1.0f) {
      DrawRectangleRounded(
          {seekBarBase.x, seekBarBase.y, activeW, seekBarBase.height}, 0.5f, 6,
          th.primary);
    }
    if (inactiveW > 1.0f) {
      DrawRectangleRounded(
          {inactiveX, seekBarBase.y, inactiveW, seekBarBase.height}, 0.5f, 6,
          th.surfaceHighest);
    }

    const float thumbW = (seekHover || isDraggingSeek)
                             ? std::round(5.0f * pillScale)
                             : std::round(4.0f * pillScale);
    const float thumbH = (seekHover || isDraggingSeek)
                             ? std::round(22.0f * pillScale)
                             : std::round(18.0f * pillScale);
    const Rectangle thumbPill = {
        thumbX - thumbW * 0.5f, seekBarBase.y + seekBarH * 0.5f - thumbH * 0.5f,
        thumbW, thumbH};
    DrawRectangleRounded(thumbPill, 0.5f, 4, th.primary);

    if ((seekHover || isDraggingSeek) && lengthSec > 0.05f) {
      float hoverRatio = (mousePos.x - seekBarBase.x) / seekBarBase.width;
      hoverRatio = std::max(0.0f, std::min(1.0f, hoverRatio));
      const std::string tipText = formatDuration(hoverRatio * lengthSec);
      const Vector2 tipSz =
          MeasureTextEx(pillBoldFont, tipText.c_str(), pillPx, 0.0f);
      const float tipW = tipSz.x + std::round(20.0f * pillScale);
      const float tipH = std::round(26.0f * pillScale);
      const float tipX = std::max(
          seekBarBase.x, std::min(seekBarBase.x + seekBarBase.width - tipW,
                                  mousePos.x - tipW * 0.5f));
      const Rectangle tipRect = {tipX, seekBarBase.y - tipH - 12.0f, tipW,
                                 tipH};
      DrawRectangleRounded(tipRect, cornerRoundness(tipRect, tipH * 0.5f), 8,
                           th.primary);
      drawTextVN(pillBoldFont, tipText,
                 {tipRect.x + (tipRect.width - tipSz.x) * 0.5f,
                  tipRect.y + (tipRect.height - tipSz.y) * 0.5f},
                 pillPx, th.onPrimary);
    }

    const float timeLabelY =
        seekBarBase.y + seekBarH + std::round(8.0f * pillScale);
    drawTextVN(pillBoldFont, formatDuration(playedSec),
               {seekBarBase.x, timeLabelY}, pillPx, th.onSurfaceVariant);
    const std::string totalStr = formatDuration(lengthSec);
    const float totalW = measureVN(pillBoldFont, totalStr, pillPx);
    drawTextVN(pillBoldFont, totalStr,
               {seekBarBase.x + seekBarBase.width - totalW, timeLabelY}, pillPx,
               th.onSurfaceVariant);
    curY += seekBodyH + seekToCtrlGap;

    // Cụm nút điều khiển phát
    const float ctrlCenterY = std::floor(curY + ctrlBodyH * 0.5f + 0.5f);
    const float fabSize = std::round(56.0f * ctrlScale);
    const Rectangle fabRect = {centerX - fabSize * 0.5f,
                               ctrlCenterY - fabSize * 0.5f, fabSize, fabSize};
    const Vector2 playCenter = {centerX, ctrlCenterY};
    const bool playHover =
        allowBgInput && CheckCollisionPointRec(mousePos, fabRect);
    const bool playPress = playHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (playHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;

    const float fabRadius =
        (28.0f - 10.0f * fabMorph) * ctrlScale; // tròn -> squircle
    const float fabRnd = cornerRoundness(fabRect, fabRadius);
    DrawRectangleRounded(
        {fabRect.x, fabRect.y + 2.0f, fabRect.width, fabRect.height}, fabRnd,
        16, th.shadow);
    DrawRectangleRounded(fabRect, fabRnd, 16, th.primary);
    drawM3StateLayer(fabRect, fabRadius, th.onPrimary, playHover, playPress);

    if (isPlaying) {
      drawIconPause(playCenter, 1.32f * ctrlScale, th.onPrimary);
    } else {
      drawIconPlay(playCenter, 1.32f * ctrlScale, th.onPrimary);
    }
    if (playHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      togglePlayPause();
    }

    const float prevNextOffset = std::round(64.0f * ctrlScale);
    const float prevNextR = std::round(21.0f * ctrlScale);
    const float sideOffset = std::round(116.0f * ctrlScale);
    const float sideR = std::round(19.0f * ctrlScale);

    const Vector2 prevCenter = {centerX - prevNextOffset, ctrlCenterY};
    const bool prevBtnHover =
        allowBgInput &&
        CheckCollisionPointCircle(mousePos, prevCenter, prevNextR);
    const bool prevBtnPress =
        prevBtnHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (prevBtnHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    DrawCircleV(prevCenter, prevNextR, th.surfaceHigh);
    drawM3CircleStateLayer(prevCenter, prevNextR, th.onSurface, prevBtnHover,
                           prevBtnPress);
    drawIconSkipPrev(prevCenter, 1.05f * ctrlScale, th.onSurface);
    if (prevBtnHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      const MoveResult res = playlist.prevSong();
      if (res == MoveResult::Moved)
        loadAndPlayCurrent(true);
      else if (res == MoveResult::ReachedStart)
        setStatus("Đang ở bài đầu tiên và Lặp vòng đang TẮT", true);
      else
        setStatus("Danh sách đang rỗng", true);
    }

    const Vector2 nextCenter = {centerX + prevNextOffset, ctrlCenterY};
    const bool nextBtnHover =
        allowBgInput &&
        CheckCollisionPointCircle(mousePos, nextCenter, prevNextR);
    const bool nextBtnPress =
        nextBtnHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (nextBtnHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    DrawCircleV(nextCenter, prevNextR, th.surfaceHigh);
    drawM3CircleStateLayer(nextCenter, prevNextR, th.onSurface, nextBtnHover,
                           nextBtnPress);
    drawIconSkipNext(nextCenter, 1.05f * ctrlScale, th.onSurface);
    if (nextBtnHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      const MoveResult res = playlist.nextSong();
      if (res == MoveResult::Moved)
        loadAndPlayCurrent(true);
      else if (res == MoveResult::ReachedEnd)
        setStatus("Đang ở bài cuối cùng và Lặp vòng đang TẮT", true);
      else
        setStatus("Danh sách đang rỗng", true);
    }

    const Vector2 randCenter = {centerX - sideOffset, ctrlCenterY};
    const bool randHover =
        allowBgInput && CheckCollisionPointCircle(mousePos, randCenter, sideR);
    const bool randPress = randHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (randHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    if (shufOn)
      DrawCircleV(randCenter, sideR, th.secondaryContainer);
    drawM3CircleStateLayer(randCenter, sideR,
                           shufOn ? th.onSecondaryContainer : th.onSurface,
                           randHover, randPress);
    drawIconShuffle(randCenter, 0.92f * ctrlScale,
                    shufOn ? th.onSecondaryContainer : th.onSurfaceVariant);
    if (randHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      playlist.toggleShuffle();
      setStatus(playlist.getShuffle()
                    ? "Đã BẬT chế độ Ngẫu nhiên"
                    : "Đã TẮT chế độ Ngẫu nhiên (Danh sách sẽ phát tuần tự)");
    }

    const Vector2 repCenter = {centerX + sideOffset, ctrlCenterY};
    const bool repHover =
        allowBgInput && CheckCollisionPointCircle(mousePos, repCenter, sideR);
    const bool repPress = repHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (repHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    if (repOn)
      DrawCircleV(repCenter, sideR, th.secondaryContainer);
    drawM3CircleStateLayer(repCenter, sideR,
                           repOn ? th.onSecondaryContainer : th.onSurface,
                           repHover, repPress);
    drawIconRepeat(repCenter, 0.92f * ctrlScale,
                   repOn ? th.onSecondaryContainer : th.onSurfaceVariant);
    if (repHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      playlist.toggleRepeatAll();
      setStatus(playlist.getRepeatAll() ? "Đã BẬT chế độ Lặp vòng"
                                        : "Đã TẮT chế độ Lặp vòng");
    }
    curY += ctrlBodyH + ctrlToDockGap;

    // Hàng dưới cùng: pill "Tiếp theo" (bấm để phát ngay) và cụm điều chỉnh âm
    // lượng
    const float dockCenterY = curY + dockBodyH * 0.5f;
    const float volW = std::clamp(contentW * 0.23f, 96.0f, 240.0f);
    const float shownVol = isMuted ? 0.0f : volume;
    const std::string volPctText =
        std::to_string(static_cast<int>(std::round(shownVol * 100.0f))) + "%";
    const float pctReservedW = std::round(38.0f * pillScale);
    const float volIconSpan = std::round(34.0f * pillScale);
    const float volGapPct = std::round(10.0f * pillScale);
    const float volGroupW = volIconSpan + volW + volGapPct + pctReservedW;
    const float volGroupX = hasPlayerNextUp
                                ? (contentLeft + contentW - volGroupW)
                                : (centerX - volGroupW * 0.5f);

    const float spkR = std::round(16.0f * pillScale);
    const Vector2 spkCenter = {volGroupX + std::round(14.0f * pillScale),
                               dockCenterY};
    const bool spkHover =
        allowBgInput && CheckCollisionPointCircle(mousePos, spkCenter, spkR);
    const bool spkPress = spkHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (spkHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    drawM3CircleStateLayer(spkCenter, spkR, th.onSurface, spkHover, spkPress);
    drawIconSpeaker(spkCenter, 0.95f * pillScale, volume, isMuted,
                    th.onSurfaceVariant, th.error);
    if (spkHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      isMuted = !isMuted;
      if (isMuted) {
        volumeBeforeMute = volume;
        if (isMusicLoaded)
          SetMusicVolume(currentMusic, 0.0f);
        setStatus("Đã tắt tiếng (Mute)");
      } else {
        volume = volumeBeforeMute > 0.01f ? volumeBeforeMute : 0.6f;
        if (isMusicLoaded)
          SetMusicVolume(currentMusic, volume);
        setStatus("Đã bật lại âm thanh");
      }
    }

    const float volBarH = std::round(5.0f * pillScale);
    const Rectangle volBar = {volGroupX + volIconSpan,
                              dockCenterY - volBarH * 0.5f, volW, volBarH};
    const Rectangle volHit = {volBar.x, volBar.y - 10.0f, volBar.width,
                              volBarH + 20.0f};
    const bool volHover =
        allowBgInput && CheckCollisionPointRec(mousePos, volHit);
    if (volHover)
      desiredCursor = MOUSE_CURSOR_POINTING_HAND;
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && volHover) {
      volume = std::max(0.0f,
                        std::min(1.0f, (mousePos.x - volBar.x) / volBar.width));
      isMuted = (volume <= 0.001f);
      if (isMusicLoaded)
        SetMusicVolume(currentMusic, volume);
    }

    const float volThumbX = volBar.x + volBar.width * shownVol;
    const float volActW =
        std::max(0.0f, (volThumbX - 4.0f * pillScale) - volBar.x);
    const float volInactX =
        std::min(volBar.x + volBar.width, volThumbX + 4.0f * pillScale);
    const float volInactW =
        std::max(0.0f, (volBar.x + volBar.width) - volInactX);
    if (volActW > 1.0f) {
      DrawRectangleRounded({volBar.x, volBar.y, volActW, volBar.height}, 0.5f,
                           4, th.primary);
    }
    if (volInactW > 1.0f) {
      DrawRectangleRounded({volInactX, volBar.y, volInactW, volBar.height},
                           0.5f, 4, th.surfaceHighest);
    }
    const float volThumbW = std::round(4.0f * pillScale);
    const float volThumbH = volHover ? std::round(16.0f * pillScale)
                                     : std::round(13.0f * pillScale);
    DrawRectangleRounded({volThumbX - volThumbW * 0.5f,
                          dockCenterY - volThumbH * 0.5f, volThumbW, volThumbH},
                         0.5f, 4, th.primary);

    drawTextVN(pillBoldFont, volPctText,
               {volBar.x + volBar.width + volGapPct,
                dockCenterY - pillPx * 0.5f - 0.5f},
               pillPx, th.onSurfaceVariant);

    if (hasPlayerNextUp) {
      const float maxNextW = std::max(
          140.0f, (volGroupX - std::round(18.0f * pillScale)) - contentLeft);
      const float leftIconArea = std::round(34.0f * pillScale);
      const float rightPlayArea = std::round(34.0f * pillScale);
      const std::string prefixTxt = "Tiếp theo  •  ";
      const float prefixW = measureVN(pillBoldFont, prefixTxt, pillPx);

      std::string artistPart =
          playerNextUp->artist.empty() ? "" : (" - " + playerNextUp->artist);
      const float maxTextW =
          std::max(40.0f, maxNextW - leftIconArea - rightPlayArea);
      const float availForSong = std::max(24.0f, maxTextW - prefixW);

      std::string titleTxt = playerNextUp->title;
      float titleW = measureVN(pillBoldFont, titleTxt, pillPx);
      std::string fittedArtist;
      float artistPartW = 0.0f;

      if (titleW > availForSong) {
        titleTxt = fitTextUTF8(pillBoldFont, titleTxt, pillPx, availForSong);
        titleW = measureVN(pillBoldFont, titleTxt, pillPx);
      } else if (!artistPart.empty() && availForSong - titleW > 36.0f) {
        fittedArtist =
            fitTextUTF8(pillRegFont, artistPart, pillPx, availForSong - titleW);
        artistPartW = measureVN(pillRegFont, fittedArtist, pillPx);
      }

      const float pillW = std::min(maxNextW, leftIconArea + prefixW + titleW +
                                                 artistPartW + rightPlayArea);
      const float pillH = dockBodyH;
      const Rectangle nextPill = {contentLeft, dockCenterY - pillH * 0.5f,
                                  pillW, pillH};
      const bool nextHover =
          allowBgInput && CheckCollisionPointRec(mousePos, nextPill);
      const bool nextPress = nextHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
      if (nextHover)
        desiredCursor = MOUSE_CURSOR_POINTING_HAND;

      const float nextRnd = cornerRoundness(nextPill, pillH * 0.5f);
      DrawRectangleRounded(nextPill, nextRnd, 12, th.surfaceHigh);
      drawM3StateLayer(nextPill, pillH * 0.5f, th.onSurface, nextHover,
                       nextPress);
      DrawRectangleRoundedLinesEx(nextPill, nextRnd, 12, 1.0f,
                                  nextHover
                                      ? colorWithAlpha(th.primary, 150)
                                      : colorWithAlpha(th.outlineVariant, 120));

      const Vector2 nextIcPos = {nextPill.x + std::round(18.0f * pillScale),
                                 nextPill.y + nextPill.height * 0.5f};
      if (shufOn) {
        drawIconShuffle(nextIcPos, 0.78f * pillScale, th.primary);
      } else {
        drawIconSkipNext(nextIcPos, 0.78f * pillScale, th.primary);
      }

      const float textY = nextPill.y + (nextPill.height - pillPx) * 0.5f - 0.5f;
      float tx = nextPill.x + leftIconArea;
      drawTextVN(pillBoldFont, prefixTxt, {tx, textY}, pillPx, th.primary);
      tx += prefixW;
      drawTextVN(pillBoldFont, titleTxt, {tx, textY}, pillPx, th.onSurface);
      tx += titleW;
      if (!fittedArtist.empty()) {
        drawTextVN(pillRegFont, fittedArtist, {tx, textY}, pillPx,
                   th.onSurfaceVariant);
      }

      const float miniR = std::round(10.5f * pillScale);
      const Vector2 miniPlayCenter = {nextPill.x + nextPill.width -
                                          std::round(17.0f * pillScale),
                                      nextPill.y + nextPill.height * 0.5f};
      DrawCircleV(miniPlayCenter, miniR,
                  nextHover ? th.primary : th.surfaceHighest);
      drawIconPlay(miniPlayCenter, 0.60f * pillScale,
                   nextHover ? th.onPrimary : th.onSurfaceVariant);

      if (nextHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (playlist.setCurrent(playerNextUp)) {
          loadAndPlayCurrent(true);
        }
      }
    }

    // Các lớp phủ vẽ cuối cùng để luôn nổi trên toàn bộ giao diện: menu [Thêm
    // nhạc], snackbar và dialog phím tắt
    if (addMenuOpen) {
      const float menuRnd = cornerRoundness(addMenuRect, 12.0f);
      DrawRectangleRounded({addMenuRect.x, addMenuRect.y + 5.0f,
                            addMenuRect.width, addMenuRect.height},
                           menuRnd, 12, th.shadow);
      DrawRectangleRounded(addMenuRect, menuRnd, 12, th.surfaceHigh);
      DrawRectangleRoundedLinesEx(addMenuRect, menuRnd, 12, 1.0f,
                                  th.outlineVariant);

      const char *itemLabels[2] = {"Thêm bài hát", "Thêm thư mục"};

      for (int m = 0; m < 2; ++m) {
        const Rectangle itemRect = {addMenuRect.x + 6.0f,
                                    addMenuRect.y + 8.0f +
                                        static_cast<float>(m) * 46.0f,
                                    addMenuRect.width - 12.0f, 46.0f};
        const bool mHover = CheckCollisionPointRec(mousePos, itemRect);
        const bool mPress = mHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        if (mHover)
          desiredCursor = MOUSE_CURSOR_POINTING_HAND;

        drawM3StateLayer(itemRect, 8.0f, th.onSurface, mHover, mPress);
        const float itemCenterY = itemRect.y + itemRect.height * 0.5f;
        const Vector2 icCenter = {itemRect.x + 20.0f, itemCenterY};
        if (m == 0) {
          drawIconMusicNote(icCenter, 0.85f, th.primary);
        } else {
          drawIconFolder(icCenter, 0.90f, th.primary);
        }

        const Vector2 mSz =
            MeasureTextEx(fonts.bodyReg, itemLabels[m], kFontBody, 0.0f);
        drawTextVN(fonts.bodyReg, itemLabels[m],
                   {itemRect.x + 40.0f, itemCenterY - mSz.y * 0.5f - 0.5f},
                   kFontBody, th.onSurface);

        if (mHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
          addMenuOpen = false;
          if (m == 0) {
            int pickedCount = 0;
            openAudioFilesDialog([&](const std::string &selectedUtf8) {
              if (tryAddFromPath(selectedUtf8, true)) {
                pickedCount++;
              }
            });
            if (pickedCount > 1) {
              setStatus("Đã thêm " + std::to_string(pickedCount) +
                        " bài hát vào danh sách phát");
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

    // Toast thông báo nổi (M3 floating pill) đặt tại giữa cạnh trên & dialog
    // phím tắt
    if (snackbarTimer > 0.0f) {
      constexpr float kEnterDur = 0.24f;
      constexpr float kExitDur = 0.26f;
      const float enterT = std::clamp(snackbarElapsed / kEnterDur, 0.0f, 1.0f);
      const float exitT = std::clamp(snackbarTimer / kExitDur, 0.0f, 1.0f);
      const float enterEase =
          1.0f - (1.0f - enterT) * (1.0f - enterT) * (1.0f - enterT);
      const float exitEase =
          1.0f - (1.0f - exitT) * (1.0f - exitT) * (1.0f - exitT);
      const float anim = std::min(enterEase, exitEase);

      const float leftSafe = brandTitleRight + 18.0f;
      const float rightSafe = (helpCenter.x - 19.0f) - 18.0f;
      const float halfAvail =
          std::min(winW * 0.5f - leftSafe, rightSafe - winW * 0.5f);
      const float maxToastW = std::clamp(halfAvail * 2.0f, 220.0f, 560.0f);

      const float toastH = 40.0f;
      const float iconAreaW = 42.0f;
      const float rightPad = 18.0f;
      const std::string snackTxt =
          fitTextUTF8(fonts.smBold, statusMessage, kFontSm,
                      std::max(80.0f, maxToastW - iconAreaW - rightPad));
      const Vector2 snackSz =
          MeasureTextEx(fonts.smBold, snackTxt.c_str(), kFontSm, 0.0f);
      const float toastW =
          std::clamp(iconAreaW + snackSz.x + rightPad, 132.0f, maxToastW);
      const float toastX = std::floor((winW - toastW) * 0.5f + 0.5f);
      const float targetY = barCenterY - toastH * 0.5f;
      const float toastY = std::floor(targetY - (1.0f - anim) * 14.0f + 0.5f);
      const Rectangle toastRect = {toastX, toastY, toastW, toastH};
      const float toastRnd = cornerRoundness(toastRect, toastH * 0.5f);

      Color toastBg = statusIsError ? th.errorContainer
                                    : (isDarkTheme ? Color{35, 41, 38, 255}
                                                   : Color{255, 255, 255, 255});
      Color toastBorder =
          statusIsError
              ? colorWithAlpha(th.error, static_cast<unsigned char>(
                                             isDarkTheme ? 160 : 140))
              : colorWithAlpha(th.primary, static_cast<unsigned char>(
                                               isDarkTheme ? 105 : 115));
      Color toastFg = statusIsError ? th.onErrorContainer : th.onSurface;
      Color badgeBg = statusIsError ? (isDarkTheme ? Color{180, 28, 34, 255}
                                                   : Color{245, 185, 178, 255})
                                    : th.primaryContainer;
      Color iconFg =
          statusIsError ? th.onErrorContainer : th.onPrimaryContainer;
      Color accentCol = statusIsError ? th.error : th.primary;

      toastBg = scaleColorAlpha(toastBg, anim);
      toastBorder = scaleColorAlpha(toastBorder, anim);
      toastFg = scaleColorAlpha(toastFg, anim);
      badgeBg = scaleColorAlpha(badgeBg, anim);
      iconFg = scaleColorAlpha(iconFg, anim);

      Color ambientShadow = scaleColorAlpha(
          colorWithAlpha(BLACK,
                         static_cast<unsigned char>(isDarkTheme ? 110 : 38)),
          anim);
      Color contactShadow = scaleColorAlpha(
          colorWithAlpha(BLACK,
                         static_cast<unsigned char>(isDarkTheme ? 65 : 22)),
          anim);
      DrawRectangleRounded(
          {toastRect.x, toastRect.y + 5.0f, toastRect.width, toastRect.height},
          toastRnd, 18, ambientShadow);
      DrawRectangleRounded(
          {toastRect.x, toastRect.y + 2.0f, toastRect.width, toastRect.height},
          toastRnd, 18, contactShadow);

      DrawRectangleRounded(toastRect, toastRnd, 18, toastBg);
      DrawRectangleRoundedLinesEx(toastRect, toastRnd, 18, 1.2f, toastBorder);

      const Vector2 badgeCenter = {toastRect.x + 21.0f,
                                   toastRect.y + toastRect.height * 0.5f};
      DrawCircleV(badgeCenter, 13.0f, badgeBg);

      switch (statusIcon) {
      case ToastIcon::Music:
        drawIconMusicNote({badgeCenter.x - 1.0f, badgeCenter.y - 1.0f}, 0.72f,
                          iconFg);
        break;
      case ToastIcon::Pause:
        drawIconPause(badgeCenter, 0.72f, iconFg);
        break;
      case ToastIcon::Shuffle:
        drawIconShuffle(badgeCenter, 0.76f, iconFg);
        break;
      case ToastIcon::Repeat:
        drawIconRepeat(badgeCenter, 0.76f, iconFg);
        break;
      case ToastIcon::VolumeOn:
        drawIconSpeaker(badgeCenter, 0.74f, 0.85f, false, iconFg, iconFg);
        break;
      case ToastIcon::VolumeMuted:
        drawIconSpeaker(badgeCenter, 0.74f, 0.0f, true, iconFg, iconFg);
        break;
      case ToastIcon::ThemeLight:
        drawIconSun(badgeCenter, 0.78f, iconFg);
        break;
      case ToastIcon::ThemeDark:
        drawIconMoon(badgeCenter, 0.76f, iconFg, badgeBg);
        break;
      case ToastIcon::Trash:
        drawIconTrash(badgeCenter, 0.76f, iconFg);
        break;
      case ToastIcon::Plus:
        drawIconPlus(badgeCenter, 0.80f, iconFg);
        break;
      case ToastIcon::Alert:
        drawIconAlert(badgeCenter, 0.82f, iconFg);
        break;
      case ToastIcon::Check:
      default:
        drawIconCheck(badgeCenter, 0.82f, iconFg);
        break;
      }

      drawTextVN(fonts.smBold, snackTxt,
                 {toastRect.x + iconAreaW,
                  toastRect.y + (toastRect.height - snackSz.y) * 0.5f - 1.0f},
                 kFontSm, toastFg);

      // Thanh tiến trình đếm ngược mảnh dưới đáy pill
      const float progRatio =
          std::clamp(snackbarTimer / kSnackbarDuration, 0.0f, 1.0f);
      const float progTrackW = std::max(24.0f, toastRect.width - 40.0f);
      const Rectangle progTrack = {toastRect.x + 20.0f,
                                   toastRect.y + toastRect.height - 3.0f,
                                   progTrackW, 2.0f};
      DrawRectangleRounded(
          progTrack, 0.5f, 4,
          scaleColorAlpha(colorWithAlpha(accentCol, 35), anim));
      if (progTrackW * progRatio > 2.0f) {
        DrawRectangleRounded(
            {progTrack.x, progTrack.y, progTrackW * progRatio,
             progTrack.height},
            0.5f, 4, scaleColorAlpha(colorWithAlpha(accentCol, 215), anim));
      }
    }

    if (shortcutsDialogOpen) {
      DrawRectangle(
          0, 0, static_cast<int>(std::ceil(winW)),
          static_cast<int>(std::ceil(winH)),
          Color{0, 0, 0, static_cast<unsigned char>(isDarkTheme ? 155 : 95)});

      const float dlgW = std::min(640.0f, winW - 48.0f);
      const float dlgH = 436.0f;
      const Rectangle dlgRect = {std::floor((winW - dlgW) * 0.5f + 0.5f),
                                 std::floor((winH - dlgH) * 0.5f + 0.5f), dlgW,
                                 dlgH};

      const float dlgRnd = cornerRoundness(dlgRect, 28.0f);
      DrawRectangleRounded(
          {dlgRect.x, dlgRect.y + 8.0f, dlgRect.width, dlgRect.height}, dlgRnd,
          18, th.shadow);
      DrawRectangleRounded(dlgRect, dlgRnd, 18, th.surfaceHigh);
      DrawRectangleRoundedLinesEx(dlgRect, dlgRnd, 18, 1.0f, th.outlineVariant);

      drawTextVN(fonts.titleBold, "Phím tắt điều khiển",
                 {dlgRect.x + 28.0f, dlgRect.y + 20.0f}, kFontTitle,
                 th.onSurface);
      drawTextVN(
          fonts.smReg,
          fitTextUTF8(fonts.smReg,
                      "Nhấn F1 hoặc ? bất kỳ lúc nào để mở/đóng bảng này",
                      kFontSm, dlgRect.width - 56.0f),
          {dlgRect.x + 28.0f, dlgRect.y + 50.0f}, kFontSm, th.onSurfaceVariant);

      DrawLine(static_cast<int>(dlgRect.x + 24.0f),
               static_cast<int>(dlgRect.y + 78.0f),
               static_cast<int>(dlgRect.x + dlgRect.width - 24.0f),
               static_cast<int>(dlgRect.y + 78.0f), th.outlineVariant);

      struct ShortcutItem {
        const char *desc;
        const char *key1;
        const char *key2;
      };
      constexpr ShortcutItem kLeftShortcuts[] = {
          {"Phát / Tạm dừng", "Space", nullptr},
          {"Bài tiếp theo", "N", nullptr},
          {"Bài trước đó", "P", nullptr},
          {"Tua ±5 giây", "Left", "Right"},
          {"Ngẫu nhiên", "R", nullptr},
          {"Lặp vòng", "L", nullptr}};
      constexpr ShortcutItem kRightShortcuts[] = {
          {"Âm lượng ±5%", "Up", "Down"},
          {"Tắt / Bật tiếng", "M", nullptr},
          {"Xóa bài đang chọn", "Del", nullptr},
          {"Giao diện Sáng/Tối", "T", nullptr},
          {"Bảng phím tắt", "F1", "?"}};

      auto drawKeycap = [&](float rightX, float rowCenterY,
                            const char *lbl) -> float {
        const Vector2 sz = MeasureTextEx(fonts.smBold, lbl, kFontSm, 0.0f);
        const float w = std::max(28.0f, sz.x + 16.0f);
        const float h = 26.0f;
        const Rectangle r = {rightX - w, rowCenterY - h * 0.5f, w, h};
        const float rnd = cornerRoundness(r, 7.0f);
        DrawRectangleRounded(r, rnd, 8, th.surfaceContainer);
        DrawRectangleRoundedLinesEx(r, rnd, 8, 1.0f, th.outlineVariant);
        drawTextVN(fonts.smBold, lbl,
                   {r.x + (r.width - sz.x) * 0.5f,
                    r.y + (r.height - sz.y) * 0.5f - 0.5f},
                   kFontSm, th.onSurface);
        return r.x;
      };

      auto drawShortcutColumn = [&](float colX, float colW,
                                    const char *headerTitle,
                                    const ShortcutItem *items, int itemCount) {
        drawTextVN(fonts.smBold, headerTitle, {colX, dlgRect.y + 92.0f},
                   kFontSm, th.primary);
        float rowY = dlgRect.y + 116.0f;
        for (int i = 0; i < itemCount; ++i) {
          const float rowCenterY = rowY + 18.0f;
          float cursorRight = colX + colW;
          if (items[i].key2 != nullptr) {
            cursorRight = drawKeycap(cursorRight, rowCenterY, items[i].key2);
            const float slashW = measureVN(fonts.smReg, " / ", kFontSm);
            drawTextVN(
                fonts.smReg, " / ",
                {cursorRight - slashW, rowCenterY - kFontSm * 0.5f - 0.5f},
                kFontSm, th.onSurfaceVariant);
            cursorRight -= slashW;
          }
          cursorRight = drawKeycap(cursorRight, rowCenterY, items[i].key1);

          const float descMaxW = std::max(60.0f, (cursorRight - 10.0f) - colX);
          drawTextVN(fonts.smReg,
                     fitTextUTF8(fonts.smReg, items[i].desc, kFontSm, descMaxW),
                     {colX, rowCenterY - kFontSm * 0.5f - 0.5f}, kFontSm,
                     th.onSurface);

          if (i + 1 < itemCount) {
            DrawLine(static_cast<int>(colX), static_cast<int>(rowY + 39.0f),
                     static_cast<int>(colX + colW),
                     static_cast<int>(rowY + 39.0f),
                     colorWithAlpha(th.outlineVariant, 95));
          }
          rowY += 42.0f;
        }
      };

      const float colGap = 32.0f;
      const float colW = (dlgRect.width - 56.0f - colGap) * 0.5f;
      const float leftColX = dlgRect.x + 28.0f;
      const float rightColX = leftColX + colW + colGap;

      drawShortcutColumn(
          leftColX, colW, "PHÁT NHẠC", kLeftShortcuts,
          static_cast<int>(sizeof(kLeftShortcuts) / sizeof(kLeftShortcuts[0])));
      drawShortcutColumn(rightColX, colW, "ÂM THANH & TIỆN ÍCH",
                         kRightShortcuts,
                         static_cast<int>(sizeof(kRightShortcuts) /
                                          sizeof(kRightShortcuts[0])));

      drawTextVN(fonts.smReg, "Nhấn Esc để đóng",
                 {dlgRect.x + 28.0f, dlgRect.y + dlgRect.height - 40.0f},
                 kFontSm, th.onSurfaceVariant);

      const Rectangle closeBtnRect = {dlgRect.x + dlgRect.width - 28.0f - 96.0f,
                                      dlgRect.y + dlgRect.height - 52.0f, 96.0f,
                                      36.0f};
      if (drawM3PillButton(fonts.bodyBold, closeBtnRect, "Đóng", kFontBody,
                           th.primaryContainer, th.onPrimaryContainer,
                           M3Icon::None, desiredCursor, true)) {
        shortcutsDialogOpen = false;
      }
    }

    // Giải phóng toàn bộ audio stream, texture, font trước khi thoát chương
    // trình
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
  unloadFontSafe(fonts.heroReg);
  unloadFontSafe(fonts.heroMed);
  unloadFontSafe(fonts.heroBold);
  DetachAudioMixedProcessor(audioSpectrumProcessor);
  CloseAudioDevice();
  CloseWindow();

  return 0;
}

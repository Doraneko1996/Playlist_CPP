#pragma once
// Truy xuất font Roboto và nhạc mẫu .mp3 nhúng trong tài nguyên .exe (khi đóng gói standalone)

#include <filesystem>

struct EmbeddedBlob {
  const unsigned char *data = nullptr;
  int size = 0;
};

enum class EmbeddedFontId { Regular, Medium, Bold };

bool hasEmbeddedAssets();
EmbeddedBlob getEmbeddedFontData(EmbeddedFontId id);
std::filesystem::path getStandaloneMusicCacheDir();
int extractEmbeddedMusicFiles(const std::filesystem::path &targetDir);

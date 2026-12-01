// Giải nén nhạc mẫu .mp3 và truy xuất font Roboto nhúng trực tiếp trong Win32 RCDATA

#include "EmbeddedAssets.h"

#include <cstdint>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

#if defined(_WIN32) && defined(PLAYLIST_EMBEDDED_ASSETS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "EmbeddedMusicManifest.h"

namespace {

fs::path utf8ToPathEmbed(const std::string &utf8) {
#if defined(__cpp_char8_t)
  const std::u8string u8(reinterpret_cast<const char8_t *>(utf8.data()),
                         utf8.size());
  return fs::path(u8);
#else
  return fs::u8path(utf8);
#endif
}

EmbeddedBlob loadRcData(int resourceId) {
  HMODULE mod = GetModuleHandleW(nullptr);
  // ID 10 là RT_RCDATA chuẩn của Win32 (dùng MAKEINTRESOURCEW để khớp FindResourceW kể cả khi không bật UNICODE)
  HRSRC res = FindResourceW(mod, MAKEINTRESOURCEW(resourceId), MAKEINTRESOURCEW(10));
  if (res == nullptr) {
    return {};
  }
  const DWORD sz = SizeofResource(mod, res);
  if (sz == 0) {
    return {};
  }
  HGLOBAL loaded = LoadResource(mod, res);
  if (loaded == nullptr) {
    return {};
  }
  const void *ptr = LockResource(loaded);
  if (ptr == nullptr) {
    return {};
  }
  return {static_cast<const unsigned char *>(ptr), static_cast<int>(sz)};
}

} // namespace

bool hasEmbeddedAssets() {
  return true;
}

EmbeddedBlob getEmbeddedFontData(EmbeddedFontId id) {
  switch (id) {
    case EmbeddedFontId::Regular:
      return loadRcData(101);
    case EmbeddedFontId::Medium:
      return loadRcData(102);
    case EmbeddedFontId::Bold:
      return loadRcData(103);
  }
  return {};
}

fs::path getStandaloneMusicCacheDir() {
  wchar_t localAppData[MAX_PATH] = {};
  const DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, MAX_PATH);
  if (len > 0 && len < MAX_PATH) {
    return fs::path(localAppData) / L"PlaylistStudio" / L"music";
  }
  std::error_code ec;
  return fs::temp_directory_path(ec) / "PlaylistStudio" / "music";
}

int extractEmbeddedMusicFiles(const fs::path &targetDir) {
  std::error_code ec;
  fs::create_directories(targetDir, ec);

  int readyCount = 0;
  for (int i = 0; i < kEmbeddedMusicCount; ++i) {
    const EmbeddedMusicEntry &entry = kEmbeddedMusicEntries[i];
    if (entry.fileName == nullptr || entry.fileName[0] == '\0') {
      continue;
    }

    const EmbeddedBlob blob = loadRcData(entry.resourceId);
    if (blob.data == nullptr || blob.size <= 0) {
      continue;
    }

    const fs::path outPath = targetDir / utf8ToPathEmbed(entry.fileName);
    std::error_code fileEc;
    if (fs::exists(outPath, fileEc) && fs::is_regular_file(outPath, fileEc) &&
        fs::file_size(outPath, fileEc) == static_cast<uintmax_t>(blob.size)) {
      readyCount++;
      continue;
    }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
      out.write(reinterpret_cast<const char *>(blob.data),
                static_cast<std::streamsize>(blob.size));
      out.close();
      if (out.good()) {
        readyCount++;
      }
    }
  }
  return readyCount;
}

#else

bool hasEmbeddedAssets() {
  return false;
}

EmbeddedBlob getEmbeddedFontData(EmbeddedFontId id) {
  (void)id;
  return {};
}

fs::path getStandaloneMusicCacheDir() {
  std::error_code ec;
  return fs::temp_directory_path(ec) / "PlaylistStudio" / "music";
}

int extractEmbeddedMusicFiles(const fs::path &targetDir) {
  (void)targetDir;
  return 0;
}

#endif

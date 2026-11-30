// Hộp thoại chọn file và thư mục chuẩn Windows (Unicode UTF-16 -> UTF-8 cho app)

#include "FileDialog.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
// Giữ windows.h đứng trước và tách dòng trống với các header sau để prsht.h không thiếu macro CALLBACK
#include <windows.h>

#include <commdlg.h>
#include <memory>
#include <objbase.h>
#include <shobjidl.h>


namespace {

// Chuyển chuỗi đường dẫn UTF-16 của Win32 sang UTF-8 dùng xuyên suốt trong ứng dụng
std::string wideToUtf8(const wchar_t *wideStr) {
  if (wideStr == nullptr || wideStr[0] == L'\0') {
    return "";
  }
  const int needed = WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, nullptr, 0,
                                         nullptr, nullptr);
  if (needed <= 1) {
    return "";
  }
  std::string result(static_cast<size_t>(needed - 1), '\0');
  WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, &result[0], needed, nullptr,
                      nullptr);
  return result;
}

constexpr const wchar_t *kAudioFilter =
    L"Tệp âm thanh (*.mp3;*.wav)\0*.mp3;*.wav\0"
    L"Tệp MP3 (*.mp3)\0*.mp3\0"
    L"Tệp WAV (*.wav)\0*.wav\0"
    L"Tất cả tệp (*.*)\0*.*\0";

} // namespace

// Mở hộp thoại chọn 1 hoặc nhiều file nhạc; chuỗi kết quả từ GetOpenFileNameW nằm nối tiếp nhau và kết thúc bằng \0\0
bool openAudioFilesDialog(
    const std::function<void(const std::string &utf8Path)> &onFileSelected) {
  // Cấp buffer đủ lớn (16k ký tự) để nhận danh sách nhiều file cùng lúc
  constexpr DWORD kBufferChars = 16384;
  std::unique_ptr<wchar_t[]> buffer(new wchar_t[kBufferChars]());

  OPENFILENAMEW ofn{};
  ofn.lStructSize = sizeof(OPENFILENAMEW);
  ofn.hwndOwner = GetActiveWindow();
  ofn.lpstrFilter = kAudioFilter;
  ofn.nFilterIndex = 1;
  ofn.lpstrFile = buffer.get();
  ofn.nMaxFile = kBufferChars;
  ofn.lpstrTitle = L"Thêm bài hát - Chọn 1 hoặc nhiều file (.mp3 / .wav)";
  ofn.Flags = OFN_EXPLORER | OFN_ALLOWMULTISELECT | OFN_FILEMUSTEXIST |
              OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

  if (!GetOpenFileNameW(&ofn)) {
    return false;
  }

  const std::wstring firstPart(buffer.get());
  const wchar_t *cursor = buffer.get() + firstPart.size() + 1;

  if (*cursor == L'\0') {
    // Chỉ chọn 1 file -> firstPart chính là đường dẫn đầy đủ tới file đó
    if (onFileSelected) {
      onFileSelected(wideToUtf8(firstPart.c_str()));
    }
    return true;
  }

  // Chọn từ 2 file trở lên -> firstPart là thư mục gốc, các chuỗi nối tiếp sau mỗi '\0' là từng tên file
  std::wstring baseDir = firstPart;
  if (!baseDir.empty() && baseDir.back() != L'\\' && baseDir.back() != L'/') {
    baseDir += L'\\';
  }

  bool anyAdded = false;
  while (*cursor != L'\0') {
    const std::wstring fileName(cursor);
    const std::wstring fullPath = baseDir + fileName;
    if (onFileSelected) {
      onFileSelected(wideToUtf8(fullPath.c_str()));
    }
    anyAdded = true;
    cursor += fileName.size() + 1;
  }
  return anyAdded;
}

// Dùng COM IFileOpenDialog với cờ FOS_PICKFOLDERS để mở hộp thoại chọn thư mục kiểu mới
bool openAudioFolderDialog(std::string &outFolderUtf8Path) {
  outFolderUtf8Path.clear();

  // Chỉ gọi CoUninitialize nếu lần CoInitializeEx này tự khởi tạo COM thành công (tránh đụng thread đã init sẵn)
  const HRESULT hrInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED |
                                                     COINIT_DISABLE_OLE1DDE);
  const bool needUninit = SUCCEEDED(hrInit);
  if (FAILED(hrInit) && hrInit != RPC_E_CHANGED_MODE) {
    return false;
  }

  bool picked = false;
  IFileOpenDialog *dialog = nullptr;
  HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr,
                                CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog));
  if (SUCCEEDED(hr) && dialog != nullptr) {
    DWORD options = 0;
    if (SUCCEEDED(dialog->GetOptions(&options))) {
      dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST |
                         FOS_FORCEFILESYSTEM);
    }
    dialog->SetTitle(L"Thêm thư mục chứa nhạc (.mp3 / .wav)");

    hr = dialog->Show(GetActiveWindow());
    if (SUCCEEDED(hr)) {
      IShellItem *item = nullptr;
      if (SUCCEEDED(dialog->GetResult(&item)) && item != nullptr) {
        PWSTR folderPath = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &folderPath)) &&
            folderPath != nullptr) {
          outFolderUtf8Path = wideToUtf8(folderPath);
          picked = !outFolderUtf8Path.empty();
          CoTaskMemFree(folderPath);
        }
        item->Release();
      }
    }
    dialog->Release();
  }

  if (needUninit) {
    CoUninitialize();
  }
  return picked;
}

#else

bool openAudioFilesDialog(
    const std::function<void(const std::string &utf8Path)> &onFileSelected) {
  (void)onFileSelected;
  return false;
}

bool openAudioFolderDialog(std::string &outFolderUtf8Path) {
  (void)outFolderUtf8Path;
  return false;
}

#endif

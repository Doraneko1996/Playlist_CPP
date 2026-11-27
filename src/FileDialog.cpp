// ============================================================================
// FILE: FileDialog.cpp
// MỤC ĐÍCH: Triển khai 2 hộp thoại Windows API hỗ trợ đầy đủ đường dẫn tiếng Việt
//           Unicode (UTF-16 <-> UTF-8):
//           - Chọn 1 hoặc nhiều bài hát (`GetOpenFileNameW` + `OFN_ALLOWMULTISELECT`)
//           - Chọn thư mục nhạc (`IFileOpenDialog` + `FOS_PICKFOLDERS`)
// ============================================================================

#include "FileDialog.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#include <shobjidl.h>
#include <memory>

namespace {

// Chuyển chuỗi UTF-16 (`wchar_t*`) của Windows API sang `std::string` UTF-8.
std::string wideToUtf8(const wchar_t* wideStr) {
    if (wideStr == nullptr || wideStr[0] == L'\0') {
        return "";
    }
    const int needed = WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) {
        return "";
    }
    std::string result(static_cast<size_t>(needed - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, &result[0], needed, nullptr, nullptr);
    return result;
}

constexpr const wchar_t* kAudioFilter =
    L"Tệp âm thanh (*.mp3;*.wav)\0*.mp3;*.wav\0"
    L"Tệp MP3 (*.mp3)\0*.mp3\0"
    L"Tệp WAV (*.wav)\0*.wav\0"
    L"Tất cả tệp (*.*)\0*.*\0";

} // namespace

bool openAudioFilesDialog(const std::function<void(const std::string& utf8Path)>& onFileSelected) {
    // Bộ đệm 16.384 ký tự rộng trên Heap đủ chứa hàng trăm tên file khi chọn nhiều bài cùng lúc.
    constexpr DWORD kBufferChars = 16384;
    std::unique_ptr<wchar_t[]> buffer(new wchar_t[kBufferChars]());

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFilter = kAudioFilter;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = buffer.get();
    ofn.nMaxFile = kBufferChars;
    ofn.lpstrTitle = L"Thêm bài hát — Chọn 1 hoặc nhiều file (.mp3 / .wav)";
    ofn.Flags = OFN_EXPLORER | OFN_ALLOWMULTISELECT | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetOpenFileNameW(&ofn)) {
        return false;
    }

    const std::wstring firstPart(buffer.get());
    const wchar_t* cursor = buffer.get() + firstPart.size() + 1;

    if (*cursor == L'\0') {
        // Trường hợp người dùng chọn 1 file
        if (onFileSelected) {
            onFileSelected(wideToUtf8(firstPart.c_str()));
        }
        return true;
    }

    // Trường hợp chọn >= 2 file trong cùng thư mục `firstPart`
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

bool openAudioFolderDialog(std::string& outFolderUtf8Path) {
    outFolderUtf8Path.clear();

    const HRESULT hrInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    const bool needUninit = SUCCEEDED(hrInit);
    if (FAILED(hrInit) && hrInit != RPC_E_CHANGED_MODE) {
        return false;
    }

    bool picked = false;
    IFileOpenDialog* dialog = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog));
    if (SUCCEEDED(hr) && dialog != nullptr) {
        DWORD options = 0;
        if (SUCCEEDED(dialog->GetOptions(&options))) {
            dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST | FOS_FORCEFILESYSTEM);
        }
        dialog->SetTitle(L"Thêm thư mục chứa nhạc (.mp3 / .wav)");

        hr = dialog->Show(GetActiveWindow());
        if (SUCCEEDED(hr)) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dialog->GetResult(&item)) && item != nullptr) {
                PWSTR folderPath = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &folderPath)) && folderPath != nullptr) {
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

bool openAudioFilesDialog(const std::function<void(const std::string& utf8Path)>& onFileSelected) {
    (void)onFileSelected;
    return false;
}

bool openAudioFolderDialog(std::string& outFolderUtf8Path) {
    (void)outFolderUtf8Path;
    return false;
}

#endif

#pragma once
// ============================================================================
// FILE: FileDialog.h
// MỤC ĐÍCH: Tách riêng các hộp thoại chọn file / thư mục của Windows
//           (`GetOpenFileNameW` và `IFileOpenDialog`) ra một module độc lập,
//           KHÔNG `#include <windows.h>` chung với `raylib.h` để tránh xung đột
//           tên hàm/struct (`Rectangle`, `CloseWindow`, `DrawText`...).
// ============================================================================

#include <functional>
#include <string>

// 1. Mở hộp thoại chuẩn Windows cho phép chọn 1 HOẶC NHIỀU bài hát (.mp3 / .wav).
//    Gọi callback `onFileSelected(utf8Path)` cho từng bài được chọn.
bool openAudioFilesDialog(const std::function<void(const std::string& utf8Path)>& onFileSelected);

// 2. Mở hộp thoại chọn THƯ MỤC hiện đại của Windows (`IFileOpenDialog`).
//    Ghi đường dẫn thư mục UTF-8 vào `outFolderUtf8Path`.
bool openAudioFolderDialog(std::string& outFolderUtf8Path);

#pragma once
// Tách riêng hộp thoại chọn file/thư mục của Windows ra module độc lập để tránh windows.h
// đụng độ tên hàm toàn cục với raylib.h (CloseWindow, ShowCursor, DrawText, ...)

#include <functional>
#include <string>

// Mở hộp thoại cho phép chọn một hoặc nhiều file .mp3 / .wav; gọi callback với đường dẫn UTF-8 của từng file
bool openAudioFilesDialog(const std::function<void(const std::string& utf8Path)>& onFileSelected);

// Mở hộp thoại chọn thư mục (COM IFileOpenDialog) và trả đường dẫn UTF-8 vào outFolderUtf8Path
bool openAudioFolderDialog(std::string& outFolderUtf8Path);

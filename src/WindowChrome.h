#pragma once
// ============================================================================
// FILE: WindowChrome.h
// MỤC ĐÍCH: Thay thế thanh tiêu đề mặc định màu trắng của Windows bằng khung
//           cửa sổ tùy biến hiện đại (Win32 DWM), tách biệt hoàn toàn khỏi
//           `raylib.h` để tránh xung đột tên hàm/struct với `<windows.h>`.
// ============================================================================

void installCustomWindowChrome(void* nativeHandle, bool isDarkTheme);
void updateWindowChromeTheme(void* nativeHandle, bool isDarkTheme);
void updateWindowChromeLayout(float titleBarLogicalH, float rightControlsStartX, bool allowCaptionDrag);
bool isCustomWindowMaximized(void* nativeHandle);
void minimizeCustomWindow(void* nativeHandle);
void toggleMaximizeCustomWindow(void* nativeHandle);
void closeCustomWindow(void* nativeHandle);

// ============================================================================
// FILE: WindowChrome.cpp
// MỤC ĐÍCH: Tùy biến vùng Non-Client của cửa sổ Windows (`WM_NCCALCSIZE`,
//           `WM_NCHITTEST`, DWM) để bỏ thanh tiêu đề trắng mà vẫn giữ bo góc
//           Windows 11, đổ bóng, kéo giãn 4 cạnh/4 góc, kéo di chuyển thanh
//           tiêu đề, nhấp đúp phóng to và Aero Snap.
// ============================================================================

#include "WindowChrome.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>

#include <algorithm>
#include <cmath>

namespace {

WNDPROC gOriginalWndProc = nullptr;
float gTitleBarLogicalH = 64.0f;
float gRightControlsStartX = 900.0f;
bool gAllowCaptionDrag = true;

float getWindowScale(HWND hwnd) {
    const UINT dpi = GetDpiForWindow(hwnd);
    if (dpi == 0) {
        return 1.0f;
    }
    return std::clamp(static_cast<float>(dpi) / 96.0f, 1.0f, 3.0f);
}

void applyWindowCornerPreference(HWND hwnd, bool maximized) {
    // 33 = DWMWA_WINDOW_CORNER_PREFERENCE, 1 = DWMWCP_DONOTROUND, 2 = DWMWCP_ROUND
    constexpr DWORD kDwmwaWindowCornerPreference = 33;
    const DWORD cornerPref = maximized ? 1u : 2u;
    DwmSetWindowAttribute(hwnd, kDwmwaWindowCornerPreference, &cornerPref, sizeof(cornerPref));
}

LRESULT CALLBACK customChromeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_NCCALCSIZE: {
            if (wParam == TRUE) {
                NCCALCSIZE_PARAMS* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
                if (IsZoomed(hwnd)) {
                    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
                    MONITORINFO mi{};
                    mi.cbSize = sizeof(mi);
                    if (mon != nullptr && GetMonitorInfoW(mon, &mi)) {
                        params->rgrc[0] = mi.rcWork;
                    }
                }
                return 0;
            }
            break;
        }

        case WM_NCHITTEST: {
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (!ScreenToClient(hwnd, &pt)) {
                break;
            }
            RECT rc{};
            if (!GetClientRect(hwnd, &rc)) {
                break;
            }

            const float scale = getWindowScale(hwnd);
            const int border = std::max(5, static_cast<int>(std::round(6.0f * scale)));

            if (!IsZoomed(hwnd)) {
                const bool onLeft   = (pt.x >= 0 && pt.x < border);
                const bool onRight  = (pt.x >= rc.right - border && pt.x <= rc.right);
                const bool onTop    = (pt.y >= 0 && pt.y < border);
                const bool onBottom = (pt.y >= rc.bottom - border && pt.y <= rc.bottom);

                if (onTop && onLeft)     return HTTOPLEFT;
                if (onTop && onRight)    return HTTOPRIGHT;
                if (onBottom && onLeft)  return HTBOTTOMLEFT;
                if (onBottom && onRight) return HTBOTTOMRIGHT;
                if (onLeft)              return HTLEFT;
                if (onRight)             return HTRIGHT;
                if (onTop)               return HTTOP;
                if (onBottom)            return HTBOTTOM;
            }

            const int titleBarPx = static_cast<int>(std::round(gTitleBarLogicalH * scale));
            const float logicalX = static_cast<float>(pt.x) / scale;
            if (gAllowCaptionDrag && pt.y >= 0 && pt.y < titleBarPx && logicalX < gRightControlsStartX) {
                return HTCAPTION;
            }
            return HTCLIENT;
        }

        case WM_NCACTIVATE: {
            if (IsIconic(hwnd)) {
                break;
            }
            // Tránh Windows tự vẽ lại khung tiêu đề trắng kiểu cũ khi cửa sổ đổi focus
            return DefWindowProcW(hwnd, msg, wParam, static_cast<LPARAM>(-1));
        }

        case WM_ERASEBKGND: {
            return 1;
        }

        case WM_SIZE: {
            if (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED) {
                applyWindowCornerPreference(hwnd, wParam == SIZE_MAXIMIZED);
            }
            break;
        }

        default:
            break;
    }

    if (gOriginalWndProc != nullptr) {
        return CallWindowProcW(gOriginalWndProc, hwnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

void installCustomWindowChrome(void* nativeHandle, bool isDarkTheme) {
    if (nativeHandle == nullptr) {
        return;
    }
    HWND hwnd = static_cast<HWND>(nativeHandle);

    if (gOriginalWndProc == nullptr) {
        WNDPROC prevProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(customChromeWndProc)));
        if (prevProc != customChromeWndProc) {
            gOriginalWndProc = prevProc;
        }
    }

    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style &= ~WS_CAPTION;
    style |= (WS_POPUP | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);

    // Mở rộng viền DWM 1px phía dưới để giữ bóng đổ tự nhiên & bo góc Windows 11 mà không tạo viền sáng ở cạnh trên
    const MARGINS margins = {0, 0, 0, 1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);

    applyWindowCornerPreference(hwnd, IsZoomed(hwnd) != FALSE);

    updateWindowChromeTheme(nativeHandle, isDarkTheme);

    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void updateWindowChromeTheme(void* nativeHandle, bool isDarkTheme) {
    if (nativeHandle == nullptr) {
        return;
    }
    HWND hwnd = static_cast<HWND>(nativeHandle);
    // 20 = DWMWA_USE_IMMERSIVE_DARK_MODE
    constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
    const BOOL dark = isDarkTheme ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &dark, sizeof(dark));
}

void updateWindowChromeLayout(float titleBarLogicalH, float rightControlsStartX, bool allowCaptionDrag) {
    gTitleBarLogicalH = titleBarLogicalH;
    gRightControlsStartX = rightControlsStartX;
    gAllowCaptionDrag = allowCaptionDrag;
}

bool isCustomWindowMaximized(void* nativeHandle) {
    if (nativeHandle == nullptr) {
        return false;
    }
    return IsZoomed(static_cast<HWND>(nativeHandle)) != FALSE;
}

void minimizeCustomWindow(void* nativeHandle) {
    if (nativeHandle == nullptr) {
        return;
    }
    ShowWindow(static_cast<HWND>(nativeHandle), SW_MINIMIZE);
}

void toggleMaximizeCustomWindow(void* nativeHandle) {
    if (nativeHandle == nullptr) {
        return;
    }
    HWND hwnd = static_cast<HWND>(nativeHandle);
    ShowWindow(hwnd, IsZoomed(hwnd) ? SW_RESTORE : SW_MAXIMIZE);
}

void closeCustomWindow(void* nativeHandle) {
    if (nativeHandle == nullptr) {
        return;
    }
    PostMessageW(static_cast<HWND>(nativeHandle), WM_CLOSE, 0, 0);
}

#else

void installCustomWindowChrome(void* nativeHandle, bool isDarkTheme) {
    (void)nativeHandle;
    (void)isDarkTheme;
}

void updateWindowChromeTheme(void* nativeHandle, bool isDarkTheme) {
    (void)nativeHandle;
    (void)isDarkTheme;
}

void updateWindowChromeLayout(float titleBarLogicalH, float rightControlsStartX, bool allowCaptionDrag) {
    (void)titleBarLogicalH;
    (void)rightControlsStartX;
    (void)allowCaptionDrag;
}

bool isCustomWindowMaximized(void* nativeHandle) {
    (void)nativeHandle;
    return false;
}

void minimizeCustomWindow(void* nativeHandle) {
    (void)nativeHandle;
}

void toggleMaximizeCustomWindow(void* nativeHandle) {
    (void)nativeHandle;
}

void closeCustomWindow(void* nativeHandle) {
    (void)nativeHandle;
}

#endif

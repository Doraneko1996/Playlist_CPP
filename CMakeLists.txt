cmake_minimum_required(VERSION 3.20)
project(PlaylistApp LANGUAGES CXX)

# Bắt buộc C++17 (dùng std::filesystem) và xuất compile_commands.json cho clangd phân tích mã nguồn
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Tự động tải và biên dịch tĩnh thư viện Raylib 5.5 (bỏ qua examples/games để build nhanh)
include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
# Tạm tắt CMAKE_WARN_DEPRECATED qua cache quanh FetchContent_MakeAvailable vì CMakeLists của Raylib 5.5
# vẫn khai báo cmake_minimum_required 3.5; xong bước nạp thì khôi phục nguyên trạng
set(_had_cmake_warn_deprecated FALSE)
if (DEFINED CACHE{CMAKE_WARN_DEPRECATED})
    set(_had_cmake_warn_deprecated TRUE)
    set(_saved_cmake_warn_deprecated "$CACHE{CMAKE_WARN_DEPRECATED}")
endif()
set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)
if (_had_cmake_warn_deprecated)
    set(CMAKE_WARN_DEPRECATED "${_saved_cmake_warn_deprecated}" CACHE BOOL "" FORCE)
else()
    unset(CMAKE_WARN_DEPRECATED CACHE)
endif()
unset(_had_cmake_warn_deprecated)
unset(_saved_cmake_warn_deprecated)

# Bật hỗ trợ giải mã ảnh JPEG trong Raylib (mặc định tắt) để hiển thị ảnh bìa album nhúng (ID3 APIC)
target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_JPG=1)

# Ứng dụng phát nhạc chính (Raylib GUI + Playlist + Metadata + Win32 File Dialog)
add_executable(PlaylistApp
    src/main.cpp
    src/Playlist.cpp
    src/Playlist.h
    src/SongNode.h
    src/FileDialog.cpp
    src/FileDialog.h
    src/AudioMetadata.cpp
    src/AudioMetadata.h
    src/WindowChrome.cpp
    src/WindowChrome.h
)

target_include_directories(PlaylistApp PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(PlaylistApp PRIVATE raylib)

# Liên kết thêm các thư viện hệ thống Win32 cho âm thanh, hộp thoại (COM) và DWM custom title bar
if (WIN32)
    target_link_libraries(PlaylistApp PRIVATE winmm comdlg32 ole32 shell32 uuid dwmapi)
endif()

if (MSVC)
    # Ép MSVC biên dịch source dưới mã hóa UTF-8 để hiển thị đúng chuỗi tiếng Việt trong UI
    target_compile_options(PlaylistApp PRIVATE /utf-8 /W3)
else()
    target_compile_options(PlaylistApp PRIVATE -Wall -Wextra)
endif()

# Tự đồng bộ lại thư mục assets (font tiếng Việt và nhạc mẫu) cạnh file .exe sau mỗi lần build
add_custom_command(TARGET PlaylistApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:PlaylistApp>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:PlaylistApp>/assets"
    COMMENT "Đang đồng bộ thư mục assets sang thư mục chạy ứng dụng..."
)

# Bộ Unit Test độc lập kiểm thử cấu trúc danh sách vòng Playlist và bộ đọc metadata
add_executable(PlaylistTests
    tests/test_playlist.cpp
    src/Playlist.cpp
    src/Playlist.h
    src/SongNode.h
    src/AudioMetadata.cpp
    src/AudioMetadata.h
)

target_include_directories(PlaylistTests PRIVATE ${CMAKE_SOURCE_DIR}/src)

if (MSVC)
    target_compile_options(PlaylistTests PRIVATE /utf-8 /W3)
else()
    target_compile_options(PlaylistTests PRIVATE -Wall -Wextra)
endif()

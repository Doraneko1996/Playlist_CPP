cmake_minimum_required(VERSION 3.20)
project(PlaylistApp LANGUAGES CXX)

# Sử dụng chuẩn C++17 (hỗ trợ std::filesystem, nullptr, enum class...)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==============================================================================
# TỰ ĐỘNG TẢI VÀ BIÊN DỊCH THƯ VIỆN RAYLIB 5.5 BẰNG FetchContent
# Người dùng không cần tự tải hay cài đặt Raylib thủ công.
# ==============================================================================
include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# Bật giải mã ảnh JPEG trong Raylib để hiển thị ảnh bìa album nhúng (ID3 APIC)
target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_JPG=1)

# ==============================================================================
# TARGET 1: ỨNG DỤNG CHÍNH (GUI + PHÁT NHẠC THẬT)
# ==============================================================================
add_executable(PlaylistApp
    src/main.cpp
    src/Playlist.cpp
    src/Playlist.h
    src/SongNode.h
    src/FileDialog.cpp
    src/FileDialog.h
    src/AudioMetadata.cpp
    src/AudioMetadata.h
)

target_include_directories(PlaylistApp PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(PlaylistApp PRIVATE raylib)

if (WIN32)
    target_link_libraries(PlaylistApp PRIVATE winmm comdlg32 ole32 shell32 uuid)
endif()

if (MSVC)
    # RẤT QUAN TRỌNG: Bật /utf-8 để MSVC đọc đúng chuỗi tiếng Việt có dấu trong mã nguồn
    target_compile_options(PlaylistApp PRIVATE /utf-8 /W3)
else()
    target_compile_options(PlaylistApp PRIVATE -Wall -Wextra)
endif()

# Tự động đồng bộ thư mục assets (fonts, music) sang cạnh file .exe sau khi build
add_custom_command(TARGET PlaylistApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:PlaylistApp>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:PlaylistApp>/assets"
    COMMENT "Đang đồng bộ thư mục assets sang thư mục chạy ứng dụng..."
)

# ==============================================================================
# TARGET 2: CHƯƠNG TRÌNH KIỂM THỬ CẤU TRÚC DỮ LIỆU (UNIT TESTS)
# ==============================================================================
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

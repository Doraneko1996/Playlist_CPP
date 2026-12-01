cmake_minimum_required(VERSION 3.20)
project(PlaylistApp LANGUAGES CXX)

option(PLAYLIST_STANDALONE_EXE "Đóng gói thành 1 file .exe độc lập (nhúng font + nhạc mẫu .mp3, static CRT /MT, ẩn console)" OFF)

if (PLAYLIST_STANDALONE_EXE AND MSVC)
    # Ép liên kết tĩnh C++ Runtime (/MT) cho cả GLFW, Raylib và PlaylistApp (không cần cài VC++ Redistributable)
    set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    set(USE_MSVC_RUNTIME_LIBRARY_DLL OFF CACHE BOOL "" FORCE)
endif()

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

# Ứng dụng phát nhạc chính (Raylib GUI + Playlist + Metadata + Win32 File Dialog + Embedded Assets)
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
    src/EmbeddedAssets.cpp
    src/EmbeddedAssets.h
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

if (PLAYLIST_STANDALONE_EXE AND WIN32)
    # Sinh tệp tài nguyên .rc và manifest để nhúng 3 font Roboto + toàn bộ .mp3 trong assets/music vào duy nhất file .exe
    set(_gen_dir "${CMAKE_BINARY_DIR}/generated")
    file(MAKE_DIRECTORY "${_gen_dir}")

    set(_rc_content "// Tự động sinh bởi CMake cho bản đóng gói standalone\n")
    string(APPEND _rc_content "101 RCDATA \"${CMAKE_SOURCE_DIR}/assets/fonts/Roboto-Regular.ttf\"\n")
    string(APPEND _rc_content "102 RCDATA \"${CMAKE_SOURCE_DIR}/assets/fonts/Roboto-Medium.ttf\"\n")
    string(APPEND _rc_content "103 RCDATA \"${CMAKE_SOURCE_DIR}/assets/fonts/Roboto-Bold.ttf\"\n")

    file(GLOB _embedded_mp3s CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets/music/*.mp3")
    list(SORT _embedded_mp3s)

    set(_hdr_entries "")
    set(_mp3_count 0)
    set(_res_id 201)
    foreach(_mp3_path IN LISTS _embedded_mp3s)
        get_filename_component(_mp3_name "${_mp3_path}" NAME)
        string(APPEND _rc_content "${_res_id} RCDATA \"${_mp3_path}\"\n")
        string(APPEND _hdr_entries "    {${_res_id}, \"${_mp3_name}\"},\n")
        math(EXPR _res_id "${_res_id} + 1")
        math(EXPR _mp3_count "${_mp3_count} + 1")
    endforeach()

    if (_mp3_count EQUAL 0)
        set(_hdr_entries "    {0, \"\"}\n")
    endif()

    set(_hdr_content "#pragma once\n// Manifest tự động sinh liệt kê các bài .mp3 đã nhúng trong Win32 RCDATA\n\n")
    string(APPEND _hdr_content "struct EmbeddedMusicEntry {\n")
    string(APPEND _hdr_content "    int resourceId;\n")
    string(APPEND _hdr_content "    const char* fileName;\n")
    string(APPEND _hdr_content "};\n\n")
    string(APPEND _hdr_content "constexpr int kEmbeddedMusicCount = ${_mp3_count};\n")
    string(APPEND _hdr_content "constexpr EmbeddedMusicEntry kEmbeddedMusicEntries[] = {\n${_hdr_entries}};\n")

    file(WRITE "${_gen_dir}/EmbeddedAssets.rc" "${_rc_content}")
    file(WRITE "${_gen_dir}/EmbeddedMusicManifest.h" "${_hdr_content}")

    target_sources(PlaylistApp PRIVATE "${_gen_dir}/EmbeddedAssets.rc")
    target_include_directories(PlaylistApp PRIVATE "${_gen_dir}")
    target_compile_definitions(PlaylistApp PRIVATE PLAYLIST_EMBEDDED_ASSETS=1)

    # Chạy dưới dạng GUI app thuần Windows (không hiện cửa sổ console đen)
    set_target_properties(PlaylistApp PROPERTIES WIN32_EXECUTABLE TRUE)
    if (MSVC)
        target_link_options(PlaylistApp PRIVATE /ENTRY:mainCRTStartup)
    endif()
endif()

if (NOT PLAYLIST_STANDALONE_EXE)
    # Tự đồng bộ lại thư mục assets (font tiếng Việt và nhạc mẫu) cạnh file .exe sau mỗi lần build dev
    add_custom_command(TARGET PlaylistApp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:PlaylistApp>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:PlaylistApp>/assets"
        COMMENT "Đang đồng bộ thư mục assets sang thư mục chạy ứng dụng..."
    )
endif()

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

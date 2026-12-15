cmake_minimum_required(VERSION 3.16)
project(WakeUpAlarmChallenge C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# 內嵌 Raylib（external/raylib）
# 使用預編譯靜態庫 libraylib.a（MinGW win64），隊友不需網路即可建置。
# ---------------------------------------------------------------------------
set(RAYLIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/raylib)

# 收集 src/ 下所有 .c 原始檔
file(GLOB_RECURSE GAME_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)

add_executable(${PROJECT_NAME} ${GAME_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${RAYLIB_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_directories(${PROJECT_NAME} PRIVATE
    ${RAYLIB_DIR}/lib
)

# 靜態連結 raylib，並補上 Windows 系統函式庫（OpenGL / GDI / 多媒體計時）
target_link_libraries(${PROJECT_NAME} PRIVATE
    raylib
    opengl32
    gdi32
    winmm
)

# 輸出目錄：把 exe 放在 build/ 頂層，方便執行
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
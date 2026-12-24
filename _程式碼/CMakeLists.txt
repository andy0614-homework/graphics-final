# c++17 + opengl 3.3 + glfw 3.5.1 + dear imgui 1.93.1 + glm 1.0.3 + glad 2.0.8
# Build script of the Lighthouse Line roller coaster game.
# 「燈塔列車」雲霄飛車遊戲的建置腳本。
cmake_minimum_required(VERSION 3.24)
project(lighthouse_line VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Third-party libraries, pinned to release tags.
# 第三方函式庫，固定在發布標籤。
include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.5.1 GIT_SHALLOW ON)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.3 GIT_SHALLOW ON)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.93.1 GIT_SHALLOW ON)
FetchContent_Declare(json GIT_REPOSITORY https://github.com/nlohmann/json.git GIT_TAG v3.12.0 GIT_SHALLOW ON)
FetchContent_MakeAvailable(glfw glm imgui json)
# Only the header is used, so its own build script is skipped.
# 只用標頭檔，略過它自己的建置腳本。
FetchContent_Declare(miniaudio GIT_REPOSITORY https://github.com/mackron/miniaudio.git GIT_TAG 0.11.26 GIT_SHALLOW ON SOURCE_SUBDIR none)
FetchContent_MakeAvailable(miniaudio)
add_library(miniaudio_lib STATIC src/ui/miniaudio_impl.cpp)
target_include_directories(miniaudio_lib PUBLIC ${miniaudio_SOURCE_DIR})
if(MSVC)
	target_compile_options(miniaudio_lib PRIVATE /utf-8 /W0)
endif()
find_package(OpenGL REQUIRED)

# Core: game logic and data only, no window or OpenGL.
# core：只有遊戲邏輯與資料，不含視窗與 OpenGL。
add_library(core STATIC
	src/core/log.cpp
	src/core/spline.cpp
	src/core/track.cpp
	src/core/game.cpp
	src/core/quality.cpp
	src/core/story.cpp
	src/core/combat.cpp
	src/core/jumps.cpp
	src/core/fork.cpp
	src/core/sync.cpp
)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC glm::glm nlohmann_json::nlohmann_json)

# LAN multiplayer, on top of the public core interface.
# 區網多人連線，只用 core 的公開接口。
add_library(net STATIC src/net/lan.cpp)
target_link_libraries(net PUBLIC core)
if(WIN32)
	target_link_libraries(net PUBLIC ws2_32)
endif()

add_library(glad STATIC third_party/glad/src/gl.c)
target_include_directories(glad PUBLIC third_party/glad/include)

add_library(imgui_lib STATIC
	${imgui_SOURCE_DIR}/imgui.cpp
	${imgui_SOURCE_DIR}/imgui_draw.cpp
	${imgui_SOURCE_DIR}/imgui_tables.cpp
	${imgui_SOURCE_DIR}/imgui_widgets.cpp
	${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
	${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui_lib PUBLIC glfw)

# WIN32 keeps the console window hidden.
# WIN32 讓程式不跳出黑色主控台視窗。
add_executable(lighthouse_line WIN32
	src/main.cpp
	src/app_icon.rc
	src/render/shader.cpp
	src/render/mesh.cpp
	src/render/scene.cpp
	src/render/renderer.cpp
	src/render/detail.cpp
	src/render/creatures.cpp
	src/render/effects.cpp
	src/render/gpu_timer.cpp
	src/ui/i18n.cpp
	src/ui/camera.cpp
	src/ui/hud.cpp
	src/ui/dialog.cpp
	src/ui/theme.cpp
	src/ui/style_menu.cpp
	src/ui/overlay.cpp
	src/ui/combat_view.cpp
	src/ui/shooter.cpp
	src/ui/audio.cpp
	src/ui/track_editor.cpp
	src/ui/file_dialog.cpp
)
target_link_libraries(lighthouse_line PRIVATE net core glad imgui_lib miniaudio_lib glfw OpenGL::GL)
if(WIN32)
	target_link_libraries(lighthouse_line PRIVATE winmm imm32 comdlg32)
endif()

if(MSVC)
	target_compile_options(core PUBLIC /utf-8)
	target_compile_options(imgui_lib PUBLIC /utf-8)
	target_compile_options(lighthouse_line PRIVATE /W4)
	target_link_options(lighthouse_line PRIVATE /ENTRY:mainCRTStartup)
	set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT lighthouse_line)
endif()

# Copy assets next to the executable on every build, so story edits take effect.
# 每次建置都把素材複製到執行檔旁，改劇情即可生效。
add_custom_target(copy_assets ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:lighthouse_line>/assets
)
add_dependencies(copy_assets lighthouse_line)

# Tests of the core library.
# core 函式庫的測試。
enable_testing()
add_executable(core_test tests/core_test.cpp)
target_link_libraries(core_test PRIVATE core net)
target_compile_definitions(core_test PRIVATE
	STORY_FILE="${CMAKE_SOURCE_DIR}/assets/story/story.json")
add_test(NAME core_test COMMAND core_test)

# The Last Lighthouse Line / 最後一班燈塔列車

[English](#english) | [繁體中文](#繁體中文)

## English

A cel-shaded roller coaster over a dusk sea. C++17, OpenGL 3.3, GLFW, Dear ImGui.

### Build

Requires Visual Studio 2022 and CMake 3.24 or newer. The first configure downloads the
libraries, so it needs a network connection.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
build\Release\lighthouse_line.exe
```

### Controls

| Input | Action |
| --- | --- |
| Space | Run or pause |
| 1, 2, 3, 4 | Ride, chase, free and top view |
| Drag, wheel | Rotate and zoom the free view |
| Tab | Advanced panel |
| L | Switch language |
| V | Next style (default pencil): pencil, cartoon, realistic (with shadows), ASCII; or use the arc menu on the style button |
| M | Switch mode: story / shooting (hold left click to throw orbs; right drag to orbit) |
| E, Enter, click | Continue the dialogue or light a lamp |

### Story

Light the five sea lamps along the track to wake the sleeping lighthouse.

### Layout

| Folder | Content |
| --- | --- |
| `src/core` | Curves, arc-length, game state; no window or OpenGL |
| `src/render` | Shaders, meshes, render passes |
| `src/ui` | Interface, cameras, strings |
| `assets` | Shaders, icon font (Lucide, ISC licence), app icon |

## 繁體中文

暮光海面上的卡通風雲霄飛車。C++17、OpenGL 3.3、GLFW、Dear ImGui。

### 建置

需要 Visual Studio 2022 與 CMake 3.24 以上。第一次設定會下載函式庫，需要網路。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
build\Release\lighthouse_line.exe
```

### 操作

| 輸入 | 動作 |
| --- | --- |
| 空白鍵 | 出發或暫停 |
| 1、2、3、4 | 車頭、跟車、自由、俯視視角 |
| 拖曳、滾輪 | 旋轉與縮放自由視角 |
| Tab | 進階面板 |
| L | 切換語言 |
| V | 切換風格（預設鉛筆）：鉛筆、卡通、寫實（含陰影）、ASCII；也可按風格按鈕開圓弧選單 |
| M | 切換模式：劇情／射擊（按住左鍵丟光彈；右鍵拖曳旋轉） |
| E、Enter、點擊 | 繼續對話或點燈 |

### 劇情

沿軌道點亮五盞海燈，喚醒沉睡的燈塔。

### 結構

| 資料夾 | 內容 |
| --- | --- |
| `src/core` | 曲線、弧長、遊戲狀態；不含視窗與 OpenGL |
| `src/render` | shader、網格、繪圖 pass |
| `src/ui` | 介面、攝影機、字串 |
| `assets` | shader、圖示字型（Lucide，ISC 授權）、應用程式圖示 |

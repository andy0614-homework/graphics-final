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
| P | Run or pause |
| Space | Jump a broken rail (shooting) or continue the story |
| 1, 2, 3, 4 | Ride, chase, free and top view |
| Drag, wheel | Rotate and zoom the free view |
| Tab | Advanced panel |
| L | Switch language |
| V | Next style (default pencil): pencil, cartoon, realistic (with shadows), ASCII; or use the arc menu on the style button |
| M | Switch mode: story / shooting. Shooting: mouse aims, left fires, right scopes (sniper), 1-4 or wheel change weapon, Esc shows the cursor |
| C (shooting) | Duck under a low beam |
| Q / wheel (shooting) | Previous weapon / cycle; an empty gun swaps to the pistol |
| Multiplayer button (shooting) | Up to 4 players on one network: one hosts, friends type the shown IP (TCP 27015); each drives an own car a quarter loop apart, with an own forks and rails |
| Space (shooting) | Jump a broken or blown-up rail; good jumps and kills build a combo |
| A / D, ← / → (shooting) | Pick a branch at a fork: yellow bolt = fuse box (health), green rounds = ammunition. Sniper and rifle spares are limited; pistol and shovel never run out |
| E (shooting) | Tap ten times at the fuse box to get health back and repair a circuit; every level ends only when all circuits work |
| V (shooting) | Next style, also the button at the top (press Esc for the cursor) |
| R / N | Reload / mute. The input method is turned off for the game window |
| Advanced panel, control points shown | Click and drag a point (Shift: height); add, remove, save, load. Story mode only |
| E, Enter, click | Continue the dialogue or light a lamp |

When a key is needed in shooting mode, only the key icon and a countdown ring appear; alone, the world slows down until you have answered.

### Story

Light the five sea lamps along the track to wake the sleeping lighthouse.

### Shooting mode

The game starts in shooting mode. Each level ends with the Gull King, who circles the train and calls helpers. Every flier is a bird: gull, swift, owl, eagle and crow (crows swerve). Crabs and octopuses crawl out of the sea and bite the six visitors on the lighthouse beach; losing all of them ends the game. The only sounds are gunshots, reloading and hits.

Random tracks always contain a vertical loop, a broken section the train jumps over, a climbing spiral and a double hill. In a saved track file, `gap` after a point removes the rails of the segment that follows it.

Five levels. Each one is a fast rush, then a slow pass by the lighthouse while a wave attacks
the lighthouse and the train. Newer fliers appear at higher levels. The view is first person and
only the mouse turns it, and the train slows while careful aiming is needed, to limit motion
sickness. Every run builds a new random loop (`--seed N` repeats one, `--seed 0` is the original).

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
| P | 出發或暫停 |
| 空白鍵 | 跳過斷軌（射擊）或繼續劇情 |
| 1、2、3、4 | 車頭、跟車、自由、俯視視角 |
| 拖曳、滾輪 | 旋轉與縮放自由視角 |
| Tab | 進階面板 |
| L | 切換語言 |
| V | 切換風格（預設鉛筆）：鉛筆、卡通、寫實（含陰影）、ASCII；也可按風格按鈕開圓弧選單 |
| M | 切換模式：劇情／射擊。射擊：滑鼠瞄準、左鍵射擊、右鍵開鏡（狙擊）、1-4 或滾輪換武器、Esc 顯示游標 |
| C（射擊） | 低頭閃過橫樑 |
| Q / 滾輪（射擊） | 換回上一把 / 輪流切換；打光自動換手槍 |
| 多人按鈕（射擊） | 同一區網最多 4 人：一人開房，朋友輸入顯示的 IP（TCP 27015）；每人一台車、相隔四分之一圈，各自遇到岔路與斷軌 |
| 空白鍵（射擊） | 跳過斷軌或被炸斷的軌道；成功跳躍與擊落累積連擊 |
| A / D、← / →（射擊） | 岔路選邊：黃色閃電＝電箱（回血），綠色子彈＝彈藥箱。狙擊與步槍備彈有限，手槍與鐵鏟無限 |
| E（射擊） | 經過電箱時連打十下：回血並修好電路；電路全部修好才能過關 |
| V（射擊） | 切換畫風，畫面上方也有按鈕（按 Esc 出現游標） |
| R / N | 換彈／靜音。遊戲視窗停用輸入法，中文狀態不卡鍵 |
| 進階面板並顯示控制點 | 點選、拖曳控制點（Shift 調高度）；新增、刪除、存檔、讀檔。限劇情模式 |
| E、Enter、點擊 | 繼續對話或點燈 |

射擊模式要按鍵時，畫面只顯示按鍵圖示與倒數環；單人遊玩時，按下之前世界會放慢。

### 劇情

沿軌道點亮五盞海燈，喚醒沉睡的燈塔。

### 射擊模式

遊戲一開始就是射擊模式。每關最後出現海鷗王，繞著列車盤旋並叫幫手。飛行敵人都是鳥：海鷗、雨燕、貓頭鷹、老鷹、烏鴉（烏鴉蛇行）。螃蟹與章魚從海裡爬上岸，咬燈塔沙灘上的六位遊客；全部倒下就失敗。音效只有槍聲、換彈與打擊聲。

隨機軌道一定包含垂直迴圈、一段飛越的斷軌、爬升螺旋與連續兩個小丘。軌道存檔中，點後面加上 `gap` 代表其後的線段沒有鐵軌。

共 5 關。每關先高速衝刺，再慢速經過燈塔，此時一波敵人攻擊燈塔與列車；關卡越高出現越多怪飛行物。
視角為第一人稱、只由滑鼠轉動，需要瞄準時列車放慢，減少暈眩。每次執行都是新的隨機環線
（`--seed N` 重現同一條，`--seed 0` 為原始軌道）。

### 結構

| 資料夾 | 內容 |
| --- | --- |
| `src/core` | 曲線、弧長、遊戲狀態；不含視窗與 OpenGL |
| `src/render` | shader、網格、繪圖 pass |
| `src/ui` | 介面、攝影機、字串 |
| `assets` | shader、圖示字型（Lucide，ISC 授權）、應用程式圖示 |

// c++17 + win32 common dialogs
// Ask the player for a track file.
// 讓玩家選擇軌道檔案。
#pragma once

#include <string>

namespace ui {

// System open or save window; returns a UTF-8 path, empty when cancelled.
// 系統開檔或存檔視窗；回傳 UTF-8 路徑，取消時為空字串。
std::string askTrackFile(bool isSave);

}  // namespace ui

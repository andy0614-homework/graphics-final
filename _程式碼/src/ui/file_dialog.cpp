// c++17 + win32 common dialogs
// The Windows file window; other systems fall back to a fixed name.
// Windows 檔案視窗；其他系統改用固定檔名。
#include "ui/file_dialog.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <commdlg.h>
#include <filesystem>
#endif

namespace ui {

std::string askTrackFile(bool isSave) {
#ifdef _WIN32
	wchar_t path[1024] = L"track.txt";
	if (!isSave) {
		path[0] = L'\0';
	}
	OPENFILENAMEW dialog = {};
	dialog.lStructSize = sizeof(dialog);
	dialog.hwndOwner = GetActiveWindow();
	dialog.lpstrFilter = L"Track (*.txt)\0*.txt\0All files (*.*)\0*.*\0";
	dialog.lpstrFile = path;
	dialog.nMaxFile = 1024;
	dialog.lpstrDefExt = L"txt";
	// Without this flag the dialog would change the working folder.
	// 沒有這個旗標，對話框會改掉工作目錄。
	dialog.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
	BOOL isChosen = FALSE;
	if (isSave) {
		dialog.Flags |= OFN_OVERWRITEPROMPT;
		isChosen = GetSaveFileNameW(&dialog);
	} else {
		dialog.Flags |= OFN_FILEMUSTEXIST;
		isChosen = GetOpenFileNameW(&dialog);
	}
	if (isChosen == FALSE) {
		return "";
	}
	return std::filesystem::path(path).u8string();
#else
	(void)isSave;
	return "track.txt";
#endif
}

}  // namespace ui

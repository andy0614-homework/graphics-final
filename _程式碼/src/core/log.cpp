// c++17
// Logging implementation.
// log 實作。
#include "core/log.h"

#include <cstdio>
#include <ctime>
#include <cstring>

namespace core {
namespace {

// Return the level name shown in the log.
// 回傳 log 顯示的等級名稱。
const char* levelName(LogLevel level) {
	if (level == LogLevel::Debug) {
		return "Debug";
	}
	if (level == LogLevel::Info) {
		return "Info";
	}
	if (level == LogLevel::Warn) {
		return "Warn";
	}
	return "Error";
}

// Strip the folders from a source path.
// 去掉原始碼路徑的資料夾部分。
const char* baseName(const char* path) {
	const char* name = path;
	for (const char* cursor = path; *cursor != '\0'; ++cursor) {
		if (*cursor == '/' || *cursor == '\\') {
			name = cursor + 1;
		}
	}
	return name;
}

}  // namespace

void writeLog(LogLevel level, const char* file, int line, const std::string& message) {
	char timeText[32] = "";
	const std::time_t now = std::time(nullptr);
	std::strftime(timeText, sizeof(timeText), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
	std::fprintf(stderr, "[%s](%s) %s:%d %s\n", levelName(level), timeText, baseName(file), line,
	             message.c_str());
}

}  // namespace core

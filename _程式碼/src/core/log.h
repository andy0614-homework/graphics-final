// c++17
// The only logging entry point of the project.
// 全專案唯一的 log 入口。
#pragma once

#include <string>

namespace core {

enum class LogLevel { Debug, Info, Warn, Error };

// Write one log line with the caller's file and line.
// 寫出一行 log，附上呼叫端的檔名與行號。
void writeLog(LogLevel level, const char* file, int line, const std::string& message);

}  // namespace core

#define LOG_INFO(message) core::writeLog(core::LogLevel::Info, __FILE__, __LINE__, message)
#define LOG_WARN(message) core::writeLog(core::LogLevel::Warn, __FILE__, __LINE__, message)
#define LOG_ERROR(message) core::writeLog(core::LogLevel::Error, __FILE__, __LINE__, message)

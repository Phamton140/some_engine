// SOME.UCI/logger.cpp
#include "logger.h"
#include <iostream>
#include <iomanip>
#include <ctime>

namespace SOME {

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

void Logger::setFile(const std::string& path) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_file.open(path, std::ios::app);
    m_enabled = m_file.is_open();
}

void Logger::log(LogLevel level, const std::string& msg) {
    if (!m_enabled || level < m_level) return;

    std::lock_guard<std::mutex> lock(m_mutex);
    const char* lvlStr[] = {"DEBUG", "INFO", "WARN", "ERROR"};

    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    struct tm tm_info;
#ifdef _WIN32
    localtime_s(&tm_info, &t);
#else
    localtime_r(&t, &tm_info);
#endif
    char timeBuf[20];
    std::strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", &tm_info);

    std::string line = "[" + std::string(timeBuf) + "] [" + lvlStr[(int)level] + "] " + msg + "\n";

    if (m_file.is_open()) m_file << line << std::flush;
}

void Logger::strategic(const std::string& /*msg*/) {
    // Silenciado para estabilidad UCI
}

} // namespace SOME

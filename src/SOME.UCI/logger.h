#pragma once
// ============================================================
//  SOME.UCI/logger.h
//  Logger estratégico y de debug
// ============================================================

#include <string>
#include <fstream>
#include <mutex>
#include <chrono>

namespace SOME {

enum class LogLevel { DEBUG, INFO, WARNING, ERROR };

class Logger {
public:
    static Logger& instance();

    void setEnabled(bool enabled)            { m_enabled = enabled; }
    void setLevel(LogLevel level)            { m_level = level; }
    void setFile(const std::string& path);
    void setStrategicLog(bool enabled)       { m_strategicLog = enabled; }
    bool strategicLogEnabled() const         { return m_strategicLog; }

    void log(LogLevel level, const std::string& msg);
    void debug(const std::string& msg)   { log(LogLevel::DEBUG, msg); }
    void info(const std::string& msg)    { log(LogLevel::INFO,  msg); }
    void warning(const std::string& msg) { log(LogLevel::WARNING, msg); }
    void error(const std::string& msg)   { log(LogLevel::ERROR, msg); }

    // Log estratégico (desglose Ordo Magnus) — solo se emite si está activado
    void strategic(const std::string& msg);

private:
    Logger() = default;

    bool        m_enabled{false};
    bool        m_strategicLog{false};
    LogLevel    m_level{LogLevel::INFO};
    std::ofstream m_file;
    std::mutex  m_mutex;
};

// Macros de conveniencia
#define SOME_LOG_DEBUG(msg)   SOME::Logger::instance().debug(msg)
#define SOME_LOG_INFO(msg)    SOME::Logger::instance().info(msg)
#define SOME_LOG_STRATEGY(msg) SOME::Logger::instance().strategic(msg)

} // namespace SOME

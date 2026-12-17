#pragma once

#include <string>
#include <vector>
#include <format>
#include <unordered_set>

enum class LogLevel { Info, Warn, Error, Fatal };

struct LogEntry {
    LogLevel level;
    std::string category;
    std::string message;
};

class Log {
public:
    template<typename... Args>
    static void info(const std::string& cat, std::format_string<Args...> fmt, Args&&... args) {
        push(LogLevel::Info, cat, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    static void warn(const std::string& cat, std::format_string<Args...> fmt, Args&&... args) {
        push(LogLevel::Warn, cat, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    static void error(const std::string& cat, std::format_string<Args...> fmt, Args&&... args) {
        push(LogLevel::Error, cat, std::format(fmt, std::forward<Args>(args)...));
    }

    template<typename... Args>
    static void warnOnce(const std::string& key, bool condition, const std::string& cat, std::format_string<Args...> fmt, Args&&... args) {
        if (!condition)
            s_active.erase(key); // if erasing a non-existant key, do nothing
        else if (s_active.insert(key).second)
            warn(cat, fmt, std::forward<Args>(args)...);  // warn if there wasn't already a log
    }

    static const std::vector<LogEntry>& entries();
    static void clear();

private:
    static constexpr size_t CAPACITY = 500;
    static std::vector<LogEntry> s_entries;
    static std::unordered_set<std::string> s_active;

    static void push(LogLevel level, const std::string& cat, std::string msg);
    static const char* levelToString(LogLevel level);
};
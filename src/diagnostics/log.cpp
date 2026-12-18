#include "log.h"

#include <iostream>

std::vector<LogEntry> Log::s_entries;
std::unordered_set<std::string> Log::s_active;

void Log::push(LogLevel level, const std::string& cat, std::string msg) {
    s_entries.push_back({ level, cat, msg });

    // if exceed cap, remove from oldest log
    if (s_entries.size() > CAPACITY) {
        s_entries.erase(s_entries.begin());
    }

    const char* prefix = levelToString(level);
    std::cerr << prefix << " [" << cat << "] " << msg << '\n';
}

const char* Log::levelToString(LogLevel level) {
    switch (level) {
    case LogLevel::Info:  return "[INFO]";
    case LogLevel::Warn:  return "[WARN]";
    case LogLevel::Error: return "[ERROR]";
    case LogLevel::Fatal: return "[FATAL]";
    }
    return "[UNKNOWN]";
}

const std::vector<LogEntry>& Log::entries() {
    return s_entries;
}

void Log::clear() {
    s_entries.clear();
}
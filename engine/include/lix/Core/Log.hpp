#pragma once

#include <mutex>
#include <string>
#include <vector>
#include <cstdarg>
#include <cstdio>
#include <ctime>

namespace lix {

enum class LogLevel { Trace, Info, Warn, Error };

class Log {
public:
    struct Entry {
        LogLevel level;
        std::string text;
        std::string time;
    };

    static void setLevel(LogLevel level) { minLevel() = level; }

    static void log(LogLevel level, const char* fmt, ...) {
        if (level < minLevel()) return;
        char buf[2048];
        va_list args;
        va_start(args, fmt);
        std::vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);

        char timeBuf[16];
        std::time_t t = std::time(nullptr);
        std::tm tm{};
#if defined(_WIN32)
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        std::strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", &tm);

        std::lock_guard<std::mutex> lock(mutex());
        Entry e{level, buf, timeBuf};
        auto& ring = recentEntries();
        ring.push_back(e);
        if (ring.size() > 512) ring.erase(ring.begin());

        FILE* out = (level >= LogLevel::Warn) ? stderr : stdout;
        const char* color = level == LogLevel::Error ? "\033[31m"
                          : level == LogLevel::Warn  ? "\033[33m"
                          : level == LogLevel::Info  ? "\033[36m"
                                                     : "\033[90m";
        std::fprintf(out, "%s[%s] [%s]%s %s\n", color, timeBuf, levelName(level), "\033[0m", buf);
        std::fflush(out);
    }

    static const std::vector<Entry>& entries() {
        std::lock_guard<std::mutex> lock(mutex());
        return recentEntries();
    }

private:
    static const char* levelName(LogLevel l) {
        switch (l) {
            case LogLevel::Trace: return "TRACE";
            case LogLevel::Info:  return "INFO ";
            case LogLevel::Warn:  return "WARN ";
            case LogLevel::Error: return "ERROR";
        }
        return "LOG  ";
    }

    static LogLevel& minLevel() { static LogLevel s = LogLevel::Trace; return s; }
    static std::mutex& mutex() { static std::mutex m; return m; }
    static std::vector<Entry>& recentEntries() { static std::vector<Entry> e; return e; }
};

} // namespace lix

#define LIX_TRACE(...) ::lix::Log::log(::lix::LogLevel::Trace, __VA_ARGS__)
#define LIX_INFO(...)  ::lix::Log::log(::lix::LogLevel::Info,  __VA_ARGS__)
#define LIX_WARN(...)  ::lix::Log::log(::lix::LogLevel::Warn,  __VA_ARGS__)
#define LIX_ERROR(...) ::lix::Log::log(::lix::LogLevel::Error, __VA_ARGS__)

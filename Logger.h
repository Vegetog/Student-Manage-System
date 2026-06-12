// Logger.h —— 线程安全的带时间戳日志（单例）
#pragma once

#include <fstream>
#include <mutex>
#include <sstream>
#include <string>

namespace sms {

class Logger {
public:
    // 获取全局单例
    static Logger& instance();

    // 打开/切换日志文件（追加模式）
    void open(const std::string& filename);

    // 写入一行日志，自动加时间戳前缀
    void log(const std::string& msg);

    // 变参便捷写法：log("count=", n, " avg=", a)
    template <typename... Args>
    void logf(Args&&... args) {
        std::ostringstream oss;
        (oss << ... << std::forward<Args>(args));
        log(oss.str());
    }

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    Logger() = default;
    ~Logger();

    std::ofstream out_;
    std::mutex mutex_;
};

// 便捷宏式入口
inline Logger& logger() { return Logger::instance(); }

}  // namespace sms

// Logger.cpp
#include "Logger.h"

#include <chrono>
#include <ctime>
#include <iomanip>

namespace sms {

Logger& Logger::instance() {
    static Logger inst;  // C++11 起保证线程安全的局部静态初始化
    return inst;
}

Logger::~Logger() {
    if (out_.is_open()) out_.close();
}

void Logger::open(const std::string& filename) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (out_.is_open()) out_.close();
    out_.open(filename, std::ios::app);
}

void Logger::log(const std::string& msg) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!out_.is_open()) return;

    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmv{};
    localtime_r(&t, &tmv);

    out_ << '[' << std::put_time(&tmv, "%Y-%m-%d %H:%M:%S") << "] " << msg << '\n';
    out_.flush();
}

}  // namespace sms

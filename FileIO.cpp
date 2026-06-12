// FileIO.cpp
#include "FileIO.h"
#include "Logger.h"

#include <cstdint>
#include <fstream>
#include <stdexcept>

namespace sms::fileio {

namespace {

template <typename T>
void write_pod(std::ostream& os, const T& v) {
    os.write(reinterpret_cast<const char*>(&v), sizeof(T));
}

template <typename T>
bool read_pod(std::istream& is, T& v) {
    return static_cast<bool>(is.read(reinterpret_cast<char*>(&v), sizeof(T)));
}

void write_string(std::ostream& os, const std::string& s) {
    std::uint32_t len = static_cast<std::uint32_t>(s.size());
    write_pod(os, len);
    os.write(s.data(), static_cast<std::streamsize>(len));
}

bool read_string(std::istream& is, std::string& s) {
    std::uint32_t len = 0;
    if (!read_pod(is, len)) return false;
    s.resize(len);
    return len == 0 || static_cast<bool>(is.read(s.data(), len));
}

void write_student(std::ostream& os, const Student& s) {
    write_string(os, s.id);
    write_string(os, s.name);
    write_pod(os, s.age);
    write_pod(os, s.score);
    write_pod(os, static_cast<std::int32_t>(s.cls));
}

bool read_student(std::istream& is, Student& s) {
    std::int32_t cls = 0;
    if (!read_string(is, s.id)) return false;
    if (!read_string(is, s.name)) return false;
    if (!read_pod(is, s.age)) return false;
    if (!read_pod(is, s.score)) return false;
    if (!read_pod(is, cls)) return false;
    s.cls = static_cast<ClassId>(cls);
    return true;
}

}  // namespace

std::size_t save(const std::string& filename, const StudentDB& db) {
    std::ofstream os(filename, std::ios::binary | std::ios::trunc);
    if (!os) {
        logger().logf("SAVE 失败：无法打开 ", filename);
        throw std::runtime_error("无法打开文件用于写入: " + filename);
    }
    auto items = db.snapshot();
    write_pod(os, kMagic);
    write_pod(os, static_cast<std::uint32_t>(items.size()));
    for (const auto& s : items) write_student(os, s);
    if (!os) throw std::runtime_error("写入文件出错: " + filename);
    logger().logf("SAVE 成功：", items.size(), " 条 -> ", filename);
    return items.size();
}

std::size_t load(const std::string& filename, StudentDB& db) {
    std::ifstream is(filename, std::ios::binary);
    if (!is) return 0;  // 文件不存在视为正常（首次运行）

    std::uint32_t magic = 0, count = 0;
    if (!read_pod(is, magic) || !read_pod(is, count))
        throw std::runtime_error("文件头读取失败: " + filename);
    if (magic != kMagic)
        throw std::runtime_error("文件格式非法: " + filename);

    std::size_t loaded = 0;
    for (std::uint32_t i = 0; i < count; ++i) {
        Student s;
        if (!read_student(is, s))
            throw std::runtime_error("第 " + std::to_string(i) + " 条记录读取失败");
        try {
            if (db.add(s)) ++loaded;  // add 内部会查重 + 校验
        } catch (const std::exception&) {
            // 跳过非法记录
        }
    }
    logger().logf("LOAD 成功：从 ", filename, " 载入 ", loaded, " 条");
    return loaded;
}

}  // namespace sms::fileio

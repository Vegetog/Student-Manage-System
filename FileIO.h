// FileIO.h —— 二进制持久化（自定义序列化，兼容 std::string）
#pragma once

#include "StudentDB.h"

#include <string>

namespace sms::fileio {

inline constexpr std::uint32_t kMagic = 0x53545544;  // 'STUD'

// 保存数据库到二进制文件，返回写入条数；失败抛 std::runtime_error
std::size_t save(const std::string& filename, const StudentDB& db);

// 从二进制文件加载并合并进 db，返回成功导入条数（跳过重复/非法）。
// 文件不存在返回 0；格式错误抛 std::runtime_error
std::size_t load(const std::string& filename, StudentDB& db);

}  // namespace sms::fileio

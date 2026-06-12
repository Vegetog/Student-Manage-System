// Student.h —— 学生实体与班级枚举
#pragma once

#include <string>
#include <optional>

namespace sms {

// 班级：强类型枚举
enum class ClassId { A, B, C };

std::string to_string(ClassId c);
std::optional<ClassId> class_from_string(const std::string& s);

// 校验上下限
inline constexpr int kAgeMin = 1;
inline constexpr int kAgeMax = 150;
inline constexpr double kScoreMin = 0.0;
inline constexpr double kScoreMax = 100.0;

struct Student {
    std::string id;        // 学号（唯一）
    std::string name;      // 姓名
    int age = 0;           // 年龄
    double score = 0.0;    // 成绩
    ClassId cls = ClassId::A;

    // 数据合法性校验：非法时抛 std::invalid_argument
    void validate() const;
    // 不抛异常的版本
    bool is_valid() const noexcept;
};

}  // namespace sms

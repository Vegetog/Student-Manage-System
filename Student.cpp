// Student.cpp
#include "Student.h"

#include <stdexcept>

namespace sms {

std::string to_string(ClassId c) {
    switch (c) {
        case ClassId::A: return "classA";
        case ClassId::B: return "classB";
        case ClassId::C: return "classC";
    }
    return "unknown";
}

std::optional<ClassId> class_from_string(const std::string& s) {
    if (s == "classA" || s == "A" || s == "a") return ClassId::A;
    if (s == "classB" || s == "B" || s == "b") return ClassId::B;
    if (s == "classC" || s == "C" || s == "c") return ClassId::C;
    return std::nullopt;
}

bool Student::is_valid() const noexcept {
    if (id.empty() || name.empty()) return false;
    if (age < kAgeMin || age > kAgeMax) return false;
    if (score < kScoreMin || score > kScoreMax) return false;
    return true;
}

void Student::validate() const {
    if (id.empty()) throw std::invalid_argument("学号不能为空");
    if (name.empty()) throw std::invalid_argument("姓名不能为空");
    if (age < kAgeMin || age > kAgeMax)
        throw std::invalid_argument("年龄超出范围 [" + std::to_string(kAgeMin) +
                                    ", " + std::to_string(kAgeMax) + "]");
    if (score < kScoreMin || score > kScoreMax)
        throw std::invalid_argument("成绩超出范围 [0, 100]");
}

}  // namespace sms

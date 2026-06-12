// Comparators.h —— 排序策略集合（返回可传给 StudentDB::sort 的 Comparator）
#pragma once

#include "Student.h"

#include <functional>

namespace sms::cmp {

using Comparator = std::function<bool(const Student&, const Student&)>;

inline Comparator by_score(bool ascending = true) {
    return [ascending](const Student& a, const Student& b) {
        return ascending ? a.score < b.score : a.score > b.score;
    };
}

inline Comparator by_age(bool ascending = true) {
    return [ascending](const Student& a, const Student& b) {
        return ascending ? a.age < b.age : a.age > b.age;
    };
}

inline Comparator by_id(bool ascending = true) {
    return [ascending](const Student& a, const Student& b) {
        return ascending ? a.id < b.id : a.id > b.id;
    };
}

inline Comparator by_name(bool ascending = true) {
    return [ascending](const Student& a, const Student& b) {
        return ascending ? a.name < b.name : a.name > b.name;
    };
}

}  // namespace sms::cmp

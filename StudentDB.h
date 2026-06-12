// StudentDB.h —— 学生数据库：增删改查 / 排序 / 统计 / 回调遍历（线程安全）
#pragma once

#include "Student.h"

#include <functional>
#include <mutex>
#include <optional>
#include <vector>

namespace sms {

class StudentDB {
public:
    using Comparator = std::function<bool(const Student&, const Student&)>;
    using Predicate  = std::function<bool(const Student&)>;
    using Visitor    = std::function<void(const Student&)>;

    // ---- 增删改查 ----
    // 添加；返回 false 表示学号重复；数据非法抛 std::invalid_argument
    bool add(const Student& s);
    bool remove(const std::string& id);
    // 修改（学号不可变）；找不到返回 false，新数据非法抛异常
    bool modify(const std::string& id, Student data);
    std::optional<Student> find(const std::string& id) const;

    // ---- 遍历 / 模糊搜索（回调驱动） ----
    void for_each(const Visitor& visit) const;
    void for_each(const Predicate& pred, const Visitor& visit) const;
    std::vector<Student> search_by_name(const std::string& keyword) const;
    std::vector<Student> search_by_id(const std::string& keyword) const;

    // ---- 排序（策略以 Comparator 传入） ----
    void sort(const Comparator& cmp);

    // ---- 统计 ----
    struct Stats {
        std::size_t count = 0;
        double avg = 0.0;
        double max = 0.0;
        double min = 0.0;
    };
    Stats stats() const;

    // ---- 访问 ----
    std::size_t size() const;
    bool empty() const;
    std::vector<Student> snapshot() const;  // 拷贝一份当前数据

private:
    // 调用方需已持锁
    int index_of(const std::string& id) const;

    std::vector<Student> data_;
    mutable std::mutex mutex_;
};

}  // namespace sms

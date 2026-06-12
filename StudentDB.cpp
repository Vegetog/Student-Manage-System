// StudentDB.cpp
#include "StudentDB.h"
#include "Logger.h"

#include <algorithm>
#include <cctype>

namespace sms {

namespace {
// 不区分大小写的子串匹配（模糊搜索）
bool icontains(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return true;
    auto it = std::search(
        hay.begin(), hay.end(), needle.begin(), needle.end(),
        [](char a, char b) {
            return std::tolower(static_cast<unsigned char>(a)) ==
                   std::tolower(static_cast<unsigned char>(b));
        });
    return it != hay.end();
}
}  // namespace

int StudentDB::index_of(const std::string& id) const {
    for (std::size_t i = 0; i < data_.size(); ++i)
        if (data_[i].id == id) return static_cast<int>(i);
    return -1;
}

bool StudentDB::add(const Student& s) {
    s.validate();  // 非法直接抛异常（在加锁前）
    std::lock_guard<std::mutex> lock(mutex_);
    if (index_of(s.id) >= 0) {
        logger().logf("ADD 失败：学号 ", s.id, " 已存在");
        return false;
    }
    data_.push_back(s);
    logger().logf("ADD 成功：学号=", s.id, " 姓名=", s.name);
    return true;
}

bool StudentDB::remove(const std::string& id) {
    std::lock_guard<std::mutex> lock(mutex_);
    int idx = index_of(id);
    if (idx < 0) {
        logger().logf("DELETE 失败：学号 ", id, " 不存在");
        return false;
    }
    data_.erase(data_.begin() + idx);
    logger().logf("DELETE 成功：学号=", id);
    return true;
}

bool StudentDB::modify(const std::string& id, Student data) {
    data.id = id;        // 学号不可变
    data.validate();     // 校验新数据（可能抛异常）
    std::lock_guard<std::mutex> lock(mutex_);
    int idx = index_of(id);
    if (idx < 0) {
        logger().logf("MODIFY 失败：学号 ", id, " 不存在");
        return false;
    }
    data_[idx] = std::move(data);
    logger().logf("MODIFY 成功：学号=", id);
    return true;
}

std::optional<Student> StudentDB::find(const std::string& id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    int idx = index_of(id);
    if (idx < 0) return std::nullopt;
    return data_[idx];
}

void StudentDB::for_each(const Visitor& visit) const {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& s : data_) visit(s);
}

void StudentDB::for_each(const Predicate& pred, const Visitor& visit) const {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& s : data_)
        if (pred(s)) visit(s);
}

std::vector<Student> StudentDB::search_by_name(const std::string& keyword) const {
    std::vector<Student> result;
    for_each([&](const Student& s) { if (icontains(s.name, keyword)) result.push_back(s); });
    logger().logf("QUERY：按姓名模糊搜索 \"", keyword, "\"，命中 ", result.size(), " 条");
    return result;
}

std::vector<Student> StudentDB::search_by_id(const std::string& keyword) const {
    std::vector<Student> result;
    for_each([&](const Student& s) { if (icontains(s.id, keyword)) result.push_back(s); });
    logger().logf("QUERY：按学号模糊搜索 \"", keyword, "\"，命中 ", result.size(), " 条");
    return result;
}

void StudentDB::sort(const Comparator& cmp) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::stable_sort(data_.begin(), data_.end(), cmp);
}

StudentDB::Stats StudentDB::stats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    Stats st;
    if (data_.empty()) return st;
    st.count = data_.size();
    st.max = st.min = data_[0].score;
    double sum = 0.0;
    for (const auto& s : data_) {
        sum += s.score;
        st.max = std::max(st.max, s.score);
        st.min = std::min(st.min, s.score);
    }
    st.avg = sum / static_cast<double>(st.count);
    return st;
}

std::size_t StudentDB::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return data_.size();
}

bool StudentDB::empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return data_.empty();
}

std::vector<Student> StudentDB::snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return data_;
}

}  // namespace sms

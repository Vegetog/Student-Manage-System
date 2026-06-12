// main.cpp —— 学生信息管理系统（C++ 版）命令行入口
#include "Comparators.h"
#include "FileIO.h"
#include "Logger.h"
#include "Student.h"
#include "StudentDB.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr const char* kDataFile = "students.dat";
constexpr const char* kLogFile = "system.log";

using sms::Student;
using sms::StudentDB;

// ---------- 输入辅助 ----------

std::string prompt_line(const std::string& label) {
    std::cout << label;
    std::string line;
    if (!std::getline(std::cin, line)) return std::string();
    return line;
}

// 读取并解析为目标类型；失败返回 nullopt
template <typename T>
std::optional<T> parse_line(const std::string& label) {
    std::string s = prompt_line(label);
    std::istringstream iss(s);
    T value;
    if ((iss >> value) && (iss >> std::ws).eof()) return value;
    return std::nullopt;
}

// ---------- 输出辅助 ----------

void print_header() {
    std::cout << std::left << std::setw(10) << "学号" << std::setw(16) << "姓名"
              << std::setw(6) << "年龄" << std::setw(9) << "成绩" << "班级\n";
    std::cout << "------------------------------------------------------\n";
}

void print_student(const Student& s) {
    std::cout << std::left << std::setw(10) << s.id << std::setw(16) << s.name
              << std::setw(6) << s.age << std::setw(9) << std::fixed
              << std::setprecision(2) << s.score << sms::to_string(s.cls) << '\n';
}

void print_all(const std::vector<Student>& v) {
    if (v.empty()) { std::cout << "(无数据)\n"; return; }
    print_header();
    for (const auto& s : v) print_student(s);
}

// ---------- 菜单动作 ----------

void action_add(StudentDB& db) {
    Student s;
    s.id = prompt_line("学号: ");
    s.name = prompt_line("姓名: ");
    auto age = parse_line<int>("年龄: ");
    auto score = parse_line<double>("成绩: ");
    auto cls = sms::class_from_string(prompt_line("班级 (A/B/C): "));
    if (!age || !score || !cls) { std::cout << "输入格式有误\n"; return; }
    s.age = *age;
    s.score = *score;
    s.cls = *cls;
    try {
        std::cout << (db.add(s) ? "添加成功\n" : "添加失败：学号已存在\n");
    } catch (const std::exception& e) {
        std::cout << "添加失败：" << e.what() << '\n';
    }
}

void action_remove(StudentDB& db) {
    std::string id = prompt_line("要删除的学号: ");
    std::cout << (db.remove(id) ? "删除成功\n" : "删除失败：未找到该学号\n");
}

void action_modify(StudentDB& db) {
    std::string id = prompt_line("要修改的学号: ");
    auto cur = db.find(id);
    if (!cur) { std::cout << "未找到该学号\n"; return; }
    std::cout << "当前信息："; print_student(*cur);

    Student s = *cur;
    std::string name = prompt_line("新姓名(回车保留): ");
    if (!name.empty()) s.name = name;
    if (auto age = parse_line<int>("新年龄: ")) s.age = *age; else { std::cout << "年龄非法\n"; return; }
    if (auto sc = parse_line<double>("新成绩: ")) s.score = *sc; else { std::cout << "成绩非法\n"; return; }
    std::string c = prompt_line("新班级 (A/B/C，回车保留): ");
    if (!c.empty()) {
        if (auto cls = sms::class_from_string(c)) s.cls = *cls;
        else { std::cout << "班级非法\n"; return; }
    }
    try {
        std::cout << (db.modify(id, s) ? "修改成功\n" : "修改失败\n");
    } catch (const std::exception& e) {
        std::cout << "修改失败：" << e.what() << '\n';
    }
}

void action_search(StudentDB& db) {
    std::string mode = prompt_line("搜索方式 (1=按学号 2=按姓名): ");
    std::string kw = prompt_line("关键字（支持模糊）: ");
    auto result = (mode == "1") ? db.search_by_id(kw) : db.search_by_name(kw);
    print_all(result);
    std::cout << "共找到 " << result.size() << " 条\n";
}

void action_sort(StudentDB& db) {
    std::cout << "排序策略:\n"
                 "  1) 成绩升序   2) 成绩降序\n"
                 "  3) 年龄升序   4) 年龄降序\n"
                 "  5) 学号升序   6) 姓名升序\n选择: ";
    std::string c;
    std::getline(std::cin, c);
    using namespace sms::cmp;
    StudentDB::Comparator cmp;
    std::string desc;
    if (c == "1") { cmp = by_score(true);  desc = "成绩升序"; }
    else if (c == "2") { cmp = by_score(false); desc = "成绩降序"; }
    else if (c == "3") { cmp = by_age(true);    desc = "年龄升序"; }
    else if (c == "4") { cmp = by_age(false);   desc = "年龄降序"; }
    else if (c == "5") { cmp = by_id(true);     desc = "学号升序"; }
    else if (c == "6") { cmp = by_name(true);   desc = "姓名升序"; }
    else { std::cout << "无效选择\n"; return; }
    db.sort(cmp);
    sms::logger().logf("SORT：", desc);
    std::cout << "已按【" << desc << "】排序：\n";
    print_all(db.snapshot());
}

void action_stats(StudentDB& db) {
    auto st = db.stats();
    if (st.count == 0) { std::cout << "(无数据)\n"; return; }
    std::cout << std::fixed << std::setprecision(2)
              << "记录数: " << st.count << "\n平均分: " << st.avg
              << "\n最高分: " << st.max << "\n最低分: " << st.min << '\n';
    sms::logger().logf("STATS：count=", st.count, " avg=", st.avg,
                       " max=", st.max, " min=", st.min);
}

void action_import(StudentDB& db) {
    std::string fn = prompt_line("导入文件名: ");
    if (fn.empty()) return;
    try {
        std::cout << "成功导入 " << sms::fileio::load(fn, db)
                  << " 条（已跳过重复/非法记录）\n";
    } catch (const std::exception& e) {
        std::cout << "导入失败：" << e.what() << '\n';
    }
}

// 多线程并发添加演示：每个线程批量插入，靠 StudentDB 内部互斥锁保证线程安全
void action_concurrent(StudentDB& db) {
    int threads = parse_line<int>("线程数 (默认4): ").value_or(4);
    int per = parse_line<int>("每线程添加数 (默认10): ").value_or(10);
    if (threads <= 0) threads = 4;
    if (per <= 0) per = 10;

    std::size_t before = db.size();
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) {
        pool.emplace_back([&db, t, per] {
            for (int i = 0; i < per; ++i) {
                Student s;
                std::ostringstream id, name;
                id << 'T' << std::setw(5) << std::setfill('0') << (t * per + i);
                name << "thread-" << (t * per + i);
                s.id = id.str();
                s.name = name.str();
                s.age = 18 + (i % 5);
                s.score = 60.0 + (t * per + i) % 40;
                s.cls = static_cast<sms::ClassId>((t * per + i) % 3);
                try { db.add(s); } catch (...) {}
            }
        });
    }
    for (auto& th : pool) th.join();
    std::size_t added = db.size() - before;
    std::cout << threads << " 个线程并发添加完成，新增 " << added
              << " 条（当前共 " << db.size() << " 条）\n";
    sms::logger().logf("CONCURRENT：", threads, " 线程 x ", per, "，新增 ", added, " 条");
}

void menu() {
    std::cout << "\n===== 学生信息管理系统 (C++) =====\n"
                 " 1. 添加学生\n"
                 " 2. 删除学生\n"
                 " 3. 修改学生\n"
                 " 4. 显示全部\n"
                 " 5. 模糊搜索\n"
                 " 6. 排序显示\n"
                 " 7. 数据统计\n"
                 " 8. 从文件导入\n"
                 " 9. 多线程并发添加（演示）\n"
                 " 0. 保存并退出\n"
                 "请选择: ";
}

}  // namespace

int main() {
    sms::logger().open(kLogFile);
    sms::logger().log("==== 系统启动 ====");

    StudentDB db;
    try {
        std::size_t n = sms::fileio::load(kDataFile, db);
        if (n > 0) std::cout << "已从 " << kDataFile << " 加载 " << n << " 条记录\n";
    } catch (const std::exception& e) {
        std::cout << "加载失败：" << e.what() << '\n';
    }

    bool running = true;
    while (running) {
        menu();
        std::string choice;
        if (!std::getline(std::cin, choice)) break;  // EOF
        if (choice == "1") action_add(db);
        else if (choice == "2") action_remove(db);
        else if (choice == "3") action_modify(db);
        else if (choice == "4") print_all(db.snapshot());
        else if (choice == "5") action_search(db);
        else if (choice == "6") action_sort(db);
        else if (choice == "7") action_stats(db);
        else if (choice == "8") action_import(db);
        else if (choice == "9") action_concurrent(db);
        else if (choice == "0") running = false;
        else std::cout << "无效选择\n";
    }

    try {
        std::size_t saved = sms::fileio::save(kDataFile, db);
        std::cout << "已保存 " << saved << " 条记录到 " << kDataFile << '\n';
    } catch (const std::exception& e) {
        std::cout << "保存失败：" << e.what() << '\n';
    }
    sms::logger().log("==== 系统退出 ====");
    return 0;
}

# 学生信息管理系统（C++ 版）实现说明

这份文档对照**每个功能**讲清楚：用到了哪些文件、哪些函数和变量，以及背后的 C++ 写法为什么这么写。建议配合源码一起看。

---

## 0. 先看整体：文件分工

| 文件 | 角色 | 关键类型 / 入口 |
|------|------|----------------|
| `Student.h` / `.cpp` | **数据实体** | `struct Student`、`enum class ClassId`、`validate()` |
| `StudentDB.h` / `.cpp` | **数据仓库**（增删改查/排序/统计/遍历） | `class StudentDB` |
| `Comparators.h` | **排序策略**（只有头文件） | `cmp::by_score()` 等 |
| `FileIO.h` / `.cpp` | **存盘 / 读盘** | `fileio::save()` / `fileio::load()` |
| `Logger.h` / `.cpp` | **日志**（带时间戳、线程安全） | `class Logger`（单例） |
| `main.cpp` | **界面层**（菜单、输入、并发演示） | `main()` + 各 `action_*` |

一句话理解三层：
- **`main.cpp`** 负责跟人打交道（读菜单、读输入、打印）；
- **`StudentDB`** 是大脑，所有数据和规则都在这；
- **`Student / FileIO / Logger / Comparators`** 是被它调用的零件。

`main` 不直接碰那个 `std::vector`，全部通过 `StudentDB` 的方法操作 —— 这就是「封装」。

---

## 1. 数据管理（增 / 删 / 改 / 查 + 动态数组）

### 数据长什么样
- 文件：`Student.h`
- 一条学生记录是 `struct Student`，字段：
  - `std::string id` —— 学号（唯一）
  - `std::string name` —— 姓名
  - `int age`、`double score`
  - `ClassId cls` —— 班级，是 `enum class ClassId { A, B, C }`

> **C++ 点 1：`std::string` 代替 C 的 `char[]`**
> C 版里是 `char id[10]`，要手动管长度、怕越界。`std::string` 自己管内存、能直接 `==` 比较、`+` 拼接，省心。
>
> **C++ 点 2：`enum class`（强类型枚举）**
> 写成 `ClassId::A` 而不是裸的 `CLASS_A`。好处是不会和别的整数混用、不会污染全局名字。

### 动态数组在哪
- 文件：`StudentDB.h`
- 成员变量 `std::vector<Student> data_;` 就是「自动扩容的动态数组」。

> **C++ 点 3：`std::vector` 代替手写 `realloc`**
> C 版要自己 `malloc` + `realloc` + 记 `count`/`capacity`。`vector` 全帮你做了：`push_back` 满了自动翻倍扩容，析构时自动释放。**所以 C++ 版没有一句 `free`/`delete`** —— 这就是 RAII（资源随对象生灭）。

### 增 —— `StudentDB::add`
- 文件：`StudentDB.cpp`
- 流程（对照代码）：
  1. `s.validate();` —— 先校验数据（非法直接抛异常，见 §4）；
  2. `std::lock_guard<std::mutex> lock(mutex_);` —— 上锁（线程安全，见 §8）；
  3. `index_of(s.id)` —— 查学号是否已存在，存在就返回 `false`（重复）；
  4. `data_.push_back(s);` —— 加进动态数组；
  5. `logger().logf(...)` —— 记日志，返回 `true`。
- 用到的私有辅助：`int StudentDB::index_of(const std::string& id)` —— 顺序遍历 `data_`，找到返回下标，否则 `-1`。

### 删 —— `StudentDB::remove`
- `index_of` 找下标 → `data_.erase(data_.begin() + idx)` 删除该元素 → 记日志。
- `erase` 会自动把后面的元素往前挪，`vector` 大小自动减 1。

### 改 —— `StudentDB::modify`
- 先 `data.id = id;` **强制保持学号不变**，再 `data.validate()` 校验新数据；
- `index_of` 找到后 `data_[idx] = std::move(data);` 整体覆盖。
- `std::move` 是把临时对象的内容「搬」过去而不是拷贝，效率高一点（C++ 点：移动语义）。

### 查 —— `StudentDB::find`
- 返回类型是 `std::optional<Student>`：
  - 找到 → 返回那条学生的拷贝；
  - 没找到 → 返回 `std::nullopt`。

> **C++ 点 4：`std::optional<T>`**
> 表达「可能有、可能没有」。C 版用「返回指针，找不到给 `NULL`」，调用方容易忘了判空。`optional` 强制你先 `if (cur)` 再用 `*cur`，更安全。

---

## 2. 文件操作（二进制存盘 / 读盘）

- 文件：`FileIO.h` / `FileIO.cpp`
- 入口：`fileio::save(filename, db)` 和 `fileio::load(filename, db)`
- 文件格式（`FileIO.cpp` 顶部注释）：
  ```
  magic(4字节，固定值 'STUD') | count(4字节) | 每条 Student 的序列化
  ```
  `kMagic`（在 `FileIO.h`）是「魔数」，读盘时先核对它，确认这是本程序写的文件。

### 为什么不能像 C 那样直接 fwrite 整个结构体？
因为 `Student` 里有 `std::string`，它内部是一个指针，直接写二进制写出去的是「指针地址」，换台机器/换次运行就失效。所以要**自己序列化**：

- `write_string(os, s)` —— 先写 4 字节长度，再写字符串内容；
- `read_string(is, s)` —— 先读长度，`s.resize(len)` 后再读内容；
- `write_pod` / `read_pod` —— 针对 `int`/`double`/枚举这种「纯数据」类型，直接按字节读写（POD = Plain Old Data）。
- `write_student` / `read_student` —— 把上面几个拼起来，逐字段读写一条记录。

> 这几个辅助函数放在 `FileIO.cpp` 的**匿名 `namespace {}`** 里，表示「只在本文件内用」，相当于 C 的 `static`。

### 保存：`fileio::save`
1. `std::ofstream os(filename, std::ios::binary | std::ios::trunc);` —— 以二进制+清空模式打开；
2. `db.snapshot()` —— 从 `StudentDB` 拿一份当前数据的拷贝（加锁拷出来，避免边写边被改）；
3. 依次写 `kMagic`、记录数、每条记录；
4. 返回写入条数。打开失败或写出错就 `throw std::runtime_error`。

### 加载 / 导入：`fileio::load`
1. 打开文件；**文件不存在不算错误**（首次运行），直接 `return 0`；
2. 读 `magic` 并核对，不对就抛异常；
3. 循环 `read_student` 读每条，调用 `db.add(s)` 加入 —— 因为走的是 `add`，所以**天然去重 + 校验**，非法或重复的记录被 `try/catch` 跳过；
4. 返回成功导入条数。

> 「程序启动加载、退出保存」「菜单里的从文件导入」用的是**同一个 `load`**，导入只是运行中再调一次而已。

---

## 3. 查询与排序

### 模糊搜索（不区分大小写）
- 文件：`StudentDB.cpp`
- 入口：`search_by_name(keyword)` / `search_by_id(keyword)`，返回 `std::vector<Student>`（所有命中项）。
- 核心是匿名 namespace 里的 `icontains(hay, needle)`：用 `std::search` 在 `hay` 里找子串，比较时两边都 `std::tolower`，从而**大小写无关**。
- 实现上它复用了 `for_each`（见 §5），对每条满足 `icontains` 的就塞进结果 `vector`。

### 排序（函数指针 → C++ 的 `std::function`）
- 策略定义在 `Comparators.h`，比如：
  ```cpp
  cmp::by_score(true)   // 成绩升序
  cmp::by_score(false)  // 成绩降序
  cmp::by_age(...) / by_id(...) / by_name(...)
  ```
  每个函数返回一个 `std::function<bool(const Student&, const Student&)>`（一个 lambda）。
- 执行在 `StudentDB::sort(cmp)`：上锁后 `std::stable_sort(data_.begin(), data_.end(), cmp);`

> **C++ 点 5：`std::function` + lambda 代替 C 的函数指针**
> README 里 C 版要求「用函数指针实现不同排序策略」。C++ 里更灵活：`std::function` 能装下「带参数的 lambda」。
> 看 `by_score`：
> ```cpp
> inline Comparator by_score(bool ascending = true) {
>     return [ascending](const Student& a, const Student& b) {
>         return ascending ? a.score < b.score : a.score > b.score;
>     };
> }
> ```
> 它**捕获**了 `ascending` 这个布尔，于是同一个函数既能生成升序也能生成降序比较器 —— 这是裸函数指针做不到的。
>
> **C++ 点 6：`stable_sort`**
> 稳定排序：成绩相同的人，保持原来的相对顺序。

在 `main.cpp` 的 `action_sort` 里，根据用户输入 1~6 选一个 `cmp`，调 `db.sort(cmp)`，再 `print_all(db.snapshot())` 打印。

---

## 4. 用户交互 + 输入校验

### 菜单 & 输入
- 文件：`main.cpp`
- `menu()` 打印菜单；`main()` 里 `while (running)` 循环读一行 `choice`，用 `if/else if` 分发到各 `action_*`。
- 输入辅助：
  - `prompt_line(label)` —— 打印提示并 `std::getline` 读一整行（返回 `std::string`）。
  - `parse_line<T>(label)` —— 模板函数，读一行再用 `std::istringstream` 尝试解析成 `T`（如 `int`、`double`）。解析失败返回 `std::nullopt`。

> **C++ 点 7：函数模板 `template <typename T>`**
> `parse_line<int>(...)` 和 `parse_line<double>(...)` 共用一份代码，编译器按类型各生成一份。比 C 里为每种类型写一个 `read_int`/`read_float` 更省。

### 校验
- 学号唯一：在 `StudentDB::add` 里用 `index_of` 查重，重复返回 `false`。
- 年龄/成绩范围、非空：在 `Student::validate()`（`Student.cpp`）里检查，超界就 `throw std::invalid_argument(...)`。
- 范围常量在 `Student.h`：`kAgeMin/kAgeMax/kScoreMin/kScoreMax`，用 `inline constexpr` 定义（编译期常量）。

`main.cpp` 的 `action_add` / `action_modify` 用 `try { ... } catch (const std::exception& e)` 接住校验异常，把 `e.what()`（错误原因）打印给用户。

> **C++ 点 8：异常处理代替「返回错误码」**
> C 版靠返回 `DB_ERR_INVALID` 这种码，层层判断。C++ 里校验失败直接 `throw`，在 `main` 的一处 `catch` 统一处理，业务代码更干净。

---

## 5. 回调遍历（高级功能：用回调打印满足条件的学生）

- 文件：`StudentDB.h` / `.cpp`
- 三个「函数类型别名」（在 `StudentDB` 类里）：
  - `Visitor = std::function<void(const Student&)>` —— 对每个学生做点事（比如打印）；
  - `Predicate = std::function<bool(const Student&)>` —— 判断一个学生是否满足条件；
  - `Comparator` —— 排序比较（见 §3）。
- 两个重载的 `for_each`：
  - `for_each(visit)` —— 遍历所有，逐个调用 `visit`；
  - `for_each(pred, visit)` —— 只对 `pred` 返回 `true` 的调用 `visit`。
- 例子：`search_by_name` 内部就是
  ```cpp
  for_each([&](const Student& s){ if (icontains(s.name, keyword)) result.push_back(s); });
  ```
  这里 `[&](const Student& s){...}` 就是一个临时 lambda 当作回调传进去。

---

## 6. 数据统计

- 文件：`StudentDB.cpp`，函数 `StudentDB::stats()`
- 返回内嵌结构体 `StudentDB::Stats { count, avg, max, min }`。
- 实现：上锁后遍历 `data_`，累加 `sum` 求平均，`std::max/std::min` 滚动求最高最低分；空表直接返回全 0。
- `main.cpp` 的 `action_stats` 调它并格式化打印，同时写一条统计日志。

---

## 7. 日志（带时间戳、写进 system.log）

- 文件：`Logger.h` / `Logger.cpp`
- `Logger` 是**单例**：`Logger::instance()` 返回全局唯一对象；`main.cpp` 用便捷函数 `sms::logger()` 拿到它。
- 成员变量：
  - `std::ofstream out_` —— 日志文件流；
  - `std::mutex mutex_` —— 保证多线程写日志不串行混行。
- 关键方法：
  - `open(filename)` —— 以追加模式 `std::ios::app` 打开；
  - `log(msg)` —— 加锁，取当前时间，用 `std::put_time(&tmv, "%Y-%m-%d %H:%M:%S")` 格式化成时间戳前缀，写入并 `flush`；
  - `logf(args...)` —— **变参模板**，把任意多个参数用 `<<` 拼成一个字符串再 `log`，所以能写 `logger().logf("count=", n, " avg=", a)`。

> **C++ 点 9：单例 + Meyers Singleton**
> `static Logger inst;`（局部静态）在 C++11 起**保证线程安全地只初始化一次**，是写单例的标准做法。
>
> **C++ 点 10：折叠表达式 `(oss << ... << args)`**
> `logf` 里 `(oss << ... << std::forward<Args>(args))` 是 C++17 的折叠表达式，一次把所有参数全部 `<<` 进去，不用手写循环。

哪些操作会记日志：增、删、改、查询/搜索、排序、统计、并发、文件存取、系统启动/退出 —— 在 `StudentDB.cpp`、`FileIO.cpp`、`main.cpp` 里都能看到 `logger().logf(...)` 的调用。

---

## 8. 多线程并发 + 线程安全

### 线程安全怎么保证
- 文件：`StudentDB.h`，成员 `mutable std::mutex mutex_;`
- 所有会读/写 `data_` 的方法（`add/remove/modify/find/for_each/sort/stats/size/...`）开头都有：
  ```cpp
  std::lock_guard<std::mutex> lock(mutex_);
  ```
  → 同一时刻只有一个线程能进入临界区，避免「两个线程同时 `push_back`」导致数据损坏。

> **C++ 点 11：`std::lock_guard` + RAII 锁**
> 构造时自动 `lock`，函数返回（或抛异常）时自动 `unlock`，绝不会忘记解锁。比 C 里手动 `pthread_mutex_lock/unlock` 安全。
>
> `mutex_` 标了 `mutable`，是因为像 `find`/`stats` 这些 `const` 方法也要锁它 —— `mutable` 允许 `const` 方法修改这个成员。

### 并发演示
- 文件：`main.cpp`，函数 `action_concurrent`
- 用 `std::vector<std::thread> pool;` 开多个线程，每个线程在 lambda 里循环 `db.add(s)` 批量插入；
- `for (auto& th : pool) th.join();` 等所有线程结束；
- 因为 `add` 内部加了锁，所以即便 4 个线程同时插也不会冲突。最后用「实际新增条数」验证没丢数据。

> **C++ 点 12：`std::thread`**
> 直接 `pool.emplace_back([&]{...})` 启动线程，比 C 的 `pthread_create` + 单独写 worker 函数简洁。

---

## 9. 一次「添加学生」的完整调用链（串起来看）

```
用户在菜单输入 1
└─ main.cpp: main() → action_add(db)
   ├─ prompt_line / parse_line          读学号、姓名、年龄、成绩、班级
   ├─ class_from_string(...)            字符串 → ClassId（Student.cpp）
   └─ db.add(s)                         调用 StudentDB
      ├─ s.validate()                   校验，非法 throw（Student.cpp）
      ├─ lock_guard(mutex_)             上锁（StudentDB.h 的 mutex_）
      ├─ index_of(s.id)                 查重
      ├─ data_.push_back(s)             存进 vector
      └─ logger().logf("ADD 成功...")   写日志（Logger.cpp）
退出时
└─ main.cpp: fileio::save("students.dat", db)
   └─ 序列化每条 Student 写二进制（FileIO.cpp）
```

---

## 10. C++ 关键词速查（看代码遇到时回来查）

| 写法 | 含义 / 作用 |
|------|------------|
| `std::vector<T>` | 自动扩容的动态数组，自动释放内存 |
| `std::string` | 自动管理的字符串，可直接 `==`、`+` |
| `enum class X` | 强类型枚举，用 `X::A` 访问 |
| `std::optional<T>` | 「可能有值可能没有」，配 `if(x)` / `*x` 使用 |
| `std::function<...>` | 能装函数/lambda 的「可调用对象」容器 |
| `[capture](args){...}` | lambda（匿名函数），`[&]` 表示按引用捕获外部变量 |
| `std::lock_guard<std::mutex>` | RAII 锁，进作用域加锁、出作用域解锁 |
| `throw / try / catch` | 异常处理，替代错误码 |
| `template<typename T>` | 模板，一份代码适配多种类型 |
| `namespace sms { }` | 命名空间，避免名字冲突（本项目都在 `sms` 下） |
| `static T inst;`（函数内） | 局部静态，单例的线程安全初始化 |
| `std::move(x)` | 移动语义，搬走资源而非拷贝 |
| `inline constexpr` | 编译期常量 |

---

## 11. 怎么编译运行

```bash
cd 2026-6-15/pro3-cpp
make run        # 编译并运行
make            # 只编译
make clean      # 清理
```

入口 `main()` 在 `main.cpp`；可执行文件叫 `student_sys`；数据存 `students.dat`，日志写 `system.log`。

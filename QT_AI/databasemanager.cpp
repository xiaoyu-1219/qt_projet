#include "databasemanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QVariant>

DatabaseManager::DatabaseManager()
    : m_connectionName(QStringLiteral("qt_ai_learning_connection"))
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_database.isOpen()) {
        m_database.close();
    }
}

bool DatabaseManager::initialize()
{
    if (QSqlDatabase::contains(m_connectionName)) {
        m_database = QSqlDatabase::database(m_connectionName);
    } else {
        m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    }

    m_database.setDatabaseName(databasePath());
    if (!m_database.open()) {
        m_lastError = QStringLiteral("数据库打开失败：%1").arg(m_database.lastError().text());
        return false;
    }

    return createTables() && seedDemoQuestionsIfNeeded();
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

QString DatabaseManager::databasePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty()) {
        dir = QCoreApplication::applicationDirPath();
    }

    QDir().mkpath(dir);
    return dir + QDir::separator() + QStringLiteral("qt_ai_learning.db");
}

bool DatabaseManager::createTables()
{
    // 这里集中维护数据库结构，便于后续扩展迁移脚本。
    const QStringList statements = {
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS questions (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                category TEXT NOT NULL,
                difficulty TEXT NOT NULL,
                language TEXT NOT NULL,
                content TEXT NOT NULL,
                answer TEXT NOT NULL,
                tags TEXT NOT NULL
            )
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS practice_records (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                question_id INTEGER NOT NULL,
                user_answer TEXT NOT NULL,
                is_correct INTEGER NOT NULL,
                elapsed_seconds INTEGER NOT NULL DEFAULT 0,
                created_at TEXT NOT NULL,
                FOREIGN KEY(question_id) REFERENCES questions(id)
            )
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS diagnosis_records (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                language TEXT NOT NULL,
                code TEXT NOT NULL,
                issue TEXT NOT NULL,
                result TEXT NOT NULL,
                created_at TEXT NOT NULL
            )
        )SQL")
    };

    for (const QString &statement : statements) {
        QSqlQuery query(m_database);
        if (!query.exec(statement)) {
            m_lastError = QStringLiteral("建表失败：%1").arg(query.lastError().text());
            return false;
        }
    }

    return true;
}

bool DatabaseManager::seedDemoQuestionsIfNeeded()
{
    const auto q = [](const QString &title,
                      const QString &category,
                      const QString &difficulty,
                      const QString &language,
                      const QString &content,
                      const QString &answer,
                      const QString &tags) {
        Question question;
        question.title = title;
        question.category = category;
        question.difficulty = difficulty;
        question.language = language;
        question.content = content;
        question.answer = answer;
        question.tags = tags;
        return question;
    };

    // 题库初始化采用幂等插入：旧数据库已经存在时，也会自动补齐新增题目。
    const QList<Question> demoQuestions = {
        q(QStringLiteral("两数之和"),
          QStringLiteral("算法"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("给定一个整数数组 nums 和一个目标值 target，请返回数组中和为 target 的两个数下标。要求时间复杂度优于 O(n^2)。"),
          QStringLiteral("使用哈希表保存已经遍历过的数值与下标。遍历 nums 时计算 complement = target - nums[i]，如果 complement 已存在，则返回对应下标和 i；否则记录 nums[i]。时间复杂度 O(n)，空间复杂度 O(n)。"),
          QStringLiteral("哈希表,数组,面试高频")),
        q(QStringLiteral("反转链表"),
          QStringLiteral("算法"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("请实现单链表反转，并说明迭代写法中 pre、cur、next 指针的变化过程。"),
          QStringLiteral("迭代时维护 pre 和 cur。每轮先保存 next = cur->next，再令 cur->next = pre，然后 pre = cur、cur = next。循环结束后 pre 指向新的头节点。时间复杂度 O(n)，空间复杂度 O(1)。"),
          QStringLiteral("链表,指针,基础算法")),
        q(QStringLiteral("二分查找边界"),
          QStringLiteral("算法"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("在升序数组中查找第一个大于等于 target 的位置，要求说明循环条件和边界更新规则。"),
          QStringLiteral("使用左闭右开区间 [left, right)。当 nums[mid] >= target 时收缩右边界 right = mid，否则 left = mid + 1。循环结束时 left 就是 lower_bound 位置。"),
          QStringLiteral("二分,边界,lower_bound")),
        q(QStringLiteral("有效括号"),
          QStringLiteral("算法"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("给定只包含括号字符的字符串，判断括号是否有效，要求说明为什么栈适合处理该问题。"),
          QStringLiteral("遍历字符串，左括号入栈，右括号出现时检查栈顶是否匹配。若不匹配或栈为空则无效，遍历结束后栈为空才有效。时间复杂度 O(n)，空间复杂度 O(n)。"),
          QStringLiteral("栈,字符串,括号匹配")),
        q(QStringLiteral("合并两个有序链表"),
          QStringLiteral("算法"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("给定两个升序链表，请合并为一个新的升序链表，并说明虚拟头节点的作用。"),
          QStringLiteral("使用 dummy 虚拟头节点和 tail 指针，每次连接两个链表中较小的节点。虚拟头节点可以统一处理头节点初始化，避免额外分支。时间复杂度 O(m+n)。"),
          QStringLiteral("链表,双指针,虚拟头节点")),
        q(QStringLiteral("最长无重复子串"),
          QStringLiteral("算法"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("给定字符串 s，求不含重复字符的最长子串长度，并说明滑动窗口如何移动左边界。"),
          QStringLiteral("使用哈希表记录字符最近出现位置。右指针遍历字符串，若字符已在当前窗口内出现，则左边界移动到上次位置后一位，同时更新最大窗口长度。时间复杂度 O(n)。"),
          QStringLiteral("滑动窗口,哈希表,字符串")),
        q(QStringLiteral("岛屿数量"),
          QStringLiteral("算法"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("给定由 0 和 1 组成的二维网格，统计岛屿数量，并说明 DFS 或 BFS 的遍历过程。"),
          QStringLiteral("遍历每个格子，遇到未访问的陆地就计数加一，并用 DFS/BFS 将相邻陆地全部标记为已访问。每个格子最多访问一次，时间复杂度 O(mn)。"),
          QStringLiteral("DFS,BFS,矩阵")),
        q(QStringLiteral("快速排序思想"),
          QStringLiteral("算法"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("解释快速排序的 partition 过程，并说明平均复杂度、最坏复杂度以及如何降低退化概率。"),
          QStringLiteral("选择基准值后将小于基准的元素放左侧、大于基准的元素放右侧，再递归处理两边。平均时间复杂度 O(nlogn)，最坏 O(n^2)，可通过随机选基准降低退化概率。"),
          QStringLiteral("排序,分治,partition")),
        q(QStringLiteral("动态规划爬楼梯"),
          QStringLiteral("算法"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("一次可以爬 1 或 2 级台阶，给定 n，求到达第 n 级的方法数，并说明状态转移方程。"),
          QStringLiteral("定义 dp[i] 表示到第 i 级的方法数，则 dp[i] = dp[i-1] + dp[i-2]。可以用两个变量滚动优化空间到 O(1)。"),
          QStringLiteral("动态规划,状态转移,滚动数组")),
        q(QStringLiteral("LRU 缓存设计"),
          QStringLiteral("算法"),
          QStringLiteral("困难"),
          QStringLiteral("C++"),
          QStringLiteral("设计一个支持 get 和 put，平均时间复杂度为 O(1) 的 LRU 缓存。"),
          QStringLiteral("使用哈希表定位节点，双向链表维护访问顺序。get 命中后把节点移到表头；put 更新或插入节点，容量超限时删除链表尾部最久未使用节点。"),
          QStringLiteral("哈希表,双向链表,系统设计")),

        q(QStringLiteral("C++ 虚函数与多态"),
          QStringLiteral("C++基础"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("解释 C++ 中虚函数如何实现运行时多态，并说明为什么基类析构函数通常要声明为 virtual。"),
          QStringLiteral("虚函数通常通过虚函数表和虚表指针实现。通过基类指针调用虚函数时，会根据对象真实类型分派到派生类实现。基类析构函数声明为 virtual 可以保证 delete 基类指针时完整调用派生类析构，避免资源泄漏。"),
          QStringLiteral("虚函数,多态,析构")),
        q(QStringLiteral("RAII 思想"),
          QStringLiteral("C++基础"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("什么是 RAII？请举例说明它如何降低资源泄漏风险。"),
          QStringLiteral("RAII 将资源生命周期绑定到对象生命周期，在构造函数中获取资源，在析构函数中释放资源。例如 std::unique_ptr 自动释放堆内存，std::lock_guard 自动释放互斥锁。"),
          QStringLiteral("RAII,智能指针,资源管理")),
        q(QStringLiteral("const 与 constexpr"),
          QStringLiteral("C++基础"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("说明 const 和 constexpr 的区别，并举例说明编译期常量的使用场景。"),
          QStringLiteral("const 表示对象不可修改，但不一定是编译期常量；constexpr 要求表达式可在编译期求值，常用于数组大小、模板参数和常量表达式函数。"),
          QStringLiteral("const,constexpr,编译期")),
        q(QStringLiteral("左值右值与移动语义"),
          QStringLiteral("C++基础"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("解释左值、右值、右值引用和 std::move 的含义，以及移动语义解决了什么问题。"),
          QStringLiteral("左值有稳定身份，右值通常是临时对象。右值引用可以绑定临时对象，std::move 将对象转换为右值引用，使资源可以被转移，减少深拷贝开销。"),
          QStringLiteral("右值引用,移动语义,std::move")),
        q(QStringLiteral("智能指针选择"),
          QStringLiteral("C++基础"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("说明 unique_ptr、shared_ptr、weak_ptr 的区别，以及 weak_ptr 为什么能解决循环引用。"),
          QStringLiteral("unique_ptr 表示独占所有权，shared_ptr 表示共享所有权，weak_ptr 只观察 shared_ptr 管理的对象而不增加引用计数，因此可打破 shared_ptr 之间的循环引用。"),
          QStringLiteral("智能指针,所有权,循环引用")),
        q(QStringLiteral("new/delete 与 malloc/free"),
          QStringLiteral("C++基础"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("比较 new/delete 和 malloc/free 的区别，说明构造函数和析构函数是否会被调用。"),
          QStringLiteral("new 会分配内存并调用构造函数，delete 会调用析构函数并释放内存；malloc/free 只处理原始内存，不会调用 C++ 对象的构造和析构。"),
          QStringLiteral("内存管理,new,malloc")),
        q(QStringLiteral("vector 扩容与迭代器失效"),
          QStringLiteral("C++基础"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("解释 vector 扩容机制，以及哪些操作可能导致迭代器、指针或引用失效。"),
          QStringLiteral("vector 容量不足时会重新分配更大的连续内存并移动元素，原来的迭代器、指针和引用都会失效。insert、erase 也可能使当前位置之后的迭代器失效。"),
          QStringLiteral("vector,扩容,迭代器失效")),
        q(QStringLiteral("unordered_map 原理"),
          QStringLiteral("C++基础"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("说明 unordered_map 的底层思想、平均复杂度和哈希冲突处理方式。"),
          QStringLiteral("unordered_map 基于哈希表，通过哈希函数将 key 映射到桶。平均查找、插入为 O(1)，冲突通常通过链地址法等方式处理，哈希质量差时可能退化。"),
          QStringLiteral("哈希表,unordered_map,复杂度")),
        q(QStringLiteral("mutex 与 lock_guard"),
          QStringLiteral("C++基础"),
          QStringLiteral("中等"),
          QStringLiteral("C++"),
          QStringLiteral("解释 mutex 和 lock_guard 的作用，以及为什么 lock_guard 更符合 RAII。"),
          QStringLiteral("mutex 用于保护临界区，lock_guard 在构造时加锁、析构时自动解锁，即使异常返回也能释放锁，降低忘记 unlock 的风险。"),
          QStringLiteral("多线程,mutex,RAII")),
        q(QStringLiteral("面向对象三大特性"),
          QStringLiteral("C++基础"),
          QStringLiteral("简单"),
          QStringLiteral("C++"),
          QStringLiteral("说明封装、继承、多态的含义，并举一个 C++ 面向对象设计中的例子。"),
          QStringLiteral("封装隐藏内部实现并暴露稳定接口；继承复用和扩展已有类型；多态允许通过统一接口调用不同实现。示例是基类 Shape 定义 virtual area，派生类 Circle/Rectangle 实现各自面积。"),
          QStringLiteral("封装,继承,多态")),

        q(QStringLiteral("进程与线程区别"),
          QStringLiteral("操作系统"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("说明进程和线程的区别，以及线程切换为什么通常比进程切换更轻量。"),
          QStringLiteral("进程是资源分配单位，拥有独立地址空间；线程是 CPU 调度单位，同一进程内线程共享地址空间和多数资源。线程切换通常不需要切换完整地址空间，所以开销更小。"),
          QStringLiteral("进程,线程,并发")),
        q(QStringLiteral("死锁四个必要条件"),
          QStringLiteral("操作系统"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("列出死锁产生的四个必要条件，并说明常见的预防或避免策略。"),
          QStringLiteral("死锁需要互斥、占有且等待、不可抢占、循环等待四个条件。可通过破坏循环等待、按固定顺序加锁、超时释放或银行家算法等方式降低风险。"),
          QStringLiteral("死锁,并发,锁")),
        q(QStringLiteral("虚拟内存作用"),
          QStringLiteral("操作系统"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("解释虚拟内存的作用，以及页表在地址转换中承担什么职责。"),
          QStringLiteral("虚拟内存为进程提供独立连续的地址空间，并支持隔离、保护和按需加载。页表负责将虚拟页映射到物理页，配合 TLB 提升地址转换效率。"),
          QStringLiteral("虚拟内存,页表,TLB")),
        q(QStringLiteral("页面置换算法"),
          QStringLiteral("操作系统"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("说明 FIFO、LRU、Clock 页面置换算法的基本思想和优缺点。"),
          QStringLiteral("FIFO 淘汰最早进入内存的页，实现简单但可能出现 Belady 异常；LRU 淘汰最久未使用页，效果好但维护成本高；Clock 是近似 LRU 的工程折中。"),
          QStringLiteral("页面置换,FIFO,LRU")),
        q(QStringLiteral("用户态与内核态"),
          QStringLiteral("操作系统"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("解释用户态和内核态的区别，以及为什么系统调用需要切换到内核态。"),
          QStringLiteral("用户态权限受限，不能直接访问硬件和内核资源；内核态拥有更高权限。系统调用需要进入内核态，由操作系统安全地完成文件、网络、进程等操作。"),
          QStringLiteral("用户态,内核态,系统调用")),
        q(QStringLiteral("进程调度算法"),
          QStringLiteral("操作系统"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("介绍先来先服务、短作业优先、时间片轮转和优先级调度的特点。"),
          QStringLiteral("FCFS 简单但短任务可能等待久；SJF 平均等待时间低但难预知运行时间；时间片轮转适合交互系统；优先级调度可表达重要性但需防止饥饿。"),
          QStringLiteral("调度,时间片,优先级")),
        q(QStringLiteral("互斥与同步"),
          QStringLiteral("操作系统"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("说明互斥和同步的区别，并举例说明信号量或条件变量的使用场景。"),
          QStringLiteral("互斥关注同一时刻只有一个线程访问临界资源；同步关注多个线程按条件或顺序协作。信号量可限制资源数量，条件变量常用于生产者消费者等待通知。"),
          QStringLiteral("互斥,同步,条件变量")),
        q(QStringLiteral("共享内存与 mmap"),
          QStringLiteral("操作系统"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("说明共享内存和 mmap 的用途，以及使用共享内存时为什么还需要同步机制。"),
          QStringLiteral("共享内存允许多个进程访问同一块内存，mmap 可将文件或匿名内存映射到进程地址空间。共享数据会产生竞争条件，因此仍需要锁、信号量等同步机制。"),
          QStringLiteral("共享内存,mmap,IPC")),
        q(QStringLiteral("中断与系统调用"),
          QStringLiteral("操作系统"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("比较中断、异常和系统调用的触发来源与处理流程。"),
          QStringLiteral("中断通常来自外部硬件事件，异常来自 CPU 执行指令时的异常情况，系统调用是用户程序主动请求内核服务。它们都会进入内核处理，但触发原因不同。"),
          QStringLiteral("中断,异常,系统调用")),
        q(QStringLiteral("堆和栈区别"),
          QStringLiteral("操作系统"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("说明进程地址空间中堆和栈的区别，以及栈溢出通常如何产生。"),
          QStringLiteral("栈由编译器自动管理，保存函数调用帧和局部变量；堆由程序动态申请释放，生命周期更灵活。深递归或过大局部数组可能导致栈溢出。"),
          QStringLiteral("内存布局,堆,栈")),

        q(QStringLiteral("TCP 三次握手"),
          QStringLiteral("计算机网络"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("解释 TCP 建立连接为什么需要三次握手，而不是两次。"),
          QStringLiteral("三次握手用于确认双方收发能力都正常，并同步初始序列号。两次握手无法让服务端确认客户端接收能力，也可能因为历史重复连接请求导致错误建立连接。"),
          QStringLiteral("TCP,三次握手,网络")),
        q(QStringLiteral("TCP 四次挥手"),
          QStringLiteral("计算机网络"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("解释 TCP 断开连接为什么通常需要四次挥手，以及 TIME_WAIT 的作用。"),
          QStringLiteral("TCP 是全双工连接，双方发送方向需要分别关闭，因此通常需要四次挥手。TIME_WAIT 用于确保最后 ACK 可重传，并让旧连接报文在网络中消失。"),
          QStringLiteral("TCP,四次挥手,TIME_WAIT")),
        q(QStringLiteral("TCP 与 UDP 区别"),
          QStringLiteral("计算机网络"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("比较 TCP 和 UDP 的连接方式、可靠性、开销和典型应用场景。"),
          QStringLiteral("TCP 面向连接、可靠、有序，适合文件传输、HTTP 等场景；UDP 无连接、开销低、实时性好，适合直播、语音、DNS 等场景。"),
          QStringLiteral("TCP,UDP,传输层")),
        q(QStringLiteral("HTTP 与 HTTPS"),
          QStringLiteral("计算机网络"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("说明 HTTP 和 HTTPS 的区别，以及 TLS 提供了哪些安全能力。"),
          QStringLiteral("HTTPS 是 HTTP over TLS，提供加密传输、身份认证和完整性校验。相比 HTTP，它可以防止明文窃听和常见中间人篡改。"),
          QStringLiteral("HTTP,HTTPS,TLS")),
        q(QStringLiteral("DNS 解析流程"),
          QStringLiteral("计算机网络"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("描述浏览器访问域名前 DNS 解析的大致流程，以及本地缓存的作用。"),
          QStringLiteral("浏览器会先查本地缓存、hosts、系统缓存，再向递归 DNS 查询；递归 DNS 可能向根、顶级域、权威 DNS 逐级查询。缓存可减少延迟和外部查询次数。"),
          QStringLiteral("DNS,域名解析,缓存")),
        q(QStringLiteral("HTTP 状态码"),
          QStringLiteral("计算机网络"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("列举常见 HTTP 状态码 200、301、302、400、401、403、404、500、502、504 的含义。"),
          QStringLiteral("2xx 表示成功，3xx 表示重定向，4xx 表示客户端请求问题，5xx 表示服务端问题。面试中要能结合场景说明 401 未认证、403 无权限、502 网关错误、504 网关超时。"),
          QStringLiteral("HTTP,状态码,Web")),
        q(QStringLiteral("滑动窗口与拥塞控制"),
          QStringLiteral("计算机网络"),
          QStringLiteral("困难"),
          QStringLiteral("通用"),
          QStringLiteral("说明 TCP 滑动窗口和拥塞控制分别解决什么问题。"),
          QStringLiteral("滑动窗口主要做流量控制，避免发送方把接收方缓冲区打满；拥塞控制关注网络整体负载，通过慢启动、拥塞避免、快重传、快恢复调整发送速率。"),
          QStringLiteral("TCP,流量控制,拥塞控制")),
        q(QStringLiteral("Cookie Session Token"),
          QStringLiteral("计算机网络"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("比较 Cookie、Session 和 Token 在登录态维护中的作用与区别。"),
          QStringLiteral("Cookie 是浏览器存储并自动携带的小段数据；Session 通常存服务端，用 Cookie 保存会话标识；Token 可自包含用户信息，常用于前后端分离和无状态认证。"),
          QStringLiteral("认证,Cookie,Session,Token")),
        q(QStringLiteral("OSI 与 TCP/IP 模型"),
          QStringLiteral("计算机网络"),
          QStringLiteral("简单"),
          QStringLiteral("通用"),
          QStringLiteral("说明 OSI 七层模型和 TCP/IP 四层模型的层次，以及常见协议分别属于哪一层。"),
          QStringLiteral("OSI 包括物理、数据链路、网络、传输、会话、表示、应用层；TCP/IP 常归纳为网络接口、网络、传输、应用层。IP 属于网络层，TCP/UDP 属于传输层，HTTP/DNS 属于应用层。"),
          QStringLiteral("OSI,TCP/IP,网络分层")),
        q(QStringLiteral("CDN 缓存原理"),
          QStringLiteral("计算机网络"),
          QStringLiteral("中等"),
          QStringLiteral("通用"),
          QStringLiteral("解释 CDN 如何加速静态资源访问，以及缓存命中率受哪些因素影响。"),
          QStringLiteral("CDN 将资源缓存到离用户更近的边缘节点，减少跨地域访问延迟。缓存命中率受资源热度、缓存时间、URL 版本化、回源策略和缓存控制头影响。"),
          QStringLiteral("CDN,缓存,静态资源")),

        q(QStringLiteral("数据库索引失效"),
          QStringLiteral("数据库"),
          QStringLiteral("中等"),
          QStringLiteral("SQL"),
          QStringLiteral("列举常见导致索引失效的 SQL 写法，并说明如何优化。"),
          QStringLiteral("常见情况包括对索引列使用函数或表达式、前导通配符 like、隐式类型转换、联合索引不满足最左前缀等。优化方式是让查询条件直接命中索引列，统一字段类型，并按查询模式设计联合索引。"),
          QStringLiteral("索引,SQL优化,MySQL")),
        q(QStringLiteral("B+ 树索引"),
          QStringLiteral("数据库"),
          QStringLiteral("中等"),
          QStringLiteral("SQL"),
          QStringLiteral("说明 MySQL InnoDB 为什么常用 B+ 树作为索引结构。"),
          QStringLiteral("B+ 树高度低、磁盘 IO 次数少，非叶子节点只保存键和指针，叶子节点有序并通过链表连接，适合范围查询和排序。"),
          QStringLiteral("B+树,InnoDB,索引")),
        q(QStringLiteral("事务 ACID"),
          QStringLiteral("数据库"),
          QStringLiteral("简单"),
          QStringLiteral("SQL"),
          QStringLiteral("解释事务的 ACID 四个特性，并说明它们分别解决什么问题。"),
          QStringLiteral("原子性保证事务要么全成功要么全失败；一致性保证数据满足约束；隔离性降低并发事务相互影响；持久性保证提交后的数据不会因故障丢失。"),
          QStringLiteral("事务,ACID,一致性")),
        q(QStringLiteral("事务隔离级别"),
          QStringLiteral("数据库"),
          QStringLiteral("中等"),
          QStringLiteral("SQL"),
          QStringLiteral("说明读未提交、读已提交、可重复读、串行化隔离级别，以及脏读、不可重复读、幻读。"),
          QStringLiteral("隔离级别越高并发越低但一致性越强。读未提交可能脏读，读已提交避免脏读，可重复读避免不可重复读，串行化最严格。InnoDB 可重复读通过 MVCC 和锁减少幻读问题。"),
          QStringLiteral("隔离级别,脏读,幻读")),
        q(QStringLiteral("MVCC 原理"),
          QStringLiteral("数据库"),
          QStringLiteral("困难"),
          QStringLiteral("SQL"),
          QStringLiteral("解释 MVCC 如何提高数据库并发读写能力，以及 ReadView 大致解决什么问题。"),
          QStringLiteral("MVCC 通过保存数据多版本，让读操作基于一致性视图读取历史版本，减少读写阻塞。ReadView 用于判断某个版本对当前事务是否可见。"),
          QStringLiteral("MVCC,ReadView,并发控制")),
        q(QStringLiteral("SQL JOIN 区别"),
          QStringLiteral("数据库"),
          QStringLiteral("简单"),
          QStringLiteral("SQL"),
          QStringLiteral("说明 inner join、left join、right join 的区别，并举例说明使用场景。"),
          QStringLiteral("inner join 只返回两表匹配行；left join 保留左表所有行，右表无匹配时为 NULL；right join 保留右表所有行。业务上常用 left join 查询主表及可选关联信息。"),
          QStringLiteral("JOIN,SQL,关联查询")),
        q(QStringLiteral("慢查询优化"),
          QStringLiteral("数据库"),
          QStringLiteral("中等"),
          QStringLiteral("SQL"),
          QStringLiteral("一条 SQL 执行很慢时，你会从哪些角度排查和优化？"),
          QStringLiteral("先看执行计划和扫描行数，确认索引是否命中；再检查 where、join、order by、limit、返回列数量和数据量；必要时调整索引、改写 SQL、拆分查询或做缓存。"),
          QStringLiteral("慢查询,执行计划,索引优化")),
        q(QStringLiteral("主从复制与读写分离"),
          QStringLiteral("数据库"),
          QStringLiteral("中等"),
          QStringLiteral("SQL"),
          QStringLiteral("说明数据库主从复制和读写分离的基本思路，以及可能遇到的数据一致性问题。"),
          QStringLiteral("主库处理写入并将日志复制到从库，从库承担读请求以提升吞吐。问题是复制延迟可能导致读到旧数据，关键读可走主库或引入延迟检测。"),
          QStringLiteral("主从复制,读写分离,一致性")),
        q(QStringLiteral("缓存穿透雪崩击穿"),
          QStringLiteral("数据库"),
          QStringLiteral("困难"),
          QStringLiteral("通用"),
          QStringLiteral("比较缓存穿透、缓存雪崩、缓存击穿，并说明常见解决方案。"),
          QStringLiteral("穿透是查询不存在数据绕过缓存，可用布隆过滤器或缓存空值；雪崩是大量缓存同时失效，可加随机过期和限流；击穿是热点 key 失效，可用互斥锁或逻辑过期。"),
          QStringLiteral("缓存,Redis,高并发")),
        q(QStringLiteral("数据库范式与反范式"),
          QStringLiteral("数据库"),
          QStringLiteral("简单"),
          QStringLiteral("SQL"),
          QStringLiteral("说明数据库范式设计的目的，以及为什么实际业务中有时会做反范式设计。"),
          QStringLiteral("范式设计减少冗余和更新异常，提高数据一致性；反范式通过适度冗余减少 join 和复杂查询，提升读取性能，但需要额外维护一致性。"),
          QStringLiteral("范式,反范式,数据建模"))
    };

    for (const Question &question : demoQuestions) {
        if (!insertQuestion(question)) {
            return false;
        }
    }

    return true;
}

bool DatabaseManager::insertQuestion(const Question &question)
{
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral(R"SQL(
        INSERT INTO questions(title, category, difficulty, language, content, answer, tags)
        SELECT :title, :category, :difficulty, :language, :content, :answer, :tags
        WHERE NOT EXISTS (
            SELECT 1 FROM questions
            WHERE title = :exists_title AND category = :exists_category
        )
    )SQL"));
    query.bindValue(QStringLiteral(":title"), question.title);
    query.bindValue(QStringLiteral(":category"), question.category);
    query.bindValue(QStringLiteral(":difficulty"), question.difficulty);
    query.bindValue(QStringLiteral(":language"), question.language);
    query.bindValue(QStringLiteral(":content"), question.content);
    query.bindValue(QStringLiteral(":answer"), question.answer);
    query.bindValue(QStringLiteral(":tags"), question.tags);
    query.bindValue(QStringLiteral(":exists_title"), question.title);
    query.bindValue(QStringLiteral(":exists_category"), question.category);

    if (!query.exec()) {
        m_lastError = QStringLiteral("写入演示题失败：%1").arg(query.lastError().text());
        return false;
    }

    return true;
}

Question DatabaseManager::readQuestion(QSqlQuery &query) const
{
    Question question;
    question.id = query.value(QStringLiteral("id")).toInt();
    question.title = query.value(QStringLiteral("title")).toString();
    question.category = query.value(QStringLiteral("category")).toString();
    question.difficulty = query.value(QStringLiteral("difficulty")).toString();
    question.language = query.value(QStringLiteral("language")).toString();
    question.content = query.value(QStringLiteral("content")).toString();
    question.answer = query.value(QStringLiteral("answer")).toString();
    question.tags = query.value(QStringLiteral("tags")).toString();
    return question;
}

QStringList DatabaseManager::fetchCategories() const
{
    QStringList categories;
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT DISTINCT category FROM questions ORDER BY category"))) {
        m_lastError = QStringLiteral("读取分类失败：%1").arg(query.lastError().text());
        return categories;
    }

    while (query.next()) {
        categories << query.value(0).toString();
    }
    return categories;
}

QStringList DatabaseManager::fetchDifficulties() const
{
    QStringList difficulties;
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT DISTINCT difficulty FROM questions ORDER BY difficulty"))) {
        m_lastError = QStringLiteral("读取难度失败：%1").arg(query.lastError().text());
        return difficulties;
    }

    while (query.next()) {
        difficulties << query.value(0).toString();
    }
    return difficulties;
}

QList<Question> DatabaseManager::fetchQuestions(const QString &category, const QString &difficulty) const
{
    QList<Question> questions;
    QStringList conditions;
    if (!category.isEmpty() && category != QStringLiteral("全部")) {
        conditions << QStringLiteral("category = :category");
    }
    if (!difficulty.isEmpty() && difficulty != QStringLiteral("全部")) {
        conditions << QStringLiteral("difficulty = :difficulty");
    }

    QString sql = QStringLiteral("SELECT id, title, category, difficulty, language, content, answer, tags FROM questions");
    if (!conditions.isEmpty()) {
        sql += QStringLiteral(" WHERE ") + conditions.join(QStringLiteral(" AND "));
    }
    sql += QStringLiteral(" ORDER BY category, difficulty, id");

    QSqlQuery query(m_database);
    query.prepare(sql);
    if (conditions.contains(QStringLiteral("category = :category"))) {
        query.bindValue(QStringLiteral(":category"), category);
    }
    if (conditions.contains(QStringLiteral("difficulty = :difficulty"))) {
        query.bindValue(QStringLiteral(":difficulty"), difficulty);
    }

    if (!query.exec()) {
        m_lastError = QStringLiteral("读取题目失败：%1").arg(query.lastError().text());
        return questions;
    }

    while (query.next()) {
        questions << readQuestion(query);
    }

    return questions;
}

QList<Question> DatabaseManager::fetchWrongQuestions() const
{
    QList<Question> questions;
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral(R"SQL(
        SELECT DISTINCT q.id, q.title, q.category, q.difficulty, q.language, q.content, q.answer, q.tags
        FROM practice_records pr
        JOIN questions q ON q.id = pr.question_id
        WHERE pr.is_correct = 0
        ORDER BY pr.created_at DESC
        LIMIT 20
    )SQL"));

    if (!query.exec()) {
        m_lastError = QStringLiteral("读取错题失败：%1").arg(query.lastError().text());
        return questions;
    }

    while (query.next()) {
        questions << readQuestion(query);
    }
    return questions;
}

bool DatabaseManager::savePracticeRecord(int questionId,
                                         const QString &userAnswer,
                                         bool isCorrect,
                                         int elapsedSeconds)
{
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral(R"SQL(
        INSERT INTO practice_records(question_id, user_answer, is_correct, elapsed_seconds, created_at)
        VALUES(:question_id, :user_answer, :is_correct, :elapsed_seconds, :created_at)
    )SQL"));
    query.bindValue(QStringLiteral(":question_id"), questionId);
    query.bindValue(QStringLiteral(":user_answer"), userAnswer);
    query.bindValue(QStringLiteral(":is_correct"), isCorrect ? 1 : 0);
    query.bindValue(QStringLiteral(":elapsed_seconds"), elapsedSeconds);
    query.bindValue(QStringLiteral(":created_at"), QDateTime::currentDateTime().toString(Qt::ISODate));

    if (!query.exec()) {
        m_lastError = QStringLiteral("保存练习记录失败：%1").arg(query.lastError().text());
        return false;
    }

    return true;
}

QList<PracticeRecord> DatabaseManager::fetchRecentPracticeRecords(int limit) const
{
    QList<PracticeRecord> records;
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral(R"SQL(
        SELECT pr.id, pr.question_id, q.title, q.category, pr.user_answer,
               pr.is_correct, pr.elapsed_seconds, pr.created_at
        FROM practice_records pr
        JOIN questions q ON q.id = pr.question_id
        ORDER BY pr.created_at DESC
        LIMIT :limit
    )SQL"));
    query.bindValue(QStringLiteral(":limit"), limit);

    if (!query.exec()) {
        m_lastError = QStringLiteral("读取练习记录失败：%1").arg(query.lastError().text());
        return records;
    }

    while (query.next()) {
        PracticeRecord record;
        record.id = query.value(QStringLiteral("id")).toInt();
        record.questionId = query.value(QStringLiteral("question_id")).toInt();
        record.questionTitle = query.value(QStringLiteral("title")).toString();
        record.category = query.value(QStringLiteral("category")).toString();
        record.userAnswer = query.value(QStringLiteral("user_answer")).toString();
        record.isCorrect = query.value(QStringLiteral("is_correct")).toInt() == 1;
        record.elapsedSeconds = query.value(QStringLiteral("elapsed_seconds")).toInt();
        record.createdAt = QDateTime::fromString(query.value(QStringLiteral("created_at")).toString(), Qt::ISODate);
        records << record;
    }

    return records;
}

StudySummary DatabaseManager::fetchStudySummary() const
{
    StudySummary summary;

    QSqlQuery totalQuery(m_database);
    if (totalQuery.exec(QStringLiteral("SELECT COUNT(*), COALESCE(SUM(is_correct), 0) FROM practice_records"))
        && totalQuery.next()) {
        summary.totalPractice = totalQuery.value(0).toInt();
        summary.correctPractice = totalQuery.value(1).toInt();
        if (summary.totalPractice > 0) {
            summary.accuracy = summary.correctPractice * 100.0 / summary.totalPractice;
        }
    }

    QSqlQuery diagnosisQuery(m_database);
    if (diagnosisQuery.exec(QStringLiteral("SELECT COUNT(*) FROM diagnosis_records")) && diagnosisQuery.next()) {
        summary.totalDiagnosis = diagnosisQuery.value(0).toInt();
    }

    QSqlQuery categoryQuery(m_database);
    if (categoryQuery.exec(QStringLiteral(R"SQL(
        SELECT q.category, COUNT(*) AS total_count, COALESCE(SUM(pr.is_correct), 0) AS correct_count
        FROM practice_records pr
        JOIN questions q ON q.id = pr.question_id
        GROUP BY q.category
        ORDER BY total_count DESC
    )SQL"))) {
        double lowestAccuracy = 101.0;
        while (categoryQuery.next()) {
            const QString category = categoryQuery.value(QStringLiteral("category")).toString();
            const int total = categoryQuery.value(QStringLiteral("total_count")).toInt();
            const int correct = categoryQuery.value(QStringLiteral("correct_count")).toInt();
            summary.categoryPracticeCount.insert(category, total);

            const double accuracy = total > 0 ? correct * 100.0 / total : 100.0;
            if (accuracy < lowestAccuracy) {
                lowestAccuracy = accuracy;
                summary.weakCategory = category;
            }
        }
    }

    return summary;
}

bool DatabaseManager::saveDiagnosisRecord(const QString &language,
                                          const QString &code,
                                          const QString &issue,
                                          const QString &result)
{
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral(R"SQL(
        INSERT INTO diagnosis_records(language, code, issue, result, created_at)
        VALUES(:language, :code, :issue, :result, :created_at)
    )SQL"));
    query.bindValue(QStringLiteral(":language"), language);
    query.bindValue(QStringLiteral(":code"), code);
    query.bindValue(QStringLiteral(":issue"), issue);
    query.bindValue(QStringLiteral(":result"), result);
    query.bindValue(QStringLiteral(":created_at"), QDateTime::currentDateTime().toString(Qt::ISODate));

    if (!query.exec()) {
        m_lastError = QStringLiteral("保存诊断记录失败：%1").arg(query.lastError().text());
        return false;
    }

    return true;
}

QList<DiagnosisRecord> DatabaseManager::fetchRecentDiagnosisRecords(int limit) const
{
    QList<DiagnosisRecord> records;
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral(R"SQL(
        SELECT id, language, code, issue, result, created_at
        FROM diagnosis_records
        ORDER BY created_at DESC
        LIMIT :limit
    )SQL"));
    query.bindValue(QStringLiteral(":limit"), limit);

    if (!query.exec()) {
        m_lastError = QStringLiteral("读取诊断记录失败：%1").arg(query.lastError().text());
        return records;
    }

    while (query.next()) {
        DiagnosisRecord record;
        record.id = query.value(QStringLiteral("id")).toInt();
        record.language = query.value(QStringLiteral("language")).toString();
        record.code = query.value(QStringLiteral("code")).toString();
        record.issue = query.value(QStringLiteral("issue")).toString();
        record.result = query.value(QStringLiteral("result")).toString();
        record.createdAt = QDateTime::fromString(query.value(QStringLiteral("created_at")).toString(), Qt::ISODate);
        records << record;
    }

    return records;
}

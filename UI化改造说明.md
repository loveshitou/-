# C6宿舍水电费分摊与账单系统 UI 化改造说明
## 从 V3.0 控制台版升级为视频同款 C++ GUI 可视化形态（双入口）

> 适用对象：CodeBuddy / 实现者  
> 基线版本：`D:\IOT` 下已完成的 V3.0 控制台版（11 个 `.c`、10 个 `.h`、`build/C6Billing.exe`）  
> 配套文档：`V3.0_修改说明.md`、`README.md`、`C6宿舍水电费分摊与账单系统_V3.0多宿舍与角色权限修改说明.docx`  
> 参考形态：`D:\IOT\2026-12-25 18-27-13.mkv` 中的深色科技风桌面 GUI 演示  
> 本文件是施工规格，**不直接改动现有文件**；CodeBuddy 按本文件新建 `ui/` 并添加 `extern "C"` 桥接。

---

## 0. TL;DR 施工摘要

1. **业务层零改动**：现有 9 个业务 `.c`（`model/auth/profile/record/billing/report/store` 等）原样复用；只给头文件加 `extern "C"` 宏保护。
2. **技术路线**：视频同款 C++ GUI —— Qt 6 Widgets + Qt Charts，**不使用 EasyX**（EasyX 只有绘图画布，没有表格/表单/图表控件）。
3. **双入口**：保留 `src/main.c`（控制台）与 `menu.c`/`ui_util.c`；新增 `ui/main.cpp` 作为 GUI 入口，两者共用同一份 `data/*.csv` 与 `data/backup/*.txt`。
4. **界面风格**：深色科技风 QSS + 左侧 11 项扁平导航 + 右侧系统说明面板 + 柱状图/饼图/折线图三类图表。
5. **权限单点**：界面只按角色隐藏菜单项，权限判定仍由业务层 `hasPermission` 完成，绝不另写一套。

---

## 1. 现状核查（CodeBuddy 已完成的基线）

| 项目 | 实测结果 | 对 UI 化的意义 |
| --- | --- | --- |
| 源码规模 | 2761 行（11 `.c` + 10 `.h`） | 业务层稳定，可直接复用 |
| UI 解耦 | `printf/scanf` 仅存在于 `menu.c`（125 处）与 `ui_util.c`（16 处）；其余业务 `.c` 零控制台 I/O | 只需替换这两层，无需改算法与存储 |
| 输出结构体 | `model.h` 已提供 `BillOut`、`RuleCompareOut`、`StatsOut` | 表格与图表的数据源已经就绪 |
| 业务能力 | V3.0 多宿舍、三角色、`present[31]`、缴费、算法对比、统计、CSV/txt 双写、V2 迁移 | 与视频功能基本一一对应 |
| 启动流程 | `src/main.c`：`migrateV2ToV3` → `loadAllFromCsv` → `showStartupNotice` → `showLoginMenu` → `freeAllData` | GUI 入口按同样顺序初始化与收尾 |

**不可动摇的不变式**：`src/model.c`、`auth.c`、`profile.c`、`record.c`、`billing.c`、`report.c`、`store.c` 七个业务实现文件**不得修改函数签名与业务逻辑**；只允许给头文件加 `extern "C"` 保护。

---

## 2. 技术路线与为什么不用 EasyX

- **采用**：C++ Qt 6 Widgets + Qt 6 Charts（视频配套文档写明底层为 C++ 开发，且深色科技风与三类图表用 Qt 可直接实现）。
- **不采用 EasyX**：EasyX 是绘图画布库，没有按钮、输入框、表格、下拉框、布局、滚动条、信号槽与图表控件。用它做本系统要手搓 1500~2500 行控件代码，且仅支持 Windows，反而不如 Qt 省事、也达不到视频效果。
- **不采用 Win32 API**：纯 C 可行但控件与 GDI 绘图工作量大，图表需全部自绘。
- **不采用 Web**：需要网络与前后端，超出课程设计范围。

---

## 3. 桥接方式与双入口工程配置

### 3.1 `extern "C"` 桥接（只改 8 个头文件，不改任何函数签名）

给 `model.h`、`auth.h`、`profile.h`、`record.h`、`billing.h`、`report.h`、`store.h`、`common.h`、`ui_util.h` 加统一保护，示例：

```c
#ifndef C6_AUTH_H
#define C6_AUTH_H
#ifdef __cplusplus
extern "C" {
#endif
/* 原有函数声明原样保留 */
unsigned int hashPassword(const char *plain);
int loginUser(const char *username, const char *pwd, User **outUser);
/* ... */
#ifdef __cplusplus
}
#endif
#endif
```

GUI 代码 `#include "common.h"`（或具体业务头）即可直接调用 C 函数；**GUI 不得 include `menu.h` 与 `ui_util.h`**。

### 3.2 建议目录结构

```
D:/IOT/
├── CMakeLists.txt                 【新增】双入口工程
├── include/                       【加 extern "C" 保护】9 个 .h
├── src/                           【业务 .c 零改动】+ main.c/menu.c/ui_util.c 控制台入口
├── ui/                            【新增】GUI 层
│   ├── main.cpp                   GUI 入口：QApplication + 初始化 + LoginDialog
│   ├── LoginDialog.h/.cpp/.ui     角色登录与注册
│   ├── MainWindow.h/.cpp/.ui      主框架：左侧导航 + QStackedWidget + 系统说明
│   ├── PageRooms.h/.cpp/.ui       宿舍管理
│   ├── PageMembers.h/.cpp/.ui     成员与个人电器管理
│   ├── PagePresence.h/.cpp/.ui    逐日在寝日历（31 格）
│   ├── PageReading.h/.cpp/.ui     抄表录入
│   ├── PageBills.h/.cpp/.ui       账单生成、查询与缴费
│   ├── PageCompare.h/.cpp/.ui     分摊算法对比
│   ├── PageCharts.h/.cpp/.ui      个人消耗与可视化分析（三类图表）
│   ├── dark.qss                   深色科技风样式表
│   └── resources.qrc              图标与样式资源（可选）
├── data/ 与 data/backup/          【不变】两入口共用
└── build/                         编译产物
```

### 3.3 CMakeLists.txt（双入口，可直接使用）

```cmake
cmake_minimum_required(VERSION 3.16)
project(C6Billing LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)

set(C6_CORE_SRCS
    src/model.c src/auth.c src/profile.c src/record.c
    src/billing.c src/report.c src/store.c)

add_library(c6core STATIC ${C6_CORE_SRCS})
target_include_directories(c6core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# 控制台版（原样保留）
add_executable(C6Billing_CLI src/main.c src/menu.c src/ui_util.c)
target_link_libraries(C6Billing_CLI PRIVATE c6core)

# GUI 版（新增）
file(GLOB C6_UI_SRCS ui/*.cpp)
file(GLOB C6_UI_UIS  ui/*.ui)
add_executable(C6Billing_GUI ${C6_UI_SRCS} ${C6_UI_UIS})
target_include_directories(C6Billing_GUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ui)
target_link_libraries(C6Billing_GUI PRIVATE c6core Qt6::Widgets Qt6::Charts)
```

编译命令（Qt 6 for MinGW）：

```bash
cmake -S D:/IOT -B D:/IOT/build -DCMAKE_PREFIX_PATH=<Qt6安装目录>/mingw_64
cmake --build D:/IOT/build --config Release
```

> 若未安装 Qt 6，可在 `.pro` 文件中等价实现，或改用 Qt 5 + `Qt5Charts`。

### 3.4 GUI 入口启动顺序（与 `src/main.c` 对齐）

```cpp
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QFile::setEncodingFunction(...);          // 如需兼容 GBK 可在此处理
    migrateV2ToV3(g_dataDir);
    int loadFailed = (loadAllFromCsv(g_dataDir) != 0);
    if (loadFailed) QMessageBox::warning(nullptr, "提示", "部分数据文件缺失，已按空表启动");
    LoginDialog login;
    if (login.exec() != QDialog::Accepted) { freeAllData(); return 0; }
    MainWindow w;
    w.show();
    int rc = app.exec();
    saveCsvAndBackup(g_dataDir);
    freeAllData();
    return rc;
}
```

---

## 4. 逐页面控件与 C 函数映射表（施工主清单）

| 页面 / 导航项 | 调用的 C 函数（签名以 `include/*.h` 为准） | 数据源结构体 | 主要 Qt 控件 | 权限 |
| --- | --- | --- | --- | --- |
| 登录与注册 | `loginUser`、`registerUser`、`findUser`、`hasPermission`、`selectActiveRoom` | `User* g_currentUser` | `QComboBox` 角色、`QLineEdit`、`QPushButton` | 全部角色 |
| 系统说明 / 首页 | `collectStats`、`listRooms` | `StatsOut` | `QLabel` 卡片、`QProgressBar` | 全部角色（按 scope 过滤） |
| 1 设置计费参数 | `setRoomConfig`、`findRoom` | `Room` | `QComboBox` 宿舍 + 三个 `QDoubleSpinBox` | ADMIN / MAINTAINER |
| 2 宿舍管理 | `listRooms`、`addRoom`、`updateRoom`、`deleteRoom` | `Room*[]` | `QTableWidget` + 表单对话框 | ADMIN / MAINTAINER |
| 3 成员与电器 | `findStudent`、`addStudent`、`deleteStudent`、`addAppliance`、`deleteAppliance` | `Student`、`Appliance` | `QTableWidget` + 子对话框 | ADMIN / MAINTAINER |
| 4 逐日在寝日历 | `setDailyPresence`、`setAllPresence`、`findStudent`、`expandPresence` | `Student.present[32]`、`daysPresent` | 31 个 `QToolButton` 网格 +「全在寝/全不在寝」 | ADMIN / MAINTAINER；MEMBER 仅本人 |
| 5 抄表录入 | `addReading`、`findReadingByMonth` | `Reading` | 表单 +「读取上月读数」按钮 | ADMIN / MAINTAINER |
| 6 账单生成与查询 | `generateBills`、`queryBillsByMonth`、`exportMonthReport` | `BillOut[]` | 月份/宿舍选择 + `QTableWidget` + 导出按钮 | 生成：ADMIN/MAINTAINER；查询：全部 |
| 7 缴费确认 | `markBillPaid`、`queryBillsByMonth` | `BillOut[]`（`paid`/`paidTime`） | 行内「确认缴费」按钮 + `QProgressBar` | ADMIN（全部）、MEMBER（仅本人）；MAINTAINER 禁止 |
| 8 算法对比 | `compareAllocationRules` | `RuleCompareOut[]` | `QTableWidget` + 差额高亮 + 文字解读 | 全部角色（按 scope 过滤） |
| 9 个人水电消耗 | `queryBillsByStudent`、`queryBillsByMonth` | `BillOut[]` | 成员下拉 + 柱状图 | 全部角色（按 scope 过滤） |
| 10 可视化分析 | `collectStats`、`queryBillsByMonth`、遍历 `g_bills`/`g_rooms` | `StatsOut`、`BillOut[]` | 柱状图 / 饼图 / 折线图 | 全部角色（按 scope 过滤） |
| 11 备份与恢复 | `backupAllToTxt`、`restoreAllFromTxt`、`saveCsvAndBackup` | — | 菜单动作 + `QMessageBox` 二次确认 | ADMIN / MAINTAINER |
| 12 切换当前宿舍 | `selectActiveRoom` | `g_activeRoomNo` | `QComboBox`，切换后刷新所有页面 | ADMIN / MAINTAINER；MEMBER 固定本宿舍 |

**权限统一处理**：所有写操作失败返回 `ERR_PERM_DENIED`（`-3`）或对应负错误码时，调用 `getPermissionErrorText(rc, buf, size)` 生成提示并用 `QMessageBox` 显示；菜单显隐参考 `hasPermission(g_currentUser, perm)`，但**不得省略业务层校验**。

---

## 5. QSS 深色科技风配色方案（照视频风格）

写入 `ui/dark.qss`，在 `main.cpp` 中 `QFile qss(":/dark.qss"); app.setStyleSheet(qss.readAll());`。

| 用途 | 色值 | 说明 |
| --- | --- | --- |
| 主背景 | `#0B1220` | 深蓝黑底 |
| 面板/卡片 | `#111C2E` | 左侧导航、表格容器 |
| 边框与分割线 | `#1E3A5F` | 细线 1px |
| 主强调色 | `#00E5FF` | 青色：选中项、标题、按钮悬停 |
| 辅强调色 | `#7C4DFF` | 紫色：图表次系列 |
| 主文字 | `#E6F1FF` | 标题与正文 |
| 次文字 | `#8FA8C8` | 说明、提示 |
| 成功 / 已缴 | `#00E676` | 绿色 |
| 警告 / 未缴 | `#FFB300` | 琥珀色 |
| 危险 / 错误 | `#FF4081` | 粉红色 |

布局：窗口 1280×800 起，左侧 220px 导航（顶部系统标题 + 11 项导航 + 底部退出），右侧 `QStackedWidget` 页面区，顶部显示当前用户、角色与当前宿舍，首页右侧常驻「系统说明」卡片。

---

## 6. 三类图表的数据来源（Qt Charts）

| 图表 | 类型 | 数据来源 | 取数方式 |
| --- | --- | --- | --- |
| 各宿舍/各成员费用 | `QBarChart` 柱状图 | `BillOut[]` | 按 `roomNo` 或 `id` 聚合 `totalCents`，转为元 |
| 当月水电构成 | `QPieChart` 饼图 | `StatsOut.totalWaterCents` / `totalElecCents` | 两项占比，显示百分比 |
| 近 6 个月费用走势 | `QLineChart` 折线图 | `BillOut[]` / `g_readings` | 按 `month` 排序取最近 6 个月，汇总水费与电费两条折线 |

图表配色与 QSS 一致（青 `#00E5FF`、紫 `#7C4DFF`、绿 `#00E676`），无数据时显示空态提示，不画空图。**所有图表数据均来自现有 C 输出结构体，不需要扩展结构体或新增计算函数。**

> 视频中的「扫码确认在校」为模拟交互：若实现，仅做一个按钮模拟切换当天在寝状态（调用 `setDailyPresence`），并在说明中注明无硬件对接。

---

## 7. 四阶段施工顺序与阶段验收

| 阶段 | 任务 | 验收点 |
| --- | --- | --- |
| **0 桥接打通** | 给 9 个 `.h` 加 `extern "C"`；写 `CMakeLists.txt`；最小 `ui/main.cpp` 调 `migrateV2ToV3`、`loadAllFromCsv`、`loginUser` | `C6Billing_CLI` 与 `C6Billing_GUI` 均编译通过；GUI 能登录并读到 CSV 数据 |
| **1 框架与登录** | `LoginDialog`、`MainWindow` 左侧导航 + `QStackedWidget`、`dark.qss`、系统说明、宿舍与成员页 | 三角色登录后菜单按权限显隐；GUI 与 CLI 交替打开同一 `data/` 数据一致 |
| **2 核心业务页** | 在寝日历、抄表录入、账单生成与查询、缴费确认与进度条、算法对比 | TC-14~TC-21 在 GUI 上逐项通过；日历点击后 `present[day]` 与账单同步 |
| **3 图表与收尾** | 三类图表、导出报表、备份恢复、切换宿舍、回归测试 | 柱状/饼/折线图与表格数据一致；TC-08 基准算例（11200 分）与 TC-22 迁移通过 |

每个阶段结束都要执行一次 `C6Billing_CLI` 与 `C6Billing_GUI` 的交叉回归，防止界面层破坏业务数据。

---

## 8. 编码与兼容约束

1. **CSV 编码**：现有 `data/*.csv` 为 UTF-8 BOM、`data/backup/*.txt` 为 UTF-8。Qt 读写须兼容 BOM（首行以 `\xEF\xBB\xBF` 开头），导出 CSV 保持 UTF-8 BOM 以便 Excel 正常显示中文。
2. **权限单点**：`hasPermission` / `checkMemberScope` 是唯一权限依据；UI 隐藏菜单只为友好，不得作为安全边界。
3. **错误码映射**：用 `getPermissionErrorText` 或 `menu.c` 中的错误码表统一提示，不在 GUI 里另造错误文案体系。
4. **业务不搬迁**：禁止把重量计算、最大余数法、权限判断、CSV 解析写进 Qt 槽函数；槽函数只做「收集输入 → 调 C 函数 → 刷新视图」。
5. **数据目录**：沿用 `g_dataDir`，GUI 不另设路径，保证双入口共用同一份数据。

---

## 9. 回归验收清单

| 编号 | 验收项 | 标准 |
| --- | --- | --- |
| TC-08 | V2.2 基准算例 | 4 人 2026-12，水 4000 分 + 电 7200 分，分摊 3604/3199/0/4397 分，合计 11200 分，每人误差 < 1 分 |
| TC-14~TC-23 | V3.0 多宿舍与权限用例 | 见 `V3.0_修改说明.md` 第 7 节，全部通过 |
| TC-UI-01 | 双入口互通 | CLI 生成账单后 GUI 立即可见；GUI 缴费后 CLI 查询状态一致 |
| TC-UI-02 | 权限显隐 | 成员看不到参数/抄表/备份入口；维护者看不到缴费入口 |
| TC-UI-03 | 31 格日历 | 点击某日切换在寝标记，`daysPresent` 与账单重算同步 |
| TC-UI-04 | 三类图表 | 柱状/饼/折线图数据与 `BillOut`/`StatsOut` 一致，空数据有提示 |
| TC-UI-05 | 深色主题 | 全页面无浅色控件残留，中文无乱码，窗口缩放无严重错位 |

---

## 10. 给 CodeBuddy 的实现提示词（可直接粘贴）

> 请按 `D:/IOT/UI化改造说明.md` 将现有 V3.0 控制台版升级为视频同款 C++ GUI 可视化版本，并保留控制台版形成双入口。要求：① 现有 `src/` 下 7 个业务 `.c`（model/auth/profile/record/billing/report/store）零改动复用，只给 9 个 `.h` 加 `#ifdef __cplusplus extern "C" { #endif` 保护，不改任何函数签名；② 采用 Qt 6 Widgets + Qt 6 Charts，不使用 EasyX；新增 `ui/` 目录与 `CMakeLists.txt`，同时构建 `C6Billing_CLI` 与 `C6Billing_GUI` 两个可执行程序，共用 `data/*.csv` 与 `data/backup/*.txt`；③ GUI 入口按 `src/main.c` 顺序调用 `migrateV2ToV3`、`loadAllFromCsv`、`loginUser`、`saveCsvAndBackup`、`freeAllData`；④ 按文档第 4 节逐页面实现登录、系统说明、宿舍管理、成员与电器、31 格在寝日历、抄表录入、账单与缴费、算法对比、个人消耗、可视化分析、备份恢复、切换宿舍共 12 个界面，控件与 C 函数映射严格对应；⑤ 按第 5 节 `dark.qss` 做深色科技风，按第 6 节用 Qt Charts 实现柱状图/饼图/折线图，数据全部来自 `BillOut`/`RuleCompareOut`/`StatsOut`；⑥ 权限由业务层 `hasPermission`/`checkMemberScope` 单点判定，UI 仅按角色隐藏菜单，错误提示用 `getPermissionErrorText`；⑦ 槽函数只收集输入、调用 C 函数、刷新视图，禁止把业务逻辑搬进 GUI；⑧ 兼容 UTF-8 BOM 的 CSV；⑨ 完成后编译两个目标并逐项验证第 9 节 TC-08、TC-14~TC-23、TC-UI-01~TC-UI-05，给出编译命令与自测结果。

---

## 11. 风险与边界

1. **学习成本**：需要补 C++ 基础语法、信号槽与 Qt 布局，约 2~3 周；但业务核心已稳定，风险集中在界面层。
2. **二维码/扫码**：视频中的「扫码确认在校」为模拟交互，无硬件对接；答辩时须如实说明。
3. **安全边界**：密码散列与角色校验均为教学级单机实现，不作为真实安全机制。
4. **版本兼容**：GUI 与 CLI 共用同一份数据文件，避免同时运行两个进程写同一 CSV；演示时先关闭一方再打开另一方。

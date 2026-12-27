# C6宿舍水电费分摊与账单系统（V3.0）

面向大学二年级物联网专业课程设计的单机版 C 语言项目。V3.0 在 V2.2 基础上引入**多宿舍**、**三角色权限**、**缴费闭环**、**算法对比**与 **UI 解耦**，为后续 GUI 形态直接替换界面层铺路。无数据库、无网络、无第三方库，控制台交互，CSV 表格落盘 + txt 备份。

## 1. 文档清单

| 文件 | 用途 |
| --- | --- |
| `V3.0_修改说明.md` / `..._V3.0多宿舍与角色权限修改说明.docx` | **当前实现规格**：多宿舍、角色权限、新接口与数据表、迁移与验收用例 |
| `C6宿舍水电费分摊与账单系统_需求规格与概要设计_V2.2.docx` | V2.2 基线：需求、数据结构、最大余数法、基准算例 |
| `C6宿舍水电费分摊与账单系统_需求分析文档.docx` | 独立 SRS：FR-00~FR-08、计算口径、测试用例 |
| `C6宿舍水电费分摊与账单系统_模块划分文档.docx` | V2.2 模块划分与函数接口详表 |
| `README.md` | 本文件：实现入口与验收清单 |

## 2. 技术约束

- 语言：C99 / ANSI C 标准库；控制台 VT 着色仅调用 Windows `SetConsoleMode`（`<windows.h>`，非第三方库）。
- 界面：启动先进入登录注册菜单（1 登录 / 2 注册 / 0 退出），登录后进入**扁平化管理主菜单**（1~13 按角色动态过滤，0 退出登录）；数字与显示内容黄色、选项绿色；执行后清屏重绘，不暂停滚屏。
- 数据：多宿舍共享数据；密码存教学级 32 位散列（`%08X`），不明文落盘；权限为教学级门禁。
- 落盘：7 个 CSV 主文件 + `backup/` 下 7 个同名 txt 备份，每次关键修改双写；支持手动备份与从备份恢复。
- 金额：内部统一 `long long` 整数「分」，仅输出时格式化为元；尾差采用最大余数法，逐池守恒、每人误差 < 1 分。
- UI 解耦：`common.h` 为兼容头，实际拆为 `model.h/.c`（纯数据模型）与 `ui_util.h/.c`（输入显示工具）；除 `menu.c` 与 `ui_util.c` 外，业务模块只返回错误码或填充输出结构体，禁止直接 `printf/scanf`。

## 3. 角色与权限

| 角色 | 取值 | 权限 |
| --- | --- | --- |
| 管理员 `ROLE_ADMIN` | 0 | 全部权限，含任意账单缴费确认、宿舍管理、备份恢复 |
| 宿舍成员 `ROLE_MEMBER` | 1 | 仅本宿舍只读 + 本人在寝标记 + 本人缴费；用户名须为本人学号 |
| 系统维护者 `ROLE_MAINTAINER` | 2 | 数据维护、账单生成、备份恢复与查看全部；**不可缴费确认** |

统一入口 `hasPermission(const User*, Permission)`；成员数据隔离由 `checkMemberScope()` 在业务层强制校验，越权返回 `ERR_PERM_DENIED = -3`，界面只作友好隐藏。业务函数统一错误码：`0` 成功 / `-1` 记录不存在或月份非法 / `-2` 参数非法或重复 / `-3` 无权限 / `-4` 写盘失败（新增函数按 V3.0 说明第 3.2 节）。

## 4. 主要接口与文件

| 模块 | 文件 | 主要函数 |
| --- | --- | --- |
| 数据模型 | `model.h/.c` | `findRoom`、`findStudent`、`findReadingByMonth(roomNo,month)`、`freeAllData` |
| 界面工具 | `ui_util.h/.c` | `initConsoleUI`、`readInt/readDouble/readLine`、`formatMoney`、`getPermissionErrorText` |
| 兼容头 | `common.h` | `#include "model.h"` + `#include "ui_util.h"` |
| 存储 | `store.h/.c` | `loadAllFromCsv`、`saveCsvAndBackup`、`backupAllToTxt`、`restoreAllFromTxt`、`migrateV2ToV3` |
| 账号权限 | `auth.h/.c` | `registerUser(...,role,roomNo)`、`loginUser(...,outUser)`、`hasPermission`、`selectActiveRoom`、`checkMemberScope` |
| 宿舍档案 | `profile.h/.c` | `setRoomConfig`、`addRoom/updateRoom/deleteRoom`、`addStudent/deleteStudent`、`addAppliance/deleteAppliance` |
| 抄表在寝 | `record.h/.c` | `addLeaveSpan`、`deleteLeaveSpan`、`addReading(roomNo,month,...)`、`expandPresence`、`setDailyPresence`、`setAllPresence` |
| 计费缴费 | `billing.h/.c` | `cmpRemainder`、`allocateByLargestRemainder`、`generateBills(roomNo,month)`、`markBillPaid`、`compareAllocationRules` |
| 查询统计 | `report.h/.c` | `queryBillsByMonth`、`queryBillsByStudent`、`exportMonthReport`、`listRooms`、`collectStats` |
| 调度 | `menu.h/.c`、`main.c` | `readMenuChoice`、`showLoginMenu`、`showMainMenu`、`main` |

关键结构体：`Room`（替代 `RoomConfig`）、`User`/`Student`/`Reading`/`Bill` 均含 `roomNo`；`Bill` 含 `paid` 与 `paidTime[20]`；输出结构体 `BillOut`、`RuleCompareOut`、`StatsOut`。

## 5. 数据表格式（UTF-8 BOM CSV，竖线 txt 备份）

| 文件 | 列 |
| --- | --- |
| `accounts.csv` | 用户名,密码散列,角色,所属宿舍 |
| `config.csv` | 房间号,楼栋,床位数,水单价,电单价,公共占比 |
| `students.csv` | 学号,姓名,床位号,宿舍号 |
| `appliances.csv` | 学号,电器名称,功率W,日均小时 |
| `leaves.csv` | 月份,学号,起始日,结束日 |
| `readings.csv` | 宿舍号,月份,水表上月,水表本月,电表上月,电表本月 |
| `bills.csv` | 宿舍号,月份,学号,姓名,在宿天数,水费分,公共电费分,个人电器电费分,合计分,缴费状态,缴费时间 |

抄表主键 `(roomNo, month)`，账单主键 `(roomNo, month, id)`；学号保持全校唯一。旧 V2.2 数据在启动时自动调用 `migrateV2ToV3()` 迁移：旧文件备份为 `*.csv.v2`，默认宿舍 `C601,C6栋,6`，旧账号统一为管理员、账单为未缴。`tests/v2_sample/` 保留了 V2.2 样例数据供迁移验证。

## 6. 编译与运行

```bash
gcc -std=c99 -Wall -Wextra -Iinclude src/*.c -o build/C6Billing.exe
./build/C6Billing.exe
```

预置模拟数据（2026-07~2026-12，8 间宿舍、32 名学生、85 件电器、48 条抄表、192 条账单）：
- 管理员 `admin / 123456`；系统维护者 `maintainer / 123456`
- 全部已建档学号均为宿舍成员账号，密码均为 `123456`（如 `S1`、`S2`、`T1`、`S11`、`T31`）
- 宿舍分组：`C601~C604`（C6栋）+ `B201~B204`（B2栋）；C601 即 V2.2 基准算例（4 人、11200 分），B201 为 2 人宿舍（6600 分），其余 6 间为扩展算例
- 「成员与电器」页提供总功率、日均耗电、月预估用电与预估个人电费（与账单私人电费池同口径）、宿舍汇总 KPI 及选中成员电器明细

## 7. 菜单功能（扁平化，按角色动态过滤）

1 设置指定宿舍计费参数 · 2 宿舍管理 · 3 学生档案 · 4 个人电器 · 5 离宿区间与在寝标记 · 6 月度抄表 · 7 生成当月账单 · 8 查询账单与导出报表 · 9 缴费确认 · 10 算法对比与统计 · 11 立即备份到 txt · 12 从 txt 备份恢复 · 13 切换当前宿舍 · 0 退出登录。

选项 10 并排输出「按日分摊 / 平均分摊 / 加权分摊」三套金额与差额，三套总额均守恒，并展示缴费进度统计。

## 8. 基准算例与验收

C601 2026-12（4 人，水 4000 分、电费 7200 分，公共与个人电器池各 3600 分）：

| 成员 | 在宿天数 | 电器权重 K | 水费(分) | 公共电费(分) | 个人电器电费(分) | 合计(分) |
| --- | --- | --- | --- | --- | --- | --- |
| S1 张三 | 31 | 13578 | 1531 | 1378 | 695 | 3604 |
| S2 李四 | 24 | 18480 | 1185 | 1067 | 947 | 3199 |
| S3 王五 | 0 | 0 | 0 | 0 | 0 | 0 |
| S4 赵六 | 26 | 38220 | 1284 | 1155 | 1958 | 4397 |
| **合计** | 81 | 70278 | **4000** | **3600** | **3600** | **11200** |

新增验收用例 TC-14~TC-23 见 `V3.0_修改说明.md` 第 7 节（三角色登录、权限拦截、成员数据隔离、多宿舍独立结算、缴费闭环、算法对比、逐日在寝、V2.2 迁移、删除非空宿舍拦截）。

## 9. 常见坑

- 中文乱码：数据文件统一 UTF-8 BOM，程序启动时 `chcp 65001`。
- 成员账号用户名必须是本人学号，否则无法匹配本人账单与在寝标记。
- 直接修改 CSV 后如需生效，可执行「12 从 txt 备份恢复」重新同步，或重启程序。
- 用 `double` 累加金额会产生误差，内部一律以整数「分」运算。

## 10. GUI 可视化版（Qt 6 Widgets + Charts，双入口）

在 V3.0 控制台版基础上新增 C++ Qt 6 图形界面，业务层零改动复用：10 个头文件统一加 `#ifdef __cplusplus extern "C" { #endif` 保护（`markBillPaid` 形参 `operator` 因与 C++ 关键字冲突改名为 `opUser`，签名类型不变）。

**工具链（已安装在本机工作区内）**
- Qt 6.8.3（Widgets + Charts）：`Qt/6.8.3/mingw_64`
- 配套 MinGW 13.1.0 编译器：`Qt/Tools/mingw1310_64/bin`（必须与 Qt 官方构建同版本，避免 C++ ABI 冲突导致崩溃）
- 运行库与平台插件已打包到 `build/bin`

**编译与产物**
```bash
bash build_gui.sh
# 生成 build/bin/C6Billing_CLI.exe 与 build/bin/C6Billing_GUI.exe
```
也可使用 `CMakeLists.txt`（若本机装有 CMake）。运行任一入口时工作目录须为 `D:/IOT`，且不要同时运行两个进程写同一份 `data/`。

**VS Code + C/C++ 插件**
- `.vscode/c_cpp_properties.json`：IntelliSense 指向 MinGW 13.1 与 Qt 6.8.3 全部头文件；
- `.vscode/settings.json`：C/C++ 插件默认编译器与 includePath，排除 `Qt/` 与 `.tools/` 扫描；
- `.vscode/tasks.json`：`Ctrl+Shift+B` 调用 `build_gui.sh` 构建双入口；
- `.vscode/launch.json`：`F5` 可选择调试 `C6Billing GUI (Qt 6)` 或 `C6Billing CLI (控制台)`，均带 MinGW 13.1 gdb 与 Qt 运行库 PATH。

**GUI 界面**（`ui/` 下深色科技风 QSS + 11 项左侧导航）：系统说明与缴费总览、计费参数设置、宿舍管理、成员与电器、31 格逐日在寝日历、月度抄表、账单生成与缴费确认、三规则算法对比、个人消耗柱状图、可视化分析（柱状/饼/折线三类 Qt Charts）、备份恢复与切换宿舍。权限仍由业务层 `hasPermission`/`checkMemberScope` 单点判定，界面仅按角色隐藏菜单；所有图表数据来自 `BillOut`/`StatsOut`，无业务逻辑搬入 GUI 槽函数。

界面图标采用 58 个统一风格的 24×24、1.8px 圆角线宽 SVG 线性矢量图标（`ui/icons/*.svg` + `ui/resources.qrc` + `Qt6Svg`），导航三色状态（常态 `#8FA8C8` / 选中 `#00E5FF`）、角色卡与 KPI 语义图标均已接入；运行库随发布包附带 `Qt6Svg.dll` 与 `imageformats/qsvg.dll`，高分屏不模糊、不依赖外部字体或 Emoji。

**V3.1 风格对齐与安全修复**：`ui/chart_style.h` 统一图表色板与渐变，`PageCharts` 升级为「4 KPI + 宿舍/月份 `< >` 控制栏 + 5 页签大图（三池堆叠柱、空心环形图、近 6 月三折线、宿舍横向对比、在宿天数与费用双轴）+ 底部守恒条与专属解读」；`PagePersonal` 同步改水/电堆叠柱。业务层新增 `collectMonthlyTrend`、`collectRoomSummary`、`updateReading`，并修复全员离宿日按日分摊守恒、`__int128` 精确整数余数、备份恢复悬垂指针、抄表修改权限、禁止自助注册管理员、原子写盘与 `StatsOut` 整数化；内置 2026-07~12 共 12 条抄表、36 条账单，`C601 2026-12` 基准算例仍为 11200 分。

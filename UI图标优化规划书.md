# C6宿舍水电费分摊与账单系统 UI 图标优化规划书
## 从「数字前缀 + 纯文字按钮」升级为统一线性矢量图标体系

> 适用对象：CodeBuddy / 实现者  
> 当前基线：`D:\IOT\ui\` 19 个文件 2521 行；`dark.qss` 228 行深色科技风样式  
> 本文件是规划，不修改任何代码；实施时业务核心 `src/` 与 `include/` 保持零改动。

---

## 0. TL;DR 核心结论

1. **诊断结果**：当前代码里没有 `QIcon`、没有 `.svg/.png/.qrc`、没有图标字体，所谓「图标」其实是导航的 `01`~`11` 数字前缀、角色卡片的两行文字和 KPI 卡片的顶部色条——因此看起来像「带编号的纯文本菜单」，不够精致。
2. **推荐方案**：采用 **SVG 线性矢量图标 + Qt6Svg + Qt 资源系统（qrc）**，统一 24×24 网格、1.8px 线宽、青/灰/白三色状态版本；不推荐 Emoji、不推荐 PNG 位图、不推荐系统自带 QStyle 图标。
3. **改造范围**：新增 `ui/icons/` 与 `ui/resources.qrc`，`CMakeLists.txt` 加 `Qt6::Svg`；`MainWindow`、`LoginDialog`、`PageHome`、`PageBills`、`PageCharts` 及各按钮页设置 `setIcon`，并微调 `dark.qss` 的间距与对齐。
4. **验收**：任意缩放不模糊、深浅状态颜色与主题一致、中文与图标对齐无错位、原有功能与 TC-08（11200 分）回归全部通过。

---

## 1. 现状核查：为什么现在的「图标」显得丑

| 位置 | 当前实现（实读代码） | 视觉问题 |
| --- | --- | --- |
| 左侧导航 | `"01  系统说明"` ~ `"11  备份与切换宿舍"`，`QPushButton#navBtn` 纯文字 | 没有图形符号，数字前缀像目录而非图标，选中态只有左边一条 3px 青线 |
| 登录页角色卡片 | `roleCard` 按钮内两行文字（如「宿舍成员\nMEMBER · 在寝与缴费」） | 三张卡片只有文字，缺少角色识别图形，视觉重量不足 |
| 首页 / 账单 / 图表 KPI 卡 | `kpiCard` 顶部 2px 彩条 + `kpiValue` 大数字 + `kpiLabel` | 缺少与指标对应的语义图标，卡片辨识度弱 |
| 各页面操作按钮 | 「生成账单」「导出报表」「立即备份」「打开 data 目录」等纯文字 | 工具栏感不足，按钮密集时扫描效率低 |
| 资源文件 | 项目中**无** `resources.qrc`、无 `.svg/.png/.ico` | 尚未建立图标资产与统一管理方式 |

**根因**：不是颜色难看，而是**没有图标体系**——用文本编号和色条顶替了图标的位置。

---

## 2. 方案选型对比

| 方案 | 做法 | 优点 | 缺点 | 结论 |
| --- | --- | --- | --- | --- |
| **A. SVG 线性矢量 + Qt6Svg + qrc（推荐）** | 自己绘制或选用开源线性图标 SVG，编入 `resources.qrc`，按状态提供灰/白/青三色版本 | 任意分辨率清晰、颜色与深色主题完全统一、无外部字体依赖、可随源码提交、课程设计可解释 | 需新增约 20 个小 SVG 文件与少量 `setIcon` 代码 | **采用** |
| B. 图标字体（Remix Icon / Font Awesome） | 引入 `.ttf`，按钮文字用 Unicode 私有码点 | 一个文件覆盖全部图标、改色只需改字体色 | 需分发字体文件、跨平台字体回退风险、答辩解释成本高 | 可选备选 |
| C. `QApplication::style()->standardIcon()` | 调用系统标准图标 | 零资源、零额外代码 | 风格是 Windows 原生图标，与深色科技风不搭，且不同系统不一致 | 不推荐 |
| D. Emoji / Unicode 符号（★ ◆ ⚙ 等） | 直接写进按钮文字 | 最省事 | 各系统/字体渲染差异极大，彩色 Emoji 与深色霓虹风冲突，**这往往就是「丑」的直接来源** | **明确不用** |
| E. PNG 位图 | 准备 16/24/32px PNG | 简单直观 | 高分屏模糊、多套尺寸维护麻烦、不能动态换色 | 不推荐 |

---

## 3. 图标视觉规范（统一设计口径）

| 维度 | 规范 |
| --- | --- |
| 网格与线宽 | 24×24 画布，主体在 20×20 内，线宽 `1.8px`，`stroke-linecap="round"`、`stroke-linejoin="round"`，无填充（线性图标） |
| 展示尺寸 | 导航 20×20；按钮 16×16；角色卡片 28×28；KPI 卡片 18×18；窗口标题徽标 22×22 |
| 配色状态 | 常态 `#8FA8C8`（次文字灰蓝）；悬浮 `#E6F1FF`；选中/主色 `#00E5FF`；成功 `#00E676`；警告 `#FFB300`；危险 `#FF4081` |
| 着色方式 | Qt 的 QSS 不支持按状态改 SVG 颜色，因此每个图标按需提供 `gray` / `white` / `cyan` 三份（或仅对导航与角色卡做三色，其余单色），在代码里按状态 `setIcon` |
| 图标与文字间距 | 按钮 `padding-left: 12px`，图标与文字间距约 8px；导航项图标统一左对齐、文字左对齐 |
| 风格统一 | 全部线性、无阴影、无渐变、无立体感，与 `dark.qss` 的扁平科技风一致 |

---

## 4. 图标清单与落地位置

### 4.1 左侧导航 11 项（核心改造）

| 导航项 | 建议语义图形 | 资源名（示例） | 常态/选中色 |
| --- | --- | --- | --- |
| 01 系统说明 | 信息圆圈 `i` | `nav_info` | gray / cyan |
| 02 设置计费参数 | 滑杆/齿轮 | `nav_sliders` | gray / cyan |
| 03 宿舍管理 | 建筑/门牌 | `nav_building` | gray / cyan |
| 04 成员与电器 | 双人+插头 | `nav_users` | gray / cyan |
| 05 逐日在寝日历 | 日历格 | `nav_calendar` | gray / cyan |
| 06 月度抄表录入 | 水表/仪表盘 | `nav_meter` | gray / cyan |
| 07 账单生成与缴费 | 票据/账单 | `nav_receipt` | gray / cyan |
| 08 算法对比 | 天平/对比柱 | `nav_compare` | gray / cyan |
| 09 个人水电消耗 | 单人柱状图 | `nav_user_chart` | gray / cyan |
| 10 可视化分析 | 饼图/折线 | `nav_chart` | gray / cyan |
| 11 备份与切换宿舍 | 数据库/硬盘 | `nav_database` | gray / cyan |

> 改造后可去掉 `"01  "` 数字前缀，或把序号改为 `QLabel` 小号灰字放在右侧，避免「数字 + 文字」挤占图标位置。

### 4.2 登录页 3 张角色卡片 + 品牌徽标

| 位置 | 建议图形 | 颜色 |
| --- | --- | --- |
| 标题区品牌徽标 | 宿舍楼 + 闪电/水滴组合 | `#00E5FF` |
| 宿舍成员卡片 | 单人轮廓 | gray / cyan |
| 系统维护者卡片 | 扳手/工具 | gray / purple |
| 管理员卡片 | 盾牌/钥匙 | gray / green |

### 4.3 KPI 卡片与操作按钮

| 位置 | 建议图形 | 颜色 |
| --- | --- | --- |
| 水费 KPI | 水滴 | `#00E5FF` |
| 电费 KPI | 闪电 | `#7C4DFF` |
| 缴费进度 KPI | 圆形进度/对勾 | `#00E676` |
| 账单总额 KPI | 货币/票据 | `#FFB300` |
| 生成账单 / 导出报表 / 查询 | 加号 / 下载 / 搜索 | `#00E5FF` |
| 确认缴费 / 立即备份 | 对勾 / 存档 | `#00E676` |
| 删除 / 从备份恢复 | 垃圾桶 / 回滚箭头 | `#FF4081` |
| 打开 data 目录 / 切换宿舍 | 文件夹 / 切换箭头 | `#00E5FF` |

---

## 5. 具体改造清单（按文件）

| 步骤 | 文件 | 改动 |
| --- | --- | --- |
| 1 | `ui/icons/*.svg`（新增） | 按第 4 节清单放入统一风格的 SVG 线性图标，导航与角色卡提供 gray/white/cyan 三色版 |
| 2 | `ui/resources.qrc`（新增） | `<RCC><qresource prefix="/icons">` 汇总全部 SVG |
| 3 | `CMakeLists.txt` | `find_package(Qt6 REQUIRED COMPONENTS Widgets Charts Svg)`；`target_link_libraries(C6Billing_GUI PRIVATE ... Qt6::Svg)`；`file(GLOB C6_UI_QRC ui/*.qrc)` 加入 `add_executable` |
| 4 | `ui/main.cpp` | 若图标放入 qrc，无需额外路径处理；若用外部文件则加载 `:/icons/...` |
| 5 | `ui/MainWindow.cpp` | 导航按钮 `setIcon(QIcon(":/icons/nav_xxx_gray.svg"))`、`setIconSize(QSize(20,20))`；在 `onNavClicked` 或 `QButtonGroup::idClicked` 中切换选中项图标为 cyan、其余还原 gray；窗口图标 `setWindowIcon` |
| 6 | `ui/LoginDialog.cpp` | 标题区加品牌徽标；3 张 `roleCard` 加 28×28 图标，选中态换色；`setWindowIcon` |
| 7 | `ui/PageHome.cpp`、`PageBills.cpp`、`PageCharts.cpp` | KPI 卡片左侧或右上角加 18×18 语义图标；主要操作按钮加 16×16 图标 |
| 8 | `ui/PageMembers.cpp`、`PageRooms.cpp`、`PageReading.cpp`、`PagePresence.cpp`、`PageSystem.cpp` | 新增/修改/删除/保存/备份/打开目录等按钮加对应图标 |
| 9 | `ui/dark.qss` | 调整 `QPushButton`/`#navBtn`/`#roleCard` 的 `padding-left` 与 `spacing` 使图文对齐；去掉导航数字前缀相关间距；统一 `QToolButton#dayCell` 选中态图标或色块 |
| 10 | `build/bin/` | 确保 `Qt6Svg.dll` 随 GUI 可执行文件拷贝（CMake `POST_BUILD` 增加一行） |

---

## 6. 验收标准

| 类别 | 标准 |
| --- | --- |
| 清晰度 | 100% / 125% / 150% DPI 缩放及窗口最大化下图标无锯齿、无模糊 |
| 一致性 | 全部图标为同一线性风格与线宽；无 Emoji、无 PNG 位图、无系统原生图标混用 |
| 状态正确 | 导航选中项为 `#00E5FF`、未选中为 `#8FA8C8`；角色卡选中态变色；禁用按钮图标变灰 |
| 对齐 | 图标与文字垂直居中、左对齐一致；导航项高度无跳动 |
| 功能回归 | CMake 双目标编译通过（含 `Qt6Svg.dll`）；TC-08 基准算例（11200 分）、TC-14~TC-23、TC-UI-01~05 全部通过 |
| 业务零改动 | `src/` 下 7 个业务 `.c` 与 `include/` 下 9 个 `.h` 保持不变 |

---

## 7. 给 CodeBuddy 的实现提示词（可直接粘贴）

> 请按 `D:/IOT/UI图标优化规划书.md` 优化 C6 宿舍水电费系统的图标展示，**不修改 `src/` 业务核心与 `include/` 头文件**。当前界面没有任何 QIcon 或图标资源，导航用「01~11」数字前缀、角色卡与 KPI 卡只有文字和色条，显得生硬。要求：① 采用 SVG 线性矢量图标 + Qt6Svg + `resources.qrc`（不使用 Emoji、PNG 位图或系统 QStyle 图标），统一 24×24 网格、1.8px 圆角线宽、青/灰/白三色状态；② 按第 4 节清单新增 `ui/icons/*.svg` 与 `ui/resources.qrc`，在 `CMakeLists.txt` 中增加 `Qt6::Svg` 组件并将 `Qt6Svg.dll` 拷入 `build/bin/`；③ 在 `MainWindow.cpp` 为 11 个导航项设置 `setIcon`/`setIconSize(20,20)` 并在选中切换时切换 gray/cyan 图标，去掉或弱化数字前缀；④ 在 `LoginDialog.cpp` 增加品牌徽标与 3 张角色卡片图标（28×28）；⑤ 在 `PageHome`/`PageBills`/`PageCharts` 的 KPI 卡片加 18×18 语义图标，在各页面操作按钮加 16×16 图标；⑥ 调整 `dark.qss` 的 padding 与对齐保证图文整齐。完成后编译 `C6Billing_CLI` 与 `C6Billing_GUI`，验证图标在高分屏不模糊、状态换色正确，并跑通 TC-08 基准算例（11200 分）与三角色权限回归，给出编译与自测结果。

---

## 8. 边界提醒

1. **不引入外部二进制字体**：SVG 方案可随源码完整提交，避免答辩机器上字体缺失导致图标变成方块。
2. **不使用 Emoji**：Windows、Linux、不同字体下 Emoji 样式差异大，彩色 emoji 与深色霓虹主题冲突，是图标显丑的常见原因。
3. **状态换色用多份 SVG 而非 QSS 改色**：Qt 的 QSS 不支持动态给 SVG 重新着色，多色版本最稳定；若想减少文件数，可只对导航与角色卡做三色，其余按钮用单色。
4. **图标只是锦上添花**：核心业务与数据模型不动，任何改动完成后都以基准算例 11200 分与权限回归为准。

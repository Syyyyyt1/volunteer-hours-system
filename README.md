# 志愿时长管理系统

> C++ 课程大作业 · 小组成员：李泽楷、沈亿涛

本项目使用 C++17 与 Win32 API 开发，用面向对象方法管理志愿者、志愿活动和服务时长。
系统提供原生 Windows 图形界面（窗口、标签页、按钮、列表、菜单、对话框），使用文件流把数据保存到本地
`data` 文件夹，关闭程序后数据不会丢失。

GitHub 仓库：<https://github.com/Syyyyyt1/volunteer-hours-system>

## 1. 功能概览

| 模块 | 主要功能 |
| --- | --- |
| 志愿者管理 | 新增、修改、删除、清空表单；学号唯一；列表显示每人累计时长 |
| 活动管理 | 新增、修改、删除活动；维护类别、日期、地点、单人时长、人数上限 |
| 时长记录 | 选择志愿者和活动生成记录；自动带出时长和日期；重复报名、人数上限校验 |
| 统计报表 | 总体概览、志愿者时长排行榜、最受欢迎活动；一键刷新 |
| CSV 导出 | 将概览、排行榜、活动报名情况导出为带 UTF-8 BOM 的 CSV，可直接用 Excel 打开 |
| 数据持久化 | 每次增删改后自动保存；退出时再次保存；启动时自动加载 |
| 异常处理 | 非法输入、文件打开或格式错误、记录不存在、数组下标越界都有明确提示 |

## 2. 界面预览

<img src="docs/screenshots/01-volunteers.png" width="820" alt="志愿者管理">

<img src="docs/screenshots/02-activities.png" width="820" alt="活动管理">

<img src="docs/screenshots/03-records.png" width="820" alt="时长记录">

<img src="docs/screenshots/04-statistics.png" width="820" alt="统计报表">

## 3. 环境要求

- 操作系统：Windows 10 / 11 x64。
- 编译器：MinGW-w64 GCC（C++17）与 `windres`。本机已在 MSYS2 MinGW-w64 GCC 16.2.0 下完成构建和测试。
- 或者：Visual Studio 2022，需要安装“使用 C++ 的桌面开发”工作负载（v143 工具集、Windows 10/11 SDK）。
- 工程同时提供 `build.bat`（MinGW-w64 一键脚本）和 `VolunteerSystem.sln` / `VolunteerSystem.vcxproj`（Visual Studio 工程）。

## 4. 编译步骤

### 4.1 使用 build.bat（推荐，已实际验证）

`build.bat` 会优先查找 `..\_tools\msys64\mingw64\bin` 下的 g++；如果整个 `work` 文件夹被单独移动，
请把 MinGW-w64 的 `bin` 目录加入 `PATH`，或修改脚本中的工具链路径。

```bat
cd /d work
build.bat          :: 编译程序与单元测试，并运行测试
build.bat run      :: 编译程序并启动
build.bat test     :: 只编译并运行单元测试
```

构建产物：

- 程序：`bin\VolunteerSystem.exe`
- 单元测试：`bin\core_tests.exe`

### 4.2 使用 Visual Studio 2022

1. 安装 Visual Studio 2022 的“使用 C++ 的桌面开发”工作负载（含 MSVC v143 与 Windows SDK）。
2. 打开 `VolunteerSystem.sln`。
3. 选择 `Release | x64`（或 `Debug | x64`），生成解决方案。
4. 生成目录为 `bin\Release\`（或 `bin\Debug\`），可执行文件为 `VolunteerSystem.exe`。

> 说明：本机最终演示使用 `build.bat` 和 MinGW-w64 构建；Visual Studio 工程文件已按 Win32 桌面程序配置。
> 如果本机 Visual Studio 缺少 v143 工具集或 Windows SDK，请先通过 Visual Studio Installer 安装对应组件。

### 4.3 运行单元测试

```bat
build.bat test
```

当前测试共 167 项检查，覆盖继承与多态、输入校验、文件持久化、业务规则、统计和报表导出。

## 5. 运行说明

```bat
bin\VolunteerSystem.exe
```

也可以执行 `build.bat run`。程序会自动定位数据目录：

- 从可执行文件所在目录向上查找工程根目录（含 `.vcxproj`、`.git` 或 `README.md`），使用根目录下的 `data` 文件夹；
- 如果把 exe 复制到没有工程标记的位置，则在 exe 旁边创建 `data` 文件夹。

仓库中的 `data` 文件夹带有 8 名志愿者、5 个活动、19 条时长记录的示例数据，
可直接用于演示；删除 `data\*.txt` 后重新启动，即可得到空数据系统。

## 6. 操作说明

### 6.1 志愿者管理

1. 在“志愿者管理”页填写学号、姓名、手机号、专业，点击“添加”。
2. 学号为 4～20 位字母或数字（保存时统一转大写），不能重复；手机号为以 1 开头的 11 位数字。
3. 点击列表中的一行，信息会载入右侧表单；修改后点击“更新”。
4. 选中一行后点击“删除”，确认后会同时删除该志愿者的全部时长记录。
5. “清空”只清空表单，不删除数据。
6. “累计时长”由时长记录自动汇总，不能手工修改。

### 6.2 活动管理

1. 填写活动名称、类别（校内/校外）、日期、地点、单人时长、人数上限，点击“添加”。
2. 日期格式为 `YYYY-MM-DD`，并且必须是真实存在的日期（如 2024-02-29 合法，2023-02-29 非法）。
3. 单人时长为 0.5～24 小时且为 0.5 的倍数；人数上限为 1～500 的整数。
4. 选中活动后可点击“更新”；人数上限不能小于当前已报名人数。
5. 更新活动的时长或日期时，该活动已有记录会同步更新。
6. 删除活动会同时删除该活动的全部时长记录，操作前会再次确认。

### 6.3 时长记录

1. 在“时长记录”页的下拉框中选择志愿者和活动，可填写备注，点击“添加记录”。
2. 时长和日期自动取自所选活动；同一志愿者不能重复报名同一活动。
3. 报名人数不能超过活动人数上限，超出时会提示失败原因。
4. 在左侧列表选中一条记录后点击“删除记录”可移除该记录。
5. “清空”重置下拉框和备注输入框。

### 6.4 统计报表与导出

1. “统计报表”页左侧按累计时长从高到低展示排行榜；时长相同按记录数、学号排序。
2. 右侧“总体概览”显示志愿者总数、活动总数、记录总数、累计时长、人均时长和最受欢迎活动。
3. 点击“刷新统计”或按 `F5` 重新加载并刷新界面。
4. 点击“导出报表”或按 `Ctrl+E`，在保存对话框中选择位置即可导出 CSV；
   也可以从“文件 → 导出统计报表”进入。CSV 带 UTF-8 BOM，用 Excel 打开中文不会乱码。

### 6.5 菜单与快捷键

| 操作 | 入口 |
| --- | --- |
| 保存数据 | 文件 → 保存数据，或 `Ctrl+S` |
| 重新加载数据 | 文件 → 重新加载数据，或 `F5` |
| 导出统计报表 | 文件 → 导出统计报表，或 `Ctrl+E` |
| 退出 | 文件 → 退出，或关闭窗口（关闭前自动保存） |
| 使用说明 | 帮助 → 使用说明，或 `F1` |
| 关于 | 帮助 → 关于（显示数据目录） |

每次新增、修改、删除后都会自动保存；即使直接在窗口管理器中关闭程序，也会在 `WM_CLOSE` 中再次保存。

## 7. 数据文件格式

`data` 文件夹下有三个 UTF-8 文本文件，每行一条记录，字段用 `|` 分隔，`#` 开头为注释行：

| 文件 | 字段 |
| --- | --- |
| `volunteers.txt` | 编号\|姓名\|手机号\|学号\|专业 |
| `activities.txt` | 编号\|名称\|类别\|日期\|地点\|单人时长\|人数上限 |
| `records.txt` | 编号\|志愿者编号\|活动编号\|时长\|日期\|备注 |

示例（节选）：

```text
V001|张明|13800138000|2023001|计算机科学与技术
A001|校园清扫|校内|2026-11-10|图书馆广场|2.0|20
R001|V001|A001|2.0|2026-11-10|表现积极
```

加载时会校验字段数量、编号唯一性、学号唯一性、记录引用的志愿者与活动是否存在、是否存在重复报名、
报名人数是否超过容量；任何一步失败都会抛出 `FileException`，并且不会破坏当前内存数据。

## 8. 设计概要

- **继承**：`Person` 是抽象基类，`Volunteer` 公有继承 `Person` 并重写 `role()`、`summary()`；
  `AppException` 继承 `std::runtime_error`，并派生出 `ValidationException`、`FileException`、
  `NotFoundException`、`OutOfRangeException`。
- **多态**：`VolunteerService::describeVolunteer` 通过 `const Person&` 引用调用虚函数 `summary()`，
  运行时自动分派到 `Volunteer::summary()`；界面层通过 `AppException` 基类引用统一处理各类异常。
- **职责划分**：`Person`/`Volunteer`/`Activity`/`ServiceRecord` 负责领域数据，
  `Validator` 负责输入校验，`DataStore` 负责文件持久化，`VolunteerService` 负责业务规则与统计，
  `ReportWriter` 负责 CSV 报表，`MainWindow` 负责 Win32 界面与交互。
- **文件流**：`DataStore` 使用 `std::ifstream` / `std::ofstream` 读写；每次操作后自动保存。
- **界面**：主窗口包含自定义标题区、四个标签页、菜单栏、状态栏和五个界面截图对应的业务页面。

完整类设计、类图、时序说明和测试设计见 [docs/设计文档.md](docs/设计文档.md)，
合并后的 Word 版见 [docs/志愿时长管理系统课程设计报告.docx](docs/志愿时长管理系统课程设计报告.docx)。

## 9. 项目结构

```text
work/
├─ src/
│  ├─ main.cpp                 程序入口与数据目录定位
│  ├─ core/                    领域模型、校验、持久化、业务服务、报表
│  └─ ui/                      Win32 主窗口与编码转换
├─ tests/
│  └─ core_tests.cpp           核心单元测试（167 项检查）
├─ resources/
│  ├─ app.ico                  程序图标
│  └─ app.manifest             通用控件与 DPI 清单
├─ data/                       示例数据（volunteers/activities/records）
├─ docs/
│  ├─ 设计文档.md
│  ├─ 志愿时长管理系统课程设计报告.docx
│  ├─ 统计报表示例.csv
│  ├─ images/                  架构图、类图
│  └─ screenshots/             运行截图
├─ app.rc                      图标与清单资源脚本
├─ build.bat                   MinGW-w64 一键构建/测试/运行脚本
├─ VolunteerSystem.sln         Visual Studio 解决方案
├─ VolunteerSystem.vcxproj     Visual Studio 工程
└─ README.md
```

## 10. 测试说明

`build.bat test` 运行 `bin\core_tests.exe`，本机结果为 **167 / 167 项检查通过**：

- 多态：`Person*` 指向 `Volunteer`，验证 `role()`、`summary()` 的运行时分派；
- 校验：空文本、非法学号/手机号、非法日期（含闰年/平年）、非法时长、非法人数上限、分隔符注入；
- 持久化：首次加载、保存后重新加载、中文与空备注、字段数不足、非法手机号、缺失文件；
- 业务：学号唯一、重复报名、人数上限、修改活动后记录同步、容量小于已报名人数、级联删除；
- 一致性：记录引用不存在的志愿者/活动、数据文件学号重复；加载失败时不破坏内存数据；
- 异常：`ValidationException`、`FileException`、`NotFoundException`、`OutOfRangeException`、`std::out_of_range`；
- 报表：UTF-8 BOM、关键内容、空/特殊文本、导出目录创建、写入失败；
- 统计：累计时长、人均时长、排行榜排序规则、最受欢迎活动。

另外进行了界面冒烟测试：新增志愿者/活动/记录、选中行载入表单、更新、删除确认、非法手机号弹窗、
保存、重新加载、通过保存对话框导出 CSV、退出自动保存。运行截图见 `docs/screenshots`。

## 11. 小组成员与个人信息

| 姓名 | GitHub 用户名 | 邮箱 | 主要分工 |
| --- | --- | --- | --- |
| 李泽楷 | [lzklzkpng](https://github.com/lzklzkpng) | lizekai6666@qq.com | 需求分析与总体设计；领域模型与继承体系；异常体系；输入校验；文件持久化；业务服务层；统计与报表；核心单元测试（提交 1～3） |
| 沈亿涛 | [Syyyyyt1](https://github.com/Syyyyyt1) | 3183247057@qq.com | Win32 图形界面；标签页与表单交互；记录/统计页面；导出、菜单、快捷键、帮助；工程文件与资源；联调测试、运行截图、README 与设计文档整理（提交 4～6） |

## 12. Git 提交记录

| 次序 | 提交信息 | 作者 |
| --- | --- | --- |
| 1 | `feat(core): 搭建工程骨架并实现领域模型与异常体系` | 李泽楷 |
| 2 | `feat(core): 实现输入校验、文件流持久化与核心单元测试` | 李泽楷 |
| 3 | `feat(core): 实现业务服务层、统计报表导出与完整核心测试` | 李泽楷 |
| 4 | `feat(ui): 实现 Win32 图形界面与志愿者、活动、时长记录管理` | 沈亿涛 |
| 5 | `feat(ui): 增加菜单快捷键、CSV 报表导出、帮助说明与退出保存` | 沈亿涛 |
| 6 | `docs: 添加运行截图、示例数据、README、设计文档与课程设计报告` | 沈亿涛 |

每次提交均为可独立追溯的功能/文档阶段；前 3 次提交由李泽楷完成，后 3 次提交由沈亿涛完成。

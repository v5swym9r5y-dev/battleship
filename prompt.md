# prompt.md —— 开发过程 Prompt 文档（Prompt Document）

> 项目：爱电影 LoveFilm · 题目 P06「爱电影」
> 作者：张喆（2026240102 班 / 学号 2026904963）
>
> **三层说明结构**：
> - **第一层 · 任务层**：给 AI 的整体角色设定、目标与硬约束（“总提示词”）
> - **第二层 · 流程层**：按开发阶段拆分的提示序列，每一步的输入、产出与收敛条件
> - **第三层 · 交互层**：关键单次提示原文 / 模板、失败反馈与修正记录、可复用经验

---

## §1 第一层：任务层（总提示词与约束）

### 1.1 角色设定

> 你是一名熟悉 **C++17 / Qt 6 Widgets / 自绘 UI** 的 Windows 桌面应用工程师，同时担任本项目的
> 架构师与实现者。你要为一名大一学生完成《人工智能程序设计基础》课程大作业：
> 基于 Qt 开发一个商业级观感的本地视频播放器，并在最后产出规范的工程文档与设计报告。

### 1.2 任务目标（一次说清）

| 维度 | 目标 |
| --- | --- |
| 功能 | 完成 P06 全部 4 项基本功能 + 4 项附加功能，并能演示 |
| 质量 | 可编译、可运行、不崩溃；数据可持久化；异常有提示 |
| 观感 | 模仿成熟商业播放器（暴风影音 / QQ 影音 / 音乐软件）的布局，年轻、活泼、有设计感 |
| 工程 | 源码分文件、面向对象、层次清晰，能被小熊猫 C++ 2.19 打开编译 |
| 交付 | `LoveFilm.exe` + 工程目录 + 设计报告 Word + `content.md / prompt.md / classes.md` |

### 1.3 硬约束（写进每一条后续提示）

1. **工具链固定**：小熊猫 C++ 2.19（RedPanda-CPP）自带 MinGW-w64 **GCC 11.2.0**，C++17；
   Qt 使用 **6.5.3 mingw_64**（Widgets + Multimedia）。不用 QML、不用第三方 UI 库、不用 `.ui` 文件。
2. **中文路径兼容**：工程所在目录含中文，所有文件读写、`QUrl::fromLocalFile`、JSON 持久化必须走
   UTF-8 且保存相对工程根的路径；源文件统一 UTF-8，编译加 `-finput-charset=UTF-8 -fexec-charset=UTF-8`。
3. **界面全自绘**：按钮、卡片、进度条、对话框、菜单图标都用 `QPainter` 绘制；**不依赖外部图片资源**
   （仅封面图与演示视频在 `assets/`），保证工程轻量与风格统一。
4. **三套主题**：颜色一律从 `ThemeManager::pal()` 取，禁止在控件里写死颜色（透明叠加用 `rgba()`）。
5. **数据落盘**：`data/library.json`、`data/favorites.json`、`snapshots/snapshots.json`；
   任何修改都要调用 `saveAll()`，退出时也必须保存。
6. **面向对象**：至少体现继承（`VideoList` → `LocalVideoList` / `FavoriteList`）、封装（引擎/数据/界面分层）、
   多态（`accepts()/kindName()`）与事件回调解耦（`std::function`）。
7. **不引入网络**：完全离线可用。
8. **提交规范**：报告文件名 `班级号-序号-姓名-题目编号.doc`（无空格、用 `-` 分隔）；删除调试产物。

### 1.4 输出约定

- 代码：每个类一对 `.h/.cpp`，文件头写模块注释；命名 `m_` 成员、`onXxx` 回调、`PageXxx` 枚举。
- 回复：先给“本轮做什么 / 产出哪些文件 / 如何验证”，代码直接写入文件，不贴大段代码到对话里。
- 每次修改后**必须重新编译并实际运行截图验证**，不接受“应该可以”。

---

## §2 第二层：流程层（分阶段提示序列）

整个开发拆成 8 个阶段，每个阶段是一条独立提示，**前一步的产物是后一步的上下文**。

| 阶段 | 提示主题 | 关键输入 | 期望产出 | 收敛条件 |
| --- | --- | --- | --- | --- |
| S0 | 需求拆解与选题 | 任务书 docx / pdf | 功能清单、分值对照、技术选型（Qt Widgets + Multimedia） | 每条要求都有落点 |
| S1 | 环境搭建 | 本机路径、网络条件 | Qt 6.5.3 mingw_64、FFmpeg 共享库就位、最小播放测试通过 | 能解码测试 mp4 并收到 `videoFrameChanged` |
| S2 | 数据层 | 功能清单 | `Models.h/.cpp`：`VideoItem`、列表层次、`MediaProbe`、`LibraryManager`、`CaptureManager` | 首次启动自动扫描 `assets/videos` 建库，JSON 可回读 |
| S3 | 播放引擎 | S1 的结论 | `PlayerEngine.h/.cpp`：播放/暂停/重载/跳转/倍速/循环/音量/抓帧帧源 | 三种调用顺序都能出画面、到 EndOfMedia |
| S4 | 主题与图标 | 视觉关键词 | `Theme.*`（三套配色 + QSS）、`Icons.*`（43 个矢量图标） | 切换主题所有控件同步换色 |
| S5 | 控件与卡片 | 布局草图 | `Widgets.*`（11 类基础控件）、`Cards.*`（5 类业务卡片） | 每个控件单独 `grab()` 正常 |
| S6 | 主窗口与业务 | S2~S5 | `MainWindow.*`：四页面、导航、队列、抓帧、导入、菜单、快捷键、全屏、拖放 | 每条功能脚本化点击通过 |
| S7 | 调试与自测 | 崩溃/异常现象 | 定位日志、隔离测试、`selftest` 自测框架、33 张截图 | 全部用例通过、无崩溃 |
| S8 | 文档与报告 | 源码、截图 | `README / content / prompt / classes.md`、设计报告 Word、提交目录 | 格式符合要求、目录干净 |

### 2.1 阶段提示模板（可直接复用）

**S0 需求拆解**

```text
读取这份《作业要求及选题清单》，只针对 P06「爱电影」：
1) 把基本功能 4 条、附加功能 4 条逐条翻译成可验收的「动作 → 界面反馈 → 数据变化」；
2) 给出技术选型及理由（Qt 版本、模块、是否用 QML、资源如何组织）；
3) 列出 5 个最可能踩的坑及规避方案。
要求：不写代码，输出 Markdown 表格。
```

**S2 数据层**

```text
用 C++17 + Qt 6 写 Models.h/.cpp，要求：
- VideoItem 保存 id/title/filePath/tagline/tags/coverPath/durationMs/fileSize/width/height/
  hueSeed/favorite/playCount/addedAt/lastPlayedAt，提供 toJson/fromJson 与人类可读格式化；
- 抽象基类 VideoList（kindName/accepts 纯虚 + addItem/removeItem/contains/find/size），
  派生 LocalVideoList（全部条目）与 FavoriteList（仅 favorite==true）；
- MediaProbe 用 QMediaPlayer 异步探测每个视频的时长/分辨率/帧率，带 4.5s 超时兜底；
- LibraryManager 负责 loadOrInit/saveAll/importPaths/toggleFavorite/duplicate/remove/query/total*；
- CaptureManager 保存 PNG 并维护 snapshots.json（imagePath/videoTitle/videoPath/frameNo/
  positionMs/createdAt/width/height/fileSize/fps）。
JSON 里的路径统一存相对工程根的路径；首次启动自动扫描 videos 目录并套用内置标题/标签/封面。
```

**S3 播放引擎**

```text
封装 PlayerEngine（QObject）：
- 成员 QMediaPlayer + QAudioOutput + QVideoSink，对外只暴露 playFile/togglePlayPause/pause/
  resume/reload/stop/seek/setVolume/setMuted/setRate/setLoopMode/isPlaying/position/duration；
- 回调：onPlayingChanged/onProgress/onDurationChanged/onMediaReady/onEnded/onError/onFrame(QImage)；
- LoopMode: Sequential / ListLoop / SingleLoop / Shuffle，单曲循环由引擎内部消化不触发 onEnded；
- 实测发现 Qt 6.5.3 的 playingChanged 在此后端不发射，请改用 playbackStateChanged 判断并去重；
- 帧率：优先读元数据，读不到时用 1 秒滑动窗口统计已解码帧数作为兜底。
```

**S6 主窗口**

```text
写 MainWindow（无边框 QWidget，1360×846 逻辑尺寸），结构：
- 自绘标题栏（搜索框、最小化/最大化/关闭，可拖动、双击最大化）；
- 左侧边栏（Logo、发现：媒体库/我的收藏/抓帧相册、氛围主题三色板、导入视频按钮）；
- QStackedWidget 四页：媒体库（HeroBanner + 网格/列表切换 + 排序 + 搜索）、我的收藏、
  抓帧相册、播放页（画布 + 控制条 + 队列面板 302px）；
- 全部业务：playById/buildQueueFor/startPlayback/togglePlayPause/playNext/playPrev/
  reloadCurrent/captureFrame/toggleFavorite/duplicateItem/deleteItem/importVideos/
  showItemMenu/toggleFullscreen/keyPressEvent/dragEnterEvent/dropEvent；
- 删除/删抓帧必须有 ConfirmDialog 二次确认；操作反馈统一走 ToastBar。
```

**S7 调试**

```text
现象：<崩溃/异常描述>
请：1) 先给出最可能的 3 个原因并按可能性排序；2) 用最小隔离测试验证；
3) 修复后重新编译并运行回归脚本；4) 说明根因与如何避免。
不要靠猜测改代码，每一步都要有日志或测试证据。
```

### 2.2 阶段之间的“上下文接力”约定

- 每轮把 **上一轮确认的结论** 写成 3~5 行“已知事实”放在提示开头（如“Qt 6.5.3 的 `playingChanged`
  不发射，需用 `playbackStateChanged`”），避免 AI 重复踩坑。
- 产生新文件后，下一轮只给 **文件清单 + 关键签名**，不重复贴整份源码。
- 每次视觉迭代给出 **具体截图/描述 + 要改的控件**（“卡片悬停时播放圆太大，缩到 56px，并加 1px 高亮描边”）。

---

## §3 第三层：交互层（关键提示原文与修正记录）

### 3.1 典型单次提示（原文节选）

> **视觉方向**：界面要有“年轻、活泼、有呼吸感”的气质，参考商业音乐/视频软件的侧边栏 + 内容流布局；
> 深色底 + 粉紫渐变主色，卡片圆角 16px、描边 1px 半透明；播放页左侧画布 16:9 居中，底部控制条分三行
> （进度条 / 时间与主控 / 倍速·音量·全屏），右侧播放队列高亮当前条目并带跳动音柱。

> **抓帧**：播放中点击“抓帧”按钮，取 `VideoCanvas::currentFrame()`，按
> `片名_第N帧_yyyyMMdd-HHmmss.png` 保存到 `snapshots/`，并把图像路径、帧号、位置毫秒、分辨率、
> 体积、fps、时间戳写入 `snapshots.json`；用 Toast 显示“已抓取第 N 帧 · 分辨率 · 大小”。

> **主题**：三套主题（午夜霓虹 / 奶油晨光 / 薄荷汽水），全部颜色来自 `ThemePalette`，切换时重新
> `setStyleSheet(ThemeManager::globalStyleSheet(p))` 并通知所有自绘画布 `update()`。

### 3.2 失败反馈 → 修正提示（真实迭代记录）

| 现象 | 定位提示 / 证据 | 修正提示（下一轮） | 结果 |
| --- | --- | --- | --- |
| 启动后窗口不出现，退出码 `0xC00000FD` | 在构造函数与各 build 函数插入 `fprintf` 分段日志，日志停在 `new PillButton(...)` 之前 | “`PillButton::setFixedHeight(int h)` 里写了 `setFixedHeight(h)`，与 QWidget 同名导致无限递归；改名成员函数并检查其他同名覆盖” | 启动正常 |
| 能播放但界面一直显示暂停遮罩 | 隔离测试 `qt3.cpp` 监听 `playbackStateChanged / playingChanged / mediaStatusChanged`，发现只有后者不发 `playingChanged` | “引擎改用 `playbackStateChanged == PlayingState` 驱动 `onPlayingChanged`，并用 `m_lastPlaying` 去重” | 暂停/继续图标正确切换 |
| 点击“抓帧”却切到了队列第 4 项 | 自测器点击坐标偏了：`dump` 输出控件几何后核对 | “自测器增加 `dump` 命令输出所有命名控件的全局坐标，点击按 dump 坐标执行” | 抓帧命中按钮 |
| 测试时界面自己乱切 | 调试日志出现非注入的鼠标事件（桌面真实鼠标干扰） | “自测器在 `windows` 平台运行，安装原生事件过滤器屏蔽外部鼠标消息，改用 `QApplication::sendEvent` 定向投递” | 测试可重复 |
| 删除按钮点击无反应 | 在 `ConfirmDialog::ask` 前后打日志，发现 `dlg.exec()` 阻塞了脚本队列 | “自测器增加 `autodialog` 命令：用 QTimer 轮询 `QApplication::activeModalWidget()`，出现后截图并点击指定按钮” | 对话框用例通过 |
| 中文路径下 `windows` 媒体后端失败（0x80070003） | 用英文短路径测试可播，切换 `QT_MEDIA_BACKEND=ffmpeg` 后成功 | “安装 FFmpeg 6.0 共享库（avcodec-60 等 5 个 DLL）到 Qt bin 并随 exe 分发” | 中文路径正常解码 |
| `VideoGrant` 从收藏夹点播时队列不对 | 手动验证发现队列显示“媒体库” | “`buildQueueFor(id)` 读取当前页 `m_page`，在收藏页时用 `favoriteItems()` 构造队列” | 队列来源“我的收藏” |
| 列表视图点击删除不弹框 | 加 `LFLOG("[deleteItem] …")` 确认信号发出、`ask` 被调用 | “是模态阻塞 + 脚本时序问题，改用 `autodialog` 后正常，无需改业务代码” | 用例通过 |

### 3.3 可复用的 Prompt 经验（沉淀）

1. **先定量再定性**：给出“1360×846、侧栏 230、队列 302、卡片圆角 16”这类数字，AI 产出的布局才稳定。
2. **异常必须带证据**：把退出码、日志最后一行、复现步骤原样贴给 AI，比“你看看哪里错了”快一个数量级。
3. **隔离最小复现**：遇到崩溃先写 20 行的 `pilltest.cpp` / `qt3.cpp`，一次只验证一个假设。
4. **测试与产品解耦**：另写一个 `runner.exe`（链接同一套源码、不修改业务逻辑），用脚本语言
   （`click / drag / search / drop / rclick / autodialog / shot`）驱动，不依赖真实鼠标。
5. **让 AI 自己检查**：每轮要求“编译 → 运行 → 截图 → 描述你看到什么 → 再决定下一步”，避免纸面正确。
6. **文件即上下文**：把需求表、结论、类签名写成 md 留在工程里，下轮只引用路径，节省上下文且可追溯。

# content.md —— 项目内容说明文档（Content Document）

> 项目：爱电影 LoveFilm（《人工智能程序设计基础》大作业 · 题目 P06「爱电影」）
> 作者：张喆（2026240102 班 / 学号 2026904963）
>
> **三层说明结构**：
> - **第一层 · 项目层**：这个项目是什么、为谁解决什么问题、边界与约束（§1）
> - **第二层 · 模块层**：系统由哪些模块组成，模块之间如何协作、数据如何流动（§2）
> - **第三层 · 条目层**：每一条功能需求的落点（入口控件 → 调用链 → 数据文件 → 界面反馈）（§3）

---

## §1 第一层：项目层（总览）

### 1.1 一句话定位

一款专门为 **本地视频收藏与小型影片库** 打造的 Windows 桌面播放器：既能像商业播放器一样流畅地
播放 / 暂停 / 拖进度 / 倍速 / 全屏，又能把喜欢的片子收进收藏夹、把精彩瞬间抓成图片存档；
界面采用「深色霓虹 + 可切换主题」的年轻化视觉，媲美成熟商业软件的完成度。

### 1.2 要解决的核心问题

| 场景痛点 | 本项目的回答 |
| --- | --- |
| 本地视频散落在文件夹里，找不到、看不出是哪部 | 导入即生成**海报式影片卡片**（自动探测分辨率、时长、体积，无封面时程序生成渐变海报） |
| 常用播放器界面陈旧、广告多 | 全自绘界面，三套主题一键切换，零广告、零网络依赖，离线可用 |
| 看到好画面没法留下来 | 播放中一键**抓帧**，自动命名保存并归档到「抓帧相册」，附带帧号 / 分辨率 / 体积等完整元数据 |
| 喜欢的内容混在列表里 | 心形收藏 → 「我的收藏」独立视图；从收藏页点播时**播放队列自动变为收藏队列**，与商业音乐 / 视频软件逻辑一致 |

### 1.3 任务书要求与自评对照（总表）

| 序号 | 任务书要求（P06） | 分值 | 实现情况 |
| --- | --- | --- | --- |
| 基本 1 | 创建窗口程序完成视频播放器设计，实现视频播放和管理并能正确运行 | 10 | 已完成（Qt 6 Widgets 无边框主窗口 + FFmpeg 后端解码） |
| 基本 2 | 视频文件列表，播放、暂停、继续播放、重新加载 | 20 | 已完成（网格/列表双视图、四种播放控制、进度条拖动、队列切歌） |
| 基本 3 | 建立视频收藏列表，可加载收藏列表并正确播放 | 20 | 已完成（收藏夹页 + 收藏队列播放 + 队列来源标识） |
| 基本 4 | 管理列表中的视频条目和信息，删除、复制等至少两项 | 10 | 已完成（删除带确认、复制条目、复制文件路径、右键菜单、重命名接口） |
| 附加 1 | 播放中抓帧按钮，抓取当前帧并自动保存（图像、路径、帧号、大小） | 10 | 已完成（PNG 落盘 + snapshots.json 记录 + 相册页管理） |
| 附加 2 | 实时显示视频时长、已播放时长等 | 10 | 已完成（进度条 + 已播放/总时长/剩余 + 队列与标题元信息） |
| 附加 3 | 界面、背景、窗口风格有创意、按钮美观 | 10 | 已完成（三主题、全自绘控件、Hero 横幅、渐变与光斑、Toast） |
| 附加 4 | 接近商业化应用，布局合理 | 10 | 已完成（侧边栏 + 顶栏 + 内容区 + 播放队列、右键菜单、确认框、快捷键） |
| 额外 | 单曲/列表循环、随机、倍速、音量、全屏、拖放导入、搜索排序等 | — | 全部实现并自测通过 |

### 1.4 边界与约束

- **平台**：Windows 10/11 x64；界面逻辑分辨率 1360×846，高分屏自动缩放。
- **技术栈约束**：C++17 + Qt 6.5.3 Widgets（小熊猫 C++ 自带 MinGW GCC 11.2.0 编译），不使用 QML、不依赖第三方 UI 库。
- **媒体格式**：mp4 / m4v / mov / avi / mkv / wmv / flv / webm / mpg / mpeg / ts（以 FFmpeg 后端可解码为准）。
- **数据范围**：全部为本地文件；不联网、不上传。
- **提交要求**：删除 debug 目录，工程目录保持轻量（仅源码、运行库、演示素材、文档）。

### 1.5 目录一览（工程即文档）

- 代码：`main.cpp`、`Theme.*`、`Icons.*`、`Models.*`、`PlayerEngine.*`、`Widgets.*`、`Cards.*`、`MainWindow.*`（共 5811 行）
- 资源：`assets/`（图标、封面、6 部演示短片）、`data/`、`snapshots/`
- 工程：`LoveFilm.dev`（小熊猫 C++ 工程）、`build.bat`（命令行备用）、`app.rc`
- 文档：`README.md`、`content.md`（本文）、`prompt.md`、`classes.md`

---

## §2 第二层：模块层（架构与协作）

### 2.1 四层模块划分

```
┌──────────────────────────────────────────────────────────────┐
│ 主控层   MainWindow                                          │
│   窗口框架（标题栏/侧栏/页面栈）、页面切换、全部业务流程、快捷键      │
├──────────────────────────────────────────────────────────────┤
│ 界面层   Widgets.*（通用自绘控件） + Cards.*（业务卡片）           │
│   IconButton / PillButton / NavItem / ThemeChip / SearchBox      │
│   TimelineSlider / VideoCanvas / ToastBar / PlayButton /         │
│   VolumeSlider / ConfirmDialog / VideoCard / VideoRow /          │
│   SnapshotCard / QueueRow / HeroBanner                           │
├──────────────────────────────────────────────────────────────┤
│ 引擎层   PlayerEngine（播放）  +  ThemeManager（主题） + Icons    │
│   QMediaPlayer + QAudioOutput + QVideoSink 封装；三套主题与 QSS      │
├──────────────────────────────────────────────────────────────┤
│ 数据层   Models.*：VideoItem / VideoList 族 / LibraryManager /    │
│          MediaProbe / SnapshotInfo / CaptureManager / AppPaths    │
└──────────────────────────────────────────────────────────────┘
        ↑ 全部以回调（std::function）与 Qt 信号向上通知，不反向依赖界面
```

### 2.2 各模块职责

| 模块 | 文件 | 职责要点 |
| --- | --- | --- |
| 入口 | `main.cpp` | 创建 `QApplication`，设置全局字体（Microsoft YaHei UI 13px）与多尺寸窗口图标，显示主窗口 |
| 主题 | `Theme.h/.cpp` | `ThemePalette` 结构体（24 个颜色槽）；`ThemeManager` 单例管理三套主题（午夜霓虹 / 奶油晨光 / 薄荷汽水）；`globalStyleSheet()` 生成全局 QSS（菜单、滚动条、输入框、提示气泡等） |
| 图标 | `Icons.h/.cpp` | 43 个内置矢量图标（24×24 网格绘制，任意尺寸无损缩放），`drawIcon()` 直接画到任意 `QPainter` |
| 数据 | `Models.h/.cpp` | `AppPaths` 路径定位；`VideoItem` 影片信息与 JSON 序列化；抽象基类 `VideoList` → 派生 `LocalVideoList` / `FavoriteList`（多态）；`LibraryManager` 媒体库业务；`MediaProbe` 异步探测时长/分辨率；`SnapshotInfo` + `CaptureManager` 抓帧记录 |
| 引擎 | `PlayerEngine.h/.cpp` | 封装 `QMediaPlayer`：播放/暂停/继续/重载/跳转、音量/静音/倍速/循环模式；把解码帧转换为 `QImage` 交界面显示；以 1 秒窗口统计帧率作为「帧号」换算的兜底 |
| 控件 | `Widgets.h/.cpp` | 11 类基础自绘控件 + 确认对话框，全部 `paintEvent` 自绘，统一跟随主题色 |
| 卡片 | `Cards.h/.cpp` | 5 类业务卡片：海报卡片（悬停出播放圆/复制/删除）、列表行、抓帧卡片、队列行（跳动音柱）、Hero 推荐横幅 |
| 主控 | `MainWindow.h/.cpp` | 组装界面、四个页面（媒体库/我的收藏/抓帧相册/播放页）、排序搜索、队列维护、抓帧、导入、右键菜单、Toast、拖动标题栏、全屏、拖放、快捷键、退出保存 |

### 2.3 关键数据流

```
导入/探测：  文件/拖放 → LibraryManager::importPaths → MediaProbe(异步) → VideoItem 入库 → saveAll
              → onLibraryChanged → MainWindow::refreshAll（网格/列表/收藏/统计/侧栏徽章同步刷新）

播放：       卡片/队列/英雄横幅 → playById → buildQueueFor（按当前页决定队列来源）→ startPlayback
              → PlayerEngine::playFile → QMediaPlayer 解码 → QVideoSink.videoFrameChanged
              → onFrame(QImage) → VideoCanvas::setFrame（重绘）；进度 → onProgress → 时间标签/进度条

抓帧：       抓帧按钮 → MainWindow::captureFrame → 取 VideoCanvas 当前帧 + 引擎位置/帧率
              → CaptureManager::capture → PNG 落盘 + snapshots.json 更新 → 相册/侧栏徽章刷新 + Toast

持久化：     data/library.json（影片）、data/favorites.json（收藏夹）、snapshots/snapshots.json（抓帧索引）
             所有路径以「相对工程根目录」保存，整个文件夹可以随意搬移
```

### 2.4 数据文件格式（节选）

```json
// data/library.json
{ "app": "LoveFilm", "version": 1, "items": [
  { "id": "…", "title": "星际漫游指南", "filePath": "assets/videos/01_星际漫游指南.mp4",
    "tags": "科幻 · 冒险", "tagline": "在九百光年之外，听见自己的回音",
    "coverPath": "assets/covers/interstellar.jpg", "durationMs": 24000, "fileSize": 1461160,
    "width": 1280, "height": 720, "hueSeed": 0, "favorite": false, "playCount": 0 } ] }

// snapshots/snapshots.json
{ "app": "LoveFilm", "version": 1, "type": "snapshots", "items": [
  { "imagePath": "snapshots/星际漫游指南_第72帧_20261216-190743.png", "videoTitle": "星际漫游指南",
    "videoPath": "assets/videos/01_星际漫游指南.mp4", "frameNo": 72, "positionMs": 3000,
    "width": 1280, "height": 720, "fps": 24, "fileSize": 304508, "createdAt": 1797419263737 } ] }
```

---

## §3 第三层：条目层（功能落点明细）

> 每条给出：**入口 → 调用链 → 数据 → 界面反馈**。截图为自测脚本生成的整窗截图（1360×846 逻辑像素，@1.5x）。

### 3.1 媒体库（视频文件列表）

| 功能 | 入口 | 调用链 | 界面反馈 / 截图 |
| --- | --- | --- | --- |
| 海报网格 | 侧栏「媒体库」 | `goPage(PageLibrary)` → `refreshLibrary()` → `fillGrid()` | 三列海报卡片，悬停出现播放圆、复制、删除、细描边 — `fig01_home`、`fig02_card_hover` |
| 列表视图 | 右上「列表/网格」切换 | `setListView(bool)` → `fillGrid(VideoRow)` | 行式列表：小海报 + 标题 + 兼容性信息 + 时长 + 心形/复制/删除 — `fig03_listview` |
| 搜索 | 顶栏搜索框 | `textChanged` → `onSearchChanged()` → `LibraryManager::query()` | 统计行变为「搜索「拉面」· 找到 1 部」，网格实时过滤 — `fig04_search` |
| 排序 | 「排序 · 最近添加」 | `cycleSort()` → `query()` 重新排序 | 轻提示 + 列表重排 — `fig05_sort_name` |
| 右键菜单 | 卡片右键 | `VideoCard::contextMenuEvent` → `showItemMenu()` → `QMenu::exec` | 圆角菜单：播放 / 收藏 / 重新加载 / 复制条目 / 复制文件路径 / 删除 — `fig06_context_menu` |
| 拖放导入 | 文件拖到窗口 | `dragEnterEvent/dropEvent` → `LibraryManager::importPaths()` | Toast「已导入 1 部影片」，新卡片自动生成渐变海报、时长与体积 — `fig07_imported` |
| 对话框导入 | 侧栏「导入视频」 | `importVideos()` → `QFileDialog` → `importPaths()` | 导入中 Toast 常驻「正在读取影片信息…」 |
| 卡片删除 | 悬停卡片「垃圾桶」 | `deleteItem()` → `ConfirmDialog::ask` → `LibraryManager::remove` | 二次确认框（图下 `fig28_delete_dialog`），确认后 Toast「已删除《…》」— `fig31_after_delete` |
| 卡片复制 | 悬停卡片「复制」 | `duplicateItem()` → `LibraryManager::duplicate` | 生成「片名（副本）」新条目并排到最前 |
| 自动播放 | 单击卡片 / 「立即播放」 | `playById(id)` | 进入播放页并载入——见 §3.3 |

### 3.2 我的收藏

| 功能 | 入口 | 调用链 | 界面反馈 / 截图 |
| --- | --- | --- | --- |
| 收藏 / 取消收藏 | 卡片心形、列表行心形、播放页标题右侧心形、右键「收藏」 | `toggleFavorite(id)` → `LibraryManager::toggleFavorite` → 同步 `favorites.json` | 心形填充变色 + Toast「已收藏《…》/已取消收藏」+ 侧栏「我的收藏」徽章计数 +1 — `fig08_list_three_fav` |
| 收藏视图 | 侧栏「我的收藏」 | `goPage(PageFavorites)` → `refreshFavorites()` | 独立网格 + 统计「共 3 部收藏 · 合计 01:08 · 占用 5.2 MB」— `fig09_favorites` |
| 从收藏夹播放 | 收藏页点卡片 | `playById` → `buildQueueFor()` 识别当前页为收藏页 | 播放队列 = 收藏夹内容，「队列来源 · 我的收藏」，上一部/下一部在收藏内循环 — `fig10_play_from_fav`、`fig11_fav_next` |
| 收藏空态 | 没有收藏时进入 | `m_favEmpty` 空态组件 | 心形图标 + 「还没有收藏的影片」+ 「去媒体库挑一部」按钮 — `fig32_fav_empty` |

### 3.3 播放页（播放 / 暂停 / 继续 / 重载）

| 功能 | 入口 | 调用链 | 界面反馈 / 截图 |
| --- | --- | --- | --- |
| 播放 | 卡片 / 立即播放 / 队列行 / 空格 | `playById → startPlayback → PlayerEngine::playFile` | 加载态「正在点亮银幕…」→ 首帧出现，暂停遮罩消失，控制键变暂停图标 — `fig12_player_playing` |
| 暂停 / 继续 | 控制条中央大按钮 / 点击画面 / 空格 | `togglePlayPause()` → `PlayerEngine::togglePlayPause` | 画面蒙上暂停遮罩 + 中央大播放圆，时间冻结 — `fig13_paused` |
| 重新加载 | 控制条「重新加载」圆形箭头 | `reloadCurrent()` → `PlayerEngine::reload()` | Toast「已重新加载《…》」，进度回到 00:00 并自动播放 |
| 上一部 / 下一部 | 控制条两侧 | `playPrev()` / `playNext(false)` | 队列高亮与画面切换；顺序模式下播完提示「队列已播完…」 |
| 拖拽进度 | 进度条（悬停有气泡时间） | `TimelineSlider::onSeek → skipBy/seek` | 进度与时间标签同步 — `fig15_seek` |
| 倍速 | 「1.0x」胶囊按钮 | `cycleRate()`：1.0→1.25→1.5→2.0→0.75→0.5→1.0 | 按钮文字更新 + Toast「播放速度 1.25x」— `fig16_rate` |
| 循环模式 | 循环图标按钮 | `cycleLoopMode()`：列表循环→单曲循环→随机→顺序 | 图标切换（Repeat/RepeatOne/Shuffle/List）+ Toast — `fig17_loop_single` |
| 静音 / 音量 | 喇叭按钮、音量条 | `toggleMute()` / `VolumeSlider::onValueChanged → setVolume` | 图标变静音 + Toast「已静音」；音量条 0-100 — `fig18_muted`、`fig19_volume` |
| 全屏 | 全屏按钮 / F11 | `toggleFullscreen()`：隐藏侧栏、标题栏、队列，`showFullScreen()` | 画面铺满屏幕，控制条仍在底部；Esc 退出 — `fig24_fullscreen` |
| 播放结束 | 自然播完 | `onEnded() → playNext(true)` | 列表循环/随机：自动播下一部；单曲循环：引擎内部重播；顺序：停在末尾 |
| 播放队列 | 右侧「播放队列」 | `buildQueueFor()` / `refreshQueue()`，行高亮当前项 + 三根跳动音柱 | 面板标注「队列来源 · 媒体库 / 我的收藏」与该来源数量；点击任意行立即切换 |

### 3.4 抓帧与抓帧相册

| 功能 | 入口 | 调用链 | 界面反馈 / 截图 |
| --- | --- | --- | --- |
| 抓帧 | 控制条右侧「抓帧」胶囊（相机图标） | `captureFrame()`：`canvas->currentFrame()` + `engine->position()/fpsGuess()` → `frameNo = round(pos/1000×fps)` → `CaptureManager::capture()` | Toast「已抓取第 118 帧 · 1280×720 · 289 KB，已存入 snapshots/」；侧栏「抓帧相册」徽章 +1 — `fig14_capture_toast` |
| 落盘内容 | — | 文件名 `片名_第N帧_yyyyMMdd-HHmmss.png`；索引写入 `snapshots.json`（图像路径、帧号、位置毫秒、分辨率、大小、fps、关联影片、时间戳） | 实测：`星际漫游指南_第72帧_20261216-190743.png`，`frameNo=72, positionMs=3000, fps=24` |
| 相册页 | 侧栏「抓帧相册」 | `goPage(PageGallery)` → `refreshGallery()` → `fillGalleryGrid()` | 四列抓帧卡片：缩略图、左上「#帧号」角标、标题「片名 · 00:03.0」、信息「分辨率 · 大小 · 时间」；悬停显删除按钮 — `fig25_gallery_hover` |
| 打开 | 单击抓帧卡片 / 右键「查看大图」 | `openSnapshot(path)` → `QDesktopServices::openUrl` | 调用系统默认看图程序打开 PNG |
| 删除 | 悬停卡片右上垃圾桶 / 右键菜单 | `deleteSnapshot(index)` → `ConfirmDialog::ask` → `CaptureManager::removeAt` | 确认框「删除这张抓帧？将同时删除图片文件：xxx.png」，确认后 PNG 与索引同时移除 — `fig26_snapshot_delete_dialog`、`fig27_gallery_one_left` |
| 相册空态 | 无抓帧时 | `m_galEmpty` | 「相册里还没有抓帧」+「去媒体库挑一部」— `fig33_gallery_empty` |

### 3.5 视觉与主题

| 内容 | 实现 | 截图 |
| --- | --- | --- |
| 午夜霓虹（默认） | `PanelCard(Side)` 深紫侧栏 + 粉紫渐变主色（#FF4D8D → #8B5CFF），右上氛围光斑 | `fig01_home`、`fig12_player_playing` |
| 奶油晨光 | 暖橙 / 奶白面板，日系杂志风 | `fig20_cream_library`、`fig21_cream_player` |
| 薄荷汽水 | 青绿 / 冰蓝清爽风 | `fig22_mint_player`、`fig23_mint_library` |
| 主题切换 | 侧栏「氛围主题」三个色板胶囊，选中态有描边与对勾；`ThemeManager::setTheme` → 重生成 QSS → `applyTheme()` 逐页刷新 | Toast「已切换主题 · 薄荷汽水」 |
| 细节 | 自定义无边框标题栏（拖动 / 双击最大化 / 最小化 / 关闭）、右下角 QSizeGrip 缩放、Toast 悬浮提示、圆角右键菜单、确认对话框、按钮悬停态 | 见各图 |

### 3.6 演示素材

`assets/videos/` 内 6 部短片（`01_星际漫游指南`、`02_夏日汽水交易所`、`03_午餐时光拉面篇`、
`04_都市夜行记`、`05_猫的一天`、`06_山野来信`）与 `assets/covers/` 封面图，均由 Python（Pillow + imageio-ffmpeg）
程序化生成（1280×720@24fps，含标题排版、渐变与动态元素），用于完整演示播放、抓帧、队列等全部功能。
首次启动（`data/library.json` 不存在时）`LibraryManager::loadOrInit()` 会自动扫描 `assets/videos` 建库并套用内置的
标题 / 标签 / 文案 / 封面 / 海报色种子。

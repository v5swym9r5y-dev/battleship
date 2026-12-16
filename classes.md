# classes.md —— 涉及的类说明文档（Classes Document）

> 项目：爱电影 LoveFilm · 题目 P06「爱电影」
> 作者：张喆（2026240102 班 / 学号 2026904963）
> 源码规模：15 个源文件（8 个模块 + `main.cpp`），共 5811 行。
>
> **三层说明结构**：
> - **第一层 · 总体层**：类全景图、继承关系、对象的创建与所有权（谁 new、谁 负责销毁）
> - **第二层 · 模块层**：按模块逐类说明“是什么 / 负责什么 / 和谁协作”
> - **第三层 · 接口层**：关键类的成员、方法签名、多态点、回调与数据契约

---

## §1 第一层：总体层（类全景）

### 1.1 类全景图

```
                         ┌─────────────────────────────┐
                         │  QApplication (main.cpp)     │
                         └──────────────┬──────────────┘
                                        │ 创建
                         ┌──────────────▼──────────────┐
                         │        MainWindow            │  无边框主窗口（业务总控）
                         │  : public QWidget            │  持有：LibraryManager /
                         └──┬───────┬───────┬──────────┘        CaptureManager / PlayerEngine /
                            │       │       │                  ToastBar / QGrip / 页面与队列
         ┌──────────────────┘       │       └──────────────────┐
         ▼                          ▼                          ▼
 ┌───────────────┐        ┌──────────────────┐        ┌──────────────────┐
 │  数据层        │        │  引擎层           │        │  界面层           │
 │ LibraryManager │        │  PlayerEngine    │        │ Widgets.* 11 类  │
 │ CaptureManager │        │  : QObject       │        │ Cards.*   5 类   │
 │ MediaProbe     │        │  ── 封装 ──▶      │        │ 全部 QWidget /   │
 │ VideoItem      │        │  QMediaPlayer    │        │ QAbstractButton  │
 │ VideoList 族   │        │  QAudioOutput    │        │ 派生（全自绘）    │
 │ SnapshotInfo   │        │  QVideoSink      │        └──────────────────┘
 └───────┬───────┘        └──────────────────┘                 ▲
         │ 提供数据                                         │ 绘制取色
         └──────────────────────┬───────────────────────────┘
                                ▼
                    ┌────────────────────────┐        ┌────────────────┐
                    │ 基础设施层              │        │ ThemeManager   │
                    │ AppPaths（目录定位）     │        │ 单例 / 3 主题  │
                    │ Icons（43 个矢量图标）   │        │ ThemePalette   │
                    └────────────────────────┘        └────────────────┘
```

### 1.2 继承关系一览

| 基类 | 派生类 | 说明 |
| --- | --- | --- |
| `QWidget` | `MainWindow`、`VideoCanvas`、`ToastBar`、`TimelineSlider`、`VolumeSlider`、`HeroBanner`、`VideoCard`、`VideoRow`、`SnapshotCard`、`QueueRow` | 自绘窗口 / 控件 |
| `QAbstractButton` | `IconButton`、`PillButton`、`NavItem`、`ThemeChip`、`PlayButton` | 统一“可点击 + 可悬停 + 自绘” |
| `QLineEdit` | `SearchBox` | 内嵌放大镜与清除按钮的搜索框 |
| `QDialog` | `ConfirmDialog` | 圆角自绘确认对话框 |
| `QObject` | `PlayerEngine`、`LibraryManager`、`MediaProbe`、`CaptureManager` | 信号/定时器/生命周期管理 |
| `VideoList`（抽象） | `LocalVideoList`、`FavoriteList` | **多态核心**：`kindName()`、`accepts()` 纯虚 |

### 1.3 对象所有权与生命周期

| 对象 | 创建者 | 销毁 | 备注 |
| --- | --- | --- | --- |
| `MainWindow` | `main()` 栈对象 | 随 `main` 返回 | 窗口关闭触发 `closeEvent → saveAll()` |
| `LibraryManager` / `CaptureManager` / `PlayerEngine` | `MainWindow` 构造（`parent = this`） | Qt 父子机制 | 引擎析构时先 `stop()` 再释放 |
| 页面、卡片、队列行 | `MainWindow::refresh* / fill*` 动态创建 | `clearLayout()` 中 `deleteLater()` 或 `delete` | 每次刷新重建，避免脏状态 |
| `ToastBar` / `QSizeGrip` | `MainWindow` | Qt 父子机制 | 不进入布局，`raise()` 悬浮 |
| `QMediaPlayer` 等 | `PlayerEngine` 内部 `new` 并指定 parent | 随引擎 | 外部只看到语义化接口 |
| `ThemeManager` | 函数内静态单例 | 进程结束 | 切换主题只改索引并触发 `onChanged` |

### 1.4 解耦方式

- **数据 → 界面**：`LibraryManager::onLibraryChanged / onImportProgress / onNotice`、`CaptureManager::onChanged`
  都是 `std::function` 回调，由 `MainWindow` 构造时装配；数据层**不 include 任何界面头文件**。
- **引擎 → 界面**：`PlayerEngine` 只向外抛语义事件（`onFrame(QImage)`、`onProgress`、`onEnded` 等）。
- **控件 → 业务**：`VideoCard / VideoRow / QueueRow / SnapshotCard` 只暴露回调（`onPlay / onToggleFav / …`），
  由 `MainWindow` 绑定到具体业务函数，卡片自身不认识 `LibraryManager`。

---

## §2 第二层：模块层（逐类职责）

### 2.1 程序入口 `main.cpp`

- 创建 `QApplication`，设置全局字体 `Microsoft YaHei UI 13px`；窗口图标优先加载 `assets/app.ico`，
  缺失时由 `iconPixmap(Icon::Play, …)` 现画；显示 `MainWindow`。

### 2.2 主题模块 `Theme.h / Theme.cpp`

| 类型 | 说明 |
| --- | --- |
| `struct ThemePalette` | 一套主题的 24 个颜色槽位：`id / name / tagline / dark / bg / bg2 / panel / panelHi / card / cardHover / canvas / text / subText / faint / border / accent / accent2 / accent3 / danger / ok`，外加派生高亮色 |
| `class ThemeManager` | 单例；持有三套 `ThemePalette`（`midnight` 午夜霓虹、`cream` 奶油晨光、`mint` 薄荷汽水）；`setTheme(i)` 切换并发 `onChanged`；静态 `globalStyleSheet(p)` 生成全局 QSS（QToolTip / QMenu / QScrollBar / `QLineEdit#searchBox` / 若干 objectName 标签）；静态工具 `rgba(c,a)`、`withAlpha(c,a)` |

### 2.3 图标模块 `Icons.h / Icons.cpp`

| 类型 | 说明 |
| --- | --- |
| `enum class Icon` | 43 个图标：播放/暂停/上下一部/重载/心形(空心/实心)/相机/删除/复制/加号/搜索/时钟/胶片/文件夹/音量/静音/全屏/退出全屏/返回/关闭/最小化/最大化/随机/循环/单曲/网格/列表/调色板/更多/对勾/星芒/箭头/图片/信息/编辑/衣架 等 |
| `drawIcon(QPainter&, Icon, const QRectF&, const QColor&)` | 在 24×24 逻辑网格内用路径绘制，按目标矩形自动缩放，支持任意 DPR 清晰显示 |
| `iconPixmap(Icon, px, color, dpr)` | 生成 `QPixmap`，用于窗口图标、按钮位图缓存等 |

### 2.4 数据模块 `Models.h / Models.cpp`

| 类型 | 角色 | 关键职责 |
| --- | --- | --- |
| `namespace AppPaths` | 路径服务 | `home()` 从可执行文件位置向上探测含 `assets` 或 `LoveFilm.dev` 的目录；`dataDir/snapshotsDir/videosDir/coversDir/ensureDirs`；`toStored` 绝对→相对、`toAbsolute` 相对→绝对，保证工程可整体搬移 |
| `struct VideoItem` | 影片实体 | 14 个字段；`durationText/sizeText/resolutionText/formatText/metaLine`；`toJson/fromJson`；静态 `prettyDuration/prettySize/prettyTime` |
| `class VideoList` | 列表抽象基类 | 存 `QVector<VideoItem>`；`addItem` 去重、`removeItem/contains/indexOf/find/size/items`；**纯虚 `kindName()`、`accepts()`** |
| `class LocalVideoList : VideoList` | 本地片库 | `accepts`：`filePath` 非空且 `title` 非空；`kindName` = “本地片库” |
| `class FavoriteList : VideoList` | 收藏夹 | `accepts`：`favorite == true` 且 `id` 非空；`sync(item)` 同步条目信息变化；`kindName` = “收藏夹” |
| `enum class SortMode` | 排序方式 | `RecentAdded / TitleAsc / DurationDesc / SizeDesc` |
| `class MediaProbe : QObject` | 异步探测 | 串行探测一组文件，用隐藏的 `QMediaPlayer` 读时长/分辨率/帧率，4.5s 超时兜底，逐文件回调 `onFile/done…`，全部完成回调 `onFinished` |
| `class LibraryManager : QObject` | 媒体库业务 | `loadOrInit`（首次扫描 videos 目录并 `applyBuiltinMeta`）、`saveAll`、`importPaths`（复制/登记 → 探测 → 入库）、`toggleFavorite`、`duplicate`、`remove`、`touchPlayed`、`updateDuration`、`renameTitle`、`query(keyword, mode, favOnly)`、`totalDurationMs/totalSize`、`supportedSuffixes()` |
| `struct SnapshotInfo` | 抓帧记录 | `imagePath/videoTitle/videoPath/frameNo/positionMs/createdAt/width/height/fileSize/fps`；`positionText/sizeText/resolutionText/timeText`；`toJson/fromJson` |
| `class CaptureManager : QObject` | 抓帧相册 | `load/save`；`capture(frame, title, path, frameNo, posMs, fps)` 存 PNG 并按时间倒序插入；`removeAt`；`count/items/totalBytes/dir/indexPath` |

### 2.5 引擎模块 `PlayerEngine.h / PlayerEngine.cpp`

| 类型 | 说明 |
| --- | --- |
| `enum class LoopMode` | `Sequential`（顺序，播完停在末尾）、`ListLoop`（列表循环）、`SingleLoop`（单曲循环）、`Shuffle`（随机） |
| `class PlayerEngine : QObject` | 封装 `QMediaPlayer + QAudioOutput + QVideoSink`；控制：`playFile / togglePlayPause / pause / resume / reload / stop / seek / setVolume / setMuted / setRate / setLoopMode`；查询：`isPlaying / hasSource / position / duration / volume / isMuted / rate / loopMode / currentPath / fpsGuess / decodedFrames`；事件：`onPlayingChanged / onProgress / onDurationChanged / onMediaReady / onEnded / onError / onFrame`。内部用 `playbackStateChanged` 推导播放状态（去重后发 `onPlayingChanged`）；单曲循环在 `EndOfMedia` 内部 `setPosition(0)+play()` 且不触发 `onEnded`；`fpsGuess()` 优先元数据帧率、否则用 1 秒窗口解码帧数估算 |

### 2.6 控件模块 `Widgets.h / Widgets.cpp`

| 类 | 基类 | 外观与用途 |
| --- | --- | --- |
| `IconButton` | `QAbstractButton` | 纯图标按钮，支持圆角/尺寸/自定义常态·悬停·选中色，用于标题栏、卡片操作、切换按钮 |
| `PillButton` | `QAbstractButton` | 胶囊按钮：`PillStyle` 7 种（Primary 渐变 / Soft / Ghost / Outline / Danger / White / Glass），可带图标，用于导入、抓帧、排序、对话框 |
| `NavItem` | `QAbstractButton` | 侧边栏导航项（图标 + 文字 + 可选徽章计数 + 左侧高亮条） |
| `ThemeChip` | `QAbstractButton` | 三色板主题选择器，选中显示描边与对勾 |
| `SearchBox` | `QLineEdit` | 圆角搜索框：左侧自绘放大镜、右侧清除按钮、占位文字“搜索片名、类型、标签…” |
| `TimelineSlider` | `QWidget` | 播放进度条：悬停显示时间气泡、拖动时发 `onSeek`、拖动状态 `onDraggingChanged` |
| `VideoCanvas` | `QWidget` | 16:9 视频画布：`setFrame(QImage)` 缩放裁剪显示；加载态“正在点亮银幕…”+ 旋转指示；暂停遮罩 + 大播放圆；错误态；空态；`onClick/onDoubleClick` |
| `ToastBar` | `QWidget` | 悬浮提示条：`showMessage`（2.4s 自动隐藏）/ `showSticky`（常驻，如导入进度）/ `hideToast`；淡入淡出动画 |
| `PlayButton` | `QAbstractButton` | 播放页主按钮：渐变圆 + 发光，`setPlaying` 切换播放/暂停图标 |
| `VolumeSlider` | `QWidget` | 0–100 音量条（定制绘制，点击/拖动） |
| `ConfirmDialog` | `QDialog` | 圆角确认框：标题/说明/危险按钮文案；`static bool ask(parent,title,message,okText,danger)` |

### 2.7 卡片模块 `Cards.h / Cards.cpp`

| 类 | 说明 |
| --- | --- |
| `VideoCard` | 海报卡片（固定高 248）：16:9 封面或渐变海报 + 标题 + `metaLine`；悬停显示播放圆/复制/删除；右上心形收藏；右键菜单回调 |
| `VideoRow` | 列表视图行（高 68）：序号 + 小海报 + 标题 + 元信息 + 时长 + 心形/复制/删除 |
| `SnapshotCard` | 抓帧卡片（高 252）：缩略图铺满 + 左上“#帧号”角标 + “片名 · 00:07.5” + “分辨率 · 大小 · 时间”；悬停删除；点击打开 |
| `QueueRow` | 队列行（高 58）：当前项渐变高亮 + 三根跳动音柱（`setPhase` 由 `MainWindow` 的定时器推动） |
| `HeroBanner` | 媒体库顶部推荐横幅（高 170）：动态渐变 + 漂浮光斑 + 星星 + 右侧海报堆叠 + “今日推荐” + 标题/推荐语 + “立即播放/换一部” |

> 匿名命名空间辅助：`blendColor`、`loadCover`（封面缓存 `QHash`）、`posterPreset(seed)`（6 组渐变海报预设）、
> `drawPoster`、`drawChip`。所有卡片**不保存业务数据副本的引用**，只保存值拷贝的 `VideoItem`，刷新时整体重建。

### 2.8 主窗口 `MainWindow.h / MainWindow.cpp`

`class MainWindow : public QWidget`（无边框）。内部职责分五块：

1. **窗口外壳**：背景渐变 + 氛围光斑（`paintEvent`）、标题栏（搜索、最小/最大/关闭、拖动、双击最大化）、
   侧边栏、右下角 `QSizeGrip`、`ToastBar`、`QStackedWidget`。
2. **四页面**：`PageLibrary`、`PageFavorites`、`PageGallery`、`PagePlayer`；
   `goPage()` 切换并触发对应刷新（`refreshLibrary / refreshFavorites / refreshGallery / refreshPlayer`）。
3. **列表呈现**：`fillGrid()` 根据 `m_listView` 选择 `VideoCard`（三列网格）或 `VideoRow`（单列列表）；
   `m_sortMode` 由“排序”按钮循环切换；搜索关键字来自 `SearchBox`，统一走 `LibraryManager::query()`。
4. **播放业务**：`playById → buildQueueFor → startPlayback`；`playNext/playPrev` 按 `LoopMode` 计算；
   `togglePlayPause / reloadCurrent / skipBy / stepVolume / toggleMute / cycleRate / cycleLoopMode /
   toggleFavorite / captureFrame / toggleFullscreen`；`onProgress` 更新进度条与“已播放 / 总时长 / 剩余”。
5. **条目与相册管理**：`duplicateItem`、`deleteItem`（`ConfirmDialog::ask`）、`copyItemPath`、
   `showItemMenu`（QMenu + 自绘图标）、`openSnapshot`、`deleteSnapshot`、`showSnapshotMenu`、`importVideos`。
6. **输入与持久化**：`keyPressEvent`（Space/←→/↑↓/M/F11/Esc）、`dragEnterEvent/dropEvent`（拖放导入）、
   `closeEvent`（保存数据与窗口状态）。
7. **自测钩子**：成员 `LF_DEBUG` 条件下不改变业务；外部 `runner.exe` 通过 Qt 元对象与 `QApplication::sendEvent`
   驱动，无需在主窗口里写测试代码。

---

## §3 第三层：接口层（成员与方法契约）

### 3.1 `VideoList` 家族（多态点）

```cpp
class VideoList {
public:
    explicit VideoList(const QString& displayName);
    virtual ~VideoList() = default;
    virtual QString kindName() const = 0;                  // 多态①
    virtual bool accepts(const VideoItem& item) const = 0; // 多态②
    virtual bool addItem(const VideoItem& item);           // 校验 accepts + 按 id 去重
    bool removeItem(const QString& id);
    bool contains(const QString& id) const;
    int indexOf(const QString& id) const;
    VideoItem* find(const QString& id);
    const VideoItem* find(const QString& id) const;
    int size() const;  bool isEmpty() const;
    const QVector<VideoItem>& items() const;
    QString displayName() const;
protected:
    QString m_name;                 // “媒体库” / “我的收藏”
    QVector<VideoItem> m_items;
};
```

- `LibraryManager` **不是**用两个普通容器，而是持有 `LocalVideoList m_local` 与 `FavoriteList m_favorites`：
  `toggleFavorite` 改 `favorite` 后，`m_favorites.addItem / removeItem / sync` 分别负责入夹、出夹、同步。
- 后续若增加“最近播放 / 待看清单”，只需再派生一个 `VideoList` 并实现 `accepts()`，界面查询逻辑不变。

### 3.2 `LibraryManager` 关键方法

| 方法 | 行为 | 副作用 / 回调 |
| --- | --- | --- |
| `loadOrInit()` | 读 `library.json` 到 `m_local`，读 `favorites.json` 同步进 `m_favorites`；文件不存在时扫描 `assets/videos` 并套内置元数据 | 返回是否成功；首次会写盘 |
| `importPaths(paths)` | 过滤支持的扩展名；外部文件复制进 `assets/videos`（同名自动加序号）；调用 `MediaProbe` 异步探测 | `onImportProgress`、`onNotice`、完成时 `onLibraryChanged` + `saveAll` |
| `toggleFavorite(id)` | 取反 `favorite`；同步 `m_favorites` | 立即 `saveAll()` + `onLibraryChanged`；返回新状态 |
| `duplicate(id)` | 复制条目，标题加“（副本）”，生成新 id 与新副本文件（或同路径引用） | 入 `m_local` 头部，`saveAll()`，返回新 id |
| `remove(id)` | 从 `m_local` 与 `m_favorites` 同时移除 | `saveAll()`；不删除磁盘源文件 |
| `query(keyword, mode, favOnly)` | 大小写不敏感匹配标题/标签/推荐语；按 `SortMode` 排序 | 纯函数，不改数据 |
| `totalDurationMs()/totalSize()` | 统计当前收藏/全部 | 供统计文案 |

### 3.3 `CaptureManager::capture` 的数据契约

```cpp
SnapshotInfo capture(const QImage& frame, const QString& videoTitle, const QString& videoPath,
                     qint64 frameNo, qint64 positionMs, double fps);
```

1. 文件名：`safeName(videoTitle)_第<frameNo>帧_<yyyyMMdd-HHmmss>.png`，保存到 `snapshots/`（失败返回空记录并提示）；
2. 读取落盘文件的 `size()` 作为 `fileSize`，`width/height = frame.size()`；
3. `createdAt = QDateTime::currentMSecsSinceEpoch()`，连同 `videoPath`（相对路径存储）写入 `snapshots.json`；
4. `prepend` 到 `m_items`，调用 `onChanged()`，由 `MainWindow` 刷新相册与徽章。

### 3.4 `PlayerEngine` 状态机与回调

```
playFile(path) ─▶ stop() → setSource(file) → setRate/Volume → play()
        │
        ├─ playbackStateChanged(Playing)   ─▶ onPlayingChanged(true)   [去重 m_lastPlaying]
        ├─ playbackStateChanged(Paused)    ─▶ onPlayingChanged(false)
        ├─ videoFrameChanged(frame)        ─▶ QImage 转换 → onFrame(img)
        ├─ positionChanged                 ─▶ onProgress(pos, duration)（单曲循环期间抑制）
        └─ mediaStatusChanged(EndOfMedia)  ─┬─ SingleLoop：setPosition(0) + play()，不触发 onEnded
                                             └─ 其他：onEnded() → MainWindow::playNext(true)
```

- `reload()` 必须 `stop(); setSource(QUrl()); setSource(file); play()`：先清空媒体再重设，否则同一 URL 不会重新开始。
- `fpsGuess()`：优先 `QMediaMetaData::VideoFrameRate`，否则用最近 1 秒 `m_measureFrames` 估算，0 时兜底 24。
- 最大音量/静音/倍速都在引擎内保存并在 `playFile()` 后重新应用。

### 3.5 自绘控件公共约定

| 约定 | 说明 |
| --- | --- |
| 配色 | 只通过 `ThemeManager::pal()` 取当前 `ThemePalette`；半透明用 `ThemeManager::rgba(c, a)` |
| 圆角 | `QPainterPath::addRoundedRect(rect, r, r)`；卡片 16px、按钮胶囊 = 高度一半 |
| 悬停 | `enterEvent/leaveEvent` 里改 `m_hover` 并 `update()`；模态/交互不依赖 QSS `:hover` |
| 光标 | 可点击控件构造时 `setCursor(Qt::PointingHandCursor)`；禁用焦点框 `setFocusPolicy(Qt::NoFocus)` |
| 抗锯齿 | 每个 `paintEvent` 开头 `p.setRenderHint(QPainter::Antialiasing)` |
| 字体 | `uiFont(px, weight, letterSpacing)` 统一 `Microsoft YaHei UI` + 像素字号（不随系统缩放模糊） |
| 尺寸 | 卡片/按钮 `sizeHint()` 固定；网格由 `QGridLayout` 均分列宽，卡片水平方向 `Expanding` |
| 回调 | 卡片类不暴露自定义信号，全部用 `std::function<void(...)>` 成员，由 `MainWindow` 赋值 |

### 3.6 `MainWindow` 成员分组（节选）

| 分组 | 主要成员 |
| --- | --- |
| 模型 | `m_lib`（`LibraryManager*`）、`m_cap`（`CaptureManager*`）、`m_engine`（`PlayerEngine*`） |
| 外壳 | `m_sideBar`、`m_titleBar`、`m_stack`、`m_toast`、`m_grip`、`m_dragOffset`、`m_isFullscreen` |
| 媒体库 | `m_libGridHost/m_libGrid`、`m_libListHost/m_libList`、`m_libEmpty`、`m_hero`、`m_libStats`、`m_sortBtn`、`m_viewGridBtn/m_viewListBtn`、`m_searchBox` |
| 收藏 / 相册 | `m_favGridHost/m_favGrid/m_favEmpty/m_favStats`、`m_galGridHost/m_galGrid/m_galEmpty/m_galStats` |
| 播放页 | `m_canvas`、`m_timeline`、`m_timeLabel`、`m_timeInfoLabel`、`m_btnPlay/Prev/Next/Reload/Fav/Back/Fullscreen/Loop/Mute`、`m_rateBtn`、`m_captureBtn`、`m_volSlider`、`m_playerTitle/m_playerMeta` |
| 队列 | `m_queuePanel`、`m_queueCount`、`m_queueSource`、`m_queueHost`、`m_queueRows`、`m_queueOrder`、`m_currentId`、`m_queueFromFav`、`m_queueTimer/m_queuePhase` |
| 状态 | `m_listView`（网格/列表）、`m_sortMode`、`m_heroIndex`、`m_scrubbing`、`m_wasMaximized` |

### 3.7 外部依赖类（Qt 提供，被封装的部分）

| Qt 类 | 使用位置 | 说明 |
| --- | --- | --- |
| `QMediaPlayer` | `PlayerEngine`、`MediaProbe` | 解码与播放；`setVideoSink` 接管帧输出；`setAudioOutput` 接管音频 |
| `QAudioOutput` | `PlayerEngine` | 音量/静音由引擎与 `QAudioOutput` 双向同步 |
| `QVideoSink` | `PlayerEngine` | `videoFrameChanged` → `QImage`，是抓帧的唯一帧源 |
| `QMediaMetaData` | `PlayerEngine` | 读取 `Duration / Resolution / VideoFrameRate` |
| `QJsonDocument / QJsonObject / QJsonArray` | `Models.cpp` | 数据持久化（UTF-8） |
| `QFileDialog` | `MainWindow::importVideos` | 多选视频导入 |
| `QMenu` + `QDesktopServices` | `MainWindow` | 右键菜单；打开抓帧图片 / 相册文件夹 |
| `QGraphicsOpacityEffect` + `QPropertyAnimation` | `ToastBar` | 提示条淡入淡出 |
| `QTimer` | `MainWindow`、`PlayerEngine`、`MediaProbe` | 队列音柱动画；帧率窗口；探测超时 |

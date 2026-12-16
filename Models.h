#pragma once
// ============================================================================
//  Models.h —— 数据层：视频信息类、列表类层次、媒体库管理器、抓帧相册
//  设计要点：VideoList 抽象基类 → LocalVideoList / FavoriteList 派生（多态）
// ============================================================================
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QJsonObject>
#include <QSize>
#include <QImage>
#include <QTimer>
#include <functional>

class QMediaPlayer;

// ---------------------------- 应用目录定位 ----------------------------
namespace AppPaths {
    QString home();          // 工程根目录（含 assets / data 的那一层）
    QString dataDir();       // home/data
    QString snapshotsDir();  // home/snapshots
    QString videosDir();     // home/assets/videos
    QString coversDir();     // home/assets/covers
    void ensureDirs();
    QString toStored(const QString& absPath);   // 绝对路径 → 存入 JSON 的相对路径
    QString toAbsolute(const QString& stored);  // 相对路径 → 运行时绝对路径
}

// ---------------------------- 视频信息类 ----------------------------
struct VideoItem {
    QString id;            // 唯一编号
    QString title;         // 片名
    QString filePath;      // 视频文件绝对路径
    QString tagline;       // 一句话推荐语
    QString tags;          // 类型标签，如「科幻 · 冒险」
    QString coverPath;     // 封面图路径（可为空，为空时程序绘制渐变海报）
    qint64  durationMs = 0;// 时长（毫秒）
    qint64  fileSize = 0;  // 文件大小（字节）
    int     width = 0;     // 画面宽
    int     height = 0;    // 画面高
    int     hueSeed = 0;   // 渐变海报配色种子
    bool    favorite = false;
    int     playCount = 0;
    qint64  addedAt = 0;   // 入库时间
    qint64  lastPlayedAt = 0;

    QString durationText() const;      // 00:24
    QString sizeText() const;          // 12.4 MB
    QString resolutionText() const;    // 1280×720
    QString formatText() const;        // MP4
    QString metaLine() const;          // MP4 · 1280×720 · 12.4 MB
    QJsonObject toJson() const;
    static VideoItem fromJson(const QJsonObject& o);

    static QString prettyDuration(qint64 ms);
    static QString prettySize(qint64 bytes);
    static QString prettyTime(qint64 ms);
};

// ---------------------------- 视频列表类层次 ----------------------------
class VideoList {
public:
    explicit VideoList(const QString& displayName);
    virtual ~VideoList() = default;

    virtual QString kindName() const = 0;                       // 多态：列表类型名
    virtual bool accepts(const VideoItem& item) const = 0;      // 多态：准入校验
    virtual bool addItem(const VideoItem& item);                // 去重后加入

    bool removeItem(const QString& id);
    bool contains(const QString& id) const;
    int indexOf(const QString& id) const;
    VideoItem* find(const QString& id);
    const VideoItem* find(const QString& id) const;
    int size() const { return m_items.size(); }
    bool isEmpty() const { return m_items.isEmpty(); }
    const QVector<VideoItem>& items() const { return m_items; }
    QString displayName() const { return m_name; }

protected:
    QString m_name;
    QVector<VideoItem> m_items;
};

// 本地片库：所有的视频都放在这里
class LocalVideoList : public VideoList {
public:
    LocalVideoList() : VideoList(QStringLiteral("媒体库")) {}
    QString kindName() const override { return QStringLiteral("本地片库"); }
    bool accepts(const VideoItem& item) const override;
};

// 收藏夹：只接收 favorite == true 的条目，并按收藏时间排序
class FavoriteList : public VideoList {
public:
    FavoriteList() : VideoList(QStringLiteral("我的收藏")) {}
    QString kindName() const override { return QStringLiteral("收藏夹"); }
    bool accepts(const VideoItem& item) const override;
    void sync(const VideoItem& item);   // 收藏条目信息变化时同步
};

// 列表排序方式（界面上的“排序”按钮循环切换）
enum class SortMode { RecentAdded, TitleAsc, DurationDesc, SizeDesc };

// ---------------------------- 媒体探测（异步读取时长/分辨率） ----------------------------
class MediaProbe : public QObject {
public:
    explicit MediaProbe(QObject* parent = nullptr);
    void probe(const QStringList& paths,
               std::function<void(const QString& path, qint64 durMs, QSize res, double fps, bool ok)> onFile,
               std::function<void(int done, int total, const QString& path)> onProgress,
               std::function<void()> onFinished);
    bool busy() const { return m_busy; }

private:
    void startNext();
    void settle(bool ok);

    QMediaPlayer* m_player = nullptr;
    QTimer* m_deadline = nullptr;
    QStringList m_queue;
    int m_index = 0;
    bool m_busy = false;
    bool m_settled = true;
    std::function<void(const QString&, qint64, QSize, double, bool)> m_onFile;
    std::function<void(int, int, const QString&)> m_onProgress;
    std::function<void()> m_onFinished;
};

// ---------------------------- 媒体库管理器 ----------------------------
class LibraryManager : public QObject {
public:
    LibraryManager(const QString& dataDir, const QString& videosDir, QObject* parent = nullptr);

    bool loadOrInit();                 // 读取 library.json / favorites.json；首次运行自动扫描视频目录
    void saveAll() const;

    void importPaths(const QStringList& paths);   // 导入新视频（异步探测后入库）
    bool isImporting() const { return m_probe->busy(); }

    const QVector<VideoItem>& allItems() const { return m_local.items(); }
    const QVector<VideoItem>& favoriteItems() const { return m_favorites.items(); }
    int favoriteCount() const { return m_favorites.size(); }
    const VideoItem* item(const QString& id) const;

    bool toggleFavorite(const QString& id);       // 收藏 / 取消收藏，返回新状态
    QString duplicate(const QString& id);         // 复制条目，返回新编号
    void remove(const QString& id);               // 删除条目（同时清理收藏）
    void touchPlayed(const QString& id);          // 记录播放次数
    void updateDuration(const QString& id, qint64 ms);
    bool renameTitle(const QString& id, const QString& newTitle);

    QVector<VideoItem> query(const QString& keyword, SortMode mode, bool favOnly) const;

    qint64 totalDurationMs() const;
    qint64 totalSize() const;

    // 事件回调（由 MainWindow 装配）
    std::function<void()> onLibraryChanged;
    std::function<void(int, int, const QString&)> onImportProgress;
    std::function<void(const QString& msg)> onNotice;

    static QStringList supportedSuffixes();

private:
    void scanFolder();
    void applyBuiltinMeta(VideoItem& item) const;
    void writeJsonFile(const QString& path, const QJsonObject& root) const;

    LocalVideoList m_local;
    FavoriteList m_favorites;
    QString m_dataDir;
    QString m_videosDir;
    MediaProbe* m_probe = nullptr;
    int m_probeSeq = 0;
};

// ---------------------------- 抓帧记录与相册管理 ----------------------------
struct SnapshotInfo {
    QString imagePath;      // 图像文件绝对路径
    QString videoTitle;     // 来源影片
    QString videoPath;      // 来源视频路径
    qint64  frameNo = 0;    // 帧号
    qint64  positionMs = 0; // 抓取时刻（毫秒）
    qint64  createdAt = 0;  // 抓取时刻（系统时间）
    int     width = 0;
    int     height = 0;
    qint64  fileSize = 0;   // 图像文件大小（字节）
    double  fps = 0;        // 换算帧号时采用的帧率

    QString positionText() const;   // 00:07.5
    QString sizeText() const;
    QString resolutionText() const;
    QString timeText() const;       // 2026-12-16 13:30:05
    QJsonObject toJson() const;
    static SnapshotInfo fromJson(const QJsonObject& o);
};

class CaptureManager : public QObject {
public:
    explicit CaptureManager(const QString& dir, QObject* parent = nullptr);

    bool load();
    bool save() const;

    // 抓取一帧：保存 PNG、生成元信息并写入相册索引
    SnapshotInfo capture(const QImage& frame, const QString& videoTitle, const QString& videoPath,
                         qint64 frameNo, qint64 positionMs, double fps);
    void removeAt(int index);

    int count() const { return m_items.size(); }
    const QVector<SnapshotInfo>& items() const { return m_items; }
    qint64 totalBytes() const;
    QString dir() const { return m_dir; }
    QString indexPath() const;

    std::function<void()> onChanged;

private:
    QString safeName(const QString& s) const;

    QString m_dir;
    QVector<SnapshotInfo> m_items;
};

#include "Models.h"
#include "Theme.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QDateTime>
#include <QUuid>
#include <QMediaPlayer>
#include <QMediaMetaData>
#include <QUrl>
#include <QSet>
#include <algorithm>

// ============================================================================
//  AppPaths —— 定位工程根目录，保证 exe 放在工程根或 bin 子目录都能跑
// ============================================================================
namespace AppPaths {

QString home() {
    static QString cached;
    if (!cached.isEmpty()) return cached;
    QStringList candidates;
    const QString app = QCoreApplication::applicationDirPath();
    candidates << app << app + "/.." << app + "/../.."
               << QDir::currentPath() << QDir::currentPath() + "/..";
    for (const QString& c : candidates) {
        QDir d(c);
        if (d.exists("assets") || d.exists("LoveFilm.dev")) {
            cached = QDir::cleanPath(d.absolutePath());
            return cached;
        }
    }
    cached = QDir::cleanPath(app);
    return cached;
}

QString dataDir() { return home() + "/data"; }
QString snapshotsDir() { return home() + "/snapshots"; }
QString videosDir() { return home() + "/assets/videos"; }
QString coversDir() { return home() + "/assets/covers"; }

void ensureDirs() {
    QDir().mkpath(dataDir());
    QDir().mkpath(snapshotsDir());
    QDir().mkpath(videosDir());
}

QString toStored(const QString& absPath) {
    if (absPath.isEmpty()) return absPath;
    const QString homePath = home() + "/";
    const QString clean = QDir::cleanPath(absPath);
    if (clean.startsWith(homePath, Qt::CaseInsensitive))
        return clean.mid(homePath.size());
    return absPath;
}

QString toAbsolute(const QString& stored) {
    if (stored.isEmpty()) return stored;
    if (QDir::isAbsolutePath(stored)) return QDir::cleanPath(stored);
    return QDir::cleanPath(home() + "/" + stored);
}

} // namespace AppPaths

// ============================================================================
//  VideoItem —— 视频信息类
// ============================================================================
QString VideoItem::prettyDuration(qint64 ms) {
    if (ms < 0) ms = 0;
    const qint64 totalSec = ms / 1000;
    const qint64 h = totalSec / 3600;
    const qint64 m = (totalSec % 3600) / 60;
    const qint64 s = totalSec % 60;
    if (h > 0)
        return QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
    return QString("%1:%2").arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}

QString VideoItem::prettySize(qint64 bytes) {
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    const double kb = bytes / 1024.0;
    if (kb < 1024) return QString("%1 KB").arg(kb, 0, 'f', 0);
    const double mb = kb / 1024.0;
    if (mb < 1024) return QString("%1 MB").arg(mb, 0, 'f', 1);
    return QString("%1 GB").arg(mb / 1024.0, 0, 'f', 2);
}

QString VideoItem::prettyTime(qint64 ms) {
    return QDateTime::fromMSecsSinceEpoch(ms).toString("yyyy-MM-dd HH:mm");
}

QString VideoItem::durationText() const { return prettyDuration(durationMs); }
QString VideoItem::sizeText() const { return prettySize(fileSize); }

QString VideoItem::resolutionText() const {
    if (width <= 0 || height <= 0) return QStringLiteral("—");
    return QString("%1×%2").arg(width).arg(height);
}

QString VideoItem::formatText() const {
    const QString suf = QFileInfo(filePath).suffix().toUpper();
    return suf.isEmpty() ? QStringLiteral("VIDEO") : suf;
}

QString VideoItem::metaLine() const {
    return QString("%1 · %2 · %3").arg(formatText(), resolutionText(), sizeText());
}

QJsonObject VideoItem::toJson() const {
    QJsonObject o;
    o.insert("id", id);
    o.insert("title", title);
    o.insert("filePath", AppPaths::toStored(filePath));
    o.insert("tagline", tagline);
    o.insert("tags", tags);
    o.insert("coverPath", AppPaths::toStored(coverPath));
    o.insert("durationMs", double(durationMs));
    o.insert("fileSize", double(fileSize));
    o.insert("width", width);
    o.insert("height", height);
    o.insert("hueSeed", hueSeed);
    o.insert("favorite", favorite);
    o.insert("playCount", playCount);
    o.insert("addedAt", double(addedAt));
    o.insert("lastPlayedAt", double(lastPlayedAt));
    return o;
}

VideoItem VideoItem::fromJson(const QJsonObject& o) {
    VideoItem v;
    v.id = o.value("id").toString();
    v.title = o.value("title").toString();
    v.filePath = AppPaths::toAbsolute(o.value("filePath").toString());
    v.tagline = o.value("tagline").toString();
    v.tags = o.value("tags").toString();
    v.coverPath = AppPaths::toAbsolute(o.value("coverPath").toString());
    v.durationMs = qint64(o.value("durationMs").toDouble());
    v.fileSize = qint64(o.value("fileSize").toDouble());
    v.width = o.value("width").toInt();
    v.height = o.value("height").toInt();
    v.hueSeed = o.value("hueSeed").toInt();
    v.favorite = o.value("favorite").toBool();
    v.playCount = o.value("playCount").toInt();
    v.addedAt = qint64(o.value("addedAt").toDouble());
    v.lastPlayedAt = qint64(o.value("lastPlayedAt").toDouble());
    if (v.id.isEmpty()) v.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    return v;
}

// ============================================================================
//  VideoList / LocalVideoList / FavoriteList —— 列表类层次
// ============================================================================
VideoList::VideoList(const QString& displayName) : m_name(displayName) {}

bool VideoList::addItem(const VideoItem& item) {
    if (!accepts(item)) return false;
    const int idx = indexOf(item.id);
    if (idx >= 0) { m_items[idx] = item; return false; }
    m_items.append(item);
    return true;
}

bool VideoList::removeItem(const QString& id) {
    const int idx = indexOf(id);
    if (idx < 0) return false;
    m_items.removeAt(idx);
    return true;
}

bool VideoList::contains(const QString& id) const { return indexOf(id) >= 0; }

int VideoList::indexOf(const QString& id) const {
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items.at(i).id == id) return i;
    return -1;
}

VideoItem* VideoList::find(const QString& id) {
    const int idx = indexOf(id);
    return idx >= 0 ? &m_items[idx] : nullptr;
}

const VideoItem* VideoList::find(const QString& id) const {
    const int idx = indexOf(id);
    return idx >= 0 ? &m_items.at(idx) : nullptr;
}

bool LocalVideoList::accepts(const VideoItem& item) const {
    return !item.filePath.isEmpty() && !item.title.isEmpty();
}

bool FavoriteList::accepts(const VideoItem& item) const {
    return item.favorite && !item.id.isEmpty();
}

void FavoriteList::sync(const VideoItem& item) {
    const int idx = indexOf(item.id);
    if (idx >= 0) m_items[idx] = item;
}

// ============================================================================
//  MediaProbe —— 异步探测视频时长 / 分辨率 / 帧率
// ============================================================================
MediaProbe::MediaProbe(QObject* parent) : QObject(parent) {
    m_player = new QMediaPlayer(this);
    m_deadline = new QTimer(this);
    m_deadline->setSingleShot(true);

    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus st) {
        if (!m_busy || m_settled) return;
        if (st == QMediaPlayer::LoadedMedia || st == QMediaPlayer::BufferedMedia || st == QMediaPlayer::EndOfMedia)
            settle(true);
        else if (st == QMediaPlayer::InvalidMedia)
            settle(false);
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString&) {
        if (m_busy && !m_settled) settle(false);
    });
    connect(m_deadline, &QTimer::timeout, this, [this]() {
        if (m_busy && !m_settled) settle(false);
    });
}

void MediaProbe::probe(const QStringList& paths,
                       std::function<void(const QString&, qint64, QSize, double, bool)> onFile,
                       std::function<void(int, int, const QString&)> onProgress,
                       std::function<void()> onFinished) {
    if (m_busy) return;
    m_queue = paths;
    m_index = 0;
    m_onFile = std::move(onFile);
    m_onProgress = std::move(onProgress);
    m_onFinished = std::move(onFinished);
    if (m_queue.isEmpty()) { if (m_onFinished) m_onFinished(); return; }
    m_busy = true;
    startNext();
}

void MediaProbe::startNext() {
    if (m_index >= m_queue.size()) {
        m_busy = false;
        auto cb = m_onFinished;
        m_onFile = nullptr; m_onProgress = nullptr; m_onFinished = nullptr;
        if (cb) cb();
        return;
    }
    const QString path = m_queue.at(m_index);
    m_settled = false;
    if (m_onProgress) m_onProgress(m_index, m_queue.size(), QFileInfo(path).fileName());
    m_player->setSource(QUrl::fromLocalFile(path));
    m_deadline->start(4500);
}

void MediaProbe::settle(bool ok) {
    if (m_settled) return;
    m_settled = true;
    m_deadline->stop();

    const QString path = m_queue.value(m_index);
    qint64 durMs = 0;
    QSize res;
    double fps = 0.0;
    if (ok) {
        durMs = m_player->duration();
        if (durMs < 0) durMs = 0;
        res = m_player->metaData().value(QMediaMetaData::Resolution).toSize();
        fps = m_player->metaData().value(QMediaMetaData::VideoFrameRate).toDouble();
    }
    m_player->setSource(QUrl());

    auto cb = m_onFile;
    if (cb) cb(path, durMs, res, fps, ok);
    ++m_index;
    QTimer::singleShot(25, this, [this]() { if (m_busy) startNext(); });
}

// ============================================================================
//  LibraryManager —— 媒体库管理器
// ============================================================================
QStringList LibraryManager::supportedSuffixes() {
    return { "mp4", "m4v", "mov", "avi", "mkv", "wmv", "flv", "webm", "mpg", "mpeg", "ts" };
}

LibraryManager::LibraryManager(const QString& dataDir, const QString& videosDir, QObject* parent)
    : QObject(parent), m_dataDir(QDir::cleanPath(dataDir)), m_videosDir(QDir::cleanPath(videosDir)) {
    m_probe = new MediaProbe(this);
}

void LibraryManager::writeJsonFile(const QString& path, const QJsonObject& root) const {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
}

bool LibraryManager::loadOrInit() {
    m_local = LocalVideoList();
    m_favorites = FavoriteList();

    const QString libPath = m_dataDir + "/library.json";
    const QString favPath = m_dataDir + "/favorites.json";
    QFile lf(libPath);
    if (lf.exists()) {
        lf.open(QIODevice::ReadOnly);
        const QJsonObject root = QJsonDocument::fromJson(lf.readAll()).object();
        lf.close();
        const QJsonArray arr = root.value("items").toArray();
        for (const QJsonValue& v : arr) m_local.addItem(VideoItem::fromJson(v.toObject()));

        QFile ff(favPath);
        if (ff.exists()) {
            ff.open(QIODevice::ReadOnly);
            const QJsonObject froot = QJsonDocument::fromJson(ff.readAll()).object();
            ff.close();
            const QJsonArray farr = froot.value("items").toArray();
            for (const QJsonValue& v : farr) {
                VideoItem favItem = VideoItem::fromJson(v.toObject());
                favItem.favorite = true;
                VideoItem* local = m_local.find(favItem.id);
                if (local) {
                    local->favorite = true;
                    favItem = *local;       // 以媒体库中的最新信息为准
                } else {
                    m_local.addItem(favItem);
                }
                m_favorites.addItem(favItem);
            }
        }
        return true;
    }

    // 首次运行：自动扫描自带视频目录
    if (!m_probe->busy()) {
        const QFileInfoList infos = QDir(m_videosDir).entryInfoList(QDir::Files, QDir::Name);
        QStringList paths;
        for (const QFileInfo& fi : infos)
            if (supportedSuffixes().contains(fi.suffix().toLower())) paths << fi.absoluteFilePath();
        if (!paths.isEmpty()) importPaths(paths);
    }
    return false;
}

void LibraryManager::saveAll() const {
    QJsonArray arr;
    for (const VideoItem& v : m_local.items()) arr.append(v.toJson());
    QJsonObject lib;
    lib.insert("app", "LoveFilm");
    lib.insert("version", 1);
    lib.insert("savedAt", QDateTime::currentDateTime().toString(Qt::ISODate));
    lib.insert("note", m_local.kindName());
    lib.insert("items", arr);
    writeJsonFile(m_dataDir + "/library.json", lib);

    QJsonArray farr;
    for (const VideoItem& v : m_favorites.items()) farr.append(v.toJson());
    QJsonObject fav;
    fav.insert("app", "LoveFilm");
    fav.insert("version", 1);
    fav.insert("savedAt", QDateTime::currentDateTime().toString(Qt::ISODate));
    fav.insert("name", m_favorites.kindName());
    fav.insert("items", farr);
    writeJsonFile(m_dataDir + "/favorites.json", fav);
}

void LibraryManager::applyBuiltinMeta(VideoItem& item) const {
    struct Preset { QString key; QString tags; QString tagline; QString cover; int seed; };
    static const Preset presets[] = {
        { QStringLiteral("星际"), QStringLiteral("科幻 · 冒险"), QStringLiteral("在九百光年之外，听见自己的回音"), QStringLiteral("interstellar.jpg"), 0 },
        { QStringLiteral("汽水"), QStringLiteral("青春 · 治愈"), QStringLiteral("一口气泡，换一个夏天"), QStringLiteral("soda.jpg"), 1 },
        { QStringLiteral("拉面"), QStringLiteral("美食 · 日常"), QStringLiteral("汤要趁热，面要大口"), QStringLiteral("ramen.jpg"), 2 },
        { QStringLiteral("都市"), QStringLiteral("都市 · 悬疑"), QStringLiteral("霓虹亮起的时候，故事才开始"), QStringLiteral("neon.jpg"), 3 },
        { QStringLiteral("猫"),   QStringLiteral("萌宠 · 搞笑"), QStringLiteral("睡醒、吃饭、监督人类"), QStringLiteral("cat.jpg"), 4 },
        { QStringLiteral("山野"), QStringLiteral("自然 · 治愈"), QStringLiteral("风把云写完，山替你寄出"), QStringLiteral("mountain.jpg"), 5 },
    };
    for (const Preset& pr : presets) {
        if (item.title.contains(pr.key)) {
            item.tags = pr.tags;
            item.tagline = pr.tagline;
            item.hueSeed = pr.seed;
            const QString cov = AppPaths::coversDir() + "/" + pr.cover;
            if (QFile::exists(cov)) item.coverPath = cov;
            return;
        }
    }
    // 其它视频：尝试同名封面
    const QFileInfo fi(item.filePath);
    const QString sameName = fi.absolutePath() + "/" + fi.completeBaseName() + ".jpg";
    if (QFile::exists(sameName)) item.coverPath = sameName;
    item.tags = item.formatText() + QStringLiteral(" · 本地导入");
    if (item.tagline.isEmpty()) item.tagline = QStringLiteral("本地导入影片，随时开映");
    item.hueSeed = int(qHash(item.title) & 0x7fffffff) % 6;
}

void LibraryManager::importPaths(const QStringList& paths) {
    if (paths.isEmpty()) return;
    if (m_probe->busy()) {
        if (onNotice) onNotice(QStringLiteral("正在导入其它影片，请稍候…"));
        return;
    }
    QSet<QString> existing;
    for (const VideoItem& v : m_local.items()) existing.insert(QDir::cleanPath(v.filePath).toLower());

    QStringList fresh;
    for (const QString& raw : paths) {
        const QFileInfo fi(raw);
        if (!fi.exists() || !fi.isFile()) continue;
        const QString suf = fi.suffix().toLower();
        if (!supportedSuffixes().contains(suf)) {
            if (onNotice) onNotice(QStringLiteral("不支持的格式：%1").arg(fi.fileName()));
            continue;
        }
        const QString abs = QDir::cleanPath(fi.absoluteFilePath());
        if (existing.contains(abs.toLower())) {
            if (onNotice) onNotice(QStringLiteral("《%1》已在媒体库中").arg(fi.completeBaseName()));
            continue;
        }
        existing.insert(abs.toLower());
        fresh << abs;
    }
    if (fresh.isEmpty()) return;

    m_probe->probe(fresh,
        [this](const QString& path, qint64 durMs, QSize res, double, bool ok) {
            Q_UNUSED(ok);
            VideoItem it;
            it.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            const QFileInfo fi(path);
            QString base = fi.completeBaseName();
            // 去掉文件名前缀的序号，如 01_xxx / 03-xxx
            static const QRegularExpression prefix("^\\d+[_\\-\\s\\.]+");
            base.remove(prefix);
            it.title = base.trimmed().isEmpty() ? fi.completeBaseName() : base.trimmed();
            it.filePath = path;
            it.fileSize = fi.size();
            it.durationMs = durMs;
            if (res.isValid() && res.width() > 0) { it.width = res.width(); it.height = res.height(); }
            it.addedAt = QDateTime::currentMSecsSinceEpoch();
            it.hueSeed = m_local.size() % 6;
            applyBuiltinMeta(it);
            m_local.addItem(it);
            saveAll();
            if (onLibraryChanged) onLibraryChanged();
        },
        [this](int done, int total, const QString& name) {
            if (onImportProgress) onImportProgress(done, total, name);
        },
        [this]() {
            if (onNotice) onNotice(QStringLiteral("影片导入完成"));
            if (onLibraryChanged) onLibraryChanged();
        });
}

const VideoItem* LibraryManager::item(const QString& id) const {
    return m_local.find(id);
}

bool LibraryManager::toggleFavorite(const QString& id) {
    VideoItem* it = m_local.find(id);
    if (!it) return false;
    it->favorite = !it->favorite;
    if (it->favorite) {
        m_favorites.addItem(*it);
        if (onNotice) onNotice(QStringLiteral("已收藏《%1》").arg(it->title));
    } else {
        m_favorites.removeItem(id);
        if (onNotice) onNotice(QStringLiteral("已取消收藏《%1》").arg(it->title));
    }
    saveAll();
    if (onLibraryChanged) onLibraryChanged();
    return it->favorite;
}

QString LibraryManager::duplicate(const QString& id) {
    const VideoItem* src = m_local.find(id);
    if (!src) return QString();
    VideoItem copy = *src;
    copy.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    copy.title = src->title + QStringLiteral("（副本）");
    copy.favorite = false;
    copy.playCount = 0;
    copy.lastPlayedAt = 0;
    copy.addedAt = QDateTime::currentMSecsSinceEpoch();
    m_local.addItem(copy);
    saveAll();
    if (onLibraryChanged) onLibraryChanged();
    if (onNotice) onNotice(QStringLiteral("已复制条目《%1》").arg(copy.title));
    return copy.id;
}

void LibraryManager::remove(const QString& id) {
    const VideoItem* it = m_local.find(id);
    const QString name = it ? it->title : QString();
    m_local.removeItem(id);
    m_favorites.removeItem(id);
    saveAll();
    if (onLibraryChanged) onLibraryChanged();
    if (!name.isEmpty() && onNotice) onNotice(QStringLiteral("已删除《%1》").arg(name));
}

void LibraryManager::touchPlayed(const QString& id) {
    VideoItem* it = m_local.find(id);
    if (!it) return;
    it->playCount += 1;
    it->lastPlayedAt = QDateTime::currentMSecsSinceEpoch();
    if (it->favorite) m_favorites.sync(*it);
    saveAll();
}

void LibraryManager::updateDuration(const QString& id, qint64 ms) {
    VideoItem* it = m_local.find(id);
    if (!it || ms <= 0) return;
    if (qAbs(it->durationMs - ms) < 400) return;
    it->durationMs = ms;
    if (it->favorite) m_favorites.sync(*it);
    saveAll();
}

bool LibraryManager::renameTitle(const QString& id, const QString& newTitle) {
    VideoItem* it = m_local.find(id);
    if (!it || newTitle.trimmed().isEmpty()) return false;
    it->title = newTitle.trimmed();
    if (it->favorite) m_favorites.sync(*it);
    saveAll();
    if (onLibraryChanged) onLibraryChanged();
    return true;
}

QVector<VideoItem> LibraryManager::query(const QString& keyword, SortMode mode, bool favOnly) const {
    QVector<VideoItem> out = favOnly ? m_favorites.items() : m_local.items();
    const QString kw = keyword.trimmed();
    if (!kw.isEmpty()) {
        QVector<VideoItem> filtered;
        for (const VideoItem& v : out) {
            if (v.title.contains(kw, Qt::CaseInsensitive) || v.tags.contains(kw, Qt::CaseInsensitive)
                || v.formatText().contains(kw, Qt::CaseInsensitive))
                filtered.append(v);
        }
        out = filtered;
    }
    switch (mode) {
    case SortMode::RecentAdded:
        std::sort(out.begin(), out.end(), [](const VideoItem& a, const VideoItem& b) { return a.addedAt > b.addedAt; });
        break;
    case SortMode::TitleAsc:
        std::sort(out.begin(), out.end(), [](const VideoItem& a, const VideoItem& b) { return QString::localeAwareCompare(a.title, b.title) < 0; });
        break;
    case SortMode::DurationDesc:
        std::sort(out.begin(), out.end(), [](const VideoItem& a, const VideoItem& b) { return a.durationMs > b.durationMs; });
        break;
    case SortMode::SizeDesc:
        std::sort(out.begin(), out.end(), [](const VideoItem& a, const VideoItem& b) { return a.fileSize > b.fileSize; });
        break;
    }
    return out;
}

qint64 LibraryManager::totalDurationMs() const {
    qint64 t = 0;
    for (const VideoItem& v : m_local.items()) t += v.durationMs;
    return t;
}

qint64 LibraryManager::totalSize() const {
    qint64 t = 0;
    for (const VideoItem& v : m_local.items()) t += v.fileSize;
    return t;
}

// ============================================================================
//  SnapshotInfo / CaptureManager —— 抓帧记录与相册管理
// ============================================================================
QString SnapshotInfo::positionText() const {
    const qint64 totalSec = positionMs / 1000;
    const qint64 m = totalSec / 60;
    const qint64 s = totalSec % 60;
    const qint64 tenth = (positionMs % 1000) / 100;
    return QString("%1:%2.%3").arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0')).arg(tenth);
}
QString SnapshotInfo::sizeText() const { return VideoItem::prettySize(fileSize); }
QString SnapshotInfo::resolutionText() const { return QString("%1×%2").arg(width).arg(height); }
QString SnapshotInfo::timeText() const { return QDateTime::fromMSecsSinceEpoch(createdAt).toString("yyyy-MM-dd HH:mm:ss"); }

QJsonObject SnapshotInfo::toJson() const {
    QJsonObject o;
    o.insert("imagePath", AppPaths::toStored(imagePath));
    o.insert("videoTitle", videoTitle);
    o.insert("videoPath", AppPaths::toStored(videoPath));
    o.insert("frameNo", double(frameNo));
    o.insert("positionMs", double(positionMs));
    o.insert("createdAt", double(createdAt));
    o.insert("width", width);
    o.insert("height", height);
    o.insert("fileSize", double(fileSize));
    o.insert("fps", fps);
    return o;
}

SnapshotInfo SnapshotInfo::fromJson(const QJsonObject& o) {
    SnapshotInfo s;
    s.imagePath = AppPaths::toAbsolute(o.value("imagePath").toString());
    s.videoTitle = o.value("videoTitle").toString();
    s.videoPath = AppPaths::toAbsolute(o.value("videoPath").toString());
    s.frameNo = qint64(o.value("frameNo").toDouble());
    s.positionMs = qint64(o.value("positionMs").toDouble());
    s.createdAt = qint64(o.value("createdAt").toDouble());
    s.width = o.value("width").toInt();
    s.height = o.value("height").toInt();
    s.fileSize = qint64(o.value("fileSize").toDouble());
    s.fps = o.value("fps").toDouble();
    return s;
}

CaptureManager::CaptureManager(const QString& dir, QObject* parent)
    : QObject(parent), m_dir(QDir::cleanPath(dir)) {}

QString CaptureManager::indexPath() const { return m_dir + "/snapshots.json"; }

bool CaptureManager::load() {
    m_items.clear();
    QFile f(indexPath());
    if (!f.exists()) return false;
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
    f.close();
    const QJsonArray arr = root.value("items").toArray();
    for (const QJsonValue& v : arr) {
        SnapshotInfo s = SnapshotInfo::fromJson(v.toObject());
        if (!s.imagePath.isEmpty() && QFile::exists(s.imagePath)) m_items.append(s);
    }
    return true;
}

bool CaptureManager::save() const {
    QDir().mkpath(m_dir);
    QJsonArray arr;
    for (const SnapshotInfo& s : m_items) arr.append(s.toJson());
    QJsonObject root;
    root.insert("app", "LoveFilm");
    root.insert("type", "snapshots");
    root.insert("version", 1);
    root.insert("savedAt", QDateTime::currentDateTime().toString(Qt::ISODate));
    root.insert("items", arr);
    QFile f(indexPath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
    return true;
}

QString CaptureManager::safeName(const QString& s) const {
    QString out = s;
    static const QRegularExpression bad("[\\\\/:*?\"<>|\\s]+");
    out.replace(bad, "_");
    if (out.isEmpty()) out = "movie";
    if (out.size() > 40) out = out.left(40);
    return out;
}

SnapshotInfo CaptureManager::capture(const QImage& frame, const QString& videoTitle, const QString& videoPath,
                                     qint64 frameNo, qint64 positionMs, double fps) {
    SnapshotInfo info;
    if (frame.isNull()) return info;
    QDir().mkpath(m_dir);

    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
    const QString base = QString("%1_第%2帧_%3").arg(safeName(videoTitle)).arg(frameNo).arg(stamp);
    QString abs = QString("%1/%2.png").arg(m_dir, base);
    int seq = 2;
    while (QFile::exists(abs)) { abs = QString("%1/%2_%3.png").arg(m_dir, base).arg(seq++); }

    if (!frame.save(abs, "PNG")) return info;

    info.imagePath = abs;
    info.videoTitle = videoTitle;
    info.videoPath = videoPath;
    info.frameNo = frameNo;
    info.positionMs = positionMs;
    info.createdAt = QDateTime::currentMSecsSinceEpoch();
    info.width = frame.width();
    info.height = frame.height();
    info.fileSize = QFileInfo(abs).size();
    info.fps = fps;

    m_items.prepend(info);      // 最新的排在最前
    save();
    if (onChanged) onChanged();
    return info;
}

void CaptureManager::removeAt(int index) {
    if (index < 0 || index >= m_items.size()) return;
    const QString path = m_items.at(index).imagePath;
    m_items.removeAt(index);
    if (!path.isEmpty() && QFile::exists(path)) QFile::remove(path);
    save();
    if (onChanged) onChanged();
}

qint64 CaptureManager::totalBytes() const {
    qint64 t = 0;
    for (const SnapshotInfo& s : m_items) t += s.fileSize;
    return t;
}

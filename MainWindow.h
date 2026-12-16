#pragma once
// ============================================================================
//  MainWindow.h —— 「爱电影 LoveFilm」主窗口：无边框窗口 + 侧边栏 + 四个页面
//  （媒体库 / 我的收藏 / 抓帧相册 / 播放页），并总控全部业务逻辑
// ============================================================================
#include <QWidget>
#include <QVector>
#include <QPoint>
#include "Models.h"
#include "PlayerEngine.h"
#include "Widgets.h"
#include "Cards.h"

class QLabel;
class QVBoxLayout;
class QHBoxLayout;
class QGridLayout;
class QStackedWidget;
class QScrollArea;
class QTimer;
class QSizeGrip;

class MainWindow : public QWidget {
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void paintEvent(QPaintEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;
    void closeEvent(QCloseEvent* e) override;
    bool eventFilter(QObject* obj, QEvent* e) override;

private:
    enum Page { PageLibrary = 0, PageFavorites, PageGallery, PagePlayer };

    // ---------- 界面构建 ----------
    void buildUi();
    QWidget* buildSidebar();
    QWidget* buildTitleBar();
    QWidget* buildLibraryPage();
    QWidget* buildFavoritesPage();
    QWidget* buildGalleryPage();
    QWidget* buildPlayerPage();
    QWidget* wrapScroll(QWidget* content);
    void applyTheme();

    // ---------- 数据刷新 ----------
    void refreshAll();
    void refreshSidebar();
    void updateHero();
    void refreshLibrary();
    void refreshFavorites();
    void refreshGallery();
    void refreshPlayerHeader();
    void refreshQueue();
    void fillGrid(QGridLayout* grid, QWidget* host, const QVector<VideoItem>& items, bool favContext);
    void fillGalleryGrid(const QVector<int>& indices);
    void updateTimeLabels(qint64 pos, qint64 dur);

    // ---------- 页面与导航 ----------
    void goPage(Page p);
    void onSearchChanged(const QString& text);
    void cycleSort();
    void setListView(bool listView);
    void cycleTheme();

    // ---------- 播放控制 ----------
    void playById(const QString& id, bool rebuildQueue);
    void startPlayback(const QString& id);
    void buildQueueFor(const QString& fromId);
    void togglePlayPause();
    void playNext(bool autoAdvance);
    void playPrev();
    void reloadCurrent();
    void skipBy(qint64 deltaMs);
    void stepVolume(int delta);
    void toggleMute();
    void cycleRate();
    void cycleLoopMode();
    void toggleFullscreen();
    void onEnded();
    void onFrame(const QImage& img);
    void onProgress(qint64 pos, qint64 dur);
    void onDurationChanged(qint64 dur);
    void onPlayingChanged(bool playing);
    void onEngineError(const QString& msg);
    void wireEngine();

    // ---------- 影片 / 相册操作 ----------
    void toggleFavorite(const QString& id);
    void duplicateItem(const QString& id);
    void deleteItem(const QString& id);
    void copyItemPath(const QString& id);
    void captureFrame();
    void openSnapshot(const QString& path);
    void deleteSnapshot(int index);
    void showItemMenu(const QString& id, const QPoint& pos);
    void showSnapshotMenu(int index, const QPoint& pos);
    void importVideos();
    void showToast(const QString& text, bool error = false);
    void toggleMaximize();

    bool isOnPlayerPage() const;

    // ---------- 核心对象 ----------
    LibraryManager* m_lib = nullptr;
    CaptureManager* m_cap = nullptr;
    PlayerEngine* m_engine = nullptr;

    // ---------- 侧边栏 / 标题栏 ----------
    QWidget* m_sideBar = nullptr;
    QWidget* m_titleBar = nullptr;
    NavItem* m_navLibrary = nullptr;
    NavItem* m_navFav = nullptr;
    NavItem* m_navGallery = nullptr;
    QVector<ThemeChip*> m_themeChips;
    PillButton* m_importBtn = nullptr;
    SearchBox* m_search = nullptr;
    IconButton* m_btnMin = nullptr;
    IconButton* m_btnMax = nullptr;
    IconButton* m_btnClose = nullptr;
    QSizeGrip* m_grip = nullptr;

    // ---------- 页面容器 ----------
    QStackedWidget* m_stack = nullptr;
    QWidget* m_pageLib = nullptr;
    QWidget* m_pageFav = nullptr;
    QWidget* m_pageGallery = nullptr;
    QWidget* m_pagePlayer = nullptr;

    // ---------- 媒体库页 ----------
    HeroBanner* m_hero = nullptr;
    QLabel* m_libStats = nullptr;
    PillButton* m_sortBtn = nullptr;
    IconButton* m_viewGridBtn = nullptr;
    IconButton* m_viewListBtn = nullptr;
    QWidget* m_libGridHost = nullptr;
    QGridLayout* m_libGrid = nullptr;
    QWidget* m_libListHost = nullptr;
    QVBoxLayout* m_libList = nullptr;
    QWidget* m_libEmpty = nullptr;
    QWidget* m_favGridHost = nullptr;
    QGridLayout* m_favGrid = nullptr;
    QWidget* m_favEmpty = nullptr;
    QLabel* m_favStats = nullptr;
    QWidget* m_galGridHost = nullptr;
    QGridLayout* m_galGrid = nullptr;
    QWidget* m_galEmpty = nullptr;
    QLabel* m_galStats = nullptr;
    bool m_listView = false;
    int m_sortMode = 0;      // 0 最近添加 / 1 名称 / 2 时长 / 3 大小
    int m_heroIndex = 0;

    // ---------- 播放页 ----------
    VideoCanvas* m_canvas = nullptr;
    TimelineSlider* m_timeline = nullptr;
    QLabel* m_timeLabel = nullptr;
    QLabel* m_timeInfoLabel = nullptr;
    PlayButton* m_btnPlay = nullptr;
    IconButton* m_btnPrev = nullptr;
    IconButton* m_btnNext = nullptr;
    IconButton* m_btnReload = nullptr;
    IconButton* m_btnFav = nullptr;
    IconButton* m_btnBack = nullptr;
    IconButton* m_btnFullscreen = nullptr;
    IconButton* m_btnLoop = nullptr;
    IconButton* m_btnMute = nullptr;
    PillButton* m_rateBtn = nullptr;
    PillButton* m_captureBtn = nullptr;
    VolumeSlider* m_volSlider = nullptr;
    QLabel* m_playerTitle = nullptr;
    QLabel* m_playerMeta = nullptr;
    QWidget* m_queuePanel = nullptr;
    QLabel* m_queueCount = nullptr;
    QLabel* m_queueSource = nullptr;
    QWidget* m_queueHost = nullptr;
    QVBoxLayout* m_queueList = nullptr;
    QVector<QueueRow*> m_queueRows;
    QVector<QString> m_queueOrder;
    QString m_currentId;
    QString m_lastFrameTitle;
    bool m_queueFromFav = false;
    bool m_scrubbing = false;
    bool m_isFullscreen = false;
    bool m_wasMaximized = false;
    qreal m_queuePhase = 0.0;
    QTimer* m_queueTimer = nullptr;

    // ---------- 其他 ----------
    ToastBar* m_toast = nullptr;
    QPoint m_dragOffset;
    bool m_dragging = false;
    bool m_importNoticeShown = false;
};

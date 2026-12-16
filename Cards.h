#pragma once
// ============================================================================
//  Cards.h —— 业务卡片控件：影片卡片、列表行、抓帧卡片、队列行、首页推荐横幅
// ============================================================================
#include <QWidget>
#include "Models.h"
#include "Widgets.h"

// ---------------------------------------------------------------------------
//  VideoCard —— 媒体库海报卡片（16:9 封面 + 标题 + 元信息 + 悬停操作）
// ---------------------------------------------------------------------------
class VideoCard : public QWidget {
public:
    explicit VideoCard(const VideoItem& item, QWidget* parent = nullptr);

    std::function<void(const QString& id)> onPlay;
    std::function<void(const QString& id)> onToggleFav;
    std::function<void(const QString& id)> onDuplicate;
    std::function<void(const QString& id)> onDelete;
    std::function<void(const QString& id, const QPoint& globalPos)> onContextMenu;

    QSize sizeHint() const override { return QSize(300, 248); }

protected:
    void paintEvent(QPaintEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;

private:
    VideoItem m_item;
    bool m_hover = false;
    IconButton* m_fav = nullptr;
    IconButton* m_copy = nullptr;
    IconButton* m_del = nullptr;
};

// ---------------------------------------------------------------------------
//  VideoRow —— 列表视图的单行
// ---------------------------------------------------------------------------
class VideoRow : public QWidget {
public:
    VideoRow(const VideoItem& item, int index, QWidget* parent = nullptr);

    std::function<void(const QString& id)> onPlay;
    std::function<void(const QString& id)> onToggleFav;
    std::function<void(const QString& id)> onDuplicate;
    std::function<void(const QString& id)> onDelete;
    std::function<void(const QString& id, const QPoint& globalPos)> onContextMenu;

    QSize sizeHint() const override { return QSize(420, 68); }

protected:
    void paintEvent(QPaintEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;

private:
    VideoItem m_item;
    int m_index;
    bool m_hover = false;
    IconButton* m_fav = nullptr;
    IconButton* m_copy = nullptr;
    IconButton* m_del = nullptr;
};

// ---------------------------------------------------------------------------
//  SnapshotCard —— 抓帧相册卡片
// ---------------------------------------------------------------------------
class SnapshotCard : public QWidget {
public:
    SnapshotCard(const SnapshotInfo& info, int index, QWidget* parent = nullptr);

    std::function<void(const QString& path)> onOpen;
    std::function<void(int index)> onDelete;
    std::function<void(int index, const QPoint& globalPos)> onContextMenu;

    QSize sizeHint() const override { return QSize(300, 250); }

protected:
    void paintEvent(QPaintEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;

private:
    SnapshotInfo m_info;
    int m_index;
    bool m_hover = false;
    IconButton* m_del = nullptr;
    QPixmap m_pix;
};

// ---------------------------------------------------------------------------
//  QueueRow —— 播放队列中的一行（当前播放项有跳动音柱）
// ---------------------------------------------------------------------------
class QueueRow : public QWidget {
public:
    QueueRow(const VideoItem& item, int index, bool current, QWidget* parent = nullptr);
    void setCurrent(bool cur);
    void setPhase(qreal phase);

    std::function<void(const QString& id)> onClick;
    std::function<void(const QString& id, const QPoint& globalPos)> onContextMenu;

    QSize sizeHint() const override { return QSize(260, 58); }

protected:
    void paintEvent(QPaintEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;

private:
    VideoItem m_item;
    int m_index;
    bool m_current;
    bool m_hover = false;
    qreal m_phase = 0.0;
};

// ---------------------------------------------------------------------------
//  HeroBanner —— 首页「今日推荐」横幅（动态渐变 + 漂浮光斑 + 唱片式海报堆叠）
// ---------------------------------------------------------------------------
class HeroBanner : public QWidget {
public:
    explicit HeroBanner(QWidget* parent = nullptr);
    void setItem(const VideoItem& item);

    std::function<void(const QString& id)> onPlay;
    std::function<void()> onNext;

    QSize sizeHint() const override { return QSize(600, 170); }

protected:
    void paintEvent(QPaintEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;

private:
    VideoItem m_item;
    bool m_hasItem = false;
    qreal m_phase = 0.0;
    QTimer* m_timer = nullptr;
    PillButton* m_play = nullptr;
    PillButton* m_next = nullptr;
};

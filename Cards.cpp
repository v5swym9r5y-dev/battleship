#include "Cards.h"

#include <QContextMenuEvent>
#include <QFontMetrics>
#include <QHash>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QTimer>
#include <QtMath>

namespace {

QColor blendColor(const QColor& a, const QColor& b, qreal k) {
    return QColor(int(a.red() + (b.red() - a.red()) * k),
                  int(a.green() + (b.green() - a.green()) * k),
                  int(a.blue() + (b.blue() - a.blue()) * k));
}

QPixmap loadCover(const QString& path) {
    static QHash<QString, QPixmap> cache;
    if (path.isEmpty()) return QPixmap();
    auto it = cache.find(path);
    if (it != cache.end()) return it.value();
    QPixmap pm(path);
    cache.insert(path, pm);
    return pm;
}

struct PosterPreset { QColor c1, c2, glow; };

const PosterPreset& posterPreset(int seed) {
    static const PosterPreset presets[6] = {
        { QColor("#22146B"), QColor("#7C4DFF"), QColor("#35D6FF") },   // 星际：深空紫蓝
        { QColor("#0E7490"), QColor("#F6C453"), QColor("#FF8FAB") },   // 汽水：青绿橙黄
        { QColor("#7C2D12"), QColor("#F59E0B"), QColor("#FDE047") },   // 拉面：暖橘
        { QColor("#140F33"), QColor("#B02A87"), QColor("#00E5FF") },   // 夜行：霓虹
        { QColor("#A62BC4"), QColor("#FF9EC4"), QColor("#FFE066") },   // 猫：粉紫
        { QColor("#0F3D3A"), QColor("#57B894"), QColor("#FFF3B0") },   // 山野：墨绿
    };
    return presets[qBound(0, seed, 5)];
}

// 在 rect 内绘制海报：有封面图就裁切铺满，否则用程序生成的渐变海报
void drawPoster(QPainter& p, const QRectF& rect, const VideoItem& item) {
    p.save();
    p.setClipRect(rect);
    const QPixmap pm = loadCover(item.coverPath);
    if (!pm.isNull()) {
        const qreal iw = pm.width(), ih = pm.height();
        const qreal sc = qMax(rect.width() / iw, rect.height() / ih);
        const qreal sw = rect.width() / sc, sh = rect.height() / sc;
        const QRectF src((iw - sw) / 2.0, (ih - sh) / 2.0, sw, sh);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawPixmap(rect, pm, src);
    } else {
        const PosterPreset& ps = posterPreset(item.hueSeed);
        QLinearGradient g(rect.topLeft(), rect.bottomRight());
        g.setColorAt(0.0, ps.c1);
        g.setColorAt(1.0, ps.c2);
        p.fillRect(rect, g);

        // 柔光圆斑
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 30));
        const qreal rr = rect.height() * 0.46;
        p.drawEllipse(QPointF(rect.right() - rect.width() * 0.16, rect.top() + rect.height() * 0.22), rr, rr);
        p.setBrush(QColor(255, 255, 255, 16));
        p.drawEllipse(QPointF(rect.left() + rect.width() * 0.08, rect.bottom() - rect.height() * 0.05), rr * 1.1, rr * 1.1);
        p.setBrush(ThemeManager::withAlpha(ps.glow, 70));
        p.drawEllipse(QPointF(rect.left() + rect.width() * 0.74, rect.bottom() - rect.height() * 0.1), rr * 0.42, rr * 0.42);

        // 斜向细线装饰
        p.setPen(QPen(QColor(255, 255, 255, 26), 1.4));
        for (int i = 0; i < 5; ++i) {
            const qreal x = rect.right() - 18 - i * 15;
            p.drawLine(QPointF(x, rect.top()), QPointF(x - rect.height() * 0.55, rect.bottom()));
        }

        // 片名首字
        const QString ch = item.title.left(1);
        QFont f = uiFont(int(rect.height() * 0.5), 800);
        p.setFont(f);
        p.setPen(QColor(255, 255, 255, 232));
        p.drawText(rect.adjusted(rect.width() * 0.07, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, ch);
    }
    p.restore();
}

void drawChip(QPainter& p, const QPointF& topLeft, const QString& text, const QColor& bg, const QColor& fg, int fontSize = 10) {
    const QFont f = uiFont(fontSize, 700);
    const QFontMetrics fm(f);
    const qreal w = fm.horizontalAdvance(text) + 16;
    const QRectF r(topLeft.x(), topLeft.y(), w, 22);
    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawRoundedRect(r, 11, 11);
    p.setFont(f);
    p.setPen(fg);
    p.drawText(r, Qt::AlignCenter, text);
}

} // namespace

// ===========================================================================
//  VideoCard
// ===========================================================================
VideoCard::VideoCard(const VideoItem& item, QWidget* parent) : QWidget(parent), m_item(item) {
    setFixedHeight(248);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setToolTip(QStringLiteral("点击播放《%1》").arg(m_item.title));

    m_fav = new IconButton(m_item.favorite ? Icon::HeartFilled : Icon::Heart, 16, this);
    m_fav->setFixedSize(30, 30);
    m_fav->setToolTip(m_item.favorite ? QStringLiteral("取消收藏") : QStringLiteral("收藏"));
    m_fav->setCustomColors(PAL().subText, PAL().accent, PAL().accent);
    m_fav->setHoverBg(QColor(12, 9, 24, 120));
    connect(m_fav, &QAbstractButton::clicked, this, [this]() { if (onToggleFav) onToggleFav(m_item.id); });

    m_copy = new IconButton(Icon::Copy, 15, this);
    m_copy->setFixedSize(28, 28);
    m_copy->setToolTip(QStringLiteral("复制条目"));
    m_copy->setHoverBackground(true);
    connect(m_copy, &QAbstractButton::clicked, this, [this]() { if (onDuplicate) onDuplicate(m_item.id); });

    m_del = new IconButton(Icon::Trash, 15, this);
    m_del->setFixedSize(28, 28);
    m_del->setToolTip(QStringLiteral("删除"));
    m_del->setCustomColors(PAL().subText, PAL().danger, PAL().danger);
    connect(m_del, &QAbstractButton::clicked, this, [this]() { if (onDelete) onDelete(m_item.id); });

    m_copy->hide();
    m_del->hide();
}

void VideoCard::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    m_fav->move(width() - 40, 10);
    m_copy->move(width() - 76, height() - 46);
    m_del->move(width() - 44, height() - 46);
}

void VideoCard::enterEvent(QEnterEvent* e) {
    QWidget::enterEvent(e);
    m_hover = true;
    m_copy->show();
    m_del->show();
    update();
}

void VideoCard::leaveEvent(QEvent* e) {
    QWidget::leaveEvent(e);
    m_hover = false;
    m_copy->hide();
    m_del->hide();
    update();
}

void VideoCard::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && rect().contains(e->position().toPoint())) {
        if (onPlay) onPlay(m_item.id);
    }
}

void VideoCard::contextMenuEvent(QContextMenuEvent* e) {
    if (onContextMenu) onContextMenu(m_item.id, e->globalPos());
}

void VideoCard::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect();
    const QRectF poster(0, 0, r.width(), r.height() - 64);
    const qreal radius = 18;

    const QPainterPath clip = [&]() { QPainterPath path; path.addRoundedRect(r, radius, radius); return path; }();
    p.setClipPath(clip);
    p.fillRect(r, m_hover ? PAL().cardHover : PAL().card);

    // ---- 海报区 ----
    drawPoster(p, poster, m_item);
    // 底部渐变，保证角标可读
    QLinearGradient pg(0, poster.bottom() - 52, 0, poster.bottom());
    pg.setColorAt(0.0, QColor(0, 0, 0, 0));
    pg.setColorAt(1.0, QColor(0, 0, 0, 118));
    p.fillRect(QRectF(0, poster.bottom() - 52, poster.width(), 52), pg);

    if (m_hover) {
        p.fillRect(poster, QColor(10, 8, 26, 92));
        const QPointF c = poster.center();
        p.setPen(Qt::NoPen);
        p.setBrush(ThemeManager::withAlpha(PAL().accent, 90));
        p.drawEllipse(c, 36, 36);
        p.setBrush(QColor(255, 255, 255, 246));
        p.drawEllipse(c, 29, 29);
        drawIcon(p, Icon::Play, QRectF(c.x() - 10, c.y() - 13, 26, 26), PAL().accent);
    }

    // 左上角类型标签
    if (!m_item.tags.isEmpty()) {
        const QString tag = m_item.tags.section(QStringLiteral(" · "), 0, 0);
        drawChip(p, QPointF(12, 12), tag, QColor(8, 6, 20, 140), QColor(255, 255, 255, 235), 10);
    }
    // 右下角时长
    {
        const QString dur = m_item.durationMs > 0 ? m_item.durationText() : QStringLiteral("--:--");
        const QFont f = uiFont(11, 700);
        const QFontMetrics fm(f);
        const qreal w = fm.horizontalAdvance(dur) + 16;
        const QRectF dr(poster.right() - 12 - w, poster.bottom() - 32, w, 22);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(8, 6, 20, 150));
        p.drawRoundedRect(dr, 11, 11);
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(dr, Qt::AlignCenter, dur);
    }

    // ---- 信息区 ----
    const qreal infoTop = poster.height();
    const QFont tf = uiFont(15, 700);
    const QFontMetrics tfm(tf);
    p.setFont(tf);
    p.setPen(PAL().text);
    p.drawText(QRectF(16, infoTop + 10, r.width() - 32, 24), Qt::AlignVCenter | Qt::AlignLeft,
               tfm.elidedText(m_item.title, Qt::ElideRight, int(r.width() - 32)));

    const QFont mf = uiFont(11.5, 400);
    const QFontMetrics mfm(mf);
    p.setFont(mf);
    p.setPen(PAL().subText);
    p.drawText(QRectF(16, infoTop + 36, r.width() - 92, 20), Qt::AlignVCenter | Qt::AlignLeft,
               mfm.elidedText(m_item.metaLine(), Qt::ElideRight, int(r.width() - 108)));

    // 悬停描边
    if (m_hover) {
        p.setClipping(false);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ThemeManager::withAlpha(PAL().accent, 150), 1.4));
        p.drawRoundedRect(r.adjusted(0.7, 0.7, -0.7, -0.7), radius, radius);
    }
}

// ===========================================================================
//  VideoRow
// ===========================================================================
VideoRow::VideoRow(const VideoItem& item, int index, QWidget* parent)
    : QWidget(parent), m_item(item), m_index(index) {
    setFixedHeight(68);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);

    m_fav = new IconButton(m_item.favorite ? Icon::HeartFilled : Icon::Heart, 17, this);
    m_fav->setFixedSize(32, 32);
    m_fav->setToolTip(m_item.favorite ? QStringLiteral("取消收藏") : QStringLiteral("收藏"));
    m_fav->setCustomColors(PAL().subText, PAL().accent, PAL().accent);
    connect(m_fav, &QAbstractButton::clicked, this, [this]() { if (onToggleFav) onToggleFav(m_item.id); });

    m_copy = new IconButton(Icon::Copy, 16, this);
    m_copy->setFixedSize(32, 32);
    m_copy->setToolTip(QStringLiteral("复制条目"));
    connect(m_copy, &QAbstractButton::clicked, this, [this]() { if (onDuplicate) onDuplicate(m_item.id); });

    m_del = new IconButton(Icon::Trash, 16, this);
    m_del->setFixedSize(32, 32);
    m_del->setToolTip(QStringLiteral("删除"));
    m_del->setCustomColors(PAL().subText, PAL().danger, PAL().danger);
    connect(m_del, &QAbstractButton::clicked, this, [this]() { if (onDelete) onDelete(m_item.id); });
}

void VideoRow::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    const int cy = (height() - 32) / 2;
    m_del->move(width() - 44, cy);
    m_copy->move(width() - 80, cy);
    m_fav->move(width() - 118, cy);
}

void VideoRow::enterEvent(QEnterEvent* e) { QWidget::enterEvent(e); m_hover = true; update(); }
void VideoRow::leaveEvent(QEvent* e) { QWidget::leaveEvent(e); m_hover = false; update(); }

void VideoRow::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && rect().contains(e->position().toPoint())) {
        if (onPlay) onPlay(m_item.id);
    }
}

void VideoRow::contextMenuEvent(QContextMenuEvent* e) {
    if (onContextMenu) onContextMenu(m_item.id, e->globalPos());
}

void VideoRow::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect();
    const QRectF rr = r.adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(QPen(m_hover ? ThemeManager::withAlpha(PAL().accent, 150) : PAL().border, 1.0));
    p.setBrush(m_hover ? PAL().cardHover : PAL().card);
    p.drawRoundedRect(rr, 16, 16);

    // 小海报
    const QRectF mini(14, 12, 78, 44);
    QPainterPath mp;
    mp.addRoundedRect(mini, 10, 10);
    p.save();
    p.setClipPath(mp);
    p.fillRect(mini, PAL().canvas);
    drawPoster(p, mini, m_item);
    p.restore();

    // 序号
    p.setFont(uiFont(11, 700));
    p.setPen(PAL().faint);
    p.drawText(QRectF(98, 0, 26, height()), Qt::AlignVCenter | Qt::AlignLeft, QString("%1").arg(m_index + 1, 2, 10, QChar('0')));

    // 标题
    const QFont tf = uiFont(14, 700);
    const QFontMetrics tfm(tf);
    p.setFont(tf);
    p.setPen(PAL().text);
    const qreal textX = 128;
    const qreal textW = r.width() - textX - 196;
    p.drawText(QRectF(textX, 12, textW, 24), Qt::AlignVCenter | Qt::AlignLeft, tfm.elidedText(m_item.title, Qt::ElideRight, int(textW)));

    // 元信息
    const QFont mf = uiFont(11.5, 400);
    const QFontMetrics mfm(mf);
    p.setFont(mf);
    p.setPen(PAL().subText);
    const QString meta = QString("%1 · %2 · %3 · %4").arg(m_item.tags, m_item.formatText(), m_item.resolutionText(), m_item.sizeText());
    p.drawText(QRectF(textX, 38, textW, 20), Qt::AlignVCenter | Qt::AlignLeft, mfm.elidedText(meta, Qt::ElideRight, int(textW)));

    // 时长
    p.setFont(uiFont(12.5, 600));
    p.setPen(PAL().subText);
    p.drawText(QRectF(r.width() - 216, 0, 88, height()), Qt::AlignVCenter | Qt::AlignRight,
               m_item.durationMs > 0 ? m_item.durationText() : QStringLiteral("--:--"));
}

// ===========================================================================
//  SnapshotCard
// ===========================================================================
SnapshotCard::SnapshotCard(const SnapshotInfo& info, int index, QWidget* parent)
    : QWidget(parent), m_info(info), m_index(index) {
    setFixedHeight(252);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setToolTip(QStringLiteral("点击查看大图"));

    m_pix = QPixmap(info.imagePath);

    m_del = new IconButton(Icon::Trash, 15, this);
    m_del->setFixedSize(28, 28);
    m_del->setToolTip(QStringLiteral("删除这张抓帧"));
    m_del->setCustomColors(PAL().subText, PAL().danger, PAL().danger);
    m_del->setHoverBg(QColor(12, 9, 24, 120));
    connect(m_del, &QAbstractButton::clicked, this, [this]() { if (onDelete) onDelete(m_index); });
    m_del->hide();
}

void SnapshotCard::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    m_del->move(width() - 40, 10);
}

void SnapshotCard::enterEvent(QEnterEvent* e) { QWidget::enterEvent(e); m_hover = true; m_del->show(); update(); }
void SnapshotCard::leaveEvent(QEvent* e) { QWidget::leaveEvent(e); m_hover = false; m_del->hide(); update(); }

void SnapshotCard::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && rect().contains(e->position().toPoint())) {
        if (onOpen) onOpen(m_info.imagePath);
    }
}

void SnapshotCard::contextMenuEvent(QContextMenuEvent* e) {
    if (onContextMenu) onContextMenu(m_index, e->globalPos());
}

void SnapshotCard::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect();
    const QRectF img(0, 0, r.width(), r.height() - 68);
    const qreal radius = 18;
    QPainterPath clip;
    clip.addRoundedRect(r, radius, radius);
    p.setClipPath(clip);
    p.fillRect(r, m_hover ? PAL().cardHover : PAL().card);

    // 抓帧图像（等比裁切铺满）
    p.save();
    p.setClipRect(img, Qt::IntersectClip);
    if (!m_pix.isNull()) {
        const qreal iw = m_pix.width(), ih = m_pix.height();
        const qreal sc = qMax(img.width() / iw, img.height() / ih);
        const qreal sw = img.width() / sc, sh = img.height() / sc;
        const QRectF src((iw - sw) / 2.0, (ih - sh) / 2.0, sw, sh);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawPixmap(img, m_pix, src);
    } else {
        p.fillRect(img, PAL().canvas);
        drawIcon(p, Icon::Image, QRectF(img.center().x() - 24, img.center().y() - 24, 48, 48), PAL().subText);
    }
    p.restore();

    // 左上角帧号角标
    {
        const QString chip = QStringLiteral("帧 #%1").arg(m_info.frameNo);
        drawChip(p, QPointF(12, 12), chip, QColor(8, 6, 20, 150), Qt::white, 10);
    }
    if (m_hover) {
        p.fillRect(img, QColor(10, 8, 26, 60));
    }

    // 文本
    const qreal top = img.height();
    QFont tf = uiFont(14, 700);
    QFontMetrics tfm(tf);
    p.setFont(tf);
    p.setPen(PAL().text);
    const QString line1 = QStringLiteral("%1 · %2").arg(m_info.videoTitle, m_info.positionText());
    p.drawText(QRectF(16, top + 10, r.width() - 32, 24), Qt::AlignVCenter | Qt::AlignLeft,
               tfm.elidedText(line1, Qt::ElideRight, int(r.width() - 32)));

    const QFont mf = uiFont(11.5, 400);
    QFontMetrics mfm(mf);
    p.setFont(mf);
    p.setPen(PAL().subText);
    const QString line2 = QStringLiteral("%1 · %2 · %3").arg(m_info.resolutionText(), m_info.sizeText(),
                                                              QDateTime::fromMSecsSinceEpoch(m_info.createdAt).toString("MM-dd HH:mm"));
    p.drawText(QRectF(16, top + 36, r.width() - 32, 20), Qt::AlignVCenter | Qt::AlignLeft,
               mfm.elidedText(line2, Qt::ElideRight, int(r.width() - 32)));

    if (m_hover) {
        p.setClipping(false);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ThemeManager::withAlpha(PAL().accent, 150), 1.4));
        p.drawRoundedRect(r.adjusted(0.7, 0.7, -0.7, -0.7), radius, radius);
    }
}

// ===========================================================================
//  QueueRow
// ===========================================================================
QueueRow::QueueRow(const VideoItem& item, int index, bool current, QWidget* parent)
    : QWidget(parent), m_item(item), m_index(index), m_current(current) {
    setFixedHeight(58);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setToolTip(QStringLiteral("点击播放《%1》").arg(item.title));
}

void QueueRow::setCurrent(bool cur) {
    if (m_current == cur) return;
    m_current = cur;
    update();
}

void QueueRow::setPhase(qreal phase) {
    m_phase = phase;
    if (m_current) update();
}

void QueueRow::enterEvent(QEnterEvent* e) { QWidget::enterEvent(e); m_hover = true; update(); }
void QueueRow::leaveEvent(QEvent* e) { QWidget::leaveEvent(e); m_hover = false; update(); }

void QueueRow::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && rect().contains(e->position().toPoint())) {
        if (onClick) onClick(m_item.id);
    }
}

void QueueRow::contextMenuEvent(QContextMenuEvent* e) {
    if (onContextMenu) onContextMenu(m_item.id, e->globalPos());
}

void QueueRow::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect()).adjusted(0, 2, 0, -2);
    const QRectF rr = r.adjusted(0.5, 0.5, -0.5, -0.5);

    if (m_current) {
        QLinearGradient g(rr.topLeft(), rr.topRight());
        g.setColorAt(0.0, ThemeManager::withAlpha(PAL().accent, 46));
        g.setColorAt(1.0, ThemeManager::withAlpha(PAL().accent2, 22));
        p.setPen(QPen(ThemeManager::withAlpha(PAL().accent, 96), 1.0));
        p.setBrush(g);
        p.drawRoundedRect(rr, 14, 14);
    } else if (m_hover) {
        p.setPen(QPen(Qt::NoPen));
        p.setBrush(ThemeManager::withAlpha(PAL().text, 12));
        p.drawRoundedRect(rr, 14, 14);
    }

    // 左侧：序号 或 跳动音柱
    const qreal cy = r.center().y();
    if (m_current) {
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 3; ++i) {
            const qreal h = 7 + 11 * qAbs(std::sin(m_phase + i * 1.15));
            const QRectF bar(13 + i * 5, cy - h / 2.0, 3, h);
            p.setBrush(i == 1 ? PAL().accent2 : PAL().accent);
            p.drawRoundedRect(bar, 1.5, 1.5);
        }
    } else {
        p.setFont(uiFont(11, 700));
        p.setPen(PAL().faint);
        p.drawText(QRectF(11, 0, 24, height()), Qt::AlignVCenter | Qt::AlignHCenter,
                   QString("%1").arg(m_index + 1, 2, 10, QChar('0')));
    }

    // 迷你海报
    const QRectF mini(40, cy - 16, 58, 32);
    QPainterPath mp;
    mp.addRoundedRect(mini, 8, 8);
    p.save();
    p.setClipPath(mp);
    p.fillRect(mini, PAL().canvas);
    drawPoster(p, mini, m_item);
    p.restore();

    // 标题
    const QFont tf = uiFont(13, m_current ? 700 : 500);
    const QFontMetrics tfm(tf);
    p.setFont(tf);
    p.setPen(m_current ? PAL().accent : PAL().text);
    const qreal tx = 108;
    const qreal tw = r.width() - tx - 58;
    p.drawText(QRectF(tx, 0, tw, height()), Qt::AlignVCenter | Qt::AlignLeft, tfm.elidedText(m_item.title, Qt::ElideRight, int(tw)));

    // 时长
    p.setFont(uiFont(11.5, 500));
    p.setPen(PAL().subText);
    p.drawText(QRectF(r.width() - 52, 0, 42, height()), Qt::AlignVCenter | Qt::AlignRight,
               m_item.durationMs > 0 ? m_item.durationText() : QStringLiteral("--:--"));
}

// ===========================================================================
//  HeroBanner
// ===========================================================================
HeroBanner::HeroBanner(QWidget* parent) : QWidget(parent) {
    setFixedHeight(170);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_play = new PillButton(QStringLiteral("立即播放"), Icon::Play, PillStyle::White, this);
    m_play->setFixedHeight(38);
    m_play->setFont(uiFont(13.5, 700));
    m_play->setIconSize(15);
    m_next = new PillButton(QStringLiteral("换一部"), Icon::Shuffle, PillStyle::Glass, this);
    m_next->setFixedHeight(38);
    m_next->setFont(uiFont(13.5, 600));
    m_next->setIconSize(15);
    connect(m_play, &QAbstractButton::clicked, this, [this]() { if (m_hasItem && onPlay) onPlay(m_item.id); });
    connect(m_next, &QAbstractButton::clicked, this, [this]() { if (onNext) onNext(); });

    m_timer = new QTimer(this);
    m_timer->setInterval(33);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_phase += 0.045;
        update();
    });
    m_timer->start();
}

void HeroBanner::setItem(const VideoItem& item) {
    m_item = item;
    m_hasItem = true;
    update();
}

void HeroBanner::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    m_play->adjustSize();
    m_next->adjustSize();
    const int y = height() - 38 - 16;
    m_play->move(28, y);
    m_next->move(28 + m_play->width() + 10, y);
}

void HeroBanner::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect();
    QPainterPath clip;
    clip.addRoundedRect(r, 24, 24);
    p.setClipPath(clip);

    // 渐变底
    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0.0, PAL().accent);
    g.setColorAt(0.55, blendColor(PAL().accent, PAL().accent2, 0.55));
    g.setColorAt(1.0, PAL().accent2);
    p.fillRect(r, g);

    // 漂浮光斑
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 26));
    p.drawEllipse(QPointF(r.width() * 0.68 + std::sin(m_phase) * 14, -34 + std::cos(m_phase * 0.8) * 10), 140, 140);
    p.setBrush(QColor(255, 255, 255, 18));
    p.drawEllipse(QPointF(r.width() * 0.93, r.height() * 0.98 + std::sin(m_phase * 1.1) * 8), 112, 112);
    p.setBrush(QColor(255, 255, 255, 16));
    p.drawEllipse(QPointF(r.width() * 0.5, r.height() * 0.08), 58, 58);

    // 闪烁小星星
    struct Star { qreal x, y, s, ph; };
    static const Star stars[] = {
        { 0.42, 0.20, 16, 0.0 }, { 0.50, 0.62, 11, 1.6 }, { 0.60, 0.16, 12, 2.7 },
        { 0.36, 0.80, 10, 4.1 }, { 0.66, 0.80, 14, 5.2 }, { 0.56, 0.38, 9, 3.3 },
    };
    for (const Star& s : stars) {
        const int a = int(110 + 90 * std::sin(m_phase * 2.2 + s.ph));
        drawIcon(p, Icon::Sparkle, QRectF(r.width() * s.x, r.height() * s.y, s.s, s.s), QColor(255, 255, 255, qBound(30, a, 200)));
    }

    // 右侧海报堆叠
    if (m_hasItem) {
        const QPointF c(r.width() - 118, r.height() / 2.0 + 6);
        p.save();
        p.translate(c);
        p.rotate(-7);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 34));
        p.drawRoundedRect(QRectF(-92, -54, 184, 104), 16, 16);
        p.restore();

        p.save();
        p.translate(c.x() + 10, c.y() + 4);
        p.rotate(5);
        p.setBrush(QColor(255, 255, 255, 64));
        p.drawRoundedRect(QRectF(-88, -52, 176, 100), 16, 16);
        p.restore();

        p.save();
        p.translate(c.x() + 2, c.y());
        p.rotate(-2);
        const QRectF pr(-86, -50, 172, 98);
        QPainterPath pp;
        pp.addRoundedRect(pr, 14, 14);
        p.setClipPath(pp);
        p.fillRect(pr, QColor(10, 8, 24));
        drawPoster(p, pr, m_item);
        p.setClipping(false);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 255, 255, 150), 1.6));
        p.drawRoundedRect(pr, 14, 14);
        p.restore();
    }

    // 左侧文案
    const QString pill = QStringLiteral("今日推荐");
    {
        const QFont f = uiFont(11, 700);
        const QFontMetrics fm(f);
        const qreal pw = fm.horizontalAdvance(pill) + 34;
        const QRectF pr(28, 18, pw, 24);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 46));
        p.drawRoundedRect(pr, 12, 12);
        drawIcon(p, Icon::Sparkle, QRectF(pr.left() + 9, pr.center().y() - 6, 12, 12), Qt::white);
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(QRectF(pr.left() + 24, pr.top(), pw - 24, pr.height()), Qt::AlignVCenter | Qt::AlignLeft, pill);
    }

    const QString title = m_hasItem ? m_item.title : QStringLiteral("今晚看什么？");
    const qreal maxTW = r.width() - 330;
    p.setFont(uiFont(26, 800));
    p.setPen(Qt::white);
    p.drawText(QRectF(28, 46, maxTW, 36), Qt::AlignVCenter | Qt::AlignLeft,
               QFontMetrics(uiFont(26, 800)).elidedText(title, Qt::ElideRight, int(maxTW)));

    const QString tagline = m_hasItem ? m_item.tagline : QStringLiteral("挑一部喜欢的片子，让今晚亮起来");
    p.setFont(uiFont(13, 500));
    p.setPen(QColor(255, 255, 255, 228));
    p.drawText(QRectF(28, 84, maxTW, 22), Qt::AlignVCenter | Qt::AlignLeft,
               QFontMetrics(uiFont(13, 500)).elidedText(tagline, Qt::ElideRight, int(maxTW)));
}

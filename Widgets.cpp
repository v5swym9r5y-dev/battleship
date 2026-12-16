#include "Widgets.h"

#include <QAction>
#include <QFontMetrics>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QRadialGradient>
#include <QTimer>
#include <QtMath>

// ---------------------------------------------------------------------------
QFont uiFont(int px, int weight, qreal letterSpacing) {
    QFont f(QStringList{ "Microsoft YaHei UI", "Microsoft YaHei" }, -1);
    f.setPixelSize(px);
    f.setWeight(static_cast<QFont::Weight>(weight));
    if (!qFuzzyIsNull(letterSpacing)) f.setLetterSpacing(QFont::AbsoluteSpacing, letterSpacing);
    return f;
}

QMenu* createMenu(QWidget* parent) {
    QMenu* m = new QMenu(parent);
    m->setWindowFlags(m->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    m->setAttribute(Qt::WA_TranslucentBackground);
    m->setFont(uiFont(13));
    return m;
}

QAction* addMenuAction(QMenu* menu, Icon icon, const QString& text, const QColor& color) {
    const QColor c = color.isValid() ? color : PAL().text;
    return menu->addAction(QIcon(iconPixmap(icon, 16, c, 2.0)), text);
}

static QColor blend(const QColor& a, const QColor& b, qreal k) {
    return QColor(int(a.red() + (b.red() - a.red()) * k),
                  int(a.green() + (b.green() - a.green()) * k),
                  int(a.blue() + (b.blue() - a.blue()) * k));
}

static QString clockText(qint64 ms) {
    ms = qMax<qint64>(0, ms);
    const int total = int(ms / 1000);
    return QString("%1:%2").arg(total / 60, 2, 10, QChar('0')).arg(total % 60, 2, 10, QChar('0'));
}

static QPainterPath roundedPath(const QRectF& r, qreal radius) {
    QPainterPath path;
    path.addRoundedRect(r, radius, radius);
    return path;
}

// ===========================================================================
//  IconButton
// ===========================================================================
IconButton::IconButton(Icon icon, int iconSize, QWidget* parent)
    : QAbstractButton(parent), m_icon(icon), m_iconSize(iconSize) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_Hover, true);
    setFixedSize(iconSize + 16, iconSize + 16);
}

QSize IconButton::sizeHint() const { return QSize(m_iconSize + 16, m_iconSize + 16); }

void IconButton::setCustomColors(const QColor& normal, const QColor& hover, const QColor& checked) {
    m_custom = true;
    m_normal = normal;
    m_hover = hover;
    m_checked = checked;
    update();
}

void IconButton::enterEvent(QEnterEvent* e) { QAbstractButton::enterEvent(e); update(); }
void IconButton::leaveEvent(QEvent* e) { QAbstractButton::leaveEvent(e); update(); }

void IconButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool hov = underMouse() && isEnabled();
    const bool chk = isCheckable() && isChecked();
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    QColor fg;
    if (!isEnabled()) fg = PAL().faint;
    else if (m_custom) fg = chk ? m_checked : (hov ? m_hover : m_normal);
    else fg = chk ? PAL().accent : (hov || isDown() ? PAL().text : PAL().subText);

    if (m_paintBg && (chk || hov || isDown())) {
        QColor bg;
        if (m_custom && m_hasHoverBg) bg = m_hoverBg;
        else if (chk) bg = ThemeManager::withAlpha(PAL().accent, 46);
        else bg = ThemeManager::withAlpha(chk || m_useAccentHover ? PAL().accent : PAL().text, isDown() ? 44 : 26);
        p.setPen(Qt::NoPen);
        p.setBrush(bg);
        if (m_round) p.drawEllipse(r);
        else p.drawRoundedRect(r, 9, 9);
    }

    const qreal shrink = isDown() ? 1.2 : 0.0;
    const QRectF ir(r.center().x() - m_iconSize / 2.0 + shrink, r.center().y() - m_iconSize / 2.0 + shrink,
                    m_iconSize - shrink * 2, m_iconSize - shrink * 2);
    drawIcon(p, m_icon, ir, fg);
}

// ===========================================================================
//  PillButton
// ===========================================================================
PillButton::PillButton(const QString& text, Icon icon, PillStyle style, QWidget* parent)
    : QAbstractButton(parent), m_style(style), m_icon(icon) {
    setText(text);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFont(uiFont(14, 600));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setFixedHeight(m_height);
}

QSize PillButton::sizeHint() const {
    const QFontMetrics fm(font());
    int w = fm.horizontalAdvance(text()) + 2 * m_hpad;
    if (m_icon != Icon::None) w += m_iconSize + (text().isEmpty() ? 0 : 8);
    w = qMax(w, m_minWidth);
    return QSize(w, m_height);
}

void PillButton::enterEvent(QEnterEvent* e) { QAbstractButton::enterEvent(e); m_hover = true; update(); }
void PillButton::leaveEvent(QEvent* e) { QAbstractButton::leaveEvent(e); m_hover = false; update(); }

void PillButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) p.setOpacity(0.45);

    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal rad = m_radius < 0 ? r.height() / 2.0 : m_radius;
    const QPainterPath path = roundedPath(r, rad);

    QColor textColor = PAL().text;
    QColor iconColor = PAL().text;

    switch (m_style) {
    case PillStyle::Primary: {
        QLinearGradient g(r.topLeft(), r.topRight());
        g.setColorAt(0.0, PAL().accent);
        g.setColorAt(1.0, PAL().accent2);
        p.fillPath(path, g);
        if (isDown()) p.fillPath(path, QColor(0, 0, 0, 34));
        else if (m_hover) p.fillPath(path, QColor(255, 255, 255, 26));
        textColor = iconColor = Qt::white;
        break;
    }
    case PillStyle::Soft: {
        p.fillPath(path, ThemeManager::withAlpha(PAL().accent, isDown() ? 62 : (m_hover ? 50 : 32)));
        textColor = iconColor = PAL().accent;
        break;
    }
    case PillStyle::Ghost: {
        if (isDown()) p.fillPath(path, ThemeManager::withAlpha(PAL().text, 30));
        else if (m_hover) p.fillPath(path, ThemeManager::withAlpha(PAL().text, 16));
        textColor = iconColor = m_hover ? PAL().text : PAL().subText;
        break;
    }
    case PillStyle::Outline: {
        if (m_hover || isDown()) p.fillPath(path, ThemeManager::withAlpha(PAL().accent, isDown() ? 40 : 26));
        p.setPen(QPen(ThemeManager::withAlpha(PAL().accent, m_hover ? 235 : 150), 1.4));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        textColor = iconColor = PAL().accent;
        break;
    }
    case PillStyle::Danger: {
        QLinearGradient g(r.topLeft(), r.topRight());
        g.setColorAt(0.0, PAL().danger);
        g.setColorAt(1.0, blend(PAL().danger, PAL().accent, 0.42));
        p.fillPath(path, g);
        if (isDown()) p.fillPath(path, QColor(0, 0, 0, 34));
        else if (m_hover) p.fillPath(path, QColor(255, 255, 255, 26));
        textColor = iconColor = Qt::white;
        break;
    }
    case PillStyle::White: {
        p.fillPath(path, isDown() ? QColor(236, 230, 244) : QColor(255, 255, 255));
        if (m_hover) p.fillPath(path, QColor(255, 255, 255, 60));
        textColor = iconColor = PAL().accent;
        break;
    }
    case PillStyle::Glass: {
        p.fillPath(path, QColor(255, 255, 255, isDown() ? 82 : (m_hover ? 62 : 36)));
        p.setPen(QPen(QColor(255, 255, 255, 96), 1.2));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        textColor = iconColor = Qt::white;
        break;
    }
    }

    // ---- 图标 + 文字 ----
    const QFont f = font();
    const QFontMetrics fm(f);
    const bool hasIco = m_icon != Icon::None;
    const bool hasText = !text().isEmpty();
    const int gap = (hasIco && hasText) ? 7 : 0;
    const int tw = hasText ? fm.horizontalAdvance(text()) : 0;
    const int iw = hasIco ? m_iconSize : 0;
    const qreal total = tw + gap + iw;
    qreal x = (width() - total) / 2.0;
    const qreal cy = height() / 2.0;
    if (hasIco) {
        drawIcon(p, m_icon, QRectF(x, cy - m_iconSize / 2.0, m_iconSize, m_iconSize), iconColor);
        x += iw + gap;
    }
    if (hasText) {
        p.setFont(f);
        p.setPen(textColor);
        p.drawText(QRectF(x, 0, tw + 3, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
    }
}

// ===========================================================================
//  NavItem
// ===========================================================================
NavItem::NavItem(Icon icon, const QString& text, QWidget* parent)
    : QAbstractButton(parent), m_icon(icon) {
    setText(text);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFixedHeight(46);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_Hover, true);
}

void NavItem::enterEvent(QEnterEvent* e) { QAbstractButton::enterEvent(e); m_hover = true; update(); }
void NavItem::leaveEvent(QEvent* e) { QAbstractButton::leaveEvent(e); m_hover = false; update(); }

void NavItem::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect()).adjusted(0, 2, 0, -2);
    const QPainterPath path = roundedPath(r, 14);
    const bool chk = isChecked();

    if (chk) {
        QLinearGradient g(r.topLeft(), r.bottomRight());
        g.setColorAt(0.0, ThemeManager::withAlpha(PAL().accent, 66));
        g.setColorAt(1.0, ThemeManager::withAlpha(PAL().accent2, 30));
        p.fillPath(path, g);
        p.setPen(QPen(ThemeManager::withAlpha(PAL().accent, 86), 1.0));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        // 左侧指示条
        QLinearGradient bg(r.left() + 2, 0, r.left() + 6, 0);
        bg.setColorAt(0, PAL().accent);
        bg.setColorAt(1, PAL().accent2);
        p.setPen(Qt::NoPen);
        p.setBrush(bg);
        p.drawRoundedRect(QRectF(r.left() + 1, r.center().y() - 9, 4, 18), 2, 2);
    } else if (m_hover) {
        p.fillPath(path, ThemeManager::withAlpha(PAL().text, 12));
    }

    const QColor fg = chk ? PAL().accent : (m_hover ? PAL().text : PAL().subText);
    drawIcon(p, m_icon, QRectF(r.left() + 18, r.center().y() - 10, 20, 20), fg);

    p.setFont(uiFont(14, chk ? 700 : 500));
    p.setPen(chk ? PAL().text : (m_hover ? PAL().text : PAL().subText));
    const qreal tx = r.left() + 48;
    p.drawText(QRectF(tx, r.top(), r.width() - tx - 46, r.height()), Qt::AlignVCenter | Qt::AlignLeft, text());

    if (m_badge >= 0) {
        const QString s = QString::number(m_badge);
        const QFont fb = uiFont(11, 700);
        const QFontMetrics fm(fb);
        const qreal bw = qMax<qreal>(24, fm.horizontalAdvance(s) + 16);
        const QRectF br(r.right() - 12 - bw, r.center().y() - 10, bw, 20);
        p.setPen(Qt::NoPen);
        if (chk) {
            QLinearGradient g(br.topLeft(), br.topRight());
            g.setColorAt(0, PAL().accent);
            g.setColorAt(1, PAL().accent2);
            p.setBrush(g);
        } else {
            p.setBrush(ThemeManager::withAlpha(PAL().text, 24));
        }
        p.drawRoundedRect(br, 10, 10);
        p.setFont(fb);
        p.setPen(chk ? Qt::white : PAL().subText);
        p.drawText(br, Qt::AlignCenter, s);
    }
}

// ===========================================================================
//  ThemeChip
// ===========================================================================
ThemeChip::ThemeChip(const ThemePalette& preview, int index, QWidget* parent)
    : QAbstractButton(parent), m_index(index), m_name(preview.name),
      m_c1(preview.accent), m_c2(preview.accent2), m_bg(preview.panel) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFixedHeight(42);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void ThemeChip::enterEvent(QEnterEvent* e) { QAbstractButton::enterEvent(e); m_hover = true; update(); }
void ThemeChip::leaveEvent(QEvent* e) { QAbstractButton::leaveEvent(e); m_hover = false; update(); }

void ThemeChip::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const QPainterPath path = roundedPath(r, 13);
    const bool chk = isChecked();

    if (chk) {
        p.fillPath(path, ThemeManager::withAlpha(PAL().accent, 26));
        p.setPen(QPen(ThemeManager::withAlpha(PAL().accent, 150), 1.2));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    } else if (m_hover) {
        p.fillPath(path, ThemeManager::withAlpha(PAL().text, 10));
    }

    const QPointF c(r.left() + 24, r.center().y());
    QLinearGradient g(c.x() - 11, c.y() - 11, c.x() + 11, c.y() + 11);
    g.setColorAt(0, m_c1);
    g.setColorAt(1, m_c2);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(c, 11, 11);
    // 色板中心小白点，像一颗糖果
    p.setBrush(QColor(255, 255, 255, 210));
    p.drawEllipse(c, 3.2, 3.2);
    if (chk) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(PAL().accent, 1.8));
        p.drawEllipse(c, 14.2, 14.2);
    }

    p.setFont(uiFont(13, chk ? 700 : 500));
    p.setPen(chk ? PAL().accent : (m_hover ? PAL().text : PAL().subText));
    p.drawText(QRectF(r.left() + 46, r.top(), r.width() - 46 - 26, r.height()), Qt::AlignVCenter | Qt::AlignLeft, m_name);

    if (chk) drawIcon(p, Icon::Check, QRectF(r.right() - 30, r.center().y() - 8, 16, 16), PAL().accent);
}

// ===========================================================================
//  SearchBox
// ===========================================================================
SearchBox::SearchBox(QWidget* parent) : QLineEdit(parent) {
    setObjectName("searchBox");
    setFixedHeight(40);
    setClearButtonEnabled(false);
    setFont(uiFont(13));
    refreshPalette();
}

void SearchBox::refreshPalette() {
    QPalette pl = palette();
    pl.setColor(QPalette::PlaceholderText, PAL().subText);
    pl.setColor(QPalette::Text, PAL().text);
    pl.setColor(QPalette::Highlight, ThemeManager::withAlpha(PAL().accent, 120));
    pl.setColor(QPalette::HighlightedText, PAL().text);
    setPalette(pl);
}

void SearchBox::paintEvent(QPaintEvent* e) {
    QLineEdit::paintEvent(e);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor ic = hasFocus() || !text().isEmpty() ? PAL().accent : PAL().subText;
    drawIcon(p, Icon::Search, QRectF(15, (height() - 17) / 2.0, 17, 17), ic);
    if (!text().isEmpty()) {
        const QPointF c(width() - 22, height() / 2.0);
        p.setPen(Qt::NoPen);
        p.setBrush(ThemeManager::withAlpha(PAL().text, 34));
        p.drawEllipse(c, 9, 9);
        drawIcon(p, Icon::Close, QRectF(c.x() - 6, c.y() - 6, 12, 12), PAL().text);
    }
}

void SearchBox::mousePressEvent(QMouseEvent* e) {
    if (!text().isEmpty() && e->position().x() > width() - 38) {
        clear();
        return;
    }
    QLineEdit::mousePressEvent(e);
}

// ===========================================================================
//  TimelineSlider
// ===========================================================================
TimelineSlider::TimelineSlider(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setFixedHeight(46);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void TimelineSlider::setRange(qint64 maxMs) {
    m_max = qMax<qint64>(0, maxMs);
    if (m_value > m_max) m_value = m_max;
    update();
}

void TimelineSlider::setValue(qint64 ms) {
    if (m_drag) return;
    m_value = qBound<qint64>(0, ms, qMax<qint64>(m_max, 0));
    update();
}

QRectF TimelineSlider::trackRect() const {
    const qreal ty = height() - 16.0;
    return QRectF(11, ty - 3.0, width() - 22, 6.0);
}

qreal TimelineSlider::xFor(qint64 ms) const {
    const QRectF tr = trackRect();
    if (m_max <= 0) return tr.left();
    return tr.left() + tr.width() * (double(ms) / double(m_max));
}

qint64 TimelineSlider::msAt(qreal x) const {
    const QRectF tr = trackRect();
    if (m_max <= 0) return 0;
    const qreal k = qBound<qreal>(0.0, (x - tr.left()) / tr.width(), 1.0);
    return qint64(k * double(m_max));
}

void TimelineSlider::enterEvent(QEnterEvent* e) { QWidget::enterEvent(e); m_hover = true; update(); }
void TimelineSlider::leaveEvent(QEvent* e) { QWidget::leaveEvent(e); m_hover = false; m_hoverMs = -1; update(); }

void TimelineSlider::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || m_max <= 0) return;
    m_drag = true;
    m_value = msAt(e->position().x());
    if (onDraggingChanged) onDraggingChanged(true);
    if (onSeek) onSeek(m_value);
    update();
}

void TimelineSlider::mouseMoveEvent(QMouseEvent* e) {
    if (m_max <= 0) return;
    m_hoverMs = msAt(e->position().x());
    if (m_drag) m_value = m_hoverMs;
    update();
}

void TimelineSlider::mouseReleaseEvent(QMouseEvent* e) {
    Q_UNUSED(e);
    if (!m_drag) return;
    m_drag = false;
    if (onSeek) onSeek(m_value);
    if (onDraggingChanged) onDraggingChanged(false);
    update();
}

void TimelineSlider::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF tr = trackRect();
    const qreal rad = tr.height() / 2.0;

    // 底轨
    p.setPen(Qt::NoPen);
    p.setBrush(ThemeManager::withAlpha(PAL().text, 36));
    p.drawRoundedRect(tr, rad, rad);

    // 已播放
    const qreal px = xFor(m_value);
    if (m_max > 0 && px > tr.left()) {
        QLinearGradient g(tr.left(), 0, tr.right(), 0);
        g.setColorAt(0.0, PAL().accent);
        g.setColorAt(1.0, PAL().accent2);
        p.setBrush(g);
        p.drawRoundedRect(QRectF(tr.left(), tr.top(), qMin(px - tr.left(), tr.width()), tr.height()), rad, rad);
    }

    // 悬停气泡
    const qint64 tipMs = m_drag ? m_value : m_hoverMs;
    if ((m_hover || m_drag) && m_max > 0 && tipMs >= 0) {
        const QString txt = clockText(tipMs);
        const QFont f = uiFont(11, 600);
        const QFontMetrics fm(f);
        const qreal bw = fm.horizontalAdvance(txt) + 20;
        const qreal bh = 24;
        const qreal kx = qBound<qreal>(tr.left(), xFor(tipMs), tr.right());
        const qreal bx = qBound<qreal>(4.0, kx - bw / 2.0, width() - bw - 4.0);
        const QRectF br(bx, 2, bw, bh);
        p.setPen(QPen(PAL().border, 1));
        p.setBrush(PAL().panelHi);
        p.drawRoundedRect(br, 8, 8);
        // 小三角指向滑块
        const qreal tx = qBound<qreal>(bx + 12, kx, bx + bw - 12);
        QPolygonF tri;
        tri << QPointF(tx - 5, br.bottom() - 0.5) << QPointF(tx + 5, br.bottom() - 0.5) << QPointF(tx, br.bottom() + 5);
        p.setPen(Qt::NoPen);
        p.setBrush(PAL().panelHi);
        p.drawPolygon(tri);
        p.setFont(f);
        p.setPen(PAL().text);
        p.drawText(br, Qt::AlignCenter, txt);
    }

    // 滑块
    const qreal kr = (m_hover || m_drag) ? 8.0 : 6.2;
    const QPointF kc(px, tr.center().y());
    if (m_hover || m_drag) {
        p.setPen(Qt::NoPen);
        p.setBrush(ThemeManager::withAlpha(PAL().accent, 58));
        p.drawEllipse(kc, kr + 7, kr + 7);
    }
    p.setPen(QPen(PAL().accent, 2.6));
    p.setBrush(QColor(255, 255, 255, 250));
    p.drawEllipse(kc, kr, kr);
}

// ===========================================================================
//  VideoCanvas
// ===========================================================================
VideoCanvas::VideoCanvas(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(480, 270);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    m_idleTitle = QStringLiteral("选择一部影片，开始今日放映");
    m_idleHint = QStringLiteral("支持 MP4 / MKV / AVI / MOV / WEBM 等常见格式");
    m_timer = new QTimer(this);
    m_timer->setInterval(16);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_spin = std::fmod(m_spin + 8.5, 360.0);
        update();
    });
}

void VideoCanvas::setFrame(const QImage& img) {
    if (img.isNull()) return;
    m_frame = img;
    m_hasFrame = true;
    m_error.clear();
    if (m_loading) {
        m_loading = false;
        if (m_timer) m_timer->stop();
    }
    update();
}

void VideoCanvas::clearFrame() {
    m_hasFrame = false;
    m_frame = QImage();
    update();
}

void VideoCanvas::setPlaying(bool playing) {
    if (m_playing == playing) return;
    m_playing = playing;
    update();
}

void VideoCanvas::setLoading(bool loading) {
    if (m_loading == loading) return;
    m_loading = loading;
    if (m_timer) {
        if (loading) m_timer->start();
        else m_timer->stop();
    }
    update();
}

void VideoCanvas::setError(const QString& msg) {
    m_error = msg;
    if (!msg.isEmpty()) {
        m_loading = false;
        if (m_timer) m_timer->stop();
    }
    update();
}

void VideoCanvas::setIdleText(const QString& title, const QString& hint) {
    m_idleTitle = title;
    m_idleHint = hint;
    update();
}

void VideoCanvas::enterEvent(QEnterEvent* e) { QWidget::enterEvent(e); m_hover = true; update(); }
void VideoCanvas::leaveEvent(QEvent* e) { QWidget::leaveEvent(e); m_hover = false; update(); }

void VideoCanvas::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton) m_suppressClick = false;
}

void VideoCanvas::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && !m_suppressClick && rect().contains(e->position().toPoint())) {
        if (onClick) onClick();
    }
    m_suppressClick = false;
}

void VideoCanvas::mouseDoubleClickEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton) {
        m_suppressClick = true;
        if (onDoubleClick) onDoubleClick();
    }
}

void VideoCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect();
    const QPainterPath clip = roundedPath(r, 20);
    p.setClipPath(clip);

    // 画布底色 + 氛围光晕
    p.fillRect(r, PAL().canvas);
    QRadialGradient glow(r.right() - 30, r.top() + 10, r.width() * 0.75);
    glow.setColorAt(0.0, ThemeManager::withAlpha(PAL().accent, 42));
    glow.setColorAt(0.55, ThemeManager::withAlpha(PAL().accent2, 14));
    glow.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(r, glow);

    if (m_hasFrame) {
        const QSizeF im(m_frame.width(), m_frame.height());
        const qreal sc = qMin(r.width() / im.width(), r.height() / im.height());
        const QSizeF ds(im.width() * sc, im.height() * sc);
        const QRectF target(r.center().x() - ds.width() / 2.0, r.center().y() - ds.height() / 2.0, ds.width(), ds.height());
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(target, m_frame, QRectF(m_frame.rect()));
    }

    const qreal cx = r.center().x();
    const qreal cy = r.center().y();

    if (!m_error.isEmpty()) {
        p.setPen(Qt::NoPen);
        p.setBrush(ThemeManager::withAlpha(PAL().danger, 44));
        p.drawEllipse(QPointF(cx, cy - 26), 34, 34);
        p.setFont(uiFont(30, 800));
        p.setPen(PAL().danger);
        p.drawText(QRectF(cx - 34, cy - 60, 68, 68), Qt::AlignCenter, "!");
        p.setFont(uiFont(15, 700));
        p.setPen(QColor(255, 255, 255, 235));
        p.drawText(QRectF(r.left() + 40, cy + 24, r.width() - 80, 28), Qt::AlignHCenter, QStringLiteral("播放出了点小状况"));
        p.setFont(uiFont(12.5));
        p.setPen(QColor(255, 255, 255, 170));
        p.drawText(QRectF(r.left() + 60, cy + 54, r.width() - 120, 52), Qt::TextWordWrap | Qt::AlignHCenter, m_error);
    } else if (m_loading) {
        if (m_hasFrame) p.fillRect(r, QColor(5, 4, 12, 118));
        const QPointF c(cx, cy - (m_hasFrame ? 0 : 14));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(PAL().accent, 4.6, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(c.x() - 22, c.y() - 22, 44, 44), int(m_spin * 16), 108 * 16);
        p.setPen(QPen(ThemeManager::withAlpha(PAL().accent2, 70), 4.6, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(c.x() - 22, c.y() - 22, 44, 44), int((m_spin + 180) * 16), 60 * 16);
        p.setFont(uiFont(13.5, 600));
        p.setPen(m_hasFrame ? QColor(255, 255, 255, 225) : PAL().subText);
        p.drawText(QRectF(r.left(), c.y() + 34, r.width(), 26), Qt::AlignHCenter, QStringLiteral("正在点亮银幕…"));
    } else if (!m_hasFrame) {
        p.setPen(Qt::NoPen);
        p.setBrush(ThemeManager::withAlpha(PAL().accent, 34));
        p.drawEllipse(QPointF(cx, cy - 48), 42, 42);
        drawIcon(p, Icon::Film, QRectF(cx - 22, cy - 70, 44, 44), PAL().accent);
        p.setFont(uiFont(19, 700));
        p.setPen(QColor(255, 255, 255, 238));
        p.drawText(QRectF(r.left() + 20, cy + 10, r.width() - 40, 30), Qt::AlignHCenter, m_idleTitle);
        p.setFont(uiFont(12.5));
        p.setPen(QColor(255, 255, 255, 150));
        p.drawText(QRectF(r.left() + 20, cy + 44, r.width() - 40, 24), Qt::AlignHCenter, m_idleHint);
    }

    // 暂停遮罩
    if (m_hasFrame && !m_playing && !m_loading && m_error.isEmpty()) {
        p.fillRect(r, QColor(8, 6, 20, 84));
        p.setPen(Qt::NoPen);
        p.setBrush(ThemeManager::withAlpha(PAL().accent, 62));
        p.drawEllipse(QPointF(cx, cy), 52, 52);
        p.setBrush(QColor(255, 255, 255, 245));
        p.drawEllipse(QPointF(cx, cy), 40, 40);
        drawIcon(p, Icon::Play, QRectF(cx - 20, cy - 24, 46, 46), PAL().accent);
    }
}

// ===========================================================================
//  ToastBar
// ===========================================================================
ToastBar::ToastBar(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_label = new QLabel(this);
    m_label->setStyleSheet("background: transparent;");
    QHBoxLayout* lay = new QHBoxLayout(this);
    lay->setContentsMargins(52, 12, 22, 12);
    lay->setSpacing(0);
    lay->addWidget(m_label);

    m_effect = new QGraphicsOpacityEffect(this);
    m_effect->setOpacity(0.0);
    setGraphicsEffect(m_effect);

    m_anim = new QPropertyAnimation(m_effect, "opacity", this);
    connect(m_anim, &QPropertyAnimation::finished, this, [this]() {
        if (m_effect->opacity() < 0.05) { hide(); m_visibleNow = false; }
    });
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this]() { hideToast(); });

    hide();
}

void ToastBar::present() {
    adjustSize();
    reposition();
    if (!isVisible()) { m_effect->setOpacity(0.0); show(); }
    m_anim->stop();
    m_anim->setDuration(170);
    m_anim->setStartValue(m_effect->opacity());
    m_anim->setEndValue(1.0);
    m_anim->start();
    raise();
    m_visibleNow = true;
}

void ToastBar::showMessage(const QString& text, bool error) {
    m_error = error;
    m_sticky = false;
    m_label->setText(text);
    m_label->setStyleSheet(QString("color:%1; font-size:13px; font-weight:600; background:transparent;")
                               .arg((error ? PAL().danger : PAL().text).name()));
    present();
    m_timer->start(2400);
}

void ToastBar::showSticky(const QString& text, bool error) {
    m_error = error;
    m_sticky = true;
    m_label->setText(text);
    m_label->setStyleSheet(QString("color:%1; font-size:13px; font-weight:600; background:transparent;")
                               .arg((error ? PAL().danger : PAL().text).name()));
    present();
    m_timer->stop();
}

void ToastBar::hideToast() {
    if (!isVisible()) return;
    m_timer->stop();
    m_anim->stop();
    m_anim->setDuration(220);
    m_anim->setStartValue(m_effect->opacity());
    m_anim->setEndValue(0.0);
    m_anim->start();
}

void ToastBar::reposition() {
    if (QWidget* pw = parentWidget()) {
        const int x = (pw->width() - width()) / 2;
        const int y = pw->height() - height() - 26;
        move(qMax(10, x), y);
    }
}

void ToastBar::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal rad = r.height() / 2.0;
    p.setPen(QPen(m_error ? ThemeManager::withAlpha(PAL().danger, 150) : PAL().border, 1.1));
    p.setBrush(PAL().panelHi);
    p.drawRoundedRect(r, rad, rad);

    const QColor c = m_error ? PAL().danger : PAL().accent;
    p.setPen(Qt::NoPen);
    p.setBrush(ThemeManager::withAlpha(c, 46));
    p.drawEllipse(QPointF(26, height() / 2.0), 12, 12);
    drawIcon(p, m_error ? Icon::Info : Icon::Check, QRectF(26 - 7.5, height() / 2.0 - 7.5, 15, 15), c);
}

// ===========================================================================
//  PlayButton
// ===========================================================================
PlayButton::PlayButton(QWidget* parent) : QAbstractButton(parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFixedSize(58, 58);
    setAttribute(Qt::WA_Hover, true);
    setToolTip(QStringLiteral("播放 / 暂停（空格）"));
}

void PlayButton::enterEvent(QEnterEvent* e) { QAbstractButton::enterEvent(e); m_hover = true; update(); }
void PlayButton::leaveEvent(QEvent* e) { QAbstractButton::leaveEvent(e); m_hover = false; update(); }

void PlayButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QPointF c(width() / 2.0, height() / 2.0);
    const qreal r = 25.0 - (isDown() ? 1.5 : 0.0);

    // 外发光
    if (m_hover || isDown()) {
        QRadialGradient rg(c, r + 12);
        rg.setColorAt(0.0, ThemeManager::withAlpha(PAL().accent, 90));
        rg.setColorAt(0.72, ThemeManager::withAlpha(PAL().accent2, 46));
        rg.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(rg);
        p.drawEllipse(c, r + 12, r + 12);
    }

    QLinearGradient g(c.x() - r, c.y() - r, c.x() + r, c.y() + r);
    g.setColorAt(0.0, PAL().accent);
    g.setColorAt(1.0, PAL().accent2);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(c, r, r);
    // 顶部高光
    QRadialGradient hl(c.x() - r * 0.3, c.y() - r * 0.55, r * 0.9);
    hl.setColorAt(0.0, QColor(255, 255, 255, 70));
    hl.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setBrush(hl);
    p.drawEllipse(c, r, r);

    if (m_playing) drawIcon(p, Icon::Pause, QRectF(c.x() - 12, c.y() - 12, 24, 24), Qt::white);
    else drawIcon(p, Icon::Play, QRectF(c.x() - 12, c.y() - 12.5, 25, 25), Qt::white);
}

// ===========================================================================
//  VolumeSlider
// ===========================================================================
VolumeSlider::VolumeSlider(QWidget* parent) : QWidget(parent) {
    setFixedSize(78, 28);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setToolTip(QStringLiteral("拖动调节音量"));
}

void VolumeSlider::setValue(int v) {
    m_value = qBound(0, v, 100);
    update();
}

void VolumeSlider::applyX(qreal x) {
    const qreal left = 8.0, right = width() - 8.0;
    const qreal k = qBound<qreal>(0.0, (x - left) / (right - left), 1.0);
    const int v = int(k * 100.0 + 0.5);
    if (v != m_value) {
        m_value = v;
        if (onValueChanged) onValueChanged(m_value);
    }
    update();
}

void VolumeSlider::enterEvent(QEnterEvent* e) { QWidget::enterEvent(e); m_hover = true; update(); }
void VolumeSlider::leaveEvent(QEvent* e) { QWidget::leaveEvent(e); m_hover = false; update(); }

void VolumeSlider::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    m_drag = true;
    applyX(e->position().x());
}

void VolumeSlider::mouseMoveEvent(QMouseEvent* e) {
    if (m_drag) applyX(e->position().x());
}

void VolumeSlider::mouseReleaseEvent(QMouseEvent* e) {
    Q_UNUSED(e);
    m_drag = false;
    update();
}

void VolumeSlider::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal cy = height() / 2.0;
    const QRectF tr(8, cy - 2.5, width() - 16, 5);
    p.setPen(Qt::NoPen);
    p.setBrush(ThemeManager::withAlpha(PAL().text, 40));
    p.drawRoundedRect(tr, 2.5, 2.5);

    const qreal px = tr.left() + tr.width() * m_value / 100.0;
    if (px > tr.left()) {
        QLinearGradient g(tr.left(), 0, tr.right(), 0);
        g.setColorAt(0.0, PAL().accent);
        g.setColorAt(1.0, PAL().accent2);
        p.setBrush(g);
        p.drawRoundedRect(QRectF(tr.left(), tr.top(), px - tr.left(), tr.height()), 2.5, 2.5);
    }
    const qreal kr = (m_hover || m_drag) ? 6.0 : 4.6;
    if (m_hover || m_drag) {
        p.setBrush(ThemeManager::withAlpha(PAL().accent, 60));
        p.drawEllipse(QPointF(px, cy), kr + 5, kr + 5);
    }
    p.setPen(QPen(PAL().accent, 2.0));
    p.setBrush(Qt::white);
    p.drawEllipse(QPointF(px, cy), kr - 1.2, kr - 1.2);
}

// ===========================================================================
//  ConfirmDialog
// ===========================================================================
ConfirmDialog::ConfirmDialog(QWidget* parent, const QString& title, const QString& message,
                             const QString& okText, bool danger)
    : QDialog(parent) {
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setModal(true);
    setFixedSize(432, 238);
    m_icon = Icon::Trash;
    m_accent = danger ? PAL().danger : PAL().accent;

    QLabel* t = new QLabel(title, this);
    t->setFont(uiFont(17, 700));
    t->setStyleSheet(QString("color:%1; background:transparent;").arg(PAL().text.name()));
    t->setGeometry(92, 34, 310, 30);

    QLabel* msg = new QLabel(message, this);
    msg->setWordWrap(true);
    msg->setFont(uiFont(13));
    msg->setStyleSheet(QString("color:%1; background:transparent;").arg(PAL().subText.name()));
    msg->setGeometry(32, 96, 368, 64);

    m_cancel = new PillButton(QStringLiteral("再想想"), Icon::None, PillStyle::Ghost, this);
    m_cancel->setFixedHeight(40);
    m_cancel->setGeometry(190, 176, 92, 40);

    m_ok = new PillButton(okText, Icon::None, danger ? PillStyle::Danger : PillStyle::Primary, this);
    m_ok->setFixedHeight(40);
    m_ok->setGeometry(292, 176, 108, 40);

    connect(m_cancel, &QAbstractButton::clicked, this, [this]() { reject(); });
    connect(m_ok, &QAbstractButton::clicked, this, [this]() { accept(); });
}

bool ConfirmDialog::ask(QWidget* parent, const QString& title, const QString& message,
                        const QString& okText, bool danger) {
    ConfirmDialog dlg(parent, title, message, okText, danger);
    QWidget* pw = parent ? parent->window() : nullptr;
    if (pw) {
        const QRect g = pw->geometry();
        dlg.move(g.center().x() - dlg.width() / 2, g.center().y() - dlg.height() / 2);
    }
    return dlg.exec() == QDialog::Accepted;
}

void ConfirmDialog::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(QPen(PAL().border, 1.0));
    p.setBrush(PAL().panelHi);
    p.drawRoundedRect(r, 22, 22);

    p.setPen(Qt::NoPen);
    p.setBrush(ThemeManager::withAlpha(m_accent, 40));
    p.drawEllipse(QPointF(58, 50), 24, 24);
    drawIcon(p, m_icon, QRectF(58 - 11, 50 - 11, 22, 22), m_accent);
}

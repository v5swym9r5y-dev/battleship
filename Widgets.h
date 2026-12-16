#pragma once
// ============================================================================
//  Widgets.h —— 基础自绘控件库（图标按钮、胶囊按钮、导航项、时间轴、视频画布、
//               搜索框、提示条、确认对话框等）
// ============================================================================
#include <QAbstractButton>
#include <QDialog>
#include <QLineEdit>
#include <QWidget>
#include <QImage>
#include <QMenu>
#include <functional>
#include "Icons.h"
#include "Theme.h"

class QLabel;
class QTimer;
class QGraphicsOpacityEffect;
class QPropertyAnimation;

// 便捷：当前主题 / 字号
inline const ThemePalette& PAL() { return ThemeManager::pal(); }
QFont uiFont(int px, int weight = QFont::Normal, qreal letterSpacing = 0.0);

// 创建统一样式的圆角右键菜单
QMenu* createMenu(QWidget* parent);
QAction* addMenuAction(QMenu* menu, Icon icon, const QString& text, const QColor& color = QColor());

// ---------------------------------------------------------------------------
//  IconButton —— 纯图标按钮：悬停有柔和底色，选中用强调色
// ---------------------------------------------------------------------------
class IconButton : public QAbstractButton {
public:
    IconButton(Icon icon, int iconSize = 20, QWidget* parent = nullptr);

    void setIcon(Icon icon) { m_icon = icon; update(); }
    Icon icon() const { return m_icon; }
    void setIconSize(int px) { m_iconSize = px; update(); }
    void setRounded(bool round) { m_round = round; update(); }
    void setHoverBackground(bool on) { m_paintBg = on; update(); }
    // 自定义配色（不设置则跟随主题）
    void setCustomColors(const QColor& normal, const QColor& hover, const QColor& checked);
    void clearCustomColors() { m_custom = false; update(); }
    // 指定悬停时的底色（如关闭按钮的红色悬停底）
    void setHoverBg(const QColor& c) { m_hoverBg = c; m_hasHoverBg = true; update(); }
    // 悬停底色使用强调色而非中性色
    void setAccentHover(bool on) { m_useAccentHover = on; update(); }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    Icon m_icon;
    int m_iconSize;
    bool m_round = true;
    bool m_paintBg = true;
    bool m_custom = false;
    bool m_useAccentHover = false;
    bool m_hasHoverBg = false;
    QColor m_normal, m_hover, m_checked, m_hoverBg;
};

// ---------------------------------------------------------------------------
//  PillButton —— 胶囊按钮：Primary / Soft / Ghost / Outline / Danger / White / Glass
// ---------------------------------------------------------------------------
enum class PillStyle { Primary, Soft, Ghost, Outline, Danger, White, Glass };

class PillButton : public QAbstractButton {
public:
    PillButton(const QString& text, Icon icon, PillStyle style = PillStyle::Primary, QWidget* parent = nullptr);

    void setPillStyle(PillStyle s) { m_style = s; update(); }
    void setIcon(Icon icon) { m_icon = icon; update(); }
    void setText(const QString& t) { QAbstractButton::setText(t); updateGeometry(); update(); }
    void setIconSize(int px) { m_iconSize = px; updateGeometry(); update(); }
    void setFixedHeight(int h) { m_height = h; QWidget::setFixedHeight(h); }
    void setMinWidth(int w) { m_minWidth = w; updateGeometry(); }
    void setRadius(int r) { m_radius = r; update(); }
    void setHorizontalPadding(int pad) { m_hpad = pad; updateGeometry(); }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    PillStyle m_style;
    Icon m_icon;
    int m_iconSize = 18;
    int m_hpad = 18;
    int m_height = 40;
    int m_minWidth = 0;
    int m_radius = -1;
    bool m_hover = false;
};

// ---------------------------------------------------------------------------
//  NavItem —— 侧边栏导航项：选中时渐变底 + 左侧指示条 + 计数徽章
// ---------------------------------------------------------------------------
class NavItem : public QAbstractButton {
public:
    NavItem(Icon icon, const QString& text, QWidget* parent = nullptr);
    void setBadge(int count) { m_badge = count; update(); }

protected:
    void paintEvent(QPaintEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    Icon m_icon;
    int m_badge = -1;
    bool m_hover = false;
};

// ---------------------------------------------------------------------------
//  ThemeChip —— 主题切换项：色板 + 名称 + 选中对勾
// ---------------------------------------------------------------------------
class ThemeChip : public QAbstractButton {
public:
    ThemeChip(const ThemePalette& preview, int index, QWidget* parent = nullptr);
    int themeIndex() const { return m_index; }

protected:
    void paintEvent(QPaintEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    int m_index;
    QString m_name;
    QColor m_c1, m_c2, m_bg;
    bool m_hover = false;
};

// ---------------------------------------------------------------------------
//  SearchBox —— 带放大镜与清除按钮的搜索输入框
// ---------------------------------------------------------------------------
class SearchBox : public QLineEdit {
public:
    explicit SearchBox(QWidget* parent = nullptr);
    void refreshPalette();

protected:
    void paintEvent(QPaintEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
};

// ---------------------------------------------------------------------------
//  TimelineSlider —— 播放进度条：渐变进度、悬停放大、气泡时间提示
// ---------------------------------------------------------------------------
class TimelineSlider : public QWidget {
public:
    explicit TimelineSlider(QWidget* parent = nullptr);

    void setRange(qint64 maxMs);
    void setValue(qint64 ms);
    qint64 value() const { return m_value; }
    qint64 maximum() const { return m_max; }
    bool isDragging() const { return m_drag; }

    std::function<void(qint64)> onSeek;
    std::function<void(bool)> onDraggingChanged;

protected:
    void paintEvent(QPaintEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;
    QSize sizeHint() const override { return QSize(200, 46); }

private:
    qint64 msAt(qreal x) const;
    QRectF trackRect() const;
    qreal xFor(qint64 ms) const;

    qint64 m_max = 0;
    qint64 m_value = 0;
    qint64 m_hoverMs = -1;
    bool m_drag = false;
    bool m_hover = false;
    bool m_hoverKnob = false;
};

// ---------------------------------------------------------------------------
//  VideoCanvas —— 视频画布：渲染解码帧、暂停遮罩、加载指示、错误/空态画面
// ---------------------------------------------------------------------------
class VideoCanvas : public QWidget {
public:
    explicit VideoCanvas(QWidget* parent = nullptr);

    void setFrame(const QImage& img);
    void clearFrame();
    void setPlaying(bool playing);
    void setLoading(bool loading);
    void setError(const QString& msg);
    void setIdleText(const QString& title, const QString& hint);
    bool hasFrame() const { return m_hasFrame; }
    QImage currentFrame() const { return m_frame; }

    std::function<void()> onClick;
    std::function<void()> onDoubleClick;

protected:
    void paintEvent(QPaintEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    QImage m_frame;
    bool m_hasFrame = false;
    bool m_playing = false;
    bool m_loading = false;
    bool m_hover = false;
    bool m_suppressClick = false;
    QString m_error;
    QString m_idleTitle;
    QString m_idleHint;
    qreal m_spin = 0.0;
    QTimer* m_timer = nullptr;
};

// ---------------------------------------------------------------------------
//  ToastBar —— 悬浮提示条（自动淡入淡出；支持常驻进度提示）
// ---------------------------------------------------------------------------
class ToastBar : public QWidget {
public:
    explicit ToastBar(QWidget* parent);

    void showMessage(const QString& text, bool error = false);  // 2.4 秒后自动消失
    void showSticky(const QString& text, bool error = false);   // 常驻，直到被替换或隐藏
    void hideToast();
    void reposition();

protected:
    void paintEvent(QPaintEvent* e) override;

private:
    void present();

    QLabel* m_label = nullptr;
    QGraphicsOpacityEffect* m_effect = nullptr;
    QPropertyAnimation* m_anim = nullptr;
    QTimer* m_timer = nullptr;
    bool m_error = false;
    bool m_sticky = false;
    bool m_visibleNow = false;
};

// ---------------------------------------------------------------------------
//  PlayButton —— 播放器中央的大号渐变播放 / 暂停按钮
// ---------------------------------------------------------------------------
class PlayButton : public QAbstractButton {
public:
    explicit PlayButton(QWidget* parent = nullptr);
    void setPlaying(bool playing) { m_playing = playing; update(); }
    bool isPlaying() const { return m_playing; }
    QSize sizeHint() const override { return QSize(56, 56); }

protected:
    void paintEvent(QPaintEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    bool m_playing = false;
    bool m_hover = false;
};

// ---------------------------------------------------------------------------
//  VolumeSlider —— 音量条
// ---------------------------------------------------------------------------
class VolumeSlider : public QWidget {
public:
    explicit VolumeSlider(QWidget* parent = nullptr);
    void setValue(int v);
    int value() const { return m_value; }
    std::function<void(int)> onValueChanged;

protected:
    void paintEvent(QPaintEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    void applyX(qreal x);
    int m_value = 80;
    bool m_drag = false;
    bool m_hover = false;
};

// ---------------------------------------------------------------------------
//  ConfirmDialog —— 自绘圆角确认对话框（删除前二次确认）
// ---------------------------------------------------------------------------
class ConfirmDialog : public QDialog {
public:
    ConfirmDialog(QWidget* parent, const QString& title, const QString& message,
                  const QString& okText, bool danger = true);
    static bool ask(QWidget* parent, const QString& title, const QString& message,
                    const QString& okText, bool danger = true);

protected:
    void paintEvent(QPaintEvent* e) override;

private:
    Icon m_icon;
    QColor m_accent;
    PillButton* m_cancel = nullptr;
    PillButton* m_ok = nullptr;
};

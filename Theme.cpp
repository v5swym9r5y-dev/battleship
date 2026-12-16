#include "Theme.h"

ThemeManager& ThemeManager::instance() {
    static ThemeManager mgr;
    return mgr;
}

QString ThemeManager::rgba(const QColor& c, int alpha) {
    return QString("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha);
}

QColor ThemeManager::withAlpha(const QColor& c, int alpha) {
    QColor r = c;
    r.setAlpha(alpha);
    return r;
}

ThemeManager::ThemeManager() {
    // ---------- 1. 午夜霓虹（默认：深色 + 粉紫霓虹，影院氛围） ----------
    ThemePalette midnight;
    midnight.id = "midnight";
    midnight.name = QStringLiteral("午夜霓虹");
    midnight.tagline = QStringLiteral("沉浸式影院氛围");
    midnight.dark = true;
    midnight.bg        = QColor("#0D0A1C");
    midnight.bg2       = QColor("#1B1238");
    midnight.panel     = QColor("#131029");
    midnight.panelHi   = QColor("#221C40");
    midnight.card      = QColor("#1B1636");
    midnight.cardHover = QColor("#282050");
    midnight.canvas    = QColor("#06040F");
    midnight.text      = QColor("#F6F2FF");
    midnight.subText   = QColor("#A79FC8");
    midnight.faint     = QColor("#6F6792");
    midnight.border    = QColor("#2C2556");
    midnight.accent    = QColor("#FF4D8D");
    midnight.accent2   = QColor("#8B5CFF");
    midnight.accent3   = QColor("#35D6FF");
    midnight.danger    = QColor("#FF5C6C");
    midnight.ok        = QColor("#3DDC97");
    m_themes.append(midnight);

    // ---------- 2. 奶油晨光（浅色暖调，明媚少女感） ----------
    ThemePalette cream;
    cream.id = "cream";
    cream.name = QStringLiteral("奶油晨光");
    cream.tagline = QStringLiteral("温柔奶油橘粉");
    cream.dark = false;
    cream.bg        = QColor("#FFF4EC");
    cream.bg2       = QColor("#FFE4D4");
    cream.panel     = QColor("#FFFFFF");
    cream.panelHi   = QColor("#FFFBF7");
    cream.card      = QColor("#FFFFFF");
    cream.cardHover = QColor("#FFF1E6");
    cream.canvas    = QColor("#241A2E");
    cream.text      = QColor("#2B1C33");
    cream.subText   = QColor("#8C7B93");
    cream.faint     = QColor("#BCAFC2");
    cream.border    = QColor("#F3DFD2");
    cream.accent    = QColor("#FF6B57");
    cream.accent2   = QColor("#FFA630");
    cream.accent3   = QColor("#FF5FA2");
    cream.danger    = QColor("#F4544C");
    cream.ok        = QColor("#1FBF75");
    m_themes.append(cream);

    // ---------- 3. 薄荷汽水（浅色冷调，清爽通透） ----------
    ThemePalette mint;
    mint.id = "mint";
    mint.name = QStringLiteral("薄荷汽水");
    mint.tagline = QStringLiteral("清爽薄荷气泡");
    mint.dark = false;
    mint.bg        = QColor("#EFFBF6");
    mint.bg2       = QColor("#DCF6EE");
    mint.panel     = QColor("#FFFFFF");
    mint.panelHi   = QColor("#F6FEFB");
    mint.card      = QColor("#FFFFFF");
    mint.cardHover = QColor("#E7F9F2");
    mint.canvas    = QColor("#06231F");
    mint.text      = QColor("#10302B");
    mint.subText   = QColor("#5D8078");
    mint.faint     = QColor("#A2BBB4");
    mint.border    = QColor("#D2EEE5");
    mint.accent    = QColor("#10B981");
    mint.accent2   = QColor("#22B8F0");
    mint.accent3   = QColor("#7C6BFF");
    mint.danger    = QColor("#F4604F");
    mint.ok        = QColor("#10B981");
    m_themes.append(mint);

    m_index = 0;
}

void ThemeManager::setTheme(int index) {
    if (index < 0 || index >= m_themes.size()) return;
    m_index = index;
    if (onChanged) onChanged();
}

QString ThemeManager::globalStyleSheet(const ThemePalette& p) {
    QString css;
    // 全局字体 & 文字色
    css += QString(
        "* { font-family: \"Microsoft YaHei UI\", \"Microsoft YaHei\", \"PingFang SC\", \"Segoe UI\", sans-serif; }\n"
        "QWidget { color: %1; }\n")
        .arg(p.text.name());

    // 提示气泡
    css += QString(
        "QToolTip { background-color: %1; color: %2; border: 1px solid %3; border-radius: 8px;"
        " padding: 6px 10px; font-size: 12px; }\n")
        .arg(p.panelHi.name(), p.text.name(), p.border.name());

    // 右键菜单（配合透明圆角窗口使用）
    css += QString(
        "QMenu { background-color: %1; border: 1px solid %2; border-radius: 14px; padding: 7px; }\n"
        "QMenu::item { padding: 9px 30px 9px 16px; border-radius: 9px; background: transparent; color: %3; font-size: 13px; }\n"
        "QMenu::item:selected { background: %4; color: %5; }\n"
        "QMenu::item:disabled { color: %6; }\n"
        "QMenu::separator { height: 1px; background: %2; margin: 6px 10px; }\n"
        "QMenu::icon { padding-left: 8px; }\n")
        .arg(p.panelHi.name(), p.border.name(), p.text.name(),
             rgba(p.accent, 38), p.accent.name(), p.faint.name());

    // 滚动条
    css += QString(
        "QScrollBar:vertical { background: transparent; width: 12px; margin: 4px 3px 4px 3px; }\n"
        "QScrollBar::handle:vertical { background: %1; border-radius: 3px; min-height: 40px; }\n"
        "QScrollBar::handle:vertical:hover { background: %2; }\n"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; width: 0px; background: transparent; }\n"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }\n"
        "QScrollBar:horizontal { height: 0px; }\n"
        "QScrollArea { background: transparent; border: none; }\n"
        "QScrollArea > QWidget > QWidget { background: transparent; }\n")
        .arg(rgba(p.subText, 90), rgba(p.accent, 170));

    // 搜索框
    css += QString(
        "QLineEdit#searchBox { background: %1; border: 1px solid %2; border-radius: 20px;"
        " padding-left: 42px; padding-right: 36px; color: %3; font-size: 13.5px;"
        " selection-background-color: %4; selection-color: %3; }\n"
        "QLineEdit#searchBox:focus { border: 1px solid %5; background: %6; }\n")
        .arg(rgba(p.text, p.dark ? 20 : 0), p.dark ? p.border.name() : p.border.name(),
             p.text.name(), rgba(p.accent, 90),
             rgba(p.accent, 180), p.dark ? rgba(p.text, 30) : p.panelHi.name());

    if (p.dark) {
        css += QString("QLineEdit#searchBox { background: %1; }\n").arg(rgba(p.text, 20));
    } else {
        css += QString("QLineEdit#searchBox { background: %1; }\n").arg(p.card.name());
    }

    // 普通标签
    css += QString("QLabel { background: transparent; color: %1; }\n").arg(p.text.name());
    css += QString("QLabel#pageTitle { font-size: 27px; font-weight: 800; color: %1; }\n").arg(p.text.name());
    css += QString("QLabel#pageSub { font-size: 13px; color: %1; }\n").arg(p.subText.name());
    css += QString("QLabel#sectionTitle { font-size: 17px; font-weight: 700; color: %1; }\n").arg(p.text.name());
    css += QString("QLabel#metaLabel { font-size: 12px; color: %1; }\n").arg(p.subText.name());
    css += QString("QLabel#sidebarLabel { font-size: 11.5px; font-weight: 600; color: %1; letter-spacing: 2px; }\n").arg(p.faint.name());
    css += QString("QLabel#logoTitle { font-size: 20px; font-weight: 800; color: %1; letter-spacing: 1px; }\n").arg(p.text.name());
    css += QString("QLabel#logoSub { font-size: 9.5px; font-weight: 700; color: %1; letter-spacing: 3px; }\n").arg(p.accent.name());
    css += QString("QLabel#hintLabel { font-size: 11.5px; color: %1; }\n").arg(p.faint.name());
    css += QString("QLabel#listTitle { font-size: 19px; font-weight: 800; color: %1; }\n").arg(p.text.name());
    css += QString("QLabel#playerTitle { font-size: 18px; font-weight: 800; color: %1; }\n").arg(p.text.name());
    css += QString("QLabel#queueTitle { font-size: 15px; font-weight: 700; color: %1; }\n").arg(p.text.name());

    // 对话框
    css += QString("QDialog { background: transparent; }\n");
    return css;
}
